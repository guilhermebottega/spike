#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <Wire.h>
#include <U8g2lib.h>
#include <esp_task_wdt.h>
#include "qrcode.h"
#include "BluetoothA2DPSource.h"
#include "SpikeConfig.h"
#include "SpikeMoods.h"
#include "SpikeLoRa.h"
#include "SpikeWebUi.h"
#include "secrets.h"

// ==========================================
// CONFIGURAÇÃO DE HARDWARE E REDE
// ==========================================
const char* WIFI_SSID = SPIKE_WIFI_SSID;
const char* WIFI_PASS = SPIKE_WIFI_PASSWORD;
const char* HOSTNAME  = "spike";

#define SDA_PIN SPIKE_PIN_I2C_SDA
#define SCL_PIN SPIKE_PIN_I2C_SCL

// Display SH1106 128x64 I2C com U8G2
U8G2_SH1106_128X64_NONAME_F_HW_I2C display(U8G2_R0, U8X8_PIN_NONE);

WebServer server(80);
BluetoothA2DPSource a2dp_source;

// ==========================================
// GERADOR DE ÁUDIO ROBÓTICO TWS
// ==========================================
volatile float currentToneFreq = 0.0;
volatile float freqStep = 0.0;
volatile int toneRemainingSamples = 0;
volatile int toneVolume = 8500;
float tonePhase = 0.0;

void playSound(float startFreq, float endFreq, int durationMs, int volume = 8500) {
  currentToneFreq = startFreq;
  int samples = (44100 * durationMs) / 1000;
  toneRemainingSamples = samples;
  freqStep = (endFreq - startFreq) / (float)samples;
  toneVolume = volume;
}

void playBeep(float freq, int durationMs, int volume = 8500) {
  playSound(freq, freq, durationMs, volume);
}

int32_t get_sound_data(Frame *data, int32_t len) {
  for (int i = 0; i < len; i++) {
    if (toneRemainingSamples > 0) {
      int16_t sample = (int16_t)(sin(tonePhase) * toneVolume);
      data[i].channel1 = sample;
      data[i].channel2 = sample;

      tonePhase += 2.0 * PI * currentToneFreq / 44100.0;
      if (tonePhase >= 2.0 * PI) tonePhase -= 2.0 * PI;

      currentToneFreq += freqStep;
      toneRemainingSamples--;
    } else {
      data[i].channel1 = 0;
      data[i].channel2 = 0;
      tonePhase = 0;
    }
  }
  return len;
}

bool btConnected = false;

void onBtConnectionStateChanged(esp_a2d_connection_state_t state, void *) {
  if (state == ESP_A2D_CONNECTION_STATE_CONNECTED) {
    btConnected = true;
    Serial.println("\n>>> Fone Bluetooth RS73 CONECTADO! <<<");
    playSound(450, 1100, 250);
  } else if (state == ESP_A2D_CONNECTION_STATE_DISCONNECTED) {
    btConnected = false;
    Serial.println("\n--- Fone Bluetooth DESCONECTADO ---");
  }
}

bool btSsidFilter(const char* ssid, esp_bd_addr_t address, int rssi) {
  if (ssid != nullptr) {
    String s = String(ssid);
    s.toLowerCase();
    if (s.indexOf("rs73") >= 0 || s.indexOf("rs-73") >= 0 || s.indexOf("rs 73") >= 0) {
      return true;
    }
  }
  return false;
}

// Declaração antecipada de funções
void drawMouth(int cx, int y, FaceMood mood);
void drawFace();
void setMood(FaceMood mood, unsigned long durationMs = 0);
void showQrCode(unsigned long durationMs = 30000);
void hideQrCode();
void showScanScreen(unsigned long durationMs = 15000);
void hideScanScreen();

FaceMood currentMood = MOOD_DEFAULT;
unsigned long moodStartTime = 0;
unsigned long moodDuration = 0;

// Piscada
bool isBlinking = false;
unsigned long lastBlinkTime = 0;
unsigned long blinkDuration = 180;
int gazeX = 0;
int gazeY = 0;

// Parâmetros do rosto via API (firmware 1.4.1, item 4a): escala e
// olhar. Sem "params" no face.set, valem os padrões (1.0, 0, 0)
// — exatamente como antes. Sem String dentro do desenho.
float faceScale = 1.0;
int faceParamGazeX = 0;
int faceParamGazeY = 0;

// Vida (firmware 1.4.1, item 4c): piscada em intervalo aleatório
// (2,5–5 s) e olhar que vagueia ±6 px a cada ~4 s quando ocioso.
// Tudo com millis(), sem delay().
unsigned long nextBlinkAt = 0;
unsigned long nextWanderAt = 0;

// Escala um tamanho do desenho pelo faceScale (item 4a).
int sc(int v) { return (int)(v * faceScale); }

// Diagnóstico de boot (firmware 1.4.1, item 2): estado dos
// subsistemas, exposto em GET /api/v1/status.
bool display_ok = false;
String display_i2c_addr = "";  // "" = nenhum OLED respondeu; ex.: "0x3c"
bool lora_ok = false;
// Último pacote LoRa recebido (preenchido no item 6, onLoRaPacket).
float last_lora_rssi = 0.0;
float last_lora_snr = 0.0;
bool has_last_lora = false;

// Motivo do último reset (firmware 1.4.1, item 3): capturado no
// início do setup() via esp_reset_reason() e exposto no status.
String lastResetReasonStr = "UNKNOWN";

String resetReasonToString(esp_reset_reason_t r) {
  switch (r) {
    case ESP_RST_UNKNOWN:   return "UNKNOWN";
    case ESP_RST_POWERON:   return "POWERON";
    case ESP_RST_EXT:       return "EXT";
    case ESP_RST_SW:        return "SW";
    case ESP_RST_PANIC:     return "PANIC";
    case ESP_RST_INT_WDT:   return "INT_WDT";
    case ESP_RST_TASK_WDT:  return "TASK_WDT";
    case ESP_RST_WDT:       return "WDT";
    case ESP_RST_DEEPSLEEP: return "DEEPSLEEP";
    case ESP_RST_BROWNOUT:  return "BROWNOUT";
    case ESP_RST_SDIO:      return "SDIO";
    default:                return "OTHER";
  }
}

// Wi-Fi STA com reconexão automática (firmware 1.4.1, item 1).
// O AP continua sempre ligado; a STA é reconectada em segundo
// plano, sem bloquear o rosto. Nunca chamar WiFi.disconnect().
unsigned long lastWifiRetryMs = 0;
unsigned long wifiRetryIntervalMs = 30000;  // 30 s; 60 s após 3 falhas
int wifiFailCount = 0;
bool wifiWasConnected = false;
bool mdnsStarted = false;

void startMdns() {
  if (mdnsStarted) MDNS.end();
  if (MDNS.begin(HOSTNAME)) {
    MDNS.addService("http", "tcp", 80);
    mdnsStarted = true;
    Serial.println("[mDNS] spike.local ativo");
  } else {
    mdnsStarted = false;
    Serial.println("[mDNS] Falha ao iniciar spike.local");
  }
}

