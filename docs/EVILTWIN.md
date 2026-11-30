# Portal Cativo Cesar School (ESP32) - roteiro e estudo

**Equipe:** _preencher_
**Disciplina:** _preencher_
**Placa:** ESP32 NodeMCU-32S (ESP32-WROOM-32, 4 MB, Wi-Fi 2,4 GHz)

> **Aviso etico e legal.** Demonstracao academica, em laboratorio
> controlado, contra dispositivos **da propria equipe** e com
> autorizacao explicita. Criar uma rede falsa para capturar credenciais
> de terceiros e crime (Lei 12.737/2012, art. 154-A do Codigo Penal).

---

## 1. O que o projeto demonstra

Uma placa de ~R$ 50 cria uma rede Wi-Fi aberta com nome e visual
convincentes. O celular da vitima conecta, o portal cativo pede a senha
"para restabelecer a sessao" e a senha vai para o atacante.

O ponto central: **o usuario nao tem como verificar a identidade de uma
rede aberta antes de confiar nela**. A placa cria a sua propria rede e
nao manipula outras redes.

```
   celular da vitima                ESP32                    notebook
   ------------------               ------------------       ------------
   associa em "Cesar_Visitantes" -> AP aberto (canal 6)
   abre qualquer site            -> DNS responde 192.168.4.1
                                    portal cativo  ->        [CAPTURA] ...
   digita e-mail + senha         -> POST /logar   ->        senha no log
                                    DNS livre + NAT ->       internet real
```

---

## 2. Arquitetura do firmware

| Modulo | Arquivo | Responsabilidade |
| :--- | :--- | :--- |
| boot / rede | `src/main.cpp` | uplink, AP, NAPT, serial, LED |
| portal | `src/portal.cpp` | rotas HTTP, captura, painel `/admin` |
| DNS | `src/dns_portal.cpp` | hijack antes da captura, forward depois |
| config | `include/config.h` | todos os parametros |
| HTML | `include/portal_html.h` | portal e pagina de sucesso |
| marca | `include/logo_svg.h` | SVG oficial da Cesar School |

Fluxo do `setup()`:

1. `Serial.begin(115200)`, banner, LED em GPIO2.
2. Se `UP_SSID` esta preenchido, conecta no Wi-Fi real (timeout de
   `UP_TIMEOUT_MS`).
3. Seta SSID e canal. Com uplink, usa o canal do uplink (o radio e um so).
4. `WiFi.softAPConfig(192.168.4.1/24)` + `WiFi.softAP(...)`.
5. Se ha uplink, `esp_netif_napt_enable()` no `WIFI_AP_DEF`.
6. Sobe DNS (UDP/53) e HTTP (TCP/80).

O `loop()` chama `dnsLoop()`, `portalLoop()`, le o serial e atualiza o
LED. Nada bloqueia por muito tempo.

---

## 3. Estrutura de arquivos

```
src/
├── main.cpp         # uplink, AP, NAT, serial, LED
├── portal.cpp       # rotas, captura, painel
└── dns_portal.cpp   # DNS hijack + forward

include/
├── config.h         # SSID, uplink, token
├── estado.h         # g_ssid, g_canal, g_uplink, g_nat
├── portal.h         # API do portal
├── portal_html.h    # HTML (PROGMEM)
├── logo_svg.h       # marca oficial (PROGMEM)
└── dns_portal.h     # API do DNS
```

Um unico ambiente no `platformio.ini`: `pio run`.

---

## 4. DNS cativo

`dns_portal.cpp` implementa o servidor direto sobre UDP e mantem uma
lista de clientes autenticados (ate 8 IPs):

- **cliente nao autenticado**: qualquer consulta A recebe o IP do AP,
  TTL 0; AAAA/HTTPS recebem resposta vazia (o cliente cai no A).
- **cliente autenticado**: a consulta A e repassada para
  `WiFi.dnsIP(0)` e a resposta volta para o cliente. AAAA/HTTPS continuam
  com resposta vazia: a ESP32 so tem uplink IPv4 e um AAAA real faria o
  cliente tentar IPv6 e ficar sem internet.

