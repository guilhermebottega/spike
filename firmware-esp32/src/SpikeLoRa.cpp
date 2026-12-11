#include "SpikeLoRa.h"

SpikeLoRaManager spikeLoRa;

// Flag e ponteiro de interrupção estático
static volatile bool dio0Flag = false;

#if defined(ESP32)
IRAM_ATTR
#endif
static void setDio0Flag() {
  dio0Flag = true;
}

SpikeLoRaManager::SpikeLoRaManager()
  : _radio(nullptr),
    _initialized(false),
    _dio0Triggered(false),
    _transmitting(false),
    _nextMsgId(100),
    _historyCount(0),
    _discoveredCount(0),
    _isScanning(false),
    _scanStartTime(0),
    _seenMsgIdx(0),
    _displayMessage(""),
    _displaySender(""),
    _displayMessageTime(0),
    _newDisplayMessage(false),
    _onPacketReceived(nullptr) {
  for (int i = 0; i < DUP_CACHE_SIZE; i++) {
    _seenMsgIds[i] = 0;
  }
}

bool SpikeLoRaManager::begin() {
  Serial.println("[LoRa] Inicializando SPI nos pinos definidos em SpikeConfig.h...");
  SPI.begin(SPIKE_LORA_SCK, SPIKE_LORA_MISO, SPIKE_LORA_MOSI, SPIKE_LORA_NSS);

  // Instancia módulo RadioLib SX1278
  // Module(cs, irq, rst, gpio) -> SPIKE_LORA_NSS, SPIKE_LORA_DIO0, SPIKE_LORA_RST
  _radio = new SX1278(new Module(SPIKE_LORA_NSS, SPIKE_LORA_DIO0, SPIKE_LORA_RST, RADIOLIB_NC, SPI));

  Serial.print("[LoRa] Conectando ao SX1278 na frequencia ");
  Serial.print(SPIKE_LORA_FREQ);
  Serial.println(" MHz...");

  ConfigLoRa_t cfg;
  cfg.frequency = (uint32_t)(SPIKE_LORA_FREQ * 1000000UL);
  cfg.bandwidth = (uint32_t)(SPIKE_LORA_BW * 1000UL);
  cfg.spreadingFactor = SPIKE_LORA_SF;
  cfg.codingRate = SPIKE_LORA_CR;
  cfg.syncWord = SPIKE_LORA_SYNC_WORD;
  cfg.power = SPIKE_LORA_POWER;
  cfg.preambleLength = SPIKE_LORA_PREAMBLE;

  int state = _radio->begin(cfg);

  if (state != RADIOLIB_ERR_NONE) {
    Serial.print("[LoRa] FALHA na inicializacao. Codigo de erro RadioLib: ");
    Serial.println(state);
    _initialized = false;
    return false;
  }

  // Configura rotina de interrupção não bloqueante no DIO0
  _radio->setDio0Action(setDio0Flag, RISING);

  // Coloca o rádio em modo de escuta contínua (assíncrono)
  state = _radio->startReceive();
  if (state != RADIOLIB_ERR_NONE) {
    Serial.print("[LoRa] Erro ao iniciar escuta: ");
    Serial.println(state);
    _initialized = false;
    return false;
  }

  _initialized = true;
  _transmitting = false;
  Serial.println("[LoRa] Modulo SX1278 inicializado com SUCESSO! Modo assincrono ativo.");
  return true;
}

