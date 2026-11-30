# Portal Cativo Cesar School: o Wi-Fi que parece confiável

> Projeto prático de IoT e Segurança da Informação desenvolvido na disciplina de Algoritmos e Estrutura de Dados (CESAR School).

Uma única ESP32 cria uma rede aberta com nome e identidade visual institucionais,
sequestra o DNS e apresenta um portal cativo que pede e-mail e senha. Em seguida,
libera a internet real para o cliente — exatamente como um portal de visitantes
legítimo faria. O objetivo é demonstrar, de ponta a ponta, o ataque **Evil Twin**
e as defesas que o impedem.

> ⚠️ **Uso responsável.** Demonstração acadêmica em laboratório controlado,
> contra dispositivos da própria equipe e com autorização explícita. Criar uma
> rede falsa para capturar credenciais de terceiros é crime
> (Lei 12.737/2012, art. 154-A do Código Penal).

---

## 👥 Integrantes da Equipe

- Saulo Rafael (srs6@cesar.school / [@Saul0RS](https://github.com/Saul0RS))
- Luiz Filipe (email2@cesar.school / [@Fililpe](https://github.com/Fililpe))

---

## 📖 1. Contexto e História (O Problema)

Em ambientes restritos e institucionais, o acesso à rede costuma passar por uma
rede aberta de visitantes com um portal cativo que pede e-mail e senha "para
restabelecer a sessão". O usuário já foi treinado a aceitar essa tela sem
questionar, porque ela sempre aparece.

O problema é que **o cliente não tem como verificar a identidade de uma rede
aberta antes de confiar nela**. O celular mostra o nome (SSID) e o ícone de
Wi-Fi, mas nada garante que aquele ponto de acesso pertence à instituição.
Qualquer dispositivo capaz de anunciar um SSID convincente — uma ESP32 de
R$ 50, por exemplo — pode responder às sondas de conectividade do sistema
operacional com uma página idêntica à oficial.

Esse é o cenário **Evil Twin**: o atacante sobe um AP com nome plausível, a
vítima associa automaticamente (a rede é aberta), o DNS fica sob controle do
atacante e qualquer domínio digitado cai no portal. A senha enviada ali vai
direto para o atacante — e costuma ser a mesma usada em e-mail, VPN e sistemas
internos.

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

**A pergunta que o projeto responde:** por que um usuário entrega a senha para
uma rede que nunca verificou? E o que a rede poderia fazer para se provar
confiável?

---

## ⚙️ 2. Funcionalidades do Dispositivo

- [x] Ponto de acesso aberto com SSID
- [x] Portal cativo responsivo (HTML/CSS embutido) com identidade institutional.
- [x] Sequestro de DNS: qualquer domínio digitado cai no portal.
- [x] Captura de e-mail e senha, exibida no monitor serial e no painel `/admin`.
- [x] Painel administrativo protegido por token com tabela de capturas e estado da rede.
- [x] Detecção automática de portal cativo por Android, Windows e Apple (probes CNA + DHCP option 114).
- [x] Internet real após o "login", via uplink Wi-Fi + NAPT — a simulação fica convincente.
- [x] LED de status: pisca em espera e fica fixo na primeira captura.

---

## 🛠️ 3. Especificações Técnicas e Componentes

- **Microcontrolador:** ESP32 NodeMCU-32S (ESP32-WROOM-32, 4 MB flash, Wi-Fi 2,4 GHz + BLE 4.2).
- **Ambiente de Desenvolvimento:** Visual Studio Code com extensão PlatformIO.
- **Framework:** Arduino core 3.x sobre ESP-IDF 5.x, em Linguagem C/C++.
- **Bibliotecas:** apenas as do core (`WiFi`, `WebServer`, `WiFiUdp`) — nenhuma dependência externa.
- **Consumo observado:** ~81% de flash e ~15% de RAM.

| Recurso | Especificação |
| :--- | :--- |
| AP | aberto, IP `192.168.4.1/24`, DHCP próprio |
| DNS | servidor UDP/53 com hijack e forward por cliente |
| HTTP | `WebServer` na porta 80 (portal, `/ok`, `/admin`) |
| Uplink | `WIFI_AP_STA` + NAPT (`esp_netif_napt_enable`) |
| Armazenamento | até 10 credenciais em RAM (sem persistência) |

---


## 🚀 4. Instruções de Compilação e Gravação

**Pré-requisitos:** [PlatformIO](https://platformio.org/) (CLI ou extensão do VS
Code), cabo USB de dados e uma ESP32 NodeMCU-32S.

1. Clone o repositório:
```bash
git clone https://github.com/Saul0RS/EvilTwin-Esp32.git
cd EvilTwin-Esp32
```

2. (Opcional) Configure a rede falsa e o uplink em `include/config.h`:
```c
#define ET_SSID   "Cesar_Visitantes"   // nome da rede falsa
#define ET_SENHA  ""                   // "" = rede aberta (necessário para o portal)
#define UP_SSID   ""                   // Nome (ssid) do Wifi com internet; vazio = portal sem internet
#define UP_SENHA  ""                   // Senha do Wifi com internet; vazio = portal sem internet
```

3. Conecte o cabo USB com a esp32, compile e grave (troque `COM14` pela sua porta — veja `pio device list`):
```bash
pio run
pio run -t upload --upload-port COM14
pio device monitor --port COM14 --baud 115200
```

4. Confirme no monitor serial que o AP subiu (exemplo com `ET_SSID` = `Cesar_Visitantes`):
```text
[AP] no ar: "Cesar_Visitantes" (aberta), canal 6
[AP] portal: http://192.168.4.1/
[AP] painel : http://192.168.4.1/admin?t=lab2026
```

> Se o `upload` falhar, feche o monitor serial antes de tentar de novo.

---


## 📁 6. Estrutura do Repositório

```
EvilTwin-Esp32/
├── platformio.ini          # ambiente esp32dev (Arduino)
├── README.md               # este arquivo
├── docs/
│   └── CPC-Docs.md         # documentação técnica detalhada
├── include/
│   ├── config.h            # SSID, uplink, canal, token
│   ├── estado.h            # estado compartilhado
│   ├── portal.h            # API do portal
│   ├── portal_html.h       # HTML do portal e da página de sucesso
│   ├── logo_svg.h          # marca oficial da Cesar School (SVG)
│   └── dns_portal.h        # API do DNS cativo
├── src/
│   ├── main.cpp            # boot, uplink, AP, NAT, serial, LED
│   ├── portal.cpp          # rotas HTTP, captura, painel /admin
│   └── dns_portal.cpp      # DNS hijack + forward pós-captura
├── lib/                    # padrão PlatformIO (vazio)
└── test/                   # padrão PlatformIO (vazio)
```

---

## 📚 8. Documentação Técnica

| Documento | Conteúdo |
| :--- | :--- |
| [`docs/CPC-Docs.md`](docs/CPC-Docs.md) | arquitetura, DNS cativo, NAPT, configuração, validações, defesas, FAQ e problemas comuns |

Destaques da documentação:

- **Arquitetura e fluxo do `setup()`/`loop()`** — quem faz o quê em cada arquivo.
- **DNS cativo** — por que não usar `DNSServer`, TTL 0, forward por cliente e o
  tratamento de `AAAA`/`HTTPS`.
- **Uplink + NAPT** — por que o DHCP precisa anunciar o DNS e a opção 114.
- **Validação ponta a ponta** — tabela de testes já executados.
- **Defesas** — PMF/WPA3, DoH/DoT, HSTS, 802.1X e treinamento.

---


<sub>Projeto acadêmico — CESAR School · Recife, PE · Algoritmos e Estrutura de Dados</sub>
