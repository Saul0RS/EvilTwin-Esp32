# Projeto #1 - Extracao de firmware e segredos (ESP32)

**Equipe:** _preencher_
**Disciplina:** _preencher_
**Placa:** ESP32 NodeMCU (ESP32-WROOM, 4 MB)

> **Aviso etico e legal.** Projeto academico, em laboratorio
> controlado, contra um dispositivo **da propria equipe**. O objetivo
> e entender o ataque para saber defende-lo. Extrair firmware ou
> credenciais de equipamentos de terceiros sem autorizacao e crime
> (Lei 12.737/2012 e Marco Civil da Internet).

> **Nota:** este repositorio tem dois projetos independentes. Este
> README cobre o **#1** (ambiente `esp32dev`). O **#2 (Evil Twin)**
> fica em `src/eviltwin/` e tem roteiro proprio em
> `docs/EVILTWIN.md`.

---

## 1. O que o projeto demonstra

Um dispositivo IoT comum guarda segredos (senha de Wi-Fi, chave de
API, token de provisionamento) dentro da flash. Quem tem **acesso
fisico** e um cabo USB consegue ler a flash inteira pelo bootloader
e recuperar esses segredos em segundos, sem nenhuma ferramenta
especial.

O firmware deste projeto simula esse dispositivo. O ataque e feito
pelo notebook, com `esptool` + um script de busca.

---

## 2. Estrutura de arquivos

```
EvilTwin-esp32/
├── platformio.ini          # 2 ambientes: esp32dev (#1) e eviltwin (#2)
├── README.md               # este arquivo
├── docs/
│   ├── DEFESAS.md          # pesquisa da parte "como impedir"
│   └── EVILTWIN.md         # roteiro do projeto #2
├── include/
│   ├── segredos.h          # segredos embutidos (o "erro" do projeto)
│   └── cofre.h             # interface do cofre NVS
├── src/
│   ├── main.cpp            # boot, Wi-Fi, HTTP, heartbeat
│   ├── cofre.cpp           # leitura/escrita do token na NVS
│   └── eviltwin/           # projeto #2: AP falso + portal cativo
│       ├── config.h
│       ├── portal.h
│       └── main.cpp
├── tools/
│   ├── dump_flash.py       # ataque: le a flash para dump.bin
│   └── extrair_segredos.py # ataque: procura segredos no dump
├── lib/                    # padrao PlatformIO (vazio)
└── test/                   # padrao PlatformIO (vazio)
```

**Por que separar assim?**

- `include/` guarda apenas contratos (headers). `src/` guarda a
  implementacao. Isso evita que `main.cpp` vire um arquivo gigante.
- `tools/` fica fora do build: sao scripts do **atacante**, rodam no
  notebook, nao no ESP32.
- `docs/` concentra a pesquisa de defesa, separada do codigo.
- `_legacy_eviltwin/` nao e compilado (o PlatformIO so olha `src/`).

---

## 3. Como o firmware funciona

Fluxo do `setup()`:

1. `Serial.begin(9600)` e banner.
2. `cofreIniciar()` abre o namespace `cofre` na NVS.
3. Se o token ainda nao existe, grava `DEVICE_TOKEN` em texto puro.
4. `conectarWiFi()` tenta conectar com `WIFI_SSID`/`WIFI_SENHA`
   embutidos (timeout de 10 s; se falhar, segue offline).
5. `iniciarServidor()` sobe o `WebServer` na porta 80 com `/` e
   `/status`.
6. Imprime os segredos **mascarados** no log.

O `loop()` so chama `servidor.handleClient()` e imprime um
`[HEARTBEAT]` a cada 5 s.

### Onde cada segredo fica

| Segredo | Onde esta | Como o ataque acha |
| :--- | :--- | :--- |
| `WIFI_SENHA` | string literal na particao da app | `strings` / regex no dump |
| `API_KEY` | string literal na particao da app | `strings` / regex no dump |
| `DEVICE_TOKEN` | particao `nvs`, texto puro | busca no dump |
| credenciais Wi-Fi | NVS (gravadas pelo `WiFi.begin`) | busca no dump |

O log mostra `sk_l****AL` de proposito: a serial **nao** entrega o
segredo. A prova e o dump.

---