void SpikeLoRaManager::loop() {
  if (!_initialized) return;

  // Verifica se a interrupção de DIO0 disparou (TX completo ou RX recebido)
  if (dio0Flag) {
    dio0Flag = false;

    if (_transmitting) {
      // Finalizou uma transmissão
      _transmitting = false;
      Serial.println("[LoRa] Transmissao assincrona concluida!");
      // Volta imediatamente para modo de escuta
      _radio->startReceive();
    } else {
      // Recebeu um pacote de dados!
      String str;
      int state = _radio->readData(str);
      if (state == RADIOLIB_ERR_NONE) {
        float rssi = _radio->getRSSI();
        float snr = _radio->getSNR();
        Serial.print("[LoRa RX] Bruto: ");
        Serial.print(str);
        Serial.print(" | RSSI: ");
        Serial.print(rssi);
        Serial.print(" dBm | SNR: ");
        Serial.print(snr);
        Serial.println(" dB");

        parseRawPacket(str, rssi, snr);
      } else if (state == RADIOLIB_ERR_CRC_MISMATCH) {
        Serial.println("[LoRa RX] Erro: CRC mismatch (pacote corrompido)");
      } else {
        Serial.print("[LoRa RX] Falha na leitura: ");
        Serial.println(state);
      }

      // Reativa recepção contínua
      _radio->startReceive();
    }
  }

  // Limpa mensagem do display após 7 segundos
  if (_newDisplayMessage && (millis() - _displayMessageTime > 7000)) {
    _newDisplayMessage = false;
  }
}

// Escapa uma string para uso seguro dentro de JSON: aspas, barra,
// controles e quebras de linha. Antes, payload/src/dest iam crus
// para o JSON — um texto com " ou \n quebrava a resposta da API.
static String jsonEscape(const String& s) {
  String out;
  out.reserve(s.length() + 8);
  for (unsigned int i = 0; i < s.length(); i++) {
    char c = s[i];
    switch (c) {
      case '"': out += "\\\""; break;
      case '\\': out += "\\\\"; break;
      case '\n': out += "\\n"; break;
      case '\r': out += "\\r"; break;
      case '\t': out += "\\t"; break;
      default:
        if ((unsigned char)c < 0x20) {
          char buf[7];
          snprintf(buf, sizeof(buf), "\\u%04x", c);
          out += buf;
        } else {
          out += c;
        }
        break;
    }
  }
  return out;
}

bool SpikeLoRaManager::sendMessage(const String& dest, const String& text, LoRaMessageType type) {
  if (!_initialized) {
    Serial.println("[LoRa TX] Erro: modulo nao inicializado.");
    return false;
  }

  if (_transmitting) {
    Serial.println("[LoRa TX] Modulo ocupado transmitindo outro pacote...");
    return false;
  }

  // Defesa em profundidade: '|' é o separador do protocolo
  // (SRC|DEST|TYPE|ID|PAYLOAD). Um '|' no texto/destino quebraria o
  // parsing no receptor. A API HTTP já rejeita, mas chamadas internas
  // (PING/PONG/ACK) passam por aqui — sanitiza em vez de confiar.
  if (dest.indexOf('|') >= 0 || text.indexOf('|') >= 0) {
    Serial.println("[LoRa TX] Erro: texto/destino nao pode conter '|'.");
    return false;
  }
  if (text.length() > SPIKE_MAX_LORA_TEXT || dest.length() > SPIKE_MAX_LORA_DEST) {
    Serial.println("[LoRa TX] Erro: texto/destino acima do limite.");
    return false;
  }

  uint32_t msgId = _nextMsgId++;
  String typeStr = typeToString(type);

  // Formato: [SRC]|[DEST]|[TYPE]|[MSG_ID]|[PAYLOAD]
  String packetStr = String(SPIKE_DEVICE_ID) + "|" + dest + "|" + typeStr + "|" + String(msgId) + "|" + text;

  // Registra no histórico local
  SpikeLoRaPacket pkt;
  pkt.src = SPIKE_DEVICE_ID;
  pkt.dest = dest;
  pkt.type = type;
  pkt.msgId = msgId;
  pkt.payload = text;
  pkt.rssi = 0.0;
  pkt.snr = 0.0;
  pkt.timestamp = millis();
  pkt.isOutgoing = true;
  addHistory(pkt);

  Serial.print("[LoRa TX] Enviando: ");
  Serial.println(packetStr);

  _transmitting = true;
  int state = _radio->startTransmit(packetStr);
  if (state != RADIOLIB_ERR_NONE) {
    Serial.print("[LoRa TX] Erro ao disparar transmissao: ");
    Serial.println(state);
    _transmitting = false;
    _radio->startReceive();
    return false;
  }

  return true;
}

bool SpikeLoRaManager::sendCommand(const String& dest, const String& cmd) {
  return sendMessage(dest, cmd, MSG_CMD);
}