void maintainWifi() {
  if (WIFI_SSID == nullptr || WIFI_SSID[0] == '\0') return;  // só AP
  bool connected = (WiFi.status() == WL_CONNECTED);
  if (connected) {
    if (!wifiWasConnected) {
      // Acabou de (re)conectar: reinicia o mDNS e loga o IP novo.
      wifiWasConnected = true;
      wifiFailCount = 0;
      wifiRetryIntervalMs = 30000;
      Serial.print("[WiFi] (Re)conectado na rede local! IP: ");
      Serial.println(WiFi.localIP());
      startMdns();
    }
    return;
  }
  // Desconectado: tenta de tempos em tempos, sem bloquear o loop.
  wifiWasConnected = false;
  unsigned long now = millis();
  if (now - lastWifiRetryMs >= wifiRetryIntervalMs) {
    lastWifiRetryMs = now;
    Serial.println("[WiFi] STA desconectada, tentando reconectar...");
    WiFi.reconnect();
    wifiFailCount++;
    if (wifiFailCount >= 3) wifiRetryIntervalMs = 60000;
  }
}

// Varre o barramento I2C (0x08-0x77) e devolve o endereço do OLED
// (0x3C ou 0x3D) ou -1 quando nada responde. Só lê o barramento;
// não escreve em nenhum dispositivo. Dura ~120 ms no pior caso.
int scanI2CForDisplay() {
  int found = -1;
  for (uint8_t addr = 0x08; addr <= 0x77; addr++) {
    Wire.beginTransmission(addr);
    if (Wire.endTransmission() == 0) {
      Serial.print("[I2C] Dispositivo respondeu em 0x");
      Serial.println(addr, HEX);
      if (addr == 0x3C || addr == 0x3D) found = addr;
    }
  }
  return found;
}

void setMood(FaceMood mood, unsigned long durationMs) {
  currentMood = mood;
  moodStartTime = millis();
  moodDuration = durationMs;

  switch (mood) {
    case MOOD_HAPPY:
      playSound(550, 1200, 200);
      break;
    case MOOD_CURIOUS:
      playSound(400, 750, 150);
      break;
    case MOOD_ANGRY:
      playSound(400, 180, 250);
      break;
    case MOOD_SLEEPY:
      playSound(350, 260, 350);
      break;
    case MOOD_ASLEEP:
      playSound(250, 160, 450);
      break;
    case MOOD_SCARED:
      playSound(850, 300, 300);
      break;
    case MOOD_FOCUSED:
      playSound(500, 700, 120);
      break;
    case MOOD_PARTY:
      playSound(600, 1400, 250);
      break;
    case MOOD_GAMER:
      playSound(500, 900, 150);
      break;
    case MOOD_SILENT:
      // Silencioso de propósito: sem som.
      break;
    case MOOD_YAWN:
      playSound(300, 180, 400);
      break;
    case MOOD_STAR_EYES:
      playSound(700, 1500, 200);
      break;
    case MOOD_HEART_EYES:
      playSound(600, 1200, 200);
      break;
    case MOOD_EXAGGERATED_SCARE:
      playSound(900, 200, 350);
      break;
    default:
      break;
  }
}

// Desenho da Boca
void drawMouth(int cx, int y, FaceMood mood) {
  display.setDrawColor(1);
  switch (mood) {
    case MOOD_HAPPY: // Sorriso largo aberto
      display.drawRBox(cx - sc(10), y - sc(2), sc(21), sc(9), sc(3));
      display.setDrawColor(0);
      display.drawHLine(cx - sc(8), y - sc(1), sc(17));
      display.setDrawColor(1);
      break;
    case MOOD_CURIOUS: // Boquinha redonda pequena
      display.drawDisc(cx, y + sc(1), sc(4));
      display.setDrawColor(0);
      display.drawDisc(cx, y + sc(1), sc(2));
      display.setDrawColor(1);
      break;
    case MOOD_ANGRY: // Linha reta zigue-zague tensa
      display.drawLine(cx - sc(9), y + sc(2), cx - sc(4), y - sc(1));
      display.drawLine(cx - sc(4), y - sc(1), cx, y + sc(2));
      display.drawLine(cx, y + sc(2), cx + sc(5), y - sc(1));
      display.drawLine(cx + sc(5), y - sc(1), cx + sc(9), y + sc(2));
      break;
    case MOOD_SLEEPY: // Boquinha de sono
      display.drawHLine(cx - sc(5), y + sc(1), sc(11));
      break;
    case MOOD_ASLEEP: // Traço calmo fechado
      display.drawHLine(cx - sc(6), y, sc(13));
      break;
    case MOOD_SCARED: // Tremor / espanto
      display.drawDisc(cx, y + sc(2), sc(5));
      display.setDrawColor(0);
      display.drawDisc(cx, y + sc(2), sc(3));
      display.setDrawColor(1);
      break;
    case MOOD_FOCUSED: // Linha reta fina de concentração
      display.drawHLine(cx - sc(6), y + sc(1), sc(13));
      break;
    case MOOD_PARTY: // Risada grande aberta
      display.drawRBox(cx - sc(12), y - sc(2), sc(25), sc(11), sc(4));
      display.setDrawColor(0);
      display.drawHLine(cx - sc(10), y - sc(1), sc(21));
      display.setDrawColor(1);
      break;
    case MOOD_GAMER: // Boquinha pequena concentrada
      display.drawHLine(cx - sc(4), y + sc(1), sc(9));
      break;
    case MOOD_SILENT: // Traço fechado, sem som
      display.drawHLine(cx - sc(6), y + sc(1), sc(13));
      break;
    case MOOD_YAWN: // Bocejo: oval bem aberto
      display.drawDisc(cx, y + sc(2), sc(6));
      display.setDrawColor(0);
      display.drawDisc(cx, y + sc(2), sc(4));
      display.setDrawColor(1);
      break;
    case MOOD_STAR_EYES: // Boca aberta de encanto
      display.drawRBox(cx - sc(7), y - sc(1), sc(15), sc(8), sc(3));
      display.setDrawColor(0);
      display.drawHLine(cx - sc(5), y, sc(11));
      display.setDrawColor(1);
      break;
    case MOOD_HEART_EYES: // Sorriso discreto apaixonado
      display.drawLine(cx - sc(8), y - sc(1), cx - sc(3), y + sc(2));
      display.drawLine(cx - sc(3), y + sc(2), cx + sc(3), y + sc(2));
      display.drawLine(cx + sc(3), y + sc(2), cx + sc(8), y - sc(1));
      break;
    case MOOD_EXAGGERATED_SCARE: // Gasp: boca bem aberta
      display.drawDisc(cx, y + sc(2), sc(6));
      display.setDrawColor(0);
      display.drawDisc(cx, y + sc(2), sc(4));
      display.setDrawColor(1);
      break;
    default: // Sorriso discreto neutro
      display.drawLine(cx - sc(8), y - sc(1), cx - sc(3), y + sc(2));
      display.drawLine(cx - sc(3), y + sc(2), cx + sc(3), y + sc(2));
      display.drawLine(cx + sc(3), y + sc(2), cx + sc(8), y - sc(1));
      break;
  }
}

