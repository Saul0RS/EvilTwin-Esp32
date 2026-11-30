# Portal Cativo Cesar School - ESP32

**Equipe:** _preencher_
**Disciplina:** _preencher_
**Placa:** ESP32 NodeMCU-32S (ESP32-WROOM-32, 4 MB, Wi-Fi 2,4 GHz)

> **Aviso etico e legal.** Projeto academico, em laboratorio controlado,
> contra dispositivos **da propria equipe** e com autorizacao explicita.
> Criar uma rede falsa para capturar credenciais de terceiros e crime
> (Lei 12.737/2012, art. 154-A do Codigo Penal). O objetivo aqui e
> entender o ataque para saber defende-lo.

---

## 1. O que o projeto demonstra

Uma unica ESP32 monta uma rede Wi-Fi falsa com nome e aparencia
institucionais, sequestra o DNS e apresenta um portal cativo no visual
da Cesar School. A vitima digita e-mail e senha; as credenciais aparecem
no monitor serial e no painel `/admin`.

O ponto central: **o usuario nao tem como verificar a identidade de uma
rede aberta antes de confiar nela**. Esta e a variante baseada em portal:
a placa cria a sua propria rede e nao manipula outras redes.
Tudo roda em **uma unica ESP32**, sem hardware extra:

```
  celular da vitima              ESP32 (uma placa)             notebook
  ------------------             -------------------           ---------
  associa em                     AP aberto
  "Cesar_Visitantes"   --->      canal 6 / 192.168.4.1
  abre qualquer site   --->      DNS responde 192.168.4.1
                                 portal cativo      --->       [CAPTURA] no serial
  digita e-mail+senha  --->      POST /logar        --->       /admin?t=lab2026
                                 DNS livre + NAT    --->       internet real
```

---

## 2. Hardware e limites

- 1x ESP32 NodeMCU-32S (ESP32-WROOM-32, 4 MB, CP2102).
- 1x cabo USB (dados + energia).
- Notebook com PlatformIO e um celular para a demonstracao.

Limites do ESP32:

- radio **somente 2,4 GHz** (nao ve redes de 5 GHz);
- **nao tem USB nativo** (nao faz BadUSB/HID);
- um radio so: AP e uplink compartilham o mesmo canal;
- o portal funciona sem internet; o NAT depende de um uplink real.

---

## 3. Estrutura do repositorio

```
EvilTwin-esp32/
├── platformio.ini          # um ambiente: esp32dev (Arduino)
├── README.md               # este arquivo
├── docs/
│   └── EVILTWIN.md         # roteiro detalhado, defesas e FAQ
├── include/                # contratos e conteudo estatico
│   ├── config.h            # SSID, uplink, canal, token
│   ├── estado.h            # estado compartilhado entre modulos
│   ├── portal.h            # API do portal
│   ├── portal_html.h       # HTML do portal e da pagina de sucesso
│   ├── logo_svg.h          # marca oficial da Cesar School (SVG)
│   └── dns_portal.h        # API do DNS cativo
├── src/                    # implementacao
│   ├── main.cpp            # boot, uplink, AP, NAT, serial, LED
│   ├── portal.cpp          # rotas HTTP, captura, painel /admin
│   └── dns_portal.cpp      # DNS hijack + forward pos-captura
├── lib/                    # padrao PlatformIO (vazio)
└── test/                   # padrao PlatformIO (vazio)
```

Tudo que e conteudo estatico (HTML, SVG) fica em `include/` como
`PROGMEM`, entao o portal funciona **offline**, sem CDN nem Google Fonts.

---

## 4. Como funciona

### 4.1 AP aberto

`WiFi.softAP()` sobe uma rede **aberta** (`ET_SSID`, padrao
`Cesar_Visitantes`) no canal 6, IP `192.168.4.1`, com DHCP proprio.
Rede aberta e o que faz Android/iOS exibirem o aviso de "entrar na rede".

### 4.2 DNS cativo

Um servidor DNS em UDP/53 responde **qualquer** consulta do tipo A com o
IP do AP, com TTL 0 (nao fica em cache). Assim, qualquer dominio cai no
portal.

