# Defesas contra extracao de firmware e segredos

Notas para a parte de "como impedir" da apresentacao. O ataque do
projeto #1 funciona porque a flash esta em **texto puro** e o
bootloader permite leitura. Cada defesa abaixo quebra uma parte
desse caminho.

## 1. Secure Boot v2

- A ROM do ESP32 verifica a assinatura do bootloader com uma chave
  publica gravada nos eFuses.
- O bootloader verifica a assinatura da aplicacao.
- Resultado: um firmware modificado nao inicia.
- Chave: RSA-3072 ou ECDSA. A chave privada **nunca** vai para o
  dispositivo.
- Limite: nao esconde o conteudo, so impede execucao de codigo nao
  assinado. Precisa ser combinado com Flash Encryption.

## 2. Flash Encryption

- AES-256-XTS com chave gerada no proprio chip e guardada nos eFuses.
- Tudo o que sai da flash (app, NVS, dados) fica cifrado.
- Resultado: o dump vira ruido; `strings` nao acha nada.
- Modos: Development (permite regravar) e Release (mais restrito).
- Irreversivel: queima eFuses. Fazer so em placa dedicada.

## 3. NVS Encryption

- Cifra apenas a particao `nvs` com chave derivada de uma chave
  guardada na particao `nvs_keys` (que fica protegida por Flash
  Encryption).
- Resolve o caso do token/senha gravados via `Preferences`.
- Sem isso, o token do projeto #1 aparece em texto puro no dump.

## 4. Protecoes de eFuse

| eFuse | Efeito |
| :--- | :--- |
| `UART_DOWNLOAD_DIS` | desliga o modo de download pela serial |
| `DIS_DOWNLOAD_MODE` | bloqueia o bootloader de download |
| `JTAG_DISABLE` | desliga o JTAG |
| `FLASH_CRYPT_CNT` | controla/limita Flash Encryption |
| `SECURE_BOOT_EN` | ativa Secure Boot |
| `RD_DIS` | protege blocos de leitura |

Atencao: eFuse e **one-time programmable**. Um erro pode inutilizar
a placa.

## 5. OTA seguro e anti-rollback

- Firmware assinado, HTTPS com certificate pinning.
- `CONFIG_BOOTLOADER_APP_ANTI_ROLLBACK` impede downgrade para uma
  versao vulneravel.
- Validacao da imagem antes de marcar a particao como boa.

## 6. Gestao de chaves

- Nao embutir segredo no binario: provisionar em fabrica para NVS
  cifrada ou para um elemento seguro.
- Elemento seguro externo (ex.: ATECC608A) guarda a chave privada e
  faz as operacoes criptograficas sem expor o segredo.
- Rotacao de chaves e revogacao.

## 7. Protecoes fisicas

- Desabilitar pads de debug, remover serigrafia, usar resina/potting.
- Deteccao de abertura de invólucro (hall/tamper).
- Nao e bala de prata, mas eleva o custo do ataque.

## 8. Normas e referencias

- ETSI EN 303 645 (IoT consumer)
- NIST IR 8259 (IoT device cybersecurity)
- IEC 62443 (industrial)
- PSA Certified (ARM)
- Documentacao Espressif:
  - https://docs.espressif.com/projects/esp-idf/en/latest/esp32/security/secure-boot-v2.html
  - https://docs.espressif.com/projects/esp-idf/en/latest/esp32/security/flash-encryption.html
  - https://docs.espressif.com/projects/esp-idf/en/latest/esp32/security/nvs-encryption.html

## Resumo para o slide

| Sem defesa | Com defesa |
| :--- | :--- |
| `read_flash` devolve o firmware | dump cifrado (Flash Encryption) |
| `strings` acha a senha e a API key | nada legivel |
| token da NVS em texto puro | NVS cifrada |
| firmware adulterado roda | Secure Boot recusa |
| downgrade para versao vulneravel | anti-rollback bloqueia |
| download mode sempre aberto | `UART_DOWNLOAD_DIS` |