// Desenho dos Olhos
void drawFace() {
  display.clearBuffer();

  // Olhar total: vagueio ocioso (gazeX/gazeY, item 4c) + olhar
  // pedido pela API (faceParamGazeX/Y, item 4a).
  int gx = gazeX + faceParamGazeX;
  int gy = gazeY + faceParamGazeY;
  int lx = 38 + gx;
  int rx = 90 + gx;
  int ly = 27 + gy;
  int ry = 27 + gy;

  // Indicador de Bluetooth
  if (btConnected) {
    display.setFont(u8g2_font_4x6_tf);
    display.drawStr(1, 6, "BT");
  }

  // Se estiver dormindo ou no meio de uma piscada
  if (currentMood == MOOD_ASLEEP || isBlinking) {
    display.drawHLine(lx - sc(12), ly + sc(4), sc(25));
    display.drawHLine(lx - sc(10), ly + sc(5), sc(21));
    display.drawHLine(rx - sc(12), ry + sc(4), sc(25));
    display.drawHLine(rx - sc(10), ry + sc(5), sc(21));
    drawMouth(64, 49, currentMood);
    display.sendBuffer();
    return;
  }

  switch (currentMood) {
    case MOOD_HAPPY:
      // Olhos curvados felizes em arco fechado
      display.drawRBox(lx - sc(12), ly - sc(6), sc(25), sc(20), sc(7));
      display.drawRBox(rx - sc(12), ry - sc(6), sc(25), sc(20), sc(7));
      display.setDrawColor(0);
      display.drawBox(lx - sc(14), ly + sc(3), sc(29), sc(14));
      display.drawBox(rx - sc(14), ry + sc(3), sc(29), sc(14));
      display.setDrawColor(1);
      break;

    case MOOD_ANGRY:
      // Sobrancelhas bravas caídas para o centro
      display.drawLine(lx - sc(12), ly - sc(10), lx + sc(12), ly - sc(3));
      display.drawLine(lx - sc(12), ly - sc(9), lx + sc(12), ly - sc(2));
      display.drawLine(rx - sc(12), ry - sc(3), rx + sc(12), ry - sc(10));
      display.drawLine(rx - sc(12), ry - sc(2), rx + sc(12), ry - sc(9));

      // Olhos estreitos
      display.drawRBox(lx - sc(12), ly - sc(4), sc(25), sc(16), sc(5));
      display.drawRBox(rx - sc(12), ry - sc(4), sc(25), sc(16), sc(5));
      display.setDrawColor(0);
      display.drawDisc(lx + sc(2), ly + sc(4), sc(3));
      display.drawDisc(rx - sc(2), ry + sc(4), sc(3));
      display.setDrawColor(1);
      break;

    case MOOD_CURIOUS:
      // Um olho maior e mais arregalado que o outro
      display.drawRBox(lx - sc(13), ly - sc(12), sc(27), sc(28), sc(8));
      display.drawRBox(rx - sc(10), ry - sc(7), sc(21), sc(20), sc(6));
      display.setDrawColor(0);
      display.drawDisc(lx - sc(2), ly, sc(4));
      display.drawDisc(rx - sc(2), ry + sc(1), sc(3));
      display.setDrawColor(1);
      // Sobrancelha levantada de curiosidade
      display.drawHLine(lx - sc(10), ly - sc(15), sc(21));
      break;

    case MOOD_SLEEPY:
      // Pálpebras pesadas pela metade
      display.drawRBox(lx - sc(12), ly - sc(8), sc(25), sc(22), sc(6));
      display.drawRBox(rx - sc(12), ry - sc(8), sc(25), sc(22), sc(6));
      display.setDrawColor(0);
      display.drawBox(lx - sc(13), ly - sc(9), sc(27), sc(12));
      display.drawBox(rx - sc(13), ry - sc(9), sc(27), sc(12));
      display.drawDisc(lx, ly + sc(4), sc(3));
      display.drawDisc(rx, ry + sc(4), sc(3));
      display.setDrawColor(1);
      break;

    case MOOD_SCARED:
      // Olhos esbugalhados tremendo com pupilas pequenas
      display.drawRBox(lx - sc(13), ly - sc(12), sc(27), sc(28), sc(8));
      display.drawRBox(rx - sc(13), ry - sc(12), sc(27), sc(28), sc(8));
      display.setDrawColor(0);
      display.drawDisc(lx, ly, sc(2));
      display.drawDisc(rx, ry, sc(2));
      display.setDrawColor(1);
      // Gota de suor escorrendo
      display.drawDisc(112, 16, 2);
      display.drawLine(112, 13, 112, 16);
      break;

    case MOOD_FOCUSED:
      // Olhos estreitos de concentração, sobrancelha inclinada
      display.drawLine(lx - sc(10), ly - sc(12), lx + sc(10), ly - sc(8));
      display.drawLine(rx - sc(10), ry - sc(8), rx + sc(10), ry - sc(12));
      display.drawRBox(lx - sc(12), ly - sc(4), sc(25), sc(12), sc(4));
      display.drawRBox(rx - sc(12), ry - sc(4), sc(25), sc(12), sc(4));
      display.setDrawColor(0);
      display.drawDisc(lx, ly + sc(2), sc(3));
      display.drawDisc(rx, ry + sc(2), sc(3));
      display.setDrawColor(1);
      break;

    case MOOD_PARTY:
      // Olhos de estrela (4 pontas) + brilhos ao redor
      display.drawLine(lx, ly - sc(10), lx, ly + sc(10));
      display.drawLine(lx - sc(10), ly, lx + sc(10), ly);
      display.drawLine(lx - sc(7), ly - sc(7), lx + sc(7), ly + sc(7));
      display.drawLine(lx - sc(7), ly + sc(7), lx + sc(7), ly - sc(7));
      display.drawLine(rx, ry - sc(10), rx, ry + sc(10));
      display.drawLine(rx - sc(10), ry, rx + sc(10), ry);
      display.drawLine(rx - sc(7), ry - sc(7), rx + sc(7), ry + sc(7));
      display.drawLine(rx - sc(7), ry + sc(7), rx + sc(7), ry - sc(7));
      display.drawPixel(lx - sc(14), ly - sc(12));
      display.drawPixel(rx + sc(14), ry - sc(12));
      display.drawPixel(64, ly - sc(14));
      break;

    case MOOD_GAMER:
      // Olhos focados na tela, sobrancelha inclinada
      display.drawLine(lx - sc(10), ly - sc(12), lx + sc(10), ly - sc(9));
      display.drawLine(rx - sc(10), ry - sc(9), rx + sc(10), ry - sc(12));
      display.drawRBox(lx - sc(11), ly - sc(8), sc(23), sc(20), sc(6));
      display.drawRBox(rx - sc(11), ry - sc(8), sc(23), sc(20), sc(6));
      display.setDrawColor(0);
      display.drawDisc(lx, ly + sc(1), sc(3));
      display.drawDisc(rx, ry + sc(1), sc(3));
      display.setDrawColor(1);
      display.drawPixel(lx - sc(1), ly);
      display.drawPixel(rx - sc(1), ry);
      break;

    case MOOD_SILENT:
      // Olhos fechados, rosto quieto
      display.drawHLine(lx - sc(12), ly + sc(4), sc(25));
      display.drawHLine(lx - sc(10), ly + sc(5), sc(21));
      display.drawHLine(rx - sc(12), ry + sc(4), sc(25));
      display.drawHLine(rx - sc(10), ry + sc(5), sc(21));
      break;

    case MOOD_YAWN:
      // Pálpebras bem pesadas, quase fechando
      display.drawRBox(lx - sc(12), ly - sc(8), sc(25), sc(22), sc(6));
      display.drawRBox(rx - sc(12), ry - sc(8), sc(25), sc(22), sc(6));
      display.setDrawColor(0);
      display.drawBox(lx - sc(13), ly - sc(9), sc(27), sc(15));
      display.drawBox(rx - sc(13), ry - sc(9), sc(27), sc(15));
      display.drawDisc(lx, ly + sc(5), sc(2));
      display.drawDisc(rx, ry + sc(5), sc(2));
      display.setDrawColor(1);
      break;

    case MOOD_STAR_EYES:
      // Estrelas grandes nos olhos
      display.drawLine(lx, ly - sc(12), lx, ly + sc(12));
      display.drawLine(lx - sc(12), ly, lx + sc(12), ly);
      display.drawLine(lx - sc(8), ly - sc(8), lx + sc(8), ly + sc(8));
      display.drawLine(lx - sc(8), ly + sc(8), lx + sc(8), ly - sc(8));
      display.drawLine(rx, ry - sc(12), rx, ry + sc(12));
      display.drawLine(rx - sc(12), ry, rx + sc(12), ry);
      display.drawLine(rx - sc(8), ry - sc(8), rx + sc(8), ry + sc(8));
      display.drawLine(rx - sc(8), ry + sc(8), rx + sc(8), ry - sc(8));
      display.drawDisc(lx, ly, sc(2));
      display.drawDisc(rx, ry, sc(2));
      break;

    case MOOD_HEART_EYES:
      // Coração em cada olho: dois discos + triângulo
      display.drawDisc(lx - sc(4), ly - sc(3), sc(4));
      display.drawDisc(lx + sc(4), ly - sc(3), sc(4));
      display.drawTriangle(lx - sc(8), ly - sc(1), lx + sc(8), ly - sc(1), lx, ly + sc(8));
      display.drawDisc(rx - sc(4), ry - sc(3), sc(4));
      display.drawDisc(rx + sc(4), ry - sc(3), sc(4));
      display.drawTriangle(rx - sc(8), ry - sc(1), rx + sc(8), ry - sc(1), rx, ry + sc(8));
      break;

    case MOOD_EXAGGERATED_SCARE:
      // Olhos enormes, sobrancelha preocupada, gota de suor
      display.drawLine(lx - sc(10), ly - sc(15), lx + sc(10), ly - sc(12));
      display.drawLine(rx - sc(10), ry - sc(12), rx + sc(10), ry - sc(15));
      display.drawRBox(lx - sc(14), ly - sc(13), sc(29), sc(30), sc(8));
      display.drawRBox(rx - sc(14), ry - sc(13), sc(29), sc(30), sc(8));
      display.setDrawColor(0);
      display.drawDisc(lx, ly, sc(2));
      display.drawDisc(rx, ry, sc(2));
      display.setDrawColor(1);
      display.drawDisc(112, 16, 2);
      display.drawLine(112, 13, 112, 16);
      display.drawDisc(16, 16, 2);
      display.drawLine(16, 13, 16, 16);
      break;

    default: // MOOD_DEFAULT
      // Olhos grandes amigáveis com pupila viva
      display.drawRBox(lx - sc(12), ly - sc(9), sc(25), sc(24), sc(7));
      display.drawRBox(rx - sc(12), ry - sc(9), sc(25), sc(24), sc(7));
      display.setDrawColor(0);
      display.drawDisc(lx, ly + sc(1), sc(4));
      display.drawDisc(rx, ry + sc(1), sc(4));
      display.setDrawColor(1);
      // Brilho do olho
      display.drawPixel(lx - sc(1), ly);
      display.drawPixel(rx - sc(1), ry);
      break;
  }

  // Desenha a boca
  drawMouth(64, 49, currentMood);

  // Overlay de notificação LoRa (se houver mensagem recente recebida)
  if (spikeLoRa.hasNewDisplayMessage()) {
    display.setDrawColor(0);
    display.drawRBox(4, 38, 120, 24, 4);
    display.setDrawColor(1);
    display.drawRFrame(4, 38, 120, 24, 4);

    display.setFont(u8g2_font_5x7_tf);
    String header = "[LoRa] " + spikeLoRa.getLastSender();
    display.setCursor(8, 47);
    display.print(header);

    String msg = spikeLoRa.getLastDisplayMessage();
    if (msg.length() > 20) msg = msg.substring(0, 19) + "...";
    display.setCursor(8, 57);
    display.print(msg);
  }

  display.sendBuffer();
}

