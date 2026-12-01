#pragma once

// ============================================================
//  PORTAL CATIVO CESAR SCHOOL - ESP32 NodeMCU-32S
//  ------------------------------------------------------------
//  Toda a configuracao do firmware fica neste arquivo.
//  Depois de alterar:  pio run -t upload
// ============================================================

// ---------- AP aberto ----------
// Nome da rede exibida no celular da vitima.
#define ET_SSID   "wifiCaptivePortal" // nome do wifi do captive portal

// Senha do AP. "" = rede ABERTA (necessario para o portal aparecer).
#define ET_SENHA  ""

// Canal usado quando NAO ha uplink.
#define ET_CANAL  6

// ---------- Uplink (internet real) ----------
// Wi-Fi de verdade que a placa usa para dar internet aos clientes do AP.
// Preencha com uma rede 2,4 GHz sua para ativar o NAT.
// Deixe UP_SSID vazio para rodar so o portal (sem internet).
#define UP_SSID        "" // nome do wifi q possui internet
#define UP_SENHA       "" // senha do wifi q possui internet
#define UP_TIMEOUT_MS  15000

// ---------- Portal ----------
#define ET_MAX_CRED     10
#define ET_ADMIN_TOKEN  "lab2026"     // /admin?t=lab2026
#define ET_PINO_LED     2             // LED azul da placa (GPIO2)