bool SpikeLoRaManager::sendPing(const String& dest) {
  return sendMessage(dest, "PING", MSG_PING);
}

void SpikeLoRaManager::startDiscovery() {
  Serial.println("[LoRa Varredura] Iniciando broadcast de descoberta (PING)...");
  _isScanning = true;
  _scanStartTime = millis();
  sendPing("BROADCAST");
}

const DiscoveredNode& SpikeLoRaManager::getDiscoveredNode(int index) const {
  if (index >= 0 && index < _discoveredCount) {
    return _nodes[index];
  }
  return _nodes[0];
}

String SpikeLoRaManager::getDiscoveredJson() const {
  String json = "[";
  for (int i = 0; i < _discoveredCount; i++) {
    if (i > 0) json += ",";
    json += "{\"id\":\"" + jsonEscape(_nodes[i].id) + "\",";
    json += "\"rssi\":" + String(_nodes[i].rssi, 1) + ",";
    json += "\"snr\":" + String(_nodes[i].snr, 1) + ",";
    json += "\"last_seen\":" + String(_nodes[i].lastSeen) + "}";
  }
  json += "]";
  return json;
}

void SpikeLoRaManager::parseRawPacket(const String& raw, float rssi, float snr) {
  // Esperado: SRC|DEST|TYPE|MSG_ID|PAYLOAD
  int p1 = raw.indexOf('|');
  if (p1 < 0) return;
  int p2 = raw.indexOf('|', p1 + 1);
  if (p2 < 0) return;
  int p3 = raw.indexOf('|', p2 + 1);
  if (p3 < 0) return;
  int p4 = raw.indexOf('|', p3 + 1);
  if (p4 < 0) return;

  String src = raw.substring(0, p1);
  String dest = raw.substring(p1 + 1, p2);
  String typeStr = raw.substring(p2 + 1, p3);
  uint32_t msgId = raw.substring(p3 + 1, p4).toInt();
  String payload = raw.substring(p4 + 1);

  // Filtra mensagens que não são para este dispositivo ou BROADCAST
  if (dest != SPIKE_DEVICE_ID && dest != "BROADCAST" && dest != "*") {
    // Pacote destinado a outro Spike na mesma malha
    return;
  }

  // Verifica duplicatas
  if (isDuplicate(src, msgId)) {
    Serial.println("[LoRa RX] Mensagem ignorada (duplicada).");
    return;
  }
  markAsSeen(src, msgId);

  LoRaMessageType type = stringToType(typeStr);

  SpikeLoRaPacket pkt;
  pkt.src = src;
  pkt.dest = dest;
  pkt.type = type;
  pkt.msgId = msgId;
  pkt.payload = payload;
  pkt.rssi = rssi;
  pkt.snr = snr;
  pkt.timestamp = millis();
  pkt.isOutgoing = false;
  addHistory(pkt);

  // Registra ou atualiza no catálogo de dispositivos descobertos
  bool found = false;
  for (int i = 0; i < _discoveredCount; i++) {
    if (_nodes[i].id == src) {
      _nodes[i].rssi = rssi;
      _nodes[i].snr = snr;
      _nodes[i].lastSeen = millis();
      found = true;
      break;
    }
  }
  if (!found && _discoveredCount < MAX_DISCOVERED_NODES && src != SPIKE_DEVICE_ID) {
    _nodes[_discoveredCount].id = src;
    _nodes[_discoveredCount].rssi = rssi;
    _nodes[_discoveredCount].snr = snr;
    _nodes[_discoveredCount].lastSeen = millis();
    _discoveredCount++;
    Serial.println("[LoRa Descoberta] Novo dispositivo detectado: " + src);
  }

  // Se for mensagem de chat ou comando, atualiza dados do display
  if (type == MSG_CHAT) {
    _displaySender = src;
    _displayMessage = payload;
    _displayMessageTime = millis();
    _newDisplayMessage = true;

    // Responde com ACK automaticamente se não for BROADCAST
    if (dest == SPIKE_DEVICE_ID) {
      sendMessage(src, "ACK:" + String(msgId), MSG_ACK);
    }
  } else if (type == MSG_PING) {
    // Responde ao PING com PONG
    sendMessage(src, "PONG", MSG_ACK);
  }

  // Dispara callback registrado (ex: para acionar expressões faciais ou comandos)
  if (_onPacketReceived) {
    _onPacketReceived(pkt);
  }
}

