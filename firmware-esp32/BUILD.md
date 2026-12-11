# Compilar o firmware do Spike

Ainda não há `platformio.ini` neste repositório — a compilação é
pelo Arduino IDE. Hardware ainda não validado em unidade real
(ver `docs/PLANO_TECNICO.md` e `hardware/PINOUT.md`).

## Placa

- Placa no Arduino IDE: **ESP32 Dev Module** (ESP32-WROOM-32D)
- Core Arduino-ESP32 3.x

## Bibliotecas (Library Manager / GitHub)

| Biblioteca | Uso | Include |
|---|---|---|
| U8g2 | Display OLED SH1106 128×64 I2C | `U8g2lib.h` |
| RadioLib | LoRa SX1278 | `RadioLib.h` |
| ESP32-A2DP (pschatzmann) | Áudio Bluetooth A2DP Source | `BluetoothA2DPSource.h` |
| ESP-IDF qrcode | QR Code na tela (componente do ESP-IDF) | `qrcode.h` |

## Configuração

1. Copie `secrets.example.h` para `secrets.h` (ignorado pelo Git).
2. Preencha `SPIKE_WIFI_SSID`, `SPIKE_WIFI_PASSWORD` e
   `SPIKE_AP_PASSWORD` (mín. 8 caracteres, troque o padrão).
3. Abra `firmware-esp32.ino` no Arduino IDE e faça upload.
4. Na primeira inicialização, o OLED mostra o QR do AP
   `Spike-Robot` por 10 s — e só se a rede STA não conectar nos
   primeiros 3 s após o boot (se conectar rápido, vai direto
   para o rosto). A senha só vai dentro do QR, não em texto.
   O QR pode ser dispensado a qualquer momento por
   `POST /api/v1/qr/hide`.

> Firmware 1.4.1 (10/12/2026) — não testado em hardware real:
> compilar no Arduino IDE e testar no ESP32 antes de merge
> para main.

## API

Depois de subir, a API local está em `http://spike.local`
(ou no IP do AP `192.168.4.1`). Contrato em `protocol/api-v1.md`,
firmware `1.4.1`.