// ==========================================
// ROTAS HTTP SPIKE V1
// ==========================================
void sendCors() {
  server.sendHeader("Access-Control-Allow-Origin", "*");
  server.sendHeader("Access-Control-Allow-Methods", "GET, POST, OPTIONS");
  server.sendHeader("Access-Control-Allow-Headers", "Content-Type, Accept");
}

void handleOptions() {
  sendCors();
  server.send(204);
}

void handleStatus() {
  sendCors();
  String st = "default";
  if (currentMood == MOOD_HAPPY) st = "happy";
  else if (currentMood == MOOD_CURIOUS) st = "curious";
  else if (currentMood == MOOD_ANGRY) st = "angry";
  else if (currentMood == MOOD_SLEEPY) st = "sleepy";
  else if (currentMood == MOOD_ASLEEP) st = "asleep";
  else if (currentMood == MOOD_SCARED) st = "scared";
  else if (currentMood == MOOD_FOCUSED) st = "focused";
  else if (currentMood == MOOD_PARTY) st = "party";
  else if (currentMood == MOOD_GAMER) st = "gamer";
  else if (currentMood == MOOD_SILENT) st = "silent";
  else if (currentMood == MOOD_YAWN) st = "yawn";
  else if (currentMood == MOOD_STAR_EYES) st = "star_eyes";
  else if (currentMood == MOOD_HEART_EYES) st = "heart_eyes";
  else if (currentMood == MOOD_EXAGGERATED_SCARE) st = "exaggerated_scare";

  String json = "{\n";
  json += "  \"device\": \"spike\",\n";
  json += "  \"device_id\": \"" + String(SPIKE_DEVICE_ID) + "\",\n";
  json += "  \"device_name\": \"" + String(SPIKE_DEVICE_NAME) + "\",\n";
  json += "  \"api_version\": 1,\n";
  json += "  \"firmware\": \"1.4.1\",\n";
  json += "  \"model\": \"esp32-wroom-32d\",\n";
  json += "  \"display\": {\"driver\": \"sh1106\", \"width\": 128, \"height\": 64},\n";
  json += "  \"display_ok\": " + String(display_ok ? "true" : "false") + ",\n";
  if (display_i2c_addr.length() > 0) {
    json += "  \"display_i2c_addr\": \"" + display_i2c_addr + "\",\n";
  } else {
    json += "  \"display_i2c_addr\": null,\n";
  }
  json += "  \"lora_ok\": " + String(lora_ok ? "true" : "false") + ",\n";
  if (WiFi.status() == WL_CONNECTED) {
    json += "  \"wifi_rssi\": " + String(WiFi.RSSI()) + ",\n";
    json += "  \"wifi_ssid\": \"" + WiFi.SSID() + "\",\n";
  } else {
    json += "  \"wifi_rssi\": null,\n";
    json += "  \"wifi_ssid\": null,\n";
  }
  json += "  \"uptime_s\": " + String(millis() / 1000) + ",\n";
  json += "  \"free_heap\": " + String(ESP.getFreeHeap()) + ",\n";
  if (has_last_lora) {
    json += "  \"last_lora_rssi\": " + String(last_lora_rssi, 1) + ",\n";
    json += "  \"last_lora_snr\": " + String(last_lora_snr, 1) + ",\n";
  } else {
    json += "  \"last_lora_rssi\": null,\n";
    json += "  \"last_lora_snr\": null,\n";
  }
  json += "  \"last_reset_reason\": \"" + lastResetReasonStr + "\",\n";
  json += "  \"bluetooth\": {\"connected\": " + String(btConnected ? "true" : "false") + "},\n";
  json += "  \"lora\": {\n";
  json += "    \"ready\": " + String(spikeLoRa.isReady() ? "true" : "false") + ",\n";
  json += "    \"frequency_mhz\": " + String(SPIKE_LORA_FREQ, 1) + ",\n";
  json += "    \"messages_count\": " + String(spikeLoRa.getHistoryCount()) + "\n";
  json += "  },\n";
  json += "  \"face_id\": \"" + st + "\"\n";
  json += "}";
  server.send(200, "application/json", json);
}