void SpikeLoRaManager::addHistory(const SpikeLoRaPacket& pkt) {
  // Move itens do histórico para manter as mais recentes no topo
  for (int i = LORA_HISTORY_SIZE - 1; i > 0; i--) {
    _history[i] = _history[i - 1];
  }
  _history[0] = pkt;
  if (_historyCount < LORA_HISTORY_SIZE) {
    _historyCount++;
  }
}

// Deduplicação por (remetente, msg_id): antes só o msg_id era
// comparado, e todo Spike começa o contador em 100 — dois Spikes
// diferentes gerariam o mesmo ID e a segunda mensagem seria
// descartada como duplicada. A chave mistura um hash FNV-1a do
// remetente com o ID.
static uint32_t dedupKey(const String& src, uint32_t msgId) {
  uint32_t h = 2166136261u;
  for (unsigned int i = 0; i < src.length(); i++) {
    h ^= (uint8_t)src[i];
    h *= 16777619u;
  }
  return h ^ msgId;
}

bool SpikeLoRaManager::isDuplicate(const String& src, uint32_t msgId) {
  if (msgId == 0) return false;
  uint32_t key = dedupKey(src, msgId);
  for (int i = 0; i < DUP_CACHE_SIZE; i++) {
    if (_seenMsgIds[i] == key) return true;
  }
  return false;
}

void SpikeLoRaManager::markAsSeen(const String& src, uint32_t msgId) {
  _seenMsgIds[_seenMsgIdx] = dedupKey(src, msgId);
  _seenMsgIdx = (_seenMsgIdx + 1) % DUP_CACHE_SIZE;
}

String SpikeLoRaManager::typeToString(LoRaMessageType t) const {
  switch (t) {
    case MSG_CHAT: return "CHAT";
    case MSG_CMD:  return "CMD";
    case MSG_ACK:  return "ACK";
    case MSG_PING: return "PING";
    default:       return "UNKNOWN";
  }
}

LoRaMessageType SpikeLoRaManager::stringToType(const String& s) const {
  if (s == "CHAT") return MSG_CHAT;
  if (s == "CMD")  return MSG_CMD;
  if (s == "ACK")  return MSG_ACK;
  if (s == "PING") return MSG_PING;
  return MSG_UNKNOWN;
}

const SpikeLoRaPacket& SpikeLoRaManager::getHistoryItem(int index) const {
  if (index >= 0 && index < _historyCount) {
    return _history[index];
  }
  return _history[0];
}

String SpikeLoRaManager::getHistoryJson() const {
  String json = "[";
  for (int i = 0; i < _historyCount; i++) {
    if (i > 0) json += ",";
    const SpikeLoRaPacket& p = _history[i];
    json += "{";
    json += "\"src\":\"" + jsonEscape(p.src) + "\",";
    json += "\"dest\":\"" + jsonEscape(p.dest) + "\",";
    json += "\"type\":\"" + typeToString(p.type) + "\",";
    json += "\"msg_id\":" + String(p.msgId) + ",";
    json += "\"payload\":\"" + jsonEscape(p.payload) + "\",";
    json += "\"rssi\":" + String(p.rssi, 1) + ",";
    json += "\"snr\":" + String(p.snr, 1) + ",";
    json += "\"outgoing\":" + String(p.isOutgoing ? "true" : "false") + ",";
    json += "\"timestamp\":" + String(p.timestamp);
    json += "}";
  }
  json += "]";
  return json;
}

bool SpikeLoRaManager::hasNewDisplayMessage() {
  return _newDisplayMessage;
}

String SpikeLoRaManager::getLastDisplayMessage() {
  return _displayMessage;
}

String SpikeLoRaManager::getLastSender() {
  return _displaySender;
}

void SpikeLoRaManager::clearDisplayMessage() {
  _newDisplayMessage = false;
}
