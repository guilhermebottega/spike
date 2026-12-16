#pragma once

#define HAS_GPS 0
#define HAS_SCREEN 1
#define USE_SSD1306
#define I2C_SDA 21
#define I2C_SCL 22

// Onboard BOOT doubles as the Meshtastic user button after startup.
#define BUTTON_PIN 0
#define BUTTON_ACTIVE_LOW true
#define BUTTON_ACTIVE_PULLUP true
#define BUTTON_NEED_PULLUP

#define USE_RF95
#define LORA_SCK 18
#define LORA_MISO 19
#define LORA_MOSI 23
#define LORA_CS 5
#define LORA_RESET 14
#define LORA_DIO0 26
#define LORA_DIO1 RADIOLIB_NC
#define LORA_DIO2 RADIOLIB_NC
#define RF95_MAX_POWER 5

#define USERPREFS_OEM_TEXT "SPIKE 433"
#define USERPREFS_OEM_FONT_SIZE 1
#define USERPREFS_OEM_IMAGE_WIDTH 24
#define USERPREFS_OEM_IMAGE_HEIGHT 16
#define USERPREFS_OEM_IMAGE_DATA                                                                                                 \
    {0, 24, 0, 0, 24, 0, 0, 60, 0, 0, 60, 0, 0, 102, 0, 0, 102, 0, 0, 195, 0, 24, 195, 24,                                    \
     60, 129, 60, 126, 129, 126, 231, 0, 231, 195, 0, 195, 0, 24, 0, 0, 60, 0, 0, 60, 0, 0, 24, 0}
