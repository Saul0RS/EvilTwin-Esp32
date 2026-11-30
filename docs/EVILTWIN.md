# Projeto #2 - Evil Twin + portal cativo (ESP32)

**Equipe:** _preencher_
**Disciplina:** _preencher_
**Placa:** ESP32 NodeMCU-32S (ESP32-WROOM-32, 4 MB, Wi-Fi 2,4 GHz)

> **Aviso etico e legal.** Demonstracao academica, em laboratorio
> controlado, contra dispositivos **da propria equipe**. Criar uma rede
> falsa para capturar credenciais de terceiros e crime (Lei 12.737/2012,
> art. 154-A do Codigo Penal). Use apenas com autorizacao explicita.

---

## 1. O que o projeto demonstra

Um atacante com uma placa de ~R$ 50 monta uma rede Wi-Fi falsa com nome
convincente. O celular da vitima conecta, o portal cativo pede a senha
do Wi-Fi "para restabelecer a sessao" e a senha vai para o atacante.

O ponto central: **nao existe autenticacao mutua no Wi-Fi comum**. O
usuario nao tem como saber se aquela rede e realmente a do laboratorio.

Tudo roda em **uma unica ESP32**, sem hardware extra:

```
   celular da vitima                ESP32                    serial / USB
   ------------------               ------------------       ------------
   associa em "WiFi_Livre"  --->    AP falso (canal 6)
   abre qualquer site       --->    DNS responde 192.168.4.1
                                    portal cativo  --->      [CAPTURA] ...
   digita e-mail + senha    --->    POST /logar    --->      senha no log
```

---

## 2. Como funciona (fluxo do firmware)

1. `WiFi.softAP("WiFi_Livre", NULL, 6)` sobe uma rede **aberta**.
2. `DNSServer` responde a **qualquer** dominio com o IP do AP (DNS hijack).
3. `WebServer` na porta 80:
   - `/` -> pagina do portal;
   - `/logar` (POST) -> grava e-mail/senha, redireciona para `/ok`;
   - `/admin?t=lab2026` -> painel com o que foi capturado;
   - `/generate_204` e hosts de probe (gstatic/apple/msft) -> 302 para o
     portal, que e o que faz o aviso "entrar na rede" aparecer no celular.
4. O LED azul (GPIO2) pisca enquanto espera e fica **fixo** quando captura.
5. O log serial mostra IP, e-mail e senha em tempo real.

O celular so reconecta sozinho em uma rede **com a mesma senha**; por
isso o modo padrao e AP aberto + usuario digitando a senha no portal
(engenharia social), nao clone automatico.

---

## 3. Arquivos

```
src/eviltwin/
├── config.h    # SSID, senha, canal, modo clone, deauth, token do painel
├── portal.h    # HTML do portal e da pagina de sucesso (PROGMEM)
└── main.cpp    # AP, DNS, HTTP, captura, deauth, LED, comandos seriais
```

O projeto #1 continua intacto em `src/main.cpp` + `src/cofre.cpp`.
Cada um tem seu ambiente no `platformio.ini`:

| Comando | Projeto |
| :--- | :--- |
| `pio run` | #1 - dump de flash e segredos |
| `pio run -e eviltwin` | #2 - evil twin |

---

## 4. Compilar e gravar

```bash
pio run -e eviltwin
pio run -e eviltwin -t upload --upload-port COM14
pio device monitor --port COM14 --baud 115200
```

Troque `COM14` pela sua porta (`pio device list`).

Saida esperada no boot:

```
[AP] no ar: "WiFi_Livre" (aberta), canal 6
[AP] portal: http://192.168.4.1/
[AP] painel : http://192.168.4.1/admin?t=lab2026
```

---

## 5. Roteiro da demonstracao (~3 min)

**Preparo (antes de comecar)**

- Monitor serial aberto em 115200.
- Celular com Wi-Fi ligado e fora de redes salvas que possam competir.
- Deixe a tela do celular visivel para a plateia (espelhar, se possivel).

**Passo 1 - mostrar a rede falsa**

No celular, abra a lista de redes: aparece **WiFi_Livre**, aberta, com
sinal forte. Diga: "essa rede nao existia antes; eu criei agora".

**Passo 2 - conectar e mostrar o portal**

Conecte. O portal abre sozinho (ou aparece o aviso "entrar na rede").
Mostre a pagina: "sessao expirada, confirme os dados".

**Passo 3 - capturar**

Digite um e-mail qualquer e uma senha de teste (ex.: `Senha_Demo_123`).
Toque em **Conectar**. O celular vai para a pagina "Conectado".

No serial aparece:

```
========================================
  [CAPTURA] credenciais recebidas
   ip     : 192.168.4.2
   email  : aluno@lab.local
   senha  : Senha_Demo_123
   uptime : 42 s
========================================
```

O LED para de piscar e fica aceso.

**Passo 4 - painel (opcional)**

Ainda no celular (conectado ao AP), abra
`http://192.168.4.1/admin?t=lab2026` e mostre a tabela.
O serial ja e prova suficiente; o painel e so o "uau".

**Passo 5 - fechar**

Desligue a placa (ou pressione o reset) e mostre que a rede sumiu.
Emende na parte de defesa (secao 7).

### 5.1 O que ja foi validado neste repositorio

- `pio run -e eviltwin` compila (79,7% da flash, 14,8% da RAM).
- Gravacao e boot na COM14 sem reset loop.
- AP sobe como `WiFi_Livre` aberto, canal 6, IP `192.168.4.1`.
- Auto-teste de injecao: `ESP_OK` com o override e
  `ESP_ERR_INVALID_ARG` sem ele (ver secao 6).