A inclusao acontece quando aquele IP envia o formulario
(`dnsLiberarCliente(ip)`). Se o DNS real nao responde em 1 s, o servidor
**nao** responde com o IP do AP — o cliente apenas reconsulta. O comando
`c` no serial limpa as capturas e devolve todos ao portal.

Por que nao usar `DNSServer`? A classe do Arduino so responde com um IP
fixo; ela nao encaminha consultas. Sem o forward, o portal nao teria
internet depois da captura.

---

## 5. Portal e captura

O HTML fica em `include/portal_html.h`, com a paleta do site da Cesar
School:

| Token | Cor |
| :--- | :--- |
| laranja | `#ff6002` |
| laranja hover | `#e25400` |
| creme | `#fbfae6` |
| tinta | `#070606` |
| cinza | `#5b5b5b` |
| borda | `#e6e6e6` |

Fontes: stack local `"DM Sans","Barlow",system-ui,...` (as Google Fonts
nao carregam antes do login, entao o portal nao depende delas). A marca
oficial e um SVG de 12 KB embutido, servido em `/logo.svg`.

O formulario tem **dois campos**: `email` (com `pattern` para
`@cesar.school`) e `senha`. O POST vai para `/logar`; a placa grava
e-mail, senha, IP e uptime, e redireciona para `/ok`.

Rotas:

| Rota | Resposta |
| :--- | :--- |
| `/` | portal |
| `/logo.svg` | marca (cache de 1 dia) |
| `/logar` POST | captura + 302 para `/ok` |
| `/ok` | "acesso liberado" |
| `/admin?t=lab2026` | painel com capturas e estado |
| `/admin/limpar?t=...` | limpa e volta o DNS ao portal |
| `/generate_204` | 302 para o portal (Android) |
| `/connecttest.txt`, `/ncsi.txt`, `/redirect`, `/fwlink` | 302 (Windows NCSI) |
| `/hotspot-detect.html`, `/library/test/success.html` | 302 (Apple) |
| qualquer outra | 302 para o portal (DNS hijack) |

Cada sonda aparece no serial como `[CNA] sonda recebida: ...`.
Importante: **a ESP32 nao abre guia de navegador**. Quem decide e o
sistema do cliente. Android/iOS costumam abrir a tela sozinhos; o
Windows mostra uma notificacao ("Entre na rede") que precisa ser
clicada. Para forcar a deteccao no Windows: confirme que o DNS da Wi-Fi
esta em `Automatico` (um DNS estatico como `8.8.8.8` ignora o hijack),
desconecte/reconecte, `ipconfig /flushdns` e abra `http://neverssl.com`.

O LED azul pisca a cada 600 ms em espera e fica fixo na primeira
captura. `c` no serial volta a piscar.

---

## 6. Internet real (uplink + NAPT)

No `include/config.h`:

```c
#define UP_SSID   "Nome_Da_Rede_2G"
#define UP_SENHA  "senha_da_rede"
```

Regras:

- a rede precisa ser **2,4 GHz** (o ESP32 nao ve 5 GHz);
- o AP sobe no canal do uplink, porque o radio e compartilhado;
- o `softAPConfig()` passa o lease inicial (`192.168.4.2`) e o DNS
  (`192.168.4.1`) explicitamente. Sem o quinto argumento o DHCP nao
  anuncia DNS e o cliente usa `8.8.8.8`, nunca caindo no portal;
- a URL do portal e anunciada pela opcao 114 (RFC 8914);
- o NAPT faz o NAT entre `192.168.4.0/24` e a rede real e e reafirmado
  a cada 5 s (o IDF as vezes o desliga ao renegociar a STA);
- o DNS do portal encaminha consultas A depois da captura;
- a STA e monitorada e reconectada automaticamente se cair.

No boot, confira:

```
[UPLINK] ok ip=192.168.x.y canal=6 dns=192.168.x.1
[NAT] ativo - clientes do AP terao internet
[DHCP] URL do portal anunciada: http://192.168.4.1
```

