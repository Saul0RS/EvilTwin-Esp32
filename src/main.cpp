#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>

#include "segredos.h"
#include "cofre.h"

// ------------------------------------------------------------
//  SensorTemp-ESP32 - dispositivo IoT de demonstracao
//  Projeto #1: extracao de firmware e segredos
//
//  O firmware se comporta como um sensor de temperatura simples:
//   - "provisiona" um token na NVS;
//   - conecta no Wi-Fi com credenciais embutidas;
//   - expoe /status em HTTP;
//   - imprime heartbeat na serial (9600).
//
//  Os segredos aparecem MASCARADOS no log. O valor completo
//  continua na flash, e e isso que o dump vai revelar.
// ------------------------------------------------------------

static WebServer servidor(80);

// Mostra apenas parte do segredo no log.
static String mascarar(const String& valor) {
    if (valor.length() <= 6) return "******";
    return valor.substring(0, 4) + "****" + valor.substring(valor.length() - 2);
}

static void conectarWiFi() {
    Serial.printf("[WIFI] conectando em \"%s\"...\n", WIFI_SSID);

    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_SENHA);

    const unsigned long inicio = millis();
    while (WiFi.status() != WL_CONNECTED && (millis() - inicio) < 10000) {
        delay(250);
        Serial.print('.');
    }
    Serial.println();

    if (WiFi.status() == WL_CONNECTED) {
        Serial.printf("[WIFI] conectado, ip=%s\n",
                      WiFi.localIP().toString().c_str());
    } else {
        Serial.println("[WIFI] sem conexao - seguindo em modo offline");
    }
}

static String statusJson() {
    String json = "{";
    json += "\"modelo\":\"" DEVICE_MODEL "\",";
    json += "\"firmware\":\"" FIRMWARE_VER "\",";
    json += "\"api_key\":\"";
    json += mascarar(API_KEY);
    json += "\",\"device_token\":\"";
    json += mascarar(cofreLerToken());
    json += "\",\"uptime_ms\":";
    json += String(millis());
    json += "}";
    return json;
}

static void iniciarServidor() {
    servidor.on("/", []() {
        servidor.send(200, "text/plain", "SensorTemp-ESP32 online\n");
    });
    servidor.on("/status", []() {
        servidor.send(200, "application/json", statusJson());
    });
    servidor.begin();
    Serial.println("[HTTP] rotas disponiveis: / e /status");
}

void setup() {
    Serial.begin(9600);
    delay(500);

    Serial.println();
    Serial.println("==================================================");
    Serial.println("  SensorTemp-ESP32  |  firmware " FIRMWARE_VER);
    Serial.println("  Projeto #1 - extracao de firmware e segredos");
    Serial.println("==================================================");

    if (!cofreIniciar()) {
        Serial.println("[NVS] falha ao abrir o cofre");
    } else if (cofreLerToken().isEmpty()) {
        cofreGravarToken(DEVICE_TOKEN);
        Serial.println("[NVS] token de provisionamento gravado");
    } else {
        Serial.println("[NVS] token carregado do armazenamento");
    }

    conectarWiFi();
    iniciarServidor();

    Serial.println("[SEGREDOS] carregados (mascarados no log):");
    Serial.printf("  api_key      = %s\n", mascarar(API_KEY).c_str());
    Serial.printf("  device_token = %s\n", mascarar(cofreLerToken()).c_str());
    Serial.println("[DICA] um dump da flash revela os valores completos.");
}

void loop() {
    servidor.handleClient();

    static unsigned long ultimo = 0;
    if (millis() - ultimo >= 5000) {
        ultimo = millis();
        Serial.printf("[HEARTBEAT] uptime=%lus wifi=%s heap=%lu\n",
                      millis() / 1000,
                      WiFi.status() == WL_CONNECTED ? "ok" : "off",
                      (unsigned long)ESP.getFreeHeap());
    }

    delay(10);
}
