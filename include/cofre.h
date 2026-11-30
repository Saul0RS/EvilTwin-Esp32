#pragma once
#include <Arduino.h>

// "Cofre" de configuracao do dispositivo.
// Implementado sobre a NVS (Non-Volatile Storage) do ESP32.
//
// ATENCAO: sem NVS Encryption, os valores ficam em texto puro
// na particao nvs da flash. E exatamente isso que o dump revela.

bool   cofreIniciar();
String cofreLerToken();
bool   cofreGravarToken(const String& token);
