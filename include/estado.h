#pragma once

#include <Arduino.h>

// Estado compartilhado entre os modulos.
// Definido em src/main.cpp, lido por portal.cpp / dns_portal.cpp.

extern String g_ssid;      // SSID do AP no ar
extern int    g_canal;     // canal do radio
extern bool   g_uplink;    // STA conectado a internet real?
extern bool   g_nat;       // NAPT ativo?