// Extrai o valor de uma chave string de um JSON simples, respeitando
// aspas escapadas (\"). Retorna "" quando a chave não existe.
// Antes, o código procurava a próxima aspa sem tratar escape, então
// um texto com \" quebrava o parsing.
bool extractJsonString(const String& body, const char* key, String& out) {
  String needle = String("\"") + key + "\"";
  int pKey = body.indexOf(needle);
  if (pKey < 0) return false;
  int colon = body.indexOf(":", pKey + needle.length());
  if (colon < 0) return false;
  int q1 = body.indexOf("\"", colon);
  if (q1 < 0) return false;
  String value;
  for (int i = q1 + 1; i < body.length(); i++) {
    char c = body[i];
    if (c == '\\' && i + 1 < body.length()) {
      char n = body[i + 1];
      if (n == '"' || n == '\\' || n == '/') value += n;
      else if (n == 'n') value += '\n';
      else if (n == 'r') value += '\r';
      else if (n == 't') value += '\t';
      else value += n;  // \uXXXX não é expandido; preserva o restante
      i++;
    } else if (c == '"') {
      out = value;
      return true;
    } else {
      value += c;
    }
  }
  return false;  // aspa de fechamento não encontrada
}

bool moodFromId(const String& id, FaceMood& mood, unsigned long& durationMs) {
  if (id == "happy") { mood = MOOD_HAPPY; durationMs = 5000; return true; }
  if (id == "curious") { mood = MOOD_CURIOUS; durationMs = 5000; return true; }
  if (id == "angry") { mood = MOOD_ANGRY; durationMs = 5000; return true; }
  if (id == "sleepy") { mood = MOOD_SLEEPY; durationMs = 6000; return true; }
  if (id == "asleep") { mood = MOOD_ASLEEP; durationMs = 15000; return true; }
  if (id == "scared") { mood = MOOD_SCARED; durationMs = 4000; return true; }
  if (id == "default") { mood = MOOD_DEFAULT; durationMs = 0; return true; }
  if (id == "focused") { mood = MOOD_FOCUSED; durationMs = 8000; return true; }
  if (id == "party") { mood = MOOD_PARTY; durationMs = 6000; return true; }
  if (id == "gamer") { mood = MOOD_GAMER; durationMs = 8000; return true; }
  if (id == "silent") { mood = MOOD_SILENT; durationMs = 10000; return true; }
  if (id == "yawn") { mood = MOOD_YAWN; durationMs = 5000; return true; }
  if (id == "star_eyes") { mood = MOOD_STAR_EYES; durationMs = 6000; return true; }
  if (id == "heart_eyes") { mood = MOOD_HEART_EYES; durationMs = 6000; return true; }
  if (id == "exaggerated_scare") { mood = MOOD_EXAGGERATED_SCARE; durationMs = 4000; return true; }
  return false;
}

// Extrai um número JSON simples (ex.: "scale": 1.2). Retorna
// false se a chave não existe ou o valor não é número.
bool extractJsonNumber(const String& body, const char* key, float& out) {
  String needle = String("\"") + key + "\"";
  int pKey = body.indexOf(needle);
  if (pKey < 0) return false;
  int colon = body.indexOf(":", pKey + needle.length());
  if (colon < 0) return false;
  int i = colon + 1;
  while (i < body.length() && (body[i] == ' ' || body[i] == '\t')) i++;
  int start = i;
  if (i < body.length() && (body[i] == '-' || body[i] == '+')) i++;
  bool anyDigit = false;
  bool dot = false;
  while (i < body.length()) {
    char c = body[i];
    if (c >= '0' && c <= '9') { anyDigit = true; i++; }
    else if (c == '.' && !dot) { dot = true; i++; }
    else break;
  }
  if (!anyDigit) return false;
  out = body.substring(start, i).toFloat();
  return true;
}

void handleCommands() {
  sendCors();
  String body = server.arg("plain");
  Serial.print("Comando recebido: ");
  Serial.println(body);

  // Formato documentado em protocol/api-v1.md:
  //   {"action":"face.set","id":"happy"}
  // Compatibilidade: o painel embarcado e o agente enviam
  // {"action":"happy","id":"happy"} e texto simples ("happy").
  String id;
  bool hasId = extractJsonString(body, "id", id);
  if (!hasId) hasId = extractJsonString(body, "action", id);
  if (!hasId) {
    String plain = body;
    plain.trim();
    plain.toLowerCase();
    // Texto simples: só aceita um ID exato, sem substring.
    if (plain == "happy" || plain == "curious" || plain == "angry" ||
        plain == "sleepy" || plain == "asleep" || plain == "scared" ||
        plain == "default" || plain == "qrcode" || plain == "scan" ||
        plain == "focused" || plain == "party" || plain == "gamer" ||
        plain == "silent" || plain == "yawn" || plain == "star_eyes" ||
        plain == "heart_eyes" || plain == "exaggerated_scare") {
      id = plain;
      hasId = true;
    }
  }
  if (!hasId) {
    server.send(400, "application/json",
                "{\"ok\":false,\"error\":\"Campo id/action ausente. Use {\\\"action\\\":\\\"face.set\\\",\\\"id\\\":\\\"happy\\\"}\"}");
    return;
  }
  id.toLowerCase();
  id.trim();

  if (id == "scan") {
    showScanScreen(20000);
    server.send(200, "application/json", "{\"ok\":true,\"scan\":true}");
    return;
  }
  if (id == "qrcode") {
    showQrCode(45000); // Exibe por 45 segundos ou até outro comando
    server.send(200, "application/json", "{\"ok\":true,\"qrcode\":true}");
    return;
  }

  FaceMood mood;
  unsigned long durationMs = 0;
  if (!moodFromId(id, mood, durationMs)) {
    server.send(400, "application/json",
                "{\"ok\":false,\"error\":\"Expressao desconhecida. IDs validos: default, happy, curious, angry, sleepy, asleep, scared, focused, party, gamer, silent, yawn, star_eyes, heart_eyes, exaggerated_scare, qrcode, scan\"}");
    return;
  }

  // Parâmetros do rosto (item 4a):
  //   {"action":"face.set","id":"happy","params":{"scale":1.0,"gazeX":0,"gazeY":0}}
  // Sem "params", valem os padrões — exatamente como antes. Fora
  // dos limites (escala 0,5–1,5; olhar −10…+10): 400.
  float newScale = 1.0;
  float newGazeX = 0;
  float newGazeY = 0;
  if (body.indexOf("\"params\"") >= 0) {
    float v;
    if (extractJsonNumber(body, "scale", v)) newScale = v;
    if (extractJsonNumber(body, "gazeX", v)) newGazeX = v;
    if (extractJsonNumber(body, "gazeY", v)) newGazeY = v;
  }
  if (newScale < 0.5 || newScale > 1.5 ||
      newGazeX < -10 || newGazeX > 10 ||
      newGazeY < -10 || newGazeY > 10) {
    server.send(400, "application/json",
                "{\"ok\":false,\"error\":\"Parametros fora do limite. scale 0.5-1.5, gazeX/gazeY -10..10\"}");
    return;
  }
  faceScale = newScale;
  faceParamGazeX = (int)newGazeX;
  faceParamGazeY = (int)newGazeY;

  hideQrCode();
  hideScanScreen();
  setMood(mood, durationMs);
  drawFace();
  String resp = "{\"ok\":true,\"state\":{\"face_id\":\"" + id + "\"}}";
  server.send(200, "application/json", resp);
}

