#pragma once

// ============================================================
//  PROJETO #1 - EXTRACAO DE FIRMWARE E SEGREDOS
//  ------------------------------------------------------------
//  Este arquivo representa a falha classica de um dispositivo
//  IoT: segredos embutidos no firmware, em texto puro.
//
//  Em um produto real, NADA disso deveria estar aqui.
//  O objetivo e demonstrar o que um atacante com acesso
//  fisico consegue ler apenas com um cabo USB.
//
//  >>> Troque pelos valores do SEU laboratorio se quiser. <<<
//  (use dados ficticios; nunca commite credenciais reais)
// ============================================================

// Credenciais da rede Wi-Fi.
// O Arduino tambem grava esses valores na NVS ao chamar WiFi.begin().
#define WIFI_SSID    "Laboratorio_IoT"
#define WIFI_SENHA   "Senha_WiFi_Do_Lab_2026"

// Chave de API usada para falar com o "backend".
#define API_KEY      "sk_live_51H8xQ2eZvKYlo2C_DEMO_NAO_E_REAL"

// Token de provisionamento (vai para a NVS em texto puro).
#define DEVICE_TOKEN "tok_esp32_a1b2c3d4e5f6"

// Metadados do "produto".
#define DEVICE_MODEL "SensorTemp-ESP32"
#define FIRMWARE_VER "1.0.0"
