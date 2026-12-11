#pragma once
#include <Arduino.h>
#include <SPI.h>
#include <RadioLib.h>
#include "SpikeConfig.h"

// ==========================================
// ESTRUTURA DO PROTOCOLO SPIKELORA
// ==========================================
// Formato de transmissão estruturado compacto:
// [SRC]|[DEST]|[TYPE]|[MSG_ID]|[PAYLOAD]
// Exemplo: "SPIKE_A|SPIKE_B|CHAT|1042|Ola Spike B, tudo bem?"
// Exemplo de comando: "SPIKE_A|SPIKE_B|CMD|1043|face.set:happy"
// Exemplo de ACK: "SPIKE_B|SPIKE_A|ACK|1042|OK"

enum LoRaMessageType {
  MSG_CHAT,
  MSG_CMD,
  MSG_ACK,
  MSG_PING,
  MSG_UNKNOWN
};

struct SpikeLoRaPacket {
  String src;
  String dest;
  LoRaMessageType type;
  uint32_t msgId;
  String payload;
  float rssi;
  float snr;
  unsigned long timestamp;
  bool isOutgoing;
};

// Dispositivo descoberto na rede LoRa
struct DiscoveredNode {
  String id;
  float rssi;
  float snr;
  unsigned long lastSeen;
};

#define MAX_DISCOVERED_NODES 10
#define LORA_HISTORY_SIZE 15
#define DUP_CACHE_SIZE 20

class SpikeLoRaManager {
public:
  SpikeLoRaManager();

  bool begin();
  void loop(); // Chamado continuamente no loop() do ESP32 (sem bloqueio)

  // Envio não bloqueante
  bool sendMessage(const String& dest, const String& text, LoRaMessageType type = MSG_CHAT);
  bool sendCommand(const String& dest, const String& cmd);
  bool sendPing(const String& dest = "BROADCAST");

  // Varredura e descoberta de dispositivos
  void startDiscovery();
  bool isScanning() const { return _isScanning; }
  int getDiscoveredCount() const { return _discoveredCount; }
  const DiscoveredNode& getDiscoveredNode(int index) const;
  String getDiscoveredJson() const;

  // Status e histórico
  bool isReady() const { return _initialized; }
  bool isTransmitting() const { return _transmitting; }
  int getHistoryCount() const { return _historyCount; }
  const SpikeLoRaPacket& getHistoryItem(int index) const;
  String getHistoryJson() const;

  // Notificação para display e callbacks
  bool hasNewDisplayMessage();
  String getLastDisplayMessage();
  String getLastSender();
  void clearDisplayMessage();

  // Callbacks
  typedef void (*PacketCallback)(const SpikeLoRaPacket& packet);
  void onPacketReceived(PacketCallback cb) { _onPacketReceived = cb; }

  // Função interna para interrupção de rádio (DIO0)
  void handleDio0Interrupt();

private:
  SX1278* _radio;
  bool _initialized;
  volatile bool _dio0Triggered;
  volatile bool _transmitting;
  uint32_t _nextMsgId;

  // Histórico circular de mensagens
  SpikeLoRaPacket _history[LORA_HISTORY_SIZE];
  int _historyCount;

  // Dispositivos descobertos por varredura/PING
  DiscoveredNode _nodes[MAX_DISCOVERED_NODES];
  int _discoveredCount;
  bool _isScanning;
  unsigned long _scanStartTime;

  // Filtro de mensagens duplicadas (deduplicação)
  uint32_t _seenMsgIds[DUP_CACHE_SIZE];
  int _seenMsgIdx;

  // Banner temporário para o display
  String _displayMessage;
  String _displaySender;
  unsigned long _displayMessageTime;
  bool _newDisplayMessage;

  PacketCallback _onPacketReceived;

  void parseRawPacket(const String& raw, float rssi, float snr);
  void addHistory(const SpikeLoRaPacket& pkt);
  bool isDuplicate(const String& src, uint32_t msgId);
  void markAsSeen(const String& src, uint32_t msgId);
  String typeToString(LoRaMessageType t) const;
  LoRaMessageType stringToType(const String& s) const;
};

extern SpikeLoRaManager spikeLoRa;