// Rotas de controle LoRa
void handleLoRaMessages() {
  sendCors();
  server.send(200, "application/json", spikeLoRa.getHistoryJson());
}

void handleLoRaScan() {
  sendCors();
  showScanScreen(20000);
  server.send(200, "application/json", spikeLoRa.getDiscoveredJson());
}

void handleLoRaDiscovered() {
  sendCors();
  server.send(200, "application/json", spikeLoRa.getDiscoveredJson());
}

void handleLoRaSend() {
  sendCors();
  String body = server.arg("plain");
  // Esperado JSON simples: {"dest": "SPIKE_B", "text": "Ola!", "type": "CHAT"}
  String dest = "BROADCAST";
  String text = "";
  LoRaMessageType type = MSG_CHAT;

  extractJsonString(body, "dest", dest);
  if (!extractJsonString(body, "text", text)) {
    extractJsonString(body, "message", text);
  }
  String typeStr;
  if (extractJsonString(body, "type", typeStr)) {
    typeStr.toUpperCase();
    if (typeStr == "CMD") type = MSG_CMD;
    else if (typeStr == "PING") type = MSG_PING;
    else if (typeStr == "CHAT") type = MSG_CHAT;
    else {
      server.send(400, "application/json",
                  "{\"ok\":false,\"error\":\"Tipo invalido. Use CHAT, CMD ou PING\"}");
      return;
    }
  }

  dest.trim();
  text.trim();
  if (dest.length() == 0) dest = "BROADCAST";
  if (dest.length() > SPIKE_MAX_LORA_DEST) {
    server.send(400, "application/json", "{\"ok\":false,\"error\":\"Destino muito longo (max 16 caracteres)\"}");
    return;
  }
  if (text.length() > SPIKE_MAX_LORA_TEXT) {
    server.send(400, "application/json", "{\"ok\":false,\"error\":\"Texto muito longo (max 120 caracteres)\"}");
    return;
  }
  // '|' é o separador do protocolo LoRa (SRC|DEST|TYPE|ID|PAYLOAD).
  // Um '|' no texto quebraria o parsing no receptor — rejeitado aqui
  // e também sanitizado em SpikeLoRa::sendMessage como defesa em depth.
  if (text.indexOf('|') >= 0 || dest.indexOf('|') >= 0) {
    server.send(400, "application/json", "{\"ok\":false,\"error\":\"Texto e destino nao podem conter '|'\"}");
    return;
  }

  if (text.length() == 0 && type != MSG_PING) {
    server.send(400, "application/json", "{\"ok\":false,\"error\":\"Texto vazio\"}");
    return;
  }

  bool ok = spikeLoRa.sendMessage(dest, text, type);
  if (ok) {
    playSound(700, 1400, 120);
    server.send(200, "application/json", "{\"ok\":true}");
  } else {
    server.send(503, "application/json", "{\"ok\":false,\"error\":\"LoRa indisponivel ou ocupado\"}");
  }
}

// POST /api/v1/qr/hide (item 5): dispensa o QR do boot pelo painel
// ou pelo agente, sem corpo, voltando ao rosto na hora.
void handleQrHide() {
  sendCors();
  hideQrCode();
  server.send(200, "application/json", "{\"ok\":true}");
}

// POST /api/v1/lora/ping (item 6): envia PING para BROADCAST
// para testar o rádio sem mandar chat. Resposta: {"ok": true}.
void handleLoRaPing() {
  sendCors();
  if (spikeLoRa.sendPing("BROADCAST")) {
    server.send(200, "application/json", "{\"ok\":true}");
  } else {
    server.send(503, "application/json",
                "{\"ok\":false,\"error\":\"LoRa indisponivel ou ocupado\"}");
  }
}

void handleRoot() {
  sendCors();
  server.send_P(200, "text/html", SPIKE_INDEX_HTML);
}

// Função de callback do gerador nativo do ESP-IDF para o display OLED
void displayQrOnOled(esp_qrcode_handle_t qrcode) {
  int size = esp_qrcode_get_size(qrcode);
  display.clearBuffer();

  int scale = 2; // Cada módulo do QR fica com 2x2 pixels
  int offsetX = 4;
  int offsetY = (64 - (size * scale)) / 2;
  if (offsetY < 0) offsetY = 1;

  for (int y = 0; y < size; y++) {
    for (int x = 0; x < size; x++) {
      if (esp_qrcode_get_module(qrcode, x, y)) {
        display.drawBox(offsetX + x * scale, offsetY + y * scale, scale, scale);
      }
    }
  }

  // Texto explicativo à direita do QR Code
  display.setFont(u8g2_font_5x7_tf);
  display.setCursor(68, 14);
  display.print("Conectar:");
  display.setFont(u8g2_font_6x10_tf);
  display.setCursor(68, 26);
  display.print("Spike-AP");

  // A senha do AP continua dentro do QR Code (para o celular conectar
  // ao escanear), mas não é mais impressa em texto na tela — qualquer
  // pessoa ao lado do robô a leria. Veja SPIKE_AP_PASSWORD em secrets.h.
  display.setFont(u8g2_font_5x7_tf);
  display.setCursor(68, 40);
  display.print("Senha: no QR");

  display.setCursor(68, 50);
  display.print("192.168.4.1");

  display.sendBuffer();
}

void drawQrScreen(const char* text) {
  Serial.print("[QR] Gerando QR Code para: ");
  Serial.println(text);
  esp_qrcode_config_t cfg = {
    .display_func = displayQrOnOled,
    .max_qrcode_version = 10,
    .qrcode_ecc_level = ESP_QRCODE_ECC_LOW
  };
  esp_err_t err = esp_qrcode_generate(&cfg, text);
  if (err != ESP_OK) {
    Serial.print("[QR] Erro ao gerar QR Code: ");
    Serial.println(err);
  } else {
    Serial.println("[QR] QR Code gerado com sucesso!");
  }
}

