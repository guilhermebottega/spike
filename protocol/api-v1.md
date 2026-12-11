# API local do Spike — v1 (firmware 1.4.1)

A API **está** no firmware (`firmware-esp32/firmware-esp32.ino`,
versão `1.4.1`). Este documento descreve o comportamento real —
a versão anterior dizia que a API ainda não existia e usava
valores de exemplo (firmware `0.1.0`, driver `ssd1306`).

> Firmware 1.4.1 (10/12/2026) — versão completa:
> item 2: diagnóstico de boot (scanner I2C, `display_ok`/`lora_ok`)
> e campos novos no `/status`;
> item 1: Wi-Fi STA com reconexão automática em segundo plano
> (30 s, backoff para 60 s após 3 falhas; mDNS reiniciado ao
> reconectar; AP sempre ligado);
> item 3: watchdog de 5 s na task do loop (`esp_task_wdt_init(5,
> true)`, reset a cada volta) e `last_reset_reason` no `/status`;
> item 5: QR de boot de 10 s, só se a STA não conectar nos
> primeiros 3 s, e `POST /api/v1/qr/hide` para dispensá-lo;
> item 6: `last_lora_rssi`/`last_lora_snr` preenchidos a cada
> pacote, comando LoRa por ID exato (`face.set:<id>`) e
> `POST /api/v1/lora/ping`;
> item 4: `face.set` com `params` (`scale`, `gazeX`, `gazeY`),
> 8 humores novos do catálogo do painel e rosto vivo (piscada
> aleatória 2,5–5 s, olhar que vagueia ±6 px quando ocioso).
> Não testado em hardware real — compilar no Arduino IDE e testar
> no ESP32 antes de merge para main.
> Não testado em hardware real — compilar no Arduino IDE e testar
> no ESP32 antes de merge para main.

## Identificação do dispositivo

GET /api/v1/status

Resposta de sucesso (exemplo real):

```json
{
  "device": "spike",
  "device_id": "SPIKE_A",
  "device_name": "Spike Primário",
  "api_version": 1,
  "firmware": "1.4.1",
  "model": "esp32-wroom-32d",
  "display": {"driver": "sh1106", "width": 128, "height": 64},
  "display_ok": true,
  "display_i2c_addr": "0x3c",
  "lora_ok": true,
  "wifi_rssi": -58,
  "wifi_ssid": "MinhaRede",
  "uptime_s": 123,
  "free_heap": 123456,
  "last_lora_rssi": -65.0,
  "last_lora_snr": 8.5,
  "last_reset_reason": "POWERON",
  "bluetooth": {"connected": false},
  "lora": {"ready": true, "frequency_mhz": 433.0, "messages_count": 3},
  "face_id": "happy"
}
```

Novos campos da 1.4.1 (todos compatíveis — só adicionam):

- `display_ok`: `true` quando o OLED respondeu no I2C no boot.
  No `setup()`, antes de `display.begin()`, o firmware varre o
  barramento I2C de `0x08` a `0x77` (só leitura, ~120 ms) e anota
  quem respondeu; esperado `0x3C` ou `0x3D`. `display.begin()`
  (U8g2) não devolve erro, então o diagnóstico é a resposta no
  barramento.
- `display_i2c_addr`: endereço encontrado (ex.: `"0x3c"`) ou
  `null` quando nenhum OLED respondeu.
- `lora_ok`: `true` quando `spikeLoRa.begin()` teve sucesso.
- `wifi_rssi`: RSSI em dBm da rede STA, ou `null` quando a STA
  está desconectada (o AP continua funcionando).
- `wifi_ssid`: SSID da rede STA conectada, ou `null` quando
  desconectado.
- `uptime_s`: segundos desde o boot (`millis() / 1000`).
- `free_heap`: bytes livres de heap (`ESP.getFreeHeap()`).
- `last_lora_rssi` / `last_lora_snr`: RSSI/SNR do último pacote
  LoRa recebido, preenchidos a cada pacote (item 6), ou `null`
  até o primeiro pacote.
- `last_reset_reason`: motivo do último reset, capturado no boot
  via `esp_reset_reason()` — ex.: `POWERON`, `SW`, `PANIC`,
  `TASK_WDT` (reinício pelo watchdog), `BROWNOUT`, `DEEPSLEEP`.
  Logado no Serial como `[Reset] Motivo do ultimo reset: ...`.

Log de boot no Serial, uma linha por boot:

```
[BOOT] display=OK addr=0x3c lora=OK wifi=OK rssi=-58 heap=123456
```

Com Wi-Fi fora do ar: `wifi=NO rssi=n/a`; sem OLED:
`display=FALHA addr=n/a`.

O painel só considera compatível se a resposta HTTP for válida e os
campos `device=spike` e `api_version=1` estiverem corretos.

`face_id` é o humor atual: `default`, `happy`, `curious`, `angry`,
`sleepy`, `asleep`, `scared`, `focused`, `party`, `gamer`,
`silent`, `yawn`, `star_eyes`, `heart_eyes` ou
`exaggerated_scare` — 15 humores no firmware 1.4.1 (item 4). O
catálogo do painel (`data/faces.js`) tem 76 IDs; os outros 61
ainda não são enviados ao firmware.

