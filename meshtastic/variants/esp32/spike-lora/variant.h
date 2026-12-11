// SPIKE-LORA: ESP32-WROOM-32D + SX1278 (modulo RF95) + OLED SH1106 128x64
// Pinos do robo Spike (ver hardware/PINOUT.md)

// Sem GPS
#undef GPS_RX_PIN
#undef GPS_TX_PIN

// LoRa SX1278 (familia RFM95/SX127x)
#define USE_RF95

// SPI LoRa (fiamacao do robo)
#define LORA_SCK 18
#define LORA_MISO 19
#define LORA_MOSI 23
#define LORA_CS 5

#define LORA_DIO0 26 // IRQ / RX
#define LORA_RESET 14
#define LORA_DIO1 RADIOLIB_NC // SX1278 puro usa o DIO0; DIO1 nao conectado
#define LORA_DIO2
#define LORA_DIO3

// OLED SH1106 128x64 via I2C
#define USE_SH1106
#define I2C_SDA 21
#define I2C_SCL 22

// Botao de usuario = BOOT (GPIO 0)
#define BUTTON_PIN 0
#define BUTTON_ACTIVE_LOW true
#define BUTTON_ACTIVE_PULLUP true

// Sem LED / ext notify
#undef LED_POWER
#undef EXT_NOTIFY_OUT