// Estado da tela: rosto orgânico, QR code ou Varredura LoRa
bool showingQrCode = false;
unsigned long qrCodeStartTime = 0;
unsigned long qrCodeDuration = 30000;

bool showingScanScreen = false;
unsigned long scanScreenStartTime = 0;
unsigned long scanScreenDuration = 15000;

// QR de boot (firmware 1.4.1, item 5): 10 s, mostrado só se a STA
// não conectou nos primeiros segundos após o boot. Se a STA
// conectar rápido, o boot pula direto para o rosto.
bool qrBootDecisionMade = false;
unsigned long bootTimeMs = 0;

void drawScanScreen() {
  display.clearBuffer();
  display.setFont(u8g2_font_6x10_tf);
  display.setCursor(4, 11);
  display.print("Varredura LoRa (433M)");

  display.drawLine(0, 14, 127, 14);

  int count = spikeLoRa.getDiscoveredCount();
  display.setFont(u8g2_font_5x7_tf);

  if (count == 0) {
    display.setCursor(4, 30);
    display.print("Enviando PING...");
    display.setCursor(4, 43);
    display.print("Escutando respostas...");
    display.setCursor(4, 56);
    display.print("Nenhum Spike perto");
  } else {
    for (int i = 0; i < count && i < 4; i++) {
      const DiscoveredNode& n = spikeLoRa.getDiscoveredNode(i);
      int y = 25 + (i * 12);
      display.setCursor(4, y);
      display.print(">");
      display.print(n.id);
      display.setCursor(68, y);
      display.print(String(n.rssi, 0) + "dBm");
    }
  }

  display.sendBuffer();
}

void showScanScreen(unsigned long durationMs) {
  showingQrCode = false;
  showingScanScreen = true;
  scanScreenStartTime = millis();
  scanScreenDuration = durationMs;
  spikeLoRa.startDiscovery();
  drawScanScreen();
}

void hideScanScreen() {
  showingScanScreen = false;
  drawFace();
}

void showQrCode(unsigned long durationMs) {
  showingScanScreen = false;
  showingQrCode = true;
  qrCodeStartTime = millis();
  qrCodeDuration = durationMs;
  String qrWifiPayload = "WIFI:T:WPA;S:" + String(SPIKE_AP_SSID) + ";P:" + String(SPIKE_AP_PASSWORD) + ";;";
  drawQrScreen(qrWifiPayload.c_str());
}

void hideQrCode() {
  showingQrCode = false;
  drawFace();
}

// Callback quando pacote LoRa é recebido
void onLoRaPacket(const SpikeLoRaPacket& pkt) {
  // Item 6: sinal do último pacote recebido, para o /status.
  last_lora_rssi = pkt.rssi;
  last_lora_snr = pkt.snr;
  has_last_lora = true;

  Serial.print("🔔 [LoRa Evento] De ");
  Serial.print(pkt.src);
  Serial.print(": ");
  Serial.println(pkt.payload);

  if (pkt.type == MSG_CHAT) {
    setMood(MOOD_CURIOUS, 4000);
    playSound(600, 1200, 180);
    drawFace();
  } else if (pkt.type == MSG_CMD) {
    String cmd = pkt.payload;
    cmd.trim();
    cmd.toLowerCase();
    // Formato preferido: "face.set:<id>" com ID exato.
    // Compatibilidade: IDs exatos antigos sem prefixo
    // (happy/curious/angry/sleepy/asleep/scared/default).
    // Texto que apenas contém a palavra (ex.: "não estou happy")
    // é ignorado — antes, substring trocava o humor por engano.
    String faceId = "";
    if (cmd.startsWith("face.set:")) {
      faceId = cmd.substring(9);
      faceId.trim();
    } else if (cmd == "happy" || cmd == "curious" || cmd == "angry" ||
               cmd == "sleepy" || cmd == "asleep" || cmd == "scared" ||
               cmd == "default") {
      faceId = cmd;
    }
    FaceMood mood;
    unsigned long durationMs = 0;
    if (faceId.length() > 0 && moodFromId(faceId, mood, durationMs)) {
      setMood(mood, durationMs);
      playSound(800, 1500, 150);
      drawFace();
    } else {
      Serial.print("[LoRa CMD] Ignorado (sem ID exato): ");
      Serial.println(pkt.payload);
    }
  }
}