Depois que **aquele cliente** envia o formulario, seu IP entra na lista
de liberados e so entao as consultas dele passam a ser **encaminhadas**
para o DNS do uplink. Os outros aparelhos continuam seqestrados e veem
o portal normalmente. Se o DNS real nao responder, a ESP32 nao devolve o
IP do AP (isso prenderia o usuario no portal); ele apenas reconsulta.

Consultas **AAAA (IPv6)** e HTTPS/SVCB nunca sao encaminhadas: recebem
resposta vazia. Sem isso o cliente recebia IPv6 real, tentava sair por ele
e a ESP32 (que so tem uplink IPv4) parecia "sem internet" mesmo apos o
login.

### 4.3 Portal e captura

`WebServer` na porta 80:

| Rota | Funcao |
| :--- | :--- |
| `/` | portal com a identidade visual da Cesar School |
| `/logo.svg` | marca oficial (SVG embutido, 12 KB) |
| `/logar` (POST) | valida, grava e-mail/senha e redireciona para `/ok` |
| `/ok` | pagina "acesso liberado" |
| `/admin?t=lab2026` | painel com as capturas e o estado da rede |
| `/admin/limpar?t=...` | apaga as capturas e volta o DNS ao modo portal |
| `/generate_204` | probe do Android: 302 para o portal |
| `/connecttest.txt`, `/ncsi.txt`, `/redirect`, `/fwlink` | probes do Windows: 302 para o portal |
| `/hotspot-detect.html`, `/library/test/success.html` | probes da Apple: 302 para o portal |
| qualquer outra | 302 para o portal (DNS hijack) |

Cada sonda de portal cativo aparece no serial como `[CNA] ...`, entao
da para confirmar que o aparelho detectou a rede como cativa.

O formulario tem **exatamente dois campos**: e-mail institucional
(`@cesar.school`) e senha. As credenciais vao para o serial e para o
painel. O LED azul (GPIO2) pisca em espera e fica **fixo** na primeira
captura.

### 4.4 Internet real (uplink + NAPT)

Se `UP_SSID` estiver preenchido, a placa conecta nessa rede **antes** de
subir o AP, no modo `WIFI_AP_STA`. O AP sobe no mesmo canal do uplink e
o NAPT e ativado com `esp_netif_napt_enable()`.

O IDF devolve `ESP_FAIL` se a interface lwIP do AP ainda nao estiver
`up` — isso acontecia quando o NAT era ativado logo apos `softAP()`.
Agora o firmware espera a interface ficar pronta (ate 2 s) e continua
tentando uma vez por segundo se ainda falhar.

O `softAPConfig()` recebe explicitamente o inicio do lease (`192.168.4.2`)
e o DNS (`192.168.4.1`). Isso e essencial: sem o quinto argumento, o
DHCP **nao anuncia DNS** e o cliente continua usando `8.8.8.8`, burla o
hijack e nunca ve o portal. O DHCP tambem anuncia a URL do portal pela
**opcao 114 (RFC 8914)**. O gateway faz NAT para a rede real; o DNS e o
nosso servidor, que encaminha as consultas depois da captura.

### 4.5 Quem abre a guia do navegador?

**Nao e a ESP32.** O aparelho e que decide. A placa so fornece os sinais:

1. DHCP option 114 com `http://192.168.4.1`;
2. DNS sequestrado (todo dominio -> `192.168.4.1`);
3. 302 nas sondas `generate_204` (Android), `connecttest.txt`/`ncsi.txt`
   (Windows) e `hotspot-detect.html` (Apple).

No **celular** isso costuma abrir a tela sozinho. No **Windows**, o
comportamento normal e mostrar uma **notificacao** ("Entre na rede" /
"Eu preciso entrar nesta rede para ter acesso"); clique nela para abrir
o portal. O Windows nao abre uma guia automaticamente por seguranca —
nenhum firmware consegue forcar isso sem a cooperacao do cliente.

Se o Windows nao mostrar nada:

- **confira se o DNS da Wi-Fi esta em `Automatico (DHCP)`**. Se estiver
  fixo em `8.8.8.8`/`1.1.1.1` (foi o caso deste notebook de testes), o
  cliente nao consulta a ESP32 e o portal nunca aparece;
