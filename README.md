# Spike — robô de mesa com rosto OLED e malha LoRa

O Spike é um companheiro de mesa baseado em **ESP32-WROOM-32D + SX1278 (LoRa 433 MHz) + OLED SH1106 128×64**. Ele mostra um rosto animado na telinha, conversa por uma rede em malha LoRa (Meshtastic) e se conecta a um painel web local e a um agente de IA no computador.

## Como funciona

```
┌──────────────────────────── ESP32 (Spike) ───────────────────────────┐
│  Meshtastic firmware (variante spike-lora)                           │
│   • Malha LoRa 433 MHz com outros nós Meshtastic                     │
│   • OLED SH1106: faixa superior com região + nº de nós,              │
│     rosto Spike animado no centro, última mensagem embaixo           │
│   • SpikeFaceModule: desenha olhos/boca do rosto na tela             │
└──────────────┬───────────────────────────────┬───────────────────────┘
               │ USB serial (config/monitor)    │ Wi-Fi / mDNS (spike.local)
┌──────────────▼──────────────┐   ┌─────────────▼──────────────────────┐
│ CLI meshtastic / celular    │   │ firmware-esp32 (protótipo SpikeLoRa)│
│ Meshtastic + painel web     │   │ API HTTP /api/v1 + painel dashboard/│
│ (dashboard/)                │   │ + agente-ia (Gemini no PC)          │
└─────────────────────────────┘   └────────────────────────────────────┘
```

O pacote tem **dois firmwares** para a mesma placa:

1. **`meshtastic/` (em uso no robô)** — fork do [Meshtastic firmware](https://github.com/meshtastic/firmware) (v2.8.3, commit `65961e2`) com uma variante nova `spike-lora` e o `SpikeFaceModule`, que desenha o rosto do Spike na tela Home do Meshtastic. É ele que está gravado no ESP32 agora.
2. **`firmware-esp32/` (protótipo próprio)** — firmware SpikeLoRa com API HTTP própria (`protocol/api-v1.md`), AP Wi-Fi `Spike-Robot` com QR de setup, histórico de mensagens LoRa e protocolo próprio no ar (`|` separado). Serve de base para as funções exclusivas do Spike fora do Meshtastic.

### Tela OLED (layout atual)

Na Home de 128×64, de cima para baixo:

1. **Faixa superior (a parte amarela do OLED dual-color, linhas 0–13)** — texto branco sobre preto: região LoRa à esquerda (`EU_433`) e número de nós online no centro (`2 nodos`).
2. **Rosto do Spike** centralizado (olhos + boca, ~75% de escala).
3. **Última mensagem recebida** (`remetente: texto`) ou `Sem mensagens`, alinhada à esquerda.
4. Rodapé padrão com o indicador de conexão.

O código dessa tela fica em `meshtastic/src/graphics/draw/UIRenderer.cpp` (bloco `SPIKE_LORA`) e o desenho do rosto em `meshtastic/src/modules/SpikeFaceModule.cpp`.

## Pinagem

| Função | Sinal | GPIO ESP32 |
|---|---|---|
| LoRa SX1278 | SCK | 18 |
| LoRa SX1278 | MISO | 19 |
| LoRa SX1278 | MOSI | 23 |
| LoRa SX1278 | CS/NSS | 5 |
| LoRa SX1278 | RESET | 14 |
| LoRa SX1278 | DIO0 (IRQ) | 26 |
| OLED SH1106 (I2C) | SDA | 21 |
| OLED SH1106 (I2C) | SCL | 22 |
| Botão (BOOT) | ativo baixo | 0 |

DIO1/DIO2/DIO3 do rádio ficam sem ligação (SX1278 puro usa apenas o DIO0). Detalhes e regras de energia em [`hardware/PINOUT.md`](hardware/PINOUT.md); lista de peças em [`hardware/BOM.csv`](hardware/BOM.csv).

## Rádio LoRa

- Região **EU_433** (433 MHz), preset **LONG_FAST** no Meshtastic.
- O protótipo SpikeLoRa usa 433,0 MHz, BW 125 kHz, SF7, CR 4/5, sync word `0x12` (17 dBm).
- ⚠️ O protocolo do SpikeLoRa **não** conversa com o Meshtastic no ar — são redes diferentes na mesma faixa.

## Compilando e gravando o firmware Meshtastic (variante spike-lora)

```bash
cd meshtastic
pio run -e spike-lora                                  # compilar
pio run -e spike-lora -t upload --upload-port /dev/ttyACM0   # gravar
meshtastic --port /dev/ttyACM0 --nodes                 # conferir a malha
```

Arquivos próprios desta variante:

- `variants/esp32/spike-lora/variant.h` + `platformio.ini` (pinos, SH1106, RF95, sem GPS)
- `src/modules/SpikeFaceModule.h/.cpp` (rosto)
- `src/modules/Modules.cpp` (instanciação do módulo)
- `src/graphics/draw/UIRenderer.cpp` (layout da Home 128×64)

## Firmware protótipo SpikeLoRa

1. Copie `firmware-esp32/secrets.example.h` para `firmware-esp32/src/secrets.h` e preencha Wi-Fi/senhas (**não commitar** — está no `.gitignore`).
2. Compile no Arduino IDE conforme `firmware-esp32/BUILD.md` (ESP32 DevKit, bibliotecas LoRa/SSD1306/U8g2).
3. API HTTP documentada em [`protocol/api-v1.md`](protocol/api-v1.md) (`/api/v1/status`, `/api/v1/lora/send`, `/api/v1/commands`, QR de setup etc.).

## Painel web (dashboard)

```bash
python3 -m http.server 8765   # na raiz do projeto
# abra http://localhost:8765/dashboard/
```

Painel com as 76 carinhas animadas, editor, import/export JSON e conexão ao Spike. No Windows há o `dashboard/serve.ps1`.

## Agente de IA (agente-ia)

Roda no computador, fala com o Spike pela API HTTP e usa o Gemini:

```bash
pip install -r agente-ia/requirements.txt
export GEMINI_API_KEY=...        # modelo via GEMINI_MODEL, padrão gemini-2.5-flash-lite
export SPIKE_URL=http://spike.local   # opcional
python3 agente-ia/spike_agent.py
```

## Estrutura do repositório

| Pasta | Conteúdo |
|---|---|
| `meshtastic/` | Fork do firmware Meshtastic com a variante `spike-lora` (em uso no robô) |
| `firmware-esp32/` | Firmware protótipo SpikeLoRa (API HTTP + protocolo próprio) |
| `dashboard/` | Painel web das carinhas |
| `agente-ia/` | Agente de IA (Gemini) que conversa com o Spike |
| `protocol/` | Contrato da API HTTP v1 |
| `hardware/` | Pinout e lista de peças (BOM) |
| `docs/` | Plano técnico completo |
| `telalora.jpeg` | Referência visual do layout da tela |

## Segurança

- Nenhum segredo vai para o repositório: Wi-Fi e senha do AP ficam só em `firmware-esp32/src/secrets.h` (gitignored) e a chave do Gemini no ambiente.
- O firmware Meshtastic mantém a criptografia padrão do Meshtastic (AES por canal + PKI X25519 para DMs).