## Ações permitidas

POST /api/v1/commands

Corpo aceito (formato documentado):

```json
{"action": "face.set", "id": "happy"}
```

Compatibilidade: também são aceitos `{"action": "happy", "id": "happy"}`
(como enviam o painel embarcado e o agente) e texto simples `happy`.
IDs especiais: `qrcode` (mostra o QR do AP por 45 s) e `scan`
(varredura LoRa por 20 s).

Parâmetros do rosto (1.4.1, item 4a) — opcionais, sem quebrar o
formato antigo:

```json
{"action": "face.set", "id": "happy", "params": {"scale": 1.0, "gazeX": 0, "gazeY": 0}}
```

- `scale`: tamanho dos olhos/boca, de `0.5` a `1.5` (padrão `1.0`).
- `gazeX` / `gazeY`: deslocamento do olhar em pixels, de `-10` a
  `+10` (padrão `0`). O olhar pedido pela API soma ao vagueio
  ocioso; com `gazeX`/`gazeY` diferentes de zero, o vagueio pausa.
- Sem `params`, o rosto se comporta exatamente como antes
  (escala `1.0`, olhar `0,0`).
- Fora dos limites: `400` com erro explicando os limites.

Humores novos (1.4.1, item 4b): `focused` (concentrado),
`party` (festa), `gamer` (modo gamer), `silent` (silencioso),
`yawn` (bocejo), `star_eyes` (olhos de estrela), `heart_eyes`
(olhos de coração) e `exaggerated_scare` (susto exagerado).
Todos usam só os traços que o firmware já desenha (olhos, boca,
sobrancelha) e existem no catálogo do painel (`data/faces.js`),
então o painel já os oferece — nenhum `dashboard/app.js` mudou.
Durações: `focused` 8 s, `party` 6 s, `gamer` 8 s, `silent` 10 s,
`yawn` 5 s, `star_eyes` 6 s, `heart_eyes` 6 s,
`exaggerated_scare` 4 s; depois, volta sozinho para `default`.
Também funcionam por LoRa (`face.set:<id>`, item 6).

Rosto vivo (1.4.1, item 4c): a piscada acontece em intervalo
aleatório de 2,5–5 s (antes: 3,5 s fixo) e, com o humor
`default` e sem olhar fixo da API, o olhar vagueia devagar
(muda `gazeX`/`gazeY` a cada ~4 s, dentro de ±6 px). Tudo com
`millis()`, sem `delay()`; sem `String` dentro do desenho.

Resposta de sucesso:

```json
{"ok": true, "state": {"face_id": "happy"}}
```

Erros: `400` ID desconhecido ou campo `id`/`action` ausente, ou
`params` fora do limite. IDs válidos: `default`, `happy`,
`curious`, `angry`, `sleepy`, `asleep`, `scared`, `focused`,
`party`, `gamer`, `silent`, `yawn`, `star_eyes`, `heart_eyes`,
`exaggerated_scare`, `qrcode`, `scan`.

Antes da 1.4.0, o firmware procurava a palavra em qualquer parte
do corpo (`indexOf("happy")`), então qualquer texto contendo
"happy" mudava a expressão e um ID desconhecido caía
silenciosamente para `default`. Agora o ID é extraído do campo
JSON (com suporte a aspas escapadas) e validado contra a lista.

Nunca aceitar PWM bruto, ângulo não validado, nome arbitrário de
arquivo, shell ou credenciais no corpo. Ações futuras com
enumeração fechada: `animation.play`, `mode.set`, `servo.pose`,
`audio.volume` — só depois de validação e calibração.

## QR Code do AP

- No boot, o QR do AP `Spike-Robot` aparece por **10 s** (antes:
  25 s) e **só se a rede STA não conectar nos primeiros 3 s**
  após o boot. Se a STA conectar rápido, o boot pula direto para
  o rosto — o painel já está acessível por `spike.local`.
- `POST /api/v1/qr/hide` (sem corpo) dispensa o QR na hora e
  volta ao rosto. Resposta: `{"ok": true}`. O comando
  `{"action": "face.set", "id": "qrcode"}` continua mostrando o
  QR por 45 s. `showQrCode()` / `hideQrCode()` não mudaram, só
  quando são chamados.

## Comunicação LoRa (SX1278 433 MHz)

Formato no ar: `SRC|DEST|TYPE|MSG_ID|PAYLOAD`
(ex.: `SPIKE_A|SPIKE_B|CHAT|1042|Ola Spike B, tudo bem?`).
Por isso, `dest` e `text` **não podem conter `|`** — a API
rejeita com `400` e o firmware também sanitiza internamente.

Limites: `dest` até 16 caracteres, `text` até 120 caracteres.
Deduplicação de mensagens recebidas é por `(remetente, msg_id)`,
não só por `msg_id` — todo Spike começa o contador em 100.

### 1. Obter histórico de mensagens LoRa

GET `/api/v1/lora/messages`

Resposta:

```json
[
  {
    "src": "SPIKE_B",
    "dest": "SPIKE_A",
    "type": "CHAT",
    "msg_id": 1042,
    "payload": "Ola Spike A, tudo bem?",
    "rssi": -65.0,
    "snr": 8.5,
    "outgoing": false,
    "timestamp": 45210
  }
]
```

O JSON escapa `payload`, `src` e `dest` — um texto com `"` ou
quebra de linha não quebra mais a resposta.

### 2. Transmitir mensagem LoRa

POST `/api/v1/lora/send`

Corpo JSON:

```json
{
  "dest": "SPIKE_B",
  "text": "Ola Spike B, aqui é o Spike A!",
  "type": "CHAT"
}
```

Campos suportados em `type`: `"CHAT"`, `"CMD"`, `"PING"`.
`text` também aceita a chave `message`. Resposta: `{"ok": true}`.
Erros: `400` texto vazio / longo demais / com `|` / tipo inválido;
`503` LoRa indisponível ou ocupado transmitindo.

Comando por LoRa (item 6): um pacote `CMD` com payload
`face.set:<id>` (ex.: `face.set:happy`) troca o humor do robô
que recebe; o ID é exato — texto que apenas contém a palavra
(ex.: `não estou happy`) é ignorado. Por compatibilidade, os
IDs exatos antigos sem prefixo (`happy`, `curious`, `angry`,
`sleepy`, `asleep`, `scared`, `default`) continuam funcionando;
o formato com prefixo é o preferido e é o único que aceita os
humores novos da 1.4.1 (item 4).

### 3. Ping LoRa

POST `/api/v1/lora/ping` (sem corpo) — envia PING para
`BROADCAST` para testar o rádio sem mandar chat. Resposta:
`{"ok": true}`; `503` se o LoRa estiver indisponível ou ocupado.
O outro Spike responde PONG automaticamente; o RSSI/SNR do
pacote recebido aparece no `/status` (`last_lora_rssi` /
`last_lora_snr`).

### 4. Varredura e dispositivos descobertos

POST `/api/v1/lora/scan` — inicia varredura (PING broadcast) e
mostra a tela de varredura no OLED por 20 s. Resposta: lista de
dispositivos descobertos (mesmo formato de GET abaixo).

GET `/api/v1/lora/discovered` — lista `[{"id", "rssi", "snr",
"last_seen"}]`.

## Watchdog

- Watchdog da task do loop (1.4.1, item 3): `esp_task_wdt_init(5,
  true)` no fim do `setup()` e `esp_task_wdt_add(NULL)` para a
  task do loop; `esp_task_wdt_reset()` no início de cada volta do
  `loop()`. Timeout de 5 s: o loop normal leva ~15 ms, então só
  dispara em travamento real, reiniciando o robô. O motivo do
  reset é registrado via `esp_reset_reason()` e aparece no
  `/status` como `last_reset_reason` (`TASK_WDT` quando foi o
  watchdog). Não há código de travamento-forçado no firmware
  final — o teste de travamento é só em bancada, fora do commit.
  Rollback: reverter este commit desliga o watchdog.

## Rede e segurança

- Wi-Fi STA com reconexão automática (1.4.1, item 1): o `setup()`
  não bloqueia esperando a rede local — `WiFi.begin()` é chamado
  e a conexão acontece em segundo plano. No `loop()`, a cada 30 s
  (`millis()`, sem `delay()`), se a STA estiver desconectada e
  houver SSID configurado, o firmware tenta `WiFi.reconnect()`;
  após 3 falhas seguidas o intervalo passa para 60 s e volta a
  30 s ao conectar. Ao (re)conectar, o mDNS (`spike.local`) é
  reiniciado e o IP novo é logado no Serial. O AP `Spike-Robot`
  continua sempre ligado e o `loop()` nunca chama
  `WiFi.disconnect()`.
- Primeira instalação na LAN privada; não encaminhar portas do roteador para internet.
- CORS está aberto (`*`) porque o painel pode rodar em outra origem
  (ex.: `localhost:8765` falando com `spike.local`). Só use na LAN.
- A senha do AP está em `firmware-esp32/secrets.h`
  (`SPIKE_AP_PASSWORD`, ver `secrets.example.h`) e **não** é mais
  impressa em texto na tela OLED — ela só vai dentro do QR Code.
  Sem `secrets.h`, o firmware compila com a senha padrão de
  bancada e emite um aviso; troque antes de usar fora da sua rede.
- Pareamento por ação física ou token do setup antes de habilitar movimento/áudio. Não colocar chave de IA nesta API.
- mDNS `spike.local` é conveniência; painel aceita IP quando o roteador não resolver o nome.
- GET de estado pode ficar aberto apenas na LAN durante bancada; acesso externo requer autenticação e análise separada.

## Catálogo

A fonte única do painel fica em `data/faces.js`. Ao começar firmware, validar IDs únicos e gerar uma tabela C++ compacta da mesma fonte. Renderer desenha formas por enums. Definições custom só serão carregadas depois de schema versionado, limites numéricos e compatibilidade com a tela.