- desconecte e reconecte no Wi-Fi (ou esqueça e reconecte a rede);
- rode `ipconfig /flushdns` no Prompt de Comando;
- abra `http://www.msftconnecttest.com/redirect` ou `http://neverssl.com`
  (use **HTTP**, nao HTTPS, antes do login);
- confirme no serial se apareceu `[CNA] sonda recebida: Windows ...`.

---

## 5. Configuracao (`include/config.h`)

| Define | Padrao | Para que serve |
| :--- | :--- | :--- |
| `ET_SSID` | `Cesar_Visitantes` | nome da rede falsa |
| `ET_SENHA` | `""` | senha do AP; vazio = rede aberta |
| `ET_CANAL` | `6` | canal quando nao ha uplink |
| `UP_SSID` | `""` | Wi-Fi real para dar internet (vazio = sem NAT) |
| `UP_SENHA` | `""` | senha desse Wi-Fi |
| `UP_TIMEOUT_MS` | `15000` | tempo maximo para conectar no uplink |
| `ET_MAX_CRED` | `10` | capturas mantidas em memoria |
| `ET_ADMIN_TOKEN` | `lab2026` | token do painel `/admin` |
| `ET_PINO_LED` | `2` | LED azul da placa |

### 5.1 Para o portal ter internet

1. Preencha `UP_SSID` e `UP_SENHA` com uma rede **2,4 GHz** que voce
   controla (a do laboratorio ou o hotspot do celular).
2. Regrave a placa.
3. No boot, o serial mostra `[UPLINK] ok ...` e `[NAT] ativo`.
4. Conecte o celular no AP falso e abra qualquer site.

> O uplink e o AP usam o **mesmo radio**, entao o AP sobe no canal do
> uplink. Se o uplink estiver em 5 GHz, a placa nao conecta: use 2,4 GHz.

---

## 6. Compilar, gravar e monitorar

```bash
pio run
pio run -t upload --upload-port COM14
pio device monitor --port COM14 --baud 115200
```

Troque `COM14` pela sua porta (`pio device list`). O monitor usa 115200.

Saida esperada no boot (sem uplink):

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

Comandos no monitor serial:

| Tecla | Acao |
| :--- | :--- |
| `s` | status (SSID, IP, uplink, NAT, clientes, capturas) |
| `c` | limpa as capturas e volta o DNS ao modo portal |
| `n` | detalhes de rede (IP/gateway/mask da STA, DNS, NAPT) |
| `r` | reativa o NAPT manualmente (diagnostico) |

---

## 7. Roteiro da demonstracao (~4 min)

**Preparo**

- Monitor serial aberto em 115200.
- Celular com Wi-Fi ligado; apague redes salvas que possam competir.
- Se for usar NAT, confirme `[UPLINK] ok` e `[NAT] ativo` no boot.
- Deixe a tela do celular visivel para a plateia (espelhar, se possivel).

**Passo 1 - mostrar a rede falsa**

Abra a lista de redes no celular: aparece **Cesar_Visitantes**, aberta,
com sinal forte. Diga: "essa rede nao existia; eu criei agora".

**Passo 2 - conectar e mostrar o portal**

Conecte. O portal abre sozinho; se nao abrir, use
`http://192.168.4.1/`. Mostre a pagina com a marca da Cesar School:
"sessao expirada, confirme seus dados".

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

O LED para de piscar e fica aceso. A pagina `/ok` confirma o "acesso".

**Passo 4 - painel e internet**

Abra `http://192.168.4.1/admin?t=lab2026` no celular e mostre a tabela.
Se o NAT estiver ativo, toque em **Continuar** e navegue em um site real:
o DNS daquele aparelho ja esta livre e o trafego passa pelo NAT.

**Passo 5 - fechar**

Desligue a placa (ou reset) e mostre que a rede sumiu. Emende na parte
de defesa (secao 9).

---

## 8. O que ja foi validado

