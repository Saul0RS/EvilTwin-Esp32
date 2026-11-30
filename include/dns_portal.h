#pragma once

#include <Arduino.h>

// Servidor DNS do portal cativo.
//  - cliente NAO autenticado: qualquer nome responde com o IP do AP (hijack);
//  - cliente autenticado   : consulta e repassada para o DNS do uplink.
// A liberacao e POR CLIENTE: cada aparelho precisa passar pelo portal.
void dnsIniciar();
void dnsLoop();

void dnsLiberarCliente(IPAddress ip);   // chamado apos a captura desse IP
void dnsLimparClientes();              // usado por "limpar capturas"
bool dnsClienteLiberado(IPAddress ip);
int  dnsClientesLiberados();
