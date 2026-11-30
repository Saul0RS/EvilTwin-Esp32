#pragma once

// ============================================================
//  EVIL TWIN - configuracao
//  ------------------------------------------------------------
//  Tudo que voce pode querer mudar na demonstracao esta aqui.
//  Depois de alterar, rode:  pio run -e eviltwin -t upload
// ============================================================

// ---------- AP falso (modo padrao) ----------
// Nome da rede falsa. Use algo que a vitima escolheria entrar.
#define ET_SSID        "WiFi_Livre"

// Senha do AP falso. "" = rede ABERTA.
// Rede aberta e o que faz o portal cativo aparecer sozinho no celular.
#define ET_SENHA       ""

// Canal do radio quando NAO estamos clonando um alvo.
#define ET_CANAL       6

// ---------- Modo clone (opcional) ----------
// 0 = AP aberto "WiFi_Livre" + portal (recomendado: nao depende de nada)
// 1 = clona SSID/senha/canal de uma rede que VOCE controla e derruba os
//     clientes dela com deauth, para eles reconectarem no AP falso.
//
// ATENCAO: clone so funciona se voce souber a senha real da rede, porque
// o celular so reconecta sozinho em uma rede com a mesma seguranca.
#define ET_MODO_CLONE  0

#define ALVO_SSID      "Laboratorio_IoT"
#define ALVO_SENHA     "Senha_WiFi_Do_Lab_2026"

// ---------- Deauth (injecao de quadros 802.11) ----------
// O codigo fica compilado, mas comeca DESLIGADO. Ligue na hora da demo
// digitando 'd' no monitor serial (ou mude ET_DEAUTH_INICIAL para 1).
#define ET_HABILITAR_DEAUTH  1
#define ET_DEAUTH_INICIAL    0

// ---------- Portal / captura ----------
#define ET_MAX_CRED     10
#define ET_ADMIN_TOKEN  "lab2026"     // /admin?t=lab2026
#define ET_PINO_LED     2             // LED azul da placa (GPIO2)
