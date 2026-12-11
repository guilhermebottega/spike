#pragma once
#include <Arduino.h>

// ==========================================
// CENTRALIZAÇÃO DE PINAGEM - SPIKE ROBOT
// ==========================================

// Display OLED I2C (SH1106 / SSD1306)
#define SPIKE_PIN_I2C_SDA      21
#define SPIKE_PIN_I2C_SCL      22

// Módulo LoRa SX1278 (XL1278-SMT / Ra-02) via SPI
#define SPIKE_LORA_SCK         18
#define SPIKE_LORA_MISO        19
#define SPIKE_LORA_MOSI        23
#define SPIKE_LORA_NSS         5
#define SPIKE_LORA_RST         14
#define SPIKE_LORA_DIO0        26

// ==========================================
// CONFIGURAÇÃO DE REDE WI-FI E ACCESS POINT
// ==========================================
// A senha do AP NÃO fica mais hardcoded aqui.
// Defina SPIKE_AP_PASSWORD em firmware-esp32/secrets.h
// (copie secrets.example.h). Sem ela, o firmware usa um
// fallback apenas para bancada e avisa em compilação —
// troque antes de usar fora da sua rede local.
#if __has_include("secrets.h")
#include "secrets.h"
#endif
#ifndef SPIKE_AP_PASSWORD
#warning "SPIKE_AP_PASSWORD nao definida em secrets.h — usando senha padrao de bancada. Defina uma senha propria em secrets.h."
#define SPIKE_AP_PASSWORD      "spike1234"    // Apenas bancada — troque em secrets.h
#endif
#define SPIKE_AP_SSID          "Spike-Robot"
#define SPIKE_AP_IP            IPAddress(192, 168, 4, 1)

// ==========================================
// CONFIGURAÇÃO DE RÁDIO LoRa (433 MHz)
// ==========================================
#define SPIKE_LORA_FREQ        433.0     // MHz
#define SPIKE_LORA_BW          125.0     // kHz
#define SPIKE_LORA_SF          7         // Spreading Factor (7 a 12)
#define SPIKE_LORA_CR          5         // Coding Rate (4/5)
#define SPIKE_LORA_SYNC_WORD   0x12      // Palavra de sincronização de rede Spike
#define SPIKE_LORA_POWER       17        // dBm (2 a 17 dBm padrão SX1278)
#define SPIKE_LORA_PREAMBLE    8         // Comprimento do preâmbulo

// ==========================================
// IDENTIFICAÇÃO DO DISPOSITIVO
// ==========================================
#define SPIKE_DEVICE_ID        "SPIKE_A"
#define SPIKE_DEVICE_NAME      "Spike Primário"

// Limites da API v1 — ver protocol/api-v1.md
#define SPIKE_MAX_LORA_TEXT    120       // caracteres de texto LoRa
#define SPIKE_MAX_LORA_DEST    16        // caracteres de destino LoRa
