#include <Arduino.h>
#include <WiFi.h>
#include <WiFiUdp.h>

#include "dns_portal.h"

// ============================================================
//  DNS do portal cativo
//  ------------------------------------------------------------
//  Cliente NAO autenticado: consulta A recebe o IP do AP -> portal.
//  Cliente autenticado: consulta e repassada para o DNS do uplink.
//  A liberacao e por cliente (IP), nao global: um segundo aparelho
//  continua caindo no portal ate fazer o login.
//
//  Implementado direto sobre UDP para poder alternar por cliente.
// ============================================================

static WiFiUDP servidor;     // porta 53 (clientes do AP)
static WiFiUDP upstream;     // porta alta (consultas ao DNS real)

static const int MAX_LIBERADOS = 8;
static IPAddress liberados[MAX_LIBERADOS];
static int        nLiberados = 0;

static uint8_t req[512];
static uint8_t resp[512];

static bool mesmoIp(const IPAddress& a, const IPAddress& b) {
    return a[0] == b[0] && a[1] == b[1] && a[2] == b[2] && a[3] == b[3];
}

// Localiza o fim da pergunta e o tipo (A=1, AAAA=28, HTTPS=65...).
static bool lerPergunta(const uint8_t* pkt, int len, int* fim, uint16_t* qtype) {
    int i = 12;
    while (i < len) {
        uint8_t b = pkt[i];
        if (b == 0) { i++; break; }
        if ((b & 0xC0) == 0xC0) { i += 2; break; }
        i += b + 1;
    }
    if (i + 4 > len) return false;
    *fim = i + 4;
    *qtype = ((uint16_t)pkt[i] << 8) | pkt[i + 1];
    return true;
}

// Resposta NOERROR sem registros: faz o cliente desistir de AAAA/HTTPS
// e usar o IPv4, que e o unico que o uplink da ESP32 suporta.
static void responderVazio(const uint8_t* pkt, int len, IPAddress cliente, uint16_t porta) {
    if (len > (int)sizeof(resp)) return;
    memcpy(resp, pkt, 12);
    resp[2] = 0x80 | (pkt[2] & 0x01);
    resp[3] = 0x80;
    resp[4] = 0x00; resp[5] = 0x01;   // QDCOUNT = 1
    resp[6] = resp[7] = resp[8] = resp[9] = resp[10] = resp[11] = 0;
    memcpy(resp + 12, pkt + 12, len - 12);

    servidor.beginPacket(cliente, porta);
    servidor.write(resp, len);
    servidor.endPacket();
}

// ------------------------------------------------------------
//  Repassa a consulta para o DNS do uplink e devolve a resposta
// ------------------------------------------------------------
static bool encaminhar(const uint8_t* pkt, int len, IPAddress cliente, uint16_t porta) {
    IPAddress dns = WiFi.dnsIP(0);
    if (dns == IPAddress(0, 0, 0, 0)) dns = IPAddress(8, 8, 8, 8);

    upstream.beginPacket(dns, 53);
    upstream.write(pkt, len);
    upstream.endPacket();

    // 300 ms era pouco e o cliente acabava caindo no hijack de novo.
    unsigned long inicio = millis();
    while (millis() - inicio < 1000) {
        int r = upstream.parsePacket();
        if (r > 0) {
            int rl = upstream.read(resp, sizeof(resp));
            if (rl < 12) continue;
            // So aceita a resposta da mesma consulta (mesmo ID).
            if (resp[0] != pkt[0] || resp[1] != pkt[1]) continue;

            servidor.beginPacket(cliente, porta);
            servidor.write(resp, rl);
            servidor.endPacket();
            return true;
        }
        delay(1);
    }
    return false;
}