// ==========================================
// SETUP
// ==========================================
void setup() {
  Serial.begin(115200);
  delay(1000);
  bootTimeMs = millis();  // Referência para a decisão do QR (item 5).
  // Motivo do último reset (item 3): registrado antes de qualquer
  // outra inicialização, para o diagnóstico do item 2 mostrar
  // last_reset_reason no status.
  lastResetReasonStr = resetReasonToString(esp_reset_reason());
  Serial.print("[Reset] Motivo do ultimo reset: ");
  Serial.println(lastResetReasonStr);
  Serial.println("\n\n===============================");
  Serial.println(">>> Spike ESP32 + LoRa SX1278 <<<");
  Serial.println("===============================");

  Serial.println("[Display] Inicializando I2C e SH1106...");
  Wire.begin(SDA_PIN, SCL_PIN);
  Wire.setClock(400000);
  // Scanner I2C (item 2): identifica o OLED antes de display.begin().
  // display.begin() (U8g2) não devolve erro, então o diagnóstico é
  // a resposta do OLED no barramento (esperado 0x3C ou 0x3D).
  int oledAddr = scanI2CForDisplay();
  if (oledAddr == 0x3C || oledAddr == 0x3D) {
    display_ok = true;
    char addrBuf[8];
    snprintf(addrBuf, sizeof(addrBuf), "0x%02x", oledAddr);
    display_i2c_addr = String(addrBuf);
  }
  display.begin();
  display.setContrast(255);
  if (display_ok) {
    Serial.print("[Display] OK em ");
    Serial.println(display_i2c_addr);
  } else {
    Serial.println("[Display] FALHA: nenhum OLED respondeu em 0x3C/0x3D.");
  }

  setMood(MOOD_DEFAULT);
  drawFace();

  Serial.println("[LoRa] Inicializando modulo SX1278...");
  spikeLoRa.onPacketReceived(onLoRaPacket);
  lora_ok = spikeLoRa.begin();
  if (lora_ok) {
    Serial.println("[LoRa] Ativo e escutando!");
  } else {
    Serial.println("[LoRa] AVISO: Nao foi possivel inicializar o SX1278. Continuando...");
  }

  // Configuração Wi-Fi Dual (AP + STA)
  Serial.println("[WiFi] Ativando modo AP (Spike-Robot) + Estacao...");
  WiFi.mode(WIFI_AP_STA);
  WiFi.softAP(SPIKE_AP_SSID, SPIKE_AP_PASSWORD);
  Serial.print("[WiFi AP] Rede criada: ");
  Serial.print(SPIKE_AP_SSID);
  Serial.print(" | IP: ");
  Serial.println(WiFi.softAPIP());

  // Exibe o QR Code no boot só se a STA não conectar nos
  // primeiros segundos (item 5): a decisão acontece no loop(),
  // 3 s após o boot. Se a STA conectar rápido, pula direto
  // para o rosto — o painel já está acessível por spike.local.
  // QR de boot: 10 s (antes: 25 s). Dispensável a qualquer
  // momento por POST /api/v1/qr/hide.

  Serial.print("[WiFi] Conectando a rede local: ");
  Serial.println(WIFI_SSID);
  WiFi.setHostname(HOSTNAME);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  // Conexão em segundo plano (item 1): sem laço bloqueante — o
  // setup não espera a STA. O loop() (maintainWifi) tenta
  // reconectar e sobe o mDNS quando a STA conectar.
  lastWifiRetryMs = millis();
  wifiWasConnected = false;

  server.on("/", HTTP_GET, handleRoot);
  server.on("/api/v1/status", HTTP_GET, handleStatus);
  server.on("/api/v1/status", HTTP_OPTIONS, handleOptions);
  server.on("/api/v1/commands", HTTP_POST, handleCommands);
  server.on("/api/v1/commands", HTTP_OPTIONS, handleOptions);
  server.on("/api/v1/lora/messages", HTTP_GET, handleLoRaMessages);
  server.on("/api/v1/lora/messages", HTTP_OPTIONS, handleOptions);
  server.on("/api/v1/lora/scan", HTTP_POST, handleLoRaScan);
  server.on("/api/v1/lora/scan", HTTP_OPTIONS, handleOptions);
  server.on("/api/v1/lora/discovered", HTTP_GET, handleLoRaDiscovered);
  server.on("/api/v1/lora/discovered", HTTP_OPTIONS, handleOptions);
  server.on("/api/v1/lora/send", HTTP_POST, handleLoRaSend);
  server.on("/api/v1/lora/send", HTTP_OPTIONS, handleOptions);
  server.on("/api/v1/lora/ping", HTTP_POST, handleLoRaPing);
  server.on("/api/v1/lora/ping", HTTP_OPTIONS, handleOptions);
  server.on("/api/v1/qr/hide", HTTP_POST, handleQrHide);
  server.on("/api/v1/qr/hide", HTTP_OPTIONS, handleOptions);
  server.begin();
  Serial.println("[HTTP] Servidor Web escutando na porta 80");

  Serial.println("[Audio] Inicializando Bluetooth A2DP Source...");
  a2dp_source.set_on_connection_state_changed(onBtConnectionStateChanged);
  a2dp_source.set_ssid_callback(btSsidFilter);
  std::vector<const char*> targetDevices = {"rs73", "RS73", "RS-73", "rs-73", "RS 73", "rs 73", "TWS-RS73"};
  a2dp_source.start(targetDevices, get_sound_data);
  Serial.println("[Audio] A2DP iniciado buscando fone RS73");

  lastBlinkTime = millis();
  // Semente do aleatório (item 4c): piscada e olhar usam random().
  randomSeed((unsigned long)(ESP.getEfuseMac() & 0xFFFFFFFF) ^ micros());
  nextBlinkAt = millis() + 3000;
  nextWanderAt = millis() + 4000;
  // Watchdog (item 3): 5 s, com panic (reinicia em travamento real).
  // O loop normal leva ~15 ms, então 5 s é folga grande. O WDT é
  // iniciado aqui, no fim do setup(), para a inicialização (que
  // pode demorar) não dispará-lo; o reset acontece no loop().
  // Sem código de travamento-forçado no firmware final.
  // API nova (IDF 5.x / core 3.x): esp_task_wdt_init() recebe um
  // esp_task_wdt_config_t* (antigo: (timeout_ms, panic)). 5 s em ms.
  const esp_task_wdt_config_t wdt_cfg = {
    .timeout_ms = 5000,
    .trigger_panic = true,
  };
  esp_task_wdt_init(&wdt_cfg);
  esp_task_wdt_add(NULL);
  Serial.println("[WDT] Watchdog da task do loop: 5 s, panic=true.");
  // Linha única de diagnóstico de boot (item 2).
  Serial.print("[BOOT] display=");
  Serial.print(display_ok ? "OK" : "FALHA");
  Serial.print(" addr=");
  Serial.print(display_i2c_addr.length() > 0 ? display_i2c_addr : "n/a");
  Serial.print(" lora=");
  Serial.print(lora_ok ? "OK" : "FALHA");
  Serial.print(" wifi=");
  Serial.print(WiFi.status() == WL_CONNECTED ? "OK" : "NO");
  Serial.print(" rssi=");
  Serial.print(WiFi.status() == WL_CONNECTED ? String(WiFi.RSSI()) : "n/a");
  Serial.print(" heap=");
  Serial.println(ESP.getFreeHeap());
  Serial.println(">>> Spike pronto e operacional! <<<\n");
}

// ==========================================
// LOOP PRINCIPAL
// ==========================================
void loop() {
  esp_task_wdt_reset();  // Item 3: alimenta o watchdog a cada volta
  server.handleClient();
  spikeLoRa.loop(); // Processamento não bloqueante de eventos LoRa
  maintainWifi();   // Item 1: reconexão STA em segundo plano

  unsigned long now = millis();

  // Decisão do QR de boot (item 5): 3 s após o boot, se a STA
  // ainda não conectou, mostra o QR do AP por 10 s. Se já
  // conectou, o QR nem aparece e o rosto já está na tela.
  if (!qrBootDecisionMade && now - bootTimeMs >= 3000) {
    qrBootDecisionMade = true;
    if (WiFi.status() != WL_CONNECTED && !showingQrCode) {
      Serial.println("[QR] STA nao conectou em 3 s: QR do AP por 10 s.");
      showQrCode(10000);
    }
  }

  // Se estiver exibindo o QR Code, não desenha os olhos até expirar o tempo
  if (showingQrCode) {
    if (now - qrCodeStartTime > qrCodeDuration) {
      hideQrCode();
    }
    delay(15);
    return;
  }

  // Se estiver exibindo a tela de varredura LoRa
  if (showingScanScreen) {
    if (now - scanScreenStartTime > scanScreenDuration) {
      hideScanScreen();
    } else {
      // Atualiza lista na tela periodicamente durante a varredura
      static unsigned long lastScanRefresh = 0;
      if (now - lastScanRefresh > 800) {
        lastScanRefresh = now;
        drawScanScreen();
      }
    }
    delay(15);
    return;
  }

  // Controle de piscada orgânica (item 4c): intervalo aleatório
  // de 2,5–5 s em vez de 3,5 s fixo.
  if (!isBlinking && now >= nextBlinkAt) {
    isBlinking = true;
    lastBlinkTime = now;
    drawFace();
  } else if (isBlinking && (now - lastBlinkTime > blinkDuration)) {
    isBlinking = false;
    lastBlinkTime = now;
    nextBlinkAt = now + random(2500, 5001);
    drawFace();
  }

  // Olhar que vagueia quando ocioso (item 4c): a cada ~4 s, o
  // olhar muda para ±6 px — só com o humor default e sem olhar
  // fixo pedido pela API (params). Tudo com millis(), sem delay().
  if (currentMood == MOOD_DEFAULT && faceParamGazeX == 0 &&
      faceParamGazeY == 0 && now >= nextWanderAt) {
    nextWanderAt = now + 4000;
    gazeX = random(-6, 7);
    gazeY = random(-6, 7);
    drawFace();
  }

  // Retorno automático após expirar emoção
  if (moodDuration > 0 && (now - moodStartTime > moodDuration)) {
    moodDuration = 0;
    currentMood = MOOD_DEFAULT;
    drawFace();
  }

  delay(15);
}
