# Portal Cativo Cesar School (ESP32) — documentação técnica

**Equipe:** _preencher_
**Disciplina:** Algoritmos e Estrutura de Dados — CESAR School
**Placa:** ESP32 NodeMCU-32S (ESP32-WROOM-32, 4 MB, Wi-Fi 2,4 GHz)
**Repositório:** <https://github.com/Saul0RS/EvilTwin-Esp32>
**Firmware:** PlatformIO + Arduino core 3.x (ESP-IDF 5.x)

> **Aviso ético e legal.** Demonstração acadêmica, em laboratório controlado,
> contra dispositivos **da própria equipe** e com autorização explícita.
> Criar uma rede falsa para capturar credenciais de terceiros é crime
> (Lei 12.737/2012, art. 154-A do Código Penal). O objetivo aqui é entender
> o ataque para saber defendê-lo.

---

## Sumário

1. [O problema](#1-o-problema)
2. [O que o dispositivo faz](#2-o-que-o-dispositivo-faz)
3. [Arquitetura do firmware](#3-arquitetura-do-firmware)
4. [Estrutura do repositório](#4-estrutura-do-repositório)
5. [Como funciona](#5-como-funciona)
6. [Configuração](#6-configuração)
7. [Compilar, gravar e monitorar](#7-compilar-gravar-e-monitorar)
8. [Roteiro da demonstração](#8-roteiro-da-demonstração)
9. [O que já foi validado](#9-o-que-já-foi-validado)
10. [Defesas](#10-defesas)
11. [Perguntas que a banca pode fazer](#11-perguntas-que-a-banca-pode-fazer)
12. [Problemas comuns](#12-problemas-comuns)
13. [Limitações e escopo futuro](#13-limitações-e-escopo-futuro)
14. [Referências](#14-referências)

---

## 1. O problema

Em ambientes institucionais é comum existir uma rede aberta de visitantes e um
portal cativo que pede e-mail e senha "para liberar o acesso". O usuário foi
treinado a aceitar essa tela sem questionar, porque ela sempre aparece.

O problema é que **o cliente não tem como verificar a identidade de uma rede
aberta antes de confiar nela**. Um celular Android, um iPhone ou um Windows
mostram o nome (SSID) e o ícone de Wi-Fi, mas nada garante que aquele ponto de
acesso pertence à instituição. Basta um dispositivo de R$ 50 anunciar um SSID
convincente e responder às sondas de conectividade com uma página igual à
oficial.

O cenário clássico é o **Evil Twin**: o atacante cria um AP com o mesmo nome
(ou um nome vizinho plausível) de uma rede legítima. Como a rede é aberta, o
aparelho associa automaticamente; como o DNS está sob controle do atacante,
qualquer domínio digitado cai no portal; e a senha digitada ali vai direto
para o atacante — que costuma receber uma credencial reutilizada em e-mail,
VPN e sistemas internos.

**Este projeto reproduz esse fluxo em uma única ESP32**, de ponta a ponta, para
poder explicar cada etapa e, principalmente, cada defesa.

### 1.1 O cenário em uma imagem

```
  celular da vítima              ESP32 (uma placa)             notebook
  ------------------             -------------------           ---------
  associa em                     AP aberto
  "Cesar_Visitantes"   --->      canal 6 / 192.168.4.1
  abre qualquer site   --->      DNS responde 192.168.4.1
                                 portal cativo      --->       [CAPTURA] no serial
  digita e-mail+senha  --->      POST /logar        --->       /admin?t=lab2026
                                 DNS livre + NAT    --->       internet real
```

O ponto central: o portal **não precisa** derrubar TLS nem quebrar criptografia.
Ele explora o HTTP do próprio portal, o fato de a rede ser aberta e a confiança
do usuário.

---

## 2. O que o dispositivo faz

Uma única ESP32 em modo `WIFI_AP_STA`:

1. sobe um AP **aberto** com nome e identidade visual institucionais;
2. sequestra o DNS e responde qualquer consulta `A` com o próprio IP;
3. serve um **portal cativo** responsivo, com a marca da Cesar School;
4. grava e-mail e senha enviados e exibe no serial e no painel `/admin`;
5. após o envio, **libera o DNS daquele cliente** e encaminha o tráfego pelo
   NAPT quando existe uplink real — a "internet" funciona, o que aumenta a
   credibilidade da simulação.

O que **não** faz parte do firmware (para não haver promessa falsa):
cifragem da carga capturada, autenticação de dois fatores física, sensor de
abertura de gabinete e bloqueio anti-brute force. Ver
[seção 13](#13-limitações-e-escopo-futuro).

---

## 3. Arquitetura do firmware

| Módulo | Arquivo | Responsabilidade |
| :--- | :--- | :--- |
| boot / rede | `src/main.cpp` | uplink, AP, NAPT, serial, LED |
| portal | `src/portal.cpp` | rotas HTTP, captura, painel `/admin` |
| DNS | `src/dns_portal.cpp` | hijack antes da captura, forward depois |
| config | `include/config.h` | todos os parâmetros |
| estado | `include/estado.h` | `g_ssid`, `g_canal`, `g_uplink`, `g_nat` |
| HTML | `include/portal_html.h` | portal e página de sucesso (`PROGMEM`) |
| marca | `include/logo_svg.h` | SVG oficial da Cesar School (`PROGMEM`) |

Fluxo do `setup()`:

1. `Serial.begin(115200)`, banner, LED em GPIO2.
2. Se `UP_SSID` está preenchido, conecta no Wi-Fi real (timeout de
   `UP_TIMEOUT_MS`).
3. Seta SSID e canal. Com uplink, usa o canal do uplink (o rádio é um só).
4. `WiFi.softAPConfig(192.168.4.1/24)` + `WiFi.softAP(...)`.
5. Se há uplink, `esp_netif_napt_enable()` no `WIFI_AP_DEF`.
6. Sobe DNS (UDP/53) e HTTP (TCP/80).

O `loop()` chama `monitorarUplink()`, `dnsLoop()`, `portalLoop()`,
`tratarSerial()` e `atualizarLed()`, com `delay(1)`. Nada bloqueia por muito
tempo — exceto o forward de DNS, que espera no máximo 1 s pela resposta real.

Todo conteúdo estático (HTML e SVG) vive em `include/` como `PROGMEM`, então o
portal funciona **offline**, sem CDN nem Google Fonts.

---

## 4. Estrutura do repositório

```
CaptivePortal-Cesar-esp32/
├── platformio.ini          # um ambiente: esp32dev (Arduino)
├── README.md               # visão geral do projeto
├── docs/
│   └── CPC-Docs.md         # este documento (detalhes, defesas, FAQ)
├── include/                # contratos e conteúdo estático
│   ├── config.h            # SSID, uplink, canal, token
│   ├── estado.h            # estado compartilhado entre módulos
│   ├── portal.h            # API do portal
│   ├── portal_html.h       # HTML do portal e da página de sucesso
│   ├── logo_svg.h          # marca oficial da Cesar School (SVG)
│   └── dns_portal.h        # API do DNS cativo
├── src/                    # implementação
│   ├── main.cpp            # boot, uplink, AP, NAT, serial, LED
│   ├── portal.cpp          # rotas HTTP, captura, painel /admin
│   └── dns_portal.cpp      # DNS hijack + forward pós-captura
├── lib/                    # padrão PlatformIO (vazio)
└── test/                   # padrão PlatformIO (vazio)
```

Nenhuma biblioteca externa é necessária: `WiFi`, `WebServer` e `WiFiUdp` vêm
do core Arduino para ESP32.

---

## 5. Como funciona

### 5.1 AP aberto

`WiFi.softAP()` sobe uma rede **aberta** (`ET_SSID`) no canal 6, IP
`192.168.4.1`, com DHCP próprio. Rede aberta é justamente o que faz
Android/iOS/Windows exibirem o aviso de "entrar na rede" — uma rede com senha
não dispara o mecanismo de portal cativo da mesma forma.

### 5.2 DNS cativo

`dns_portal.cpp` implementa o servidor direto sobre UDP e mantém uma lista de
clientes autenticados (até 8 IPs):

- **cliente não autenticado**: qualquer consulta `A` recebe o IP do AP com
  TTL 0 (não fica em cache); `AAAA`/`HTTPS` recebem resposta vazia.
- **cliente autenticado**: a consulta `A` é repassada para `WiFi.dnsIP(0)` e a
  resposta volta ao cliente. `AAAA`/`HTTPS` continuam com resposta vazia: a
  ESP32 só tem uplink IPv4 e um `AAAA` real faria o cliente tentar IPv6 e
  ficar "sem internet".

Detalhes que só apareceram na prática:

- TTL 0 evita que o cliente guarde o IP do portal em cache e continue caindo
  nele depois do login.
- Se o DNS real não responde em 1 s, o servidor **não** devolve o IP do AP
  (isso prenderia o usuário no portal); ele simplesmente não responde e o
  cliente reconsulta.
- A inclusão na lista acontece quando aquele IP envia o formulário
  (`dnsLiberarCliente(ip)`).
- O comando `c` no serial limpa as capturas e devolve todos ao portal.

**Por que não usar `DNSServer`?** A classe do Arduino só responde com um IP
fixo; ela não encaminha consultas. Sem o forward, o portal não teria internet
depois da captura.

### 5.3 Portal e captura

`WebServer` na porta 80, com a paleta do site da Cesar School:

| Token | Cor |
| :--- | :--- |
| laranja | `#ff6002` |
| laranja hover | `#e25400` |
| creme | `#fbfae6` |
| tinta | `#070606` |
| cinza | `#5b5b5b` |
| borda | `#e6e6e6` |

Fontes: stack local `"DM Sans","Barlow",system-ui,...` (as Google Fonts não
carregam antes do login, então o portal não depende delas). A marca oficial é
um SVG de ~12 KB embutido, servido em `/logo.svg`.

O formulário tem **exatamente dois campos**: `email` (com `pattern` para
`@cesar.school`) e `senha`. O POST vai para `/logar`; a placa grava e-mail,
senha, IP de origem e uptime, e redireciona para `/ok`.

| Rota | Função |
| :--- | :--- |
| `/` | portal com a identidade visual da Cesar School |
| `/logo.svg` | marca oficial (SVG embutido, cache de 1 dia) |
| `/logar` (POST) | valida, grava e-mail/senha e redireciona para `/ok` |
| `/ok` | página "acesso liberado" |
| `/admin?t=lab2026` | painel com as capturas e o estado da rede |
| `/admin/limpar?t=...` | apaga as capturas e volta o DNS ao modo portal |
| `/generate_204` | probe do Android: 302 para o portal |
| `/connecttest.txt`, `/ncsi.txt`, `/redirect`, `/fwlink` | probes do Windows: 302 para o portal |
| `/hotspot-detect.html`, `/library/test/success.html` | probes da Apple: 302 para o portal |
| qualquer outra | 302 para o portal (DNS hijack) |

Cada sonda de portal cativo aparece no serial como `[CNA] sonda recebida: ...`,
então dá para confirmar que o aparelho detectou a rede como cativa.

O painel `/admin` exige o token (`ET_ADMIN_TOKEN`) e mostra SSID, canal, número
de clientes, uplink, NAT, clientes liberados no DNS e a tabela de capturas.
Sem o parâmetro `?t=...` correto, a rota responde 404.

O LED azul (GPIO2) pisca a cada 600 ms em espera, fica **fixo** na primeira
captura e volta a piscar com `c` no serial.

### 5.4 Internet real (uplink + NAPT)

Se `UP_SSID` estiver preenchido, a placa conecta nessa rede **antes** de subir
o AP, no modo `WIFI_AP_STA`. O AP sobe no mesmo canal do uplink (o rádio é
compartilhado) e o NAPT é ativado com `esp_netif_napt_enable()`.

- O IDF devolve `ESP_FAIL` se a interface lwIP do AP ainda não estiver `up` —
  isso acontecia quando o NAT era ativado logo após `softAP()`. Agora o
  firmware espera a interface ficar pronta (até 2 s) e continua tentando uma
  vez por segundo se ainda falhar.
- O `softAPConfig()` recebe explicitamente o início do lease (`192.168.4.2`)
  e o DNS (`192.168.4.1`). Isso é essencial: **sem o quinto argumento, o DHCP
  não anuncia DNS** e o cliente continua usando `8.8.8.8`, burla o hijack e
  nunca vê o portal.
- O DHCP também anuncia a URL do portal pela **opção 114 (RFC 8914)**.
- A STA é monitorada a cada 2 s e reconectada automaticamente; o NAPT é
  reafirmado a cada 5 s porque o IDF às vezes o desliga quando a STA é
  renegociada.

No boot, confira:

```
[UPLINK] ok ip=192.168.x.y canal=6 dns=192.168.x.1
[NAT] ativo - clientes do AP terao internet
[DHCP] URL do portal anunciada: http://192.168.4.1
```

Se aparecer `[UPLINK] falhou`, o portal continua funcionando, mas sem internet.
Nesse caso confirme que a rede é **2,4 GHz** e reinicie a placa.

### 5.5 Quem abre a guia do navegador?

**Não é a ESP32.** O aparelho é que decide. A placa só fornece os sinais:

1. DHCP option 114 com `http://192.168.4.1`;
2. DNS sequestrado (todo domínio → `192.168.4.1`);
3. 302 nas sondas `generate_204` (Android), `connecttest.txt`/`ncsi.txt`
   (Windows) e `hotspot-detect.html` (Apple).

No **celular** isso costuma abrir a tela sozinho. No **Windows**, o
comportamento normal é mostrar uma **notificação** ("Entre na rede" / "Eu
preciso entrar nesta rede para ter acesso"); clique nela para abrir o portal.
O Windows não abre uma guia automaticamente por segurança — nenhum firmware
consegue forçar isso sem a cooperação do cliente.

Se o Windows não mostrar nada:

- **confira se o DNS da Wi-Fi está em `Automático (DHCP)`**. Se estiver fixo em
  `8.8.8.8`/`1.1.1.1` (foi o caso do notebook de testes), o cliente não
  consulta a ESP32 e o portal nunca aparece;
- desconecte e reconecte no Wi-Fi (ou esqueça e reconecte a rede);
- rode `ipconfig /flushdns` no Prompt de Comando;
- abra `http://www.msftconnecttest.com/redirect` ou `http://neverssl.com`
  (use **HTTP**, não HTTPS, antes do login);
- confirme no serial se apareceu `[CNA] sonda recebida: Windows ...`.

---

## 6. Configuração

Tudo fica em `include/config.h`:

| Define | Padrão no repositório | Para que serve |
| :--- | :--- | :--- |
| `ET_SSID` | `uaifai-tiradentes` | nome da rede falsa |
| `ET_SENHA` | `""` | senha do AP; vazio = rede aberta |
| `ET_CANAL` | `6` | canal quando não há uplink |
| `UP_SSID` | _preenchido_ | Wi-Fi real para dar internet (vazio = sem NAT) |
| `UP_SENHA` | _preenchida_ | senha desse Wi-Fi |
| `UP_TIMEOUT_MS` | `15000` | tempo máximo para conectar no uplink |
| `ET_MAX_CRED` | `10` | capturas mantidas em memória |
| `ET_ADMIN_TOKEN` | `lab2026` | token do painel `/admin` |
| `ET_PINO_LED` | `2` | LED azul da placa |

> ⚠️ **Credenciais no repositório.** `UP_SSID`/`UP_SENHA` estão preenchidos com
> dados reais de uma rede de teste. Antes de tornar o repositório público,
> troque por placeholders (`"Nome_Da_Rede_2G"` / `"senha_da_rede"`) ou mova
> esses valores para um arquivo não versionado (ex.: `include/secrets.h` no
> `.gitignore`). Histórico do Git guarda o que já foi commitado.

### 6.1 Para o portal ter internet

1. Preencha `UP_SSID` e `UP_SENHA` com uma rede **2,4 GHz** que você controla
   (a do laboratório ou o hotspot do celular).
2. Regrave a placa (`pio run -t upload`).
3. No boot, o serial mostra `[UPLINK] ok ...` e `[NAT] ativo`.
4. Conecte o celular no AP falso e abra qualquer site.

> O uplink e o AP usam o **mesmo rádio**, então o AP sobe no canal do uplink.
> Se o uplink estiver em 5 GHz, a placa não conecta: use 2,4 GHz.

---

## 7. Compilar, gravar e monitorar

```bash
pio run                                        # compila
pio run -t upload --upload-port COM14          # grava
pio device monitor --port COM14 --baud 115200  # monitor serial
```

Troque `COM14` pela sua porta (`pio device list`). O monitor usa 115200.

Saída esperada no boot (sem uplink):

```
==================================================
  PORTAL CATIVO CESAR SCHOOL  |  ESP32 NodeMCU-32S
  Projeto academico - laboratorio controlado
==================================================
[UPLINK] nao configurado (portal sem internet)
[DNS] servidor na porta 53 (modo portal)
[HTTP] portal em http://192.168.4.1/
[AP] no ar: "uaifai-tiradentes" (aberta), canal 6
[AP] portal: http://192.168.4.1/
[AP] painel : http://192.168.4.1/admin?t=lab2026
```

Comandos no monitor serial:

| Tecla | Ação |
| :--- | :--- |
| `s` | status (SSID, IP, uplink, NAT, clientes, capturas) |
| `c` | limpa as capturas e volta o DNS ao modo portal |
| `n` | detalhes de rede (IP/gateway/mask da STA, DNS, NAPT) |
| `r` | reativa o NAPT manualmente (diagnóstico) |

---

## 8. Roteiro da demonstração (~4 min)

**Preparo**

- Monitor serial aberto em 115200.
- Celular com Wi-Fi ligado; apague redes salvas que possam competir.
- Se for usar NAT, confirme `[UPLINK] ok` e `[NAT] ativo` no boot.
- Deixe a tela do celular visível para a plateia (espelhar, se possível).

**Passo 1 — mostrar a rede falsa**

Abra a lista de redes no celular: aparece o SSID configurado em `ET_SSID`,
aberto, com sinal forte. Diga: "essa rede não existia; eu criei agora".

**Passo 2 — conectar e mostrar o portal**

Conecte. O portal abre sozinho; se não abrir, use `http://192.168.4.1/`.
Mostre a página com a marca da Cesar School: "sessão expirada, confirme seus
dados".

**Passo 3 — capturar**

Digite um e-mail de teste (ex.: `aluno@cesar.school`) e uma senha de teste
(ex.: `Senha_Demo_123`). Toque em **Entrar**.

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

O LED para de piscar e fica aceso. A página `/ok` confirma o "acesso".

**Passo 4 — painel e internet**

Abra `http://192.168.4.1/admin?t=lab2026` no celular e mostre a tabela.
Se o NAT estiver ativo, toque em **Continuar** e navegue em um site real: o DNS
daquele aparelho já está livre e o tráfego passa pelo NAT. Outros aparelhos
conectados depois continuam caindo no portal.

**Passo 5 — fechar**

Desligue a placa (ou reset) e mostre que a rede sumiu. Emende na parte de
defesa ([seção 10](#10-defesas)).

---

## 9. O que já foi validado

| Item | Resultado |
| :--- | :--- |
| `pio run` (PlatformIO, Arduino core 3.3.12 / IDF 5.5.5) | compila |
| Uso de flash / RAM | ~81% / ~15% |
| Gravação na COM14 | OK, sem reset loop |
| AP aberto, `192.168.4.1` | OK no serial |
| Uplink `303 i TIM_2G` + NAPT | OK: `[UPLINK] ok` e `[NAT] ativo` |
| NAT com cliente real | OK: HTTP 200/301 em sites externos após o login |
| Portal HTML (render local em 390x844) | layout e marca OK |
| Detecção CNA no Windows | **OK**: sondas `connecttest`/`redirect` no serial e portal aberto |

Validação ponta a ponta feita com o notebook associado ao AP (mesmo fluxo de
um celular):

| Teste | Resultado |
| :--- | :--- |
| associação + DHCP | IP `192.168.4.2` |
| DNS de um domínio aleatório | respondeu `192.168.4.1` |
| `GET /` | 200, tema Cesar School |
| `GET /logo.svg` | 200, 12.594 bytes |
| `GET /generate_204` | 302 para o portal |
| `POST /logar` | 302 para `/ok` |
| `GET /ok` | 200, "Acesso liberado" |
| `GET /admin?t=lab2026` | senha capturada visível |
| Host estrangeiro (DNS hijack) | portal servido |
| Após login: `http://www.cesar.school` | 301 na internet real via NAT |
| Após login: `http://www.msftconnecttest.com/connecttest.txt` | 200 via NAT |
| Após login: consulta `AAAA` | resposta vazia (cliente usa IPv4) |

Checklist para o celular (30 s):

1. conectar no SSID configurado;
2. o portal abre sozinho? Se não, abrir `http://192.168.4.1/`;
3. enviar e-mail + senha de teste;
4. conferir `[CAPTURA]` no serial e o painel `/admin?t=lab2026`;
5. se houver uplink, tocar em **Continuar** e abrir um site real.

> O loopback na própria placa não serve para esse teste: o lwIP do ESP32 não
> entrega pacotes para o próprio IP do AP. Por isso a validação usa um cliente
> real (notebook ou celular).

---

## 10. Defesas

| Vetor | Defesa |
| :--- | :--- |
| AP falso com nome convincente | **802.11w (PMF)** + WPA3-SAE |
| Quadros de gerenciamento forjados | PMF protege esses quadros |
| Portal pedindo senha | **nunca** digitar senha de Wi-Fi em portal; usar 802.1X/EAP |
| DNS hijack | DoH/DoT no cliente, HSTS, certificate pinning |
| Rede aberta "confiável" | desabilitar "conectar automaticamente" |
| Detecção | WIPS e monitoramento de APs desconhecidos |
| Treinamento | o elo mais fraco é o usuário, não o rádio |

Frase para o slide: **WPA2-PSK autentica o dispositivo na rede, mas não
autentica a rede para o dispositivo.** O cliente precisa de uma forma de
verificar a identidade do AP antes de confiar nele.

---

## 11. Perguntas que a banca pode fazer

- **"Precisa de duas placas?"** Não. Uma ESP32 em `WIFI_AP_STA` sobe o AP e
  faz NAT.
- **"Por que a rede é aberta?"** Porque o objetivo é o portal. Rede aberta faz
  o celular mostrar o aviso de "entrar na rede".
- **"Por que o portal abre sozinho?"** Android/iOS/Windows fazem um probe HTTP;
  o DNS responde com o IP do AP e o 302 dispara a tela. No Windows aparece uma
  notificação que precisa ser clicada — ele não abre a guia sozinho.
- **"Como o portal tem internet?"** O ESP32 conecta em um Wi-Fi real, ativa
  NAPT e encaminha o DNS. O celular navega pelo AP falso.
- **"Isso depende da segurança da rede do laboratório?"** Não. O portal roda em
  um AP criado pela placa, independente de qualquer rede real.
- **"Como detectar?"** Comparar BSSID x SSID conhecido e monitorar APs
  desconhecidos; WIPS faz isso em escala.
- **"Qual o impacto real?"** Captura de senha que costuma ser reutilizada em
  e-mail/VPN; é ponto de entrada para MITM.
- **"O que muda com HTTPS?"** O DNS hijack não quebra TLS: o navegador mostra
  erro de certificado. O ataque explora o HTTP do portal e a confiança do
  usuário, não a criptografia.
- **"Onde os dados ficam?"** Em RAM (até 10 credenciais), sem persistência e
  sem cifragem — uma limitação consciente do escopo acadêmico.

---

## 12. Problemas comuns

| Sintoma | Causa / solução |
| :--- | :--- |
| Rede não aparece | placa reiniciando (veja o serial); fonte USB fraca |
| Celular conecta mas não abre portal | abra `http://192.168.4.1/` na mão |
| Portal não abre sozinho | Android às vezes exige tocar no aviso |
| "Sem internet" e fecha o portal | sem uplink é normal; o portal continua em `192.168.4.1` |
| Painel 404 | falta `?t=lab2026` na URL |
| Sem internet mesmo com uplink | SSID/senha errados, rede 5 GHz, uplink caiu (o firmware reconecta sozinho) ou NAPT desligado (`r` no serial reativa; o firmware já reafirma a cada 5 s) |
| Windows não mostra o portal | DNS da Wi-Fi em `Automático`, não `8.8.8.8`; clique na notificação "Entre na rede"; `ipconfig /flushdns`; abra `http://neverssl.com` |
| Upload falha | feche o monitor serial; confira a porta em `pio device list` |

---

## 13. Limitações e escopo futuro

Limitações atuais, declaradas de propósito para não superestimar o projeto:

- **sem cifragem** da carga capturada: e-mail e senha trafegam em HTTP puro e
  ficam em RAM, em texto claro;
- **sem persistência**: reset apaga tudo (útil no laboratório, mas não é
  "coleta" de verdade);
- **sem HTTPS/TLS** no portal: o navegador mostraria aviso de certificado;
- **um rádio só**: AP e uplink compartilham o canal, o que limita a taxa;
- **sem 2FA físico, sensor de gabinete ou anti-brute-force**: o foco é o
  vetor de engenharia social via portal cativo, não o controle de acesso
  físico;
- **token do painel fixo** (`lab2026`) e sem rate limit.

Evoluções possíveis (fora do escopo da entrega): cifrar as capturas com AES
antes de gravar em NVS, exigir token por variável de ambiente, adicionar
contador de tentativas por IP e registrar BSSID/SSID observados para gerar um
relatório de detecção.

---

## 14. Referências

- OWASP, _Captive Portal_ / _Wireless Attacks_
- Espressif, _NAPT_ (`esp_netif_napt_enable`)
- Wi-Fi Alliance, _WPA3 Specification_
- RFC 8914 — _Extended DHCPv4 Options_ (opção 114, captive portal URL)
- IEEE 802.11w — _Protected Management Frames_
- ETSI EN 303 645; NIST IR 8259
- Lei 12.737/2012 e Código Penal, art. 154-A