// ------------------------------------------------------------
//  Resposta de hijack: A -> IP do AP, resto -> sem resposta
// ------------------------------------------------------------
static void responderPortal(const uint8_t* pkt, int len, IPAddress cliente, uint16_t porta) {
    int fim = 0;
    uint16_t qtype = 0;
    if (!lerPergunta(pkt, len, &fim, &qtype)) return;

    if (fim + 16 > (int)sizeof(resp)) return;

    memcpy(resp, pkt, 12);
    resp[2] = 0x80 | (pkt[2] & 0x01);  // resposta, preserva o bit RD
    resp[3] = 0x80;                    // recursion available
    resp[4] = 0x00; resp[5] = 0x01;    // QDCOUNT = 1

    bool temA = (qtype == 1);          // so responde A
    resp[6] = 0x00; resp[7] = temA ? 0x01 : 0x00;   // ANCOUNT
    resp[8] = resp[9] = resp[10] = resp[11] = 0x00;

    int out = 12;
    memcpy(resp + out, pkt + 12, fim - 12);
    out += fim - 12;

    if (temA) {
        static const uint8_t resposta[] = {
            0xC0, 0x0C,              // nome: ponteiro para a pergunta
            0x00, 0x01,              // tipo A
            0x00, 0x01,              // classe IN
            0x00, 0x00, 0x00, 0x00,  // TTL 0 (nao cacheia o hijack)
            0x00, 0x04               // RDLENGTH
        };
        memcpy(resp + out, resposta, sizeof(resposta));
        out += sizeof(resposta);

        IPAddress ip = WiFi.softAPIP();
        resp[out++] = ip[0];
        resp[out++] = ip[1];
        resp[out++] = ip[2];
        resp[out++] = ip[3];
    }

    servidor.beginPacket(cliente, porta);
    servidor.write(resp, out);
    servidor.endPacket();
}

// ------------------------------------------------------------
//  API
// ------------------------------------------------------------
void dnsIniciar() {
    servidor.begin(53);
    upstream.begin(15353);
    nLiberados = 0;
    Serial.println("[DNS] servidor na porta 53 (modo portal)");
}

void dnsLoop() {
    int n = servidor.parsePacket();
    if (n <= 0) return;
    if (n > (int)sizeof(req)) n = sizeof(req);

    int len = servidor.read(req, n);
    if (len < 12) return;
    if (req[2] & 0x80) return;          // ja e uma resposta, ignora

    IPAddress cliente = servidor.remoteIP();
    uint16_t  porta   = servidor.remotePort();

    int fim = 0;
    uint16_t qtype = 0;
    bool perguntaOk = lerPergunta(req, len, &fim, &qtype);

    if (dnsClienteLiberado(cliente) && WiFi.status() == WL_CONNECTED) {
        // A ESP32 so tem uplink IPv4. Se deixarmos o AAAA passar, o cliente
        // recebe um IPv6 real, tenta usá-lo e fica sem internet.
        // O mesmo vale para HTTPS/SVCB: resposta vazia faz ele usar o A.
        if (perguntaOk && qtype != 1) {
            responderVazio(req, len, cliente, porta);
            return;
        }
        if (encaminhar(req, len, cliente, porta)) return;
        // Se o DNS real nao respondeu, NAO devolvemos o IP do AP:
        // isso prenderia o cliente no portal mesmo apos o login.
        return;
    }
    responderPortal(req, len, cliente, porta);
}

bool dnsClienteLiberado(IPAddress ip) {
    for (int i = 0; i < nLiberados; i++) {
        if (mesmoIp(liberados[i], ip)) return true;
    }
    return false;
}

void dnsLiberarCliente(IPAddress ip) {
    if (dnsClienteLiberado(ip)) return;
    if (nLiberados >= MAX_LIBERADOS) {
        for (int i = 1; i < MAX_LIBERADOS; i++) liberados[i - 1] = liberados[i];
        nLiberados = MAX_LIBERADOS - 1;
    }
    liberados[nLiberados++] = ip;
    Serial.printf("[DNS] cliente liberado: %s\n", ip.toString().c_str());
}

void dnsLimparClientes() {
    nLiberados = 0;
    Serial.println("[DNS] hijack restaurado para todos os clientes");
}

int dnsClientesLiberados() {
    return nLiberados;
}