Se aparecer `[UPLINK] falhou`, o portal continua funcionando, mas sem
internet. O `ESP_FAIL` no NAT acontecia porque a interface lwIP do AP
ainda nao estava `up`: o firmware agora espera ate 2 s e tenta de novo
uma vez por segundo. Se persistir, confirme `CONFIG_LWIP_IPV4_NAPT=y`
(presente no core 3.3.x usado aqui) e reinicie a placa.

---

## 7. Compilar e gravar

```bash
pio run
pio run -t upload --upload-port COM14
pio device monitor --port COM14 --baud 115200
```

Troque `COM14` pela sua porta (`pio device list`).

Saida esperada (sem uplink):

```
==================================================
  PORTAL CATIVO CESAR SCHOOL  |  ESP32 NodeMCU-32S
  Projeto academico - laboratorio controlado
==================================================
[UPLINK] nao configurado (portal sem internet)
[DNS] servidor na porta 53 (modo portal)
[HTTP] portal em http://192.168.4.1/
[AP] no ar: "Cesar_Visitantes" (aberta), canal 6
[AP] portal: http://192.168.4.1/
[AP] painel : http://192.168.4.1/admin?t=lab2026
```

Comandos no serial: `s` mostra o status; `c` limpa as capturas; `n` mostra
IP/gateway/mask da STA, DNS e estado do NAPT; `r` reativa o NAPT na mao.

---

## 8. Roteiro da demonstracao (~4 min)

**Preparo (antes de comecar)**

- Monitor serial aberto em 115200.
- Celular com Wi-Fi ligado e fora de redes salvas que possam competir.
- Se for usar NAT, confirme `[UPLINK] ok` e `[NAT] ativo`.
- Deixe a tela do celular visivel para a plateia (espelhar, se possivel).

**Passo 1 - mostrar a rede falsa**

No celular, abra a lista de redes: aparece **Cesar_Visitantes**, aberta,
com sinal forte. Diga: "essa rede nao existia antes; eu criei agora".

**Passo 2 - conectar e mostrar o portal**

Conecte. O portal abre sozinho (ou aparece o aviso "entrar na rede").
Mostre a pagina com a marca da Cesar School: "sessao expirada,
confirme os dados".

**Passo 3 - capturar**

Digite um e-mail de teste (ex.: `aluno@cesar.school`) e uma senha de
teste (ex.: `Senha_Demo_123`). Toque em **Entrar**.

No serial aparece:

```
========================================
  [CAPTURA] credenciais recebidas
   ip     : 192.168.4.2
   email  : aluno@cesar.school
   senha  : Senha_Demo_123
   uptime : 42 s
========================================
```

O LED para de piscar e fica aceso.

**Passo 4 - painel e internet**

Ainda no celular, abra `http://192.168.4.1/admin?t=lab2026` e mostre a
tabela. Se o NAT estiver ativo, toque em **Continuar** e navegue em um
site real: o DNS daquele aparelho ja esta livre e o trafego passa pelo
NAT. Outros aparelhos conectados depois continuam caindo no portal.

**Passo 5 - fechar**

Desligue a placa (ou reset) e mostre que a rede sumiu. Emende na parte
de defesa (secao 9).

### 8.1 Validacao ponta a ponta (ja feita)

O portal foi testado com o notebook associado ao AP (o mesmo fluxo de um
celular), e nao apenas por renderizacao offline:

| Teste | Resultado |
| :--- | :--- |
| associacao + DHCP | IP `192.168.4.2` |
| DNS de um dominio aleatorio | respondeu `192.168.4.1` |
| `GET /` | 200, tema Cesar School |
| `GET /logo.svg` | 200, 12.594 bytes |
| `GET /generate_204` | 302 para o portal |
| `POST /logar` | 302 para `/ok` |
| `GET /ok` | 200, "Acesso liberado" |
| `GET /admin?t=lab2026` | senha capturada visivel |
| Host estrangeiro (DNS hijack) | portal servido |

