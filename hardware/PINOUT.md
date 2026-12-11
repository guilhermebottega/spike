# Pinout do Spike

Hardware real em uso (validado no bring-up do firmware `spike-lora`):

- **Placa:** ESP32-WROOM-32D (DOIT DevKit V1, chip ESP32-D0WDQ6 rev 1.0, 4 MB flash)
- **Rádio LoRa:** módulo SX1278 (família RFM95/SX127x)
- **Display:** OLED 0.96" SH1106 128×64 I2C (dual-color, faixa superior amarela)
- **Botão:** pino BOOT do próprio DevKit (GPIO 0)

## Tabela de pinos

| Função | Sinal | GPIO ESP32 | Observação |
|---|---|---|---|
| LoRa SPI | SCK | 18 | |
| LoRa SPI | MISO | 19 | |
| LoRa SPI | MOSI | 23 | |
| LoRa | CS/NSS | 5 | |
| LoRa | RESET | 14 | |
| LoRa | DIO0 | 26 | IRQ de RX/TX (SX1278 puro usa só o DIO0) |
| LoRa | DIO1/DIO2/DIO3 | — | Não conectados |
| OLED I2C | SDA | 21 | |
| OLED I2C | SCL | 22 | |
| Botão usuário | BOOT | 0 | Ativo baixo, pull-up interno |

Os dois firmwares (`meshtastic/` variante `spike-lora` e `firmware-esp32/`) usam exatamente esta pinagem — ver `meshtastic/variants/esp32/spike-lora/variant.h` e `firmware-esp32/src/SpikeConfig.h`.

## LoRa (referência)

- Região configurada: **EU_433** (433 MHz), preset **LONG_FAST**
- Protótipo SpikeLoRa: 433,0 MHz, BW 125 kHz, SF7, CR 4/5, sync word 0x12, 17 dBm

## Regras de energia (pendências de bateria/servo)

1. Não alimentar servo pelo pino 3V3 do ESP32.
2. Não ligar bateria diretamente ao ESP32 sem validar tensão e regulador.
3. Se o servo usar fonte própria, unir o GND dessa fonte ao GND lógico.
4. Confirmar que a saída de sensor não excede o limite lógico do GPIO.
5. Em bancada, testar cada módulo individualmente antes de integrar.
6. Medir polaridade e tensão antes de conectar o primeiro GPIO.

Bateria, servo e alimentação ainda aguardam definição das peças (ver `hardware/BOM.csv`).