## 4. Compilar e gravar

```bash
pio run
pio run --target upload
pio device monitor
```

O monitor usa 9600 baud. Se a placa nao conectar no Wi-Fi, tudo bem:
o ataque nao depende de rede.

> O `platformio.ini` usa `framework = arduino`. O core Arduino do
> ESP32 ja embute o ESP-IDF, entao APIs de IDF (`Preferences`/NVS,
> `esp_*`) continuam disponiveis. Para o modo `arduino, espidf`
> bastaria restaurar `CMakeLists.txt` e `sdkconfig.defaults` do
> backup, mas o #1 nao precisa disso.

---

## 5. Roteiro da demonstracao

### Preparo (uma vez)

```bash
pip install esptool
```

Descubra a porta: Gerenciador de Dispositivos, ou `pio device list`.

### Passo 1 - mostrar o dispositivo "normal"

Abra o monitor serial. Ele mostra o banner, o token gravado e os
segredos mascarados. Esse e o comportamento esperado de um IoT.

### Passo 2 - atacar (acesso fisico)

Com a placa conectada por USB:

```bash
python tools/dump_flash.py --port COM5
```

O script detecta o tamanho da flash e salva `dump.bin` (4 MB).

### Passo 3 - revelar os segredos

```bash
python tools/extrair_segredos.py dump.bin --segredo "Senha_WiFi_Do_Lab_2026"
```

Saida esperada (offsets variam):

```
[chave estilo Stripe] 0x000A1F30  sk_live_51H8xQ2eZvKYlo2C_DEMO_NAO_E_REAL
[token de dispositivo] 0x000A1F80  tok_esp32_a1b2c3d4e5f6
[informado] 0x000A1F00  Senha_WiFi_Do_Lab_2026
```

Para listar tudo:

```bash
python tools/extrair_segredos.py dump.bin --todos
```

### Passo 4 - fechar com as defesas

Mostre `docs/DEFESAS.md`: Secure Boot, Flash Encryption, NVS
Encryption, eFuse. O mesmo dump, com essas opcoes ligadas, vira
ruido.

> **Nao ligue Secure Boot/Flash Encryption na unica placa antes da
> apresentacao.** eFuse e irreversivel. Demonstre o ataque na placa
> "crua" e explique a defesa com o diagrama/slides.

---

## 6. Perguntas que a banca pode fazer

- **"So com um cabo USB?"** Sim. O bootloader de download e aberto
  por padrao; `esptool` le a flash sem autenticacao.
- **"E se o firmware estiver cifrado?"** O dump continua saindo, mas
  cifrado. Sem a chave nos eFuses, nao ha como ler.
- **"Secure Boot resolve?"** Nao sozinho: ele impede executar codigo
  adulterado, mas nao esconde o conteudo. Precisa de Flash
  Encryption junto.
- **"Por que o token esta na NVS e nao no codigo?"** Para mostrar
  que mesmo dado "de configuracao" vaza sem NVS Encryption.
- **"Como proteger sem eFuse?"** Reduzir superficie: nao embutir
  segredo, provisionar em fabrica, usar elemento seguro, rotacionar
  chaves.

---

## 7. Projeto #2 - Evil Twin (mesmo repositorio)

O ambiente `eviltwin` sobe um AP falso com portal cativo e captura a
senha digitada pela vitima. Roteiro completo, defesas e perguntas de
banca em `docs/EVILTWIN.md`.

```bash
pio run -e eviltwin
pio run -e eviltwin -t upload --upload-port COM14
pio device monitor --port COM14 --baud 115200
```

A fonte fica em `src/eviltwin/`; o `build_src_filter` de cada ambiente
mantem os dois projetos isolados (um `setup()` por build).

---

## 8. Referencias

- Espressif, _Secure Boot v2_:
  https://docs.espressif.com/projects/esp-idf/en/latest/esp32/security/secure-boot-v2.html
- Espressif, _Flash Encryption_:
  https://docs.espressif.com/projects/esp-idf/en/latest/esp32/security/flash-encryption.html
- Espressif, _NVS Encryption_:
  https://docs.espressif.com/projects/esp-idf/en/latest/esp32/security/nvs-encryption.html
- ETSI EN 303 645; NIST IR 8259.