| Item | Resultado |
| :--- | :--- |
| `pio run` (PlatformIO, Arduino core 3.3.12 / IDF 5.5.5) | compila |
| Uso de flash / RAM | ~81% / ~15% |
| Gravacao na COM14 | OK, sem reset loop |
| AP aberto `Cesar_Visitantes`, `192.168.4.1` | OK no serial |
| Uplink `303 i TIM_2G` + NAPT | OK: `[UPLINK] ok` e `[NAT] ativo` |
| NAT com cliente real | OK: HTTP 200/301 em sites externos apos o login |
| Portal HTML (render local em 390x844) | layout e marca OK |
| Teste ponta a ponta (notebook como cliente) | **OK** (ver abaixo) |
| Deteccao CNA no Windows | **OK**: sondas `connecttest`/`redirect` no serial e portal aberto |

Validacao ponta a ponta feita com o notebook associado ao AP (mesmo fluxo
de um celular):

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
| Apos login: `http://www.cesar.school` | 301 na internet real via NAT |
| Apos login: `http://www.msftconnecttest.com/connecttest.txt` | 200 via NAT |
| Apos login: consulta AAAA | resposta vazia (cliente usa IPv4) |

Checklist para o celular (30 s):

1. conectar em `Cesar_Visitantes`;
2. o portal abre sozinho? Se nao, abrir `http://192.168.4.1/`;
3. enviar e-mail + senha de teste;
4. conferir `[CAPTURA]` no serial e o painel `/admin?t=lab2026`;
5. se houver uplink, tocar em **Continuar** e abrir um site real.

> O NAT foi conferido com uplink real: o cliente do AP conseguiu abrir
> sites externos via ESP32 depois do login. A ESP32 reafirma o NAPT a cada
> 5 s porque o IDF as vezes o desliga quando a STA e renegociada. O Windows
> detectou o portal quando o DNS da Wi-Fi estava por DHCP; com DNS estatico
> (`8.8.8.8`) ele ignora o hijack e nao mostra a tela.

---

## 9. Defesas (o que impede esse ataque)

| Vetor | Defesa |
| :--- | :--- |
| AP falso com nome convincente | **802.11w (PMF)** + WPA3-SAE |
| Quadros de gerenciamento forjados | PMF protege esses quadros |
| Portal pedindo senha | **nunca** digitar senha de Wi-Fi em portal; usar 802.1X/EAP |
| DNS hijack | DoH/DoT no cliente, HSTS, certificate pinning |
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
- **"Por que o portal abre sozinho?"** Android/iOS/Windows fazem um
  probe HTTP; o DNS responde com o IP do AP e o 302 dispara a tela.
  No Windows aparece uma notificacao que precisa ser clicada — ele nao
  abre a guia sozinho.
- **"Como o portal tem internet?"** O ESP32 conecta em um Wi-Fi real,
  ativa NAPT e encaminha o DNS. O celular navega pelo AP falso.
- **"Isso depende da seguranca da rede do laboratorio?"** Nao. O portal
  roda em um AP criado pela placa, independente de qualquer rede real.
- **"Como detectar?"** Comparar BSSID x SSID conhecido e monitorar APs
  desconhecidos; WIPS faz isso em escala.
- **"Qual o impacto real?"** Captura de senha que costuma ser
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
| Portal nao abre sozinho | Android as vezes exige tocar no aviso |
| "Sem internet" e fecha o portal | sem uplink e normal; o portal continua em `192.168.4.1` |
| Painel 404 | falta `?t=lab2026` na URL |
| Sem internet mesmo com uplink | SSID/senha errados, rede 5 GHz, uplink caiu (o firmware reconecta sozinho) ou NAPT desligado (`r` no serial reativa; o firmware ja reafirma a cada 5 s) |
| Windows nao mostra o portal | DNS da Wi-Fi em `Automatico`, nao `8.8.8.8`; clique na notificacao "Entre na rede"; `ipconfig /flushdns`; abra `http://neverssl.com` |
| Upload falha | feche o monitor serial; confira a porta em `pio device list` |

---

## 12. Referencias

- OWASP, _Captive Portal_ / _Wireless Attacks_
- Espressif, _NAPT_ (`esp_netif_napt_enable`)
- Wi-Fi Alliance, _WPA3 Specification_
- ETSI EN 303 645; NIST IR 8259