- **Pendente:** abrir o portal em um celular (30 s). Checklist:
  1. conectar em `WiFi_Livre`;
  2. o portal abre sozinho? se nao, abrir `http://192.168.4.1/`;
  3. enviar e-mail + senha de teste;
  4. conferir `[CAPTURA]` no serial e o painel `/admin?t=lab2026`.

---

## 6. Modo clone + deauth (opcional, mais avancado)

Serve para uma rede **sua**, cuja senha voce conhece: a ESP clona
SSID/senha/canal e derruba os clientes do roteador real, que
reconectam no AP falso por ter sinal mais forte.

Em `src/eviltwin/config.h`:

```c
#define ET_MODO_CLONE  1
#define ALVO_SSID      "Nome_Da_Sua_Rede"
#define ALVO_SENHA     "senha_da_sua_rede"
```

Regrave. No boot a placa escaneia, acha o canal/BSSID e sobe o clone.
No monitor serial:

- `d` liga/desliga o deauth;
- `t` faz um **auto-teste** de injecao (quadro para MACs ficticios);
- `s` mostra o status.

Saida do auto-teste:

```
[TESTE] esp_wifi_80211_tx -> ESP_OK (0)
```

`ESP_OK` = o driver aceitou o quadro. Se der erro, o deauth nao vai
funcionar nessa build.

**Validacao feita neste repositorio (ESP32 NodeMCU-32S, core 3.3.12 /
IDF 5.4):**

| Build | Resultado do auto-teste `t` |
| :--- | :--- |
| sem o override (biblioteca padrao) | `unsupport frame type: 0c0` / `ESP_ERR_INVALID_ARG (258)` |
| com o override + `--allow-multiple-definition` | `ESP_OK (0)` |

Ou seja: o bypass e realmente necessario **e** funciona nesta versao.
O que ainda depende do alvo e o efeito (o cliente cair), que varia com
PMF, canal e intensidade de sinal.

Limitacoes (importantes para a banca):

- so 2,4 GHz (o radio do ESP32 nao ve 5 GHz);
- **802.11w (PMF)** ligado no roteador bloqueia deauth;
- o celular precisa estar com a tela ligada para reconectar rapido;
- a senha precisa ser conhecida, senao o cliente recusa o AP clonado;
- o deauth e instavel por natureza: teste antes, tenha o modo portal
  como plano B.

O `-Wl,--allow-multiple-definition` no `platformio.ini` existe porque o
ESP-IDF 5.x define `ieee80211_raw_frame_sanity_check` como simbolo
forte; a flag deixa o nosso override vencer, sem patchar a biblioteca.

---

## 7. Defesas (o que impede esse ataque)

| Vetor | Defesa |
| :--- | :--- |
| AP falso com mesmo nome | **802.11w (PMF)** + WPA3-SAE: o cliente verifica a rede |
| Deauth forjado | PMF protege quadros de gerenciamento |
| Portal pedindo senha | **nunca** digitar senha de Wi-Fi em portal; use 802.1X/EAP |
| DNS hijack | DoH/DoT no cliente + HSTS + certificate pinning |
| Rede aberta confiavel | desabilitar "conectar automaticamente" em redes abertas |
| Deteccao | WIPS / monitoramento de rogue AP e deauth flood |
| Treinamento | o elo mais fraco e o usuario, nao o radio |

Frase para o slide: **WPA2-PSK autentica o dispositivo na rede, mas nao
autentica a rede para o dispositivo.** Sem PMF, o cliente aceita
qualquer AP com o mesmo SSID e uma senha valida.

---

## 8. Perguntas que a banca pode fazer

- **"Precisa de duas placas?"** Nao. Uma ESP32 em `WIFI_AP_STA` sobe o
  AP e, no modo clone, injeta deauth no mesmo canal.
- **"Por que a rede e aberta?"** Porque o objetivo e o portal. Rede
  aberta faz o celular mostrar o aviso de "entrar na rede".
- **"Por que o portal abre sozinho?"** Android/iOS fazem um probe HTTP
  de conectividade; o DNS hijack responde com o IP do AP e o 302
  dispara a tela de login.
- **"Isso funciona em WPA3?"** O portal sim. O clone/deauth nao, se
  PMF estiver ativo.
- **"Como detectar?"** Comparar BSSID x SSID conhecido, monitorar
  deauth flood e canais duplicados; WIPS faz isso em escala.
- **"Qual o impacto real?"** Captura de senha de Wi-Fi, que costuma ser
  reutilizada em e-mail/VPN; e ponto de entrada para MITM.

---

## 9. Problemas comuns

| Sintoma | Causa / solucao |
| :--- | :--- |
| Rede nao aparece | placa reiniciando (veja o serial); fonte USB fraca |
| Celular conecta mas nao abre portal | abra `http://192.168.4.1/` na mao |
| Portal nao aparece sozinho | Android as vezes exige tocar no aviso |
| "Sem internet" e fecha o portal | normal: o AP nao tem uplink; o portal continua em 192.168.4.1 |
| Painel 404 | falta `?t=lab2026` na URL |
| Deauth sem efeito | PMF no roteador, canal 5 GHz, ou alvo nao encontrado |

---

## 10. Referencias

- IEEE 802.11w-2009 (Protected Management Frames)
- WPA3 Specification (Wi-Fi Alliance)
- OWASP, _Captive Portal_ / _Wireless Attacks_
- Espressif, _Wi-Fi Promiscuous Mode_ e `esp_wifi_80211_tx`
- ETSI EN 303 645; NIST IR 8259
