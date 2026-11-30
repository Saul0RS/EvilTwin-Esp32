#pragma once

#include <Arduino.h>

// Portal cativo (HTTP) e captura de credenciais.
void portalIniciar();
void portalLoop();

bool portalTemCaptura();
int  portalTotal();
void portalLimpar();