Com uplink real preenchido (`303 i TIM_2G`), o boot mostrou
`[UPLINK] ok`, `[NAT] ativo` e `[DHCP] URL do portal anunciada`. O
cliente do AP conseguiu abrir `http://www.cesar.school` (301) e
`http://www.msftconnecttest.com/connecttest.txt` (200) atraves do NAT.
O Windows disparou as sondas CNA e abriu o portal quando o DNS da Wi-Fi
estava por DHCP. Com DNS estatico (`8.8.8.8`), ele ignora o hijack.

> O loopback na propria placa nao serve para esse teste: o lwIP do
> ESP32 nao entrega pacotes para o proprio IP do AP. Por isso a
> validacao usa um cliente real (notebook ou celular).

---

## 9. Defesas (o que impede esse ataque)

| Vetor | Defesa |
| :--- | :--- |
| AP falso com mesmo nome | **802.11w (PMF)** + WPA3-SAE |
| Quadros de gerenciamento forjados | PMF protege esses quadros |
| Portal pedindo senha | **nunca** digitar senha de Wi-Fi em portal; usar 802.1X/EAP |
| DNS hijack | DoH/DoT no cliente + HSTS + certificate pinning |
| Rede aberta confiavel | desabilitar "conectar automaticamente" |
| Deteccao | WIPS e monitoramento de APs desconhecidos |
| Treinamento | o elo mais fraco e o usuario, nao o radio |

Frase para o slide: **WPA2-PSK autentica o dispositivo na rede, mas nao
autentica a rede para o dispositivo.** O cliente precisa de uma forma de
verificar a identidade do AP antes de confiar nele.

---

## 10. Perguntas que a banca pode fazer

- **"Precisa de duas placas?"** Nao. Uma ESP32 em `WIFI_AP_STA` sobe o
  AP e faz NAT.
- **"Por que a rede e aberta?"** Porque o objetivo e o portal. Rede
  aberta faz o celular mostrar o aviso de "entrar na rede".
- **"Por que o portal abre sozinho?"** Android/iOS fazem um probe HTTP
  de conectividade; o DNS hijack responde com o IP do AP e o 302
  dispara a tela de login.
- **"Como o portal tem internet?"** O ESP32 conecta em um Wi-Fi real,
  ativa NAPT e encaminha o DNS. O celular navega pelo AP falso.
- **"Isso depende da seguranca da rede do laboratorio?"** Nao. O portal
  roda em um AP criado pela placa, independente de qualquer rede real.
- **"Como detectar?"** Comparar BSSID x SSID conhecido e monitorar APs
  desconhecidos; WIPS faz isso em escala.
- **"Qual o impacto real?"** Captura de senha de Wi-Fi, que costuma ser
  reutilizada em e-mail/VPN; e ponto de entrada para MITM.
- **"O que muda com HTTPS?"** O DNS hijack nao quebra TLS: o navegador
  mostra erro de certificado. O ataque explora o HTTP do portal e a
  confianca do usuario, nao a criptografia.

---

## 11. Problemas comuns

| Sintoma | Causa / solucao |
| :--- | :--- |
| Rede nao aparece | placa reiniciando (veja o serial); fonte USB fraca |
| Celular conecta mas nao abre portal | abra `http://192.168.4.1/` na mao |
| Portal nao aparece sozinho | Android as vezes exige tocar no aviso |
| "Sem internet" e fecha o portal | sem uplink e normal; o portal continua em 192.168.4.1 |
| Painel 404 | falta `?t=lab2026` na URL |
| Sem internet mesmo com uplink | SSID/senha errados, rede 5 GHz, uplink caiu (reconecta sozinho) ou NAPT desligado (`r` reativa; o firmware reafirma a cada 5 s) |
| Windows nao mostra portal | DNS em `Automatico` (nao `8.8.8.8`); clique na notificacao; `ipconfig /flushdns`; `http://neverssl.com` |
| Upload falha | feche o monitor serial; confira a porta em `pio device list` |

---

## 12. Referencias

- OWASP, _Captive Portal_ / _Wireless Attacks_
- Espressif, _NAPT_ (`esp_netif_napt_enable`)
- Wi-Fi Alliance, _WPA3 Specification_
- ETSI EN 303 645; NIST IR 8259
