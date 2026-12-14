<p align="center">
  <img src="docs/spike.svg" width="100%" alt="Spike, robô de mesa com ESP32, rádio LoRa e visor OLED de 128 × 64 pixels">
</p>

<p align="center">
  <a href="#firmwares">Firmwares</a> · <a href="#pinagem">Pinagem</a> · <a href="#meshtastic">Meshtastic</a> · <a href="#spikelora">SpikeLoRa</a> · <a href="#diagnóstico">Diagnóstico</a> · <a href="#licenças">Licenças</a>
</p>

# Spike

O Spike é um robô de mesa que mostra, em uma tela de **128 × 64 pixels**, quantos nós estão online na malha LoRa e qual foi a última mensagem recebida. O rosto animado ocupa o centro da tela e continua visível em espera.

O mesmo hardware também serve de bancada para o **SpikeLoRa**, um protótipo com painel web, editor de expressões e agente de IA no computador.

## Firmwares

**Escolha um firmware por vez.** Gravar um substitui o outro. Compartilhar o rádio SX1278 e a faixa de 433 MHz não torna os dois protocolos compatíveis.

- **[Meshtastic 2.8.3](meshtastic/version.properties)** · `spike-lora`<br>
  Troque mensagens com outros nós da malha pelo aplicativo ou pela CLI Meshtastic.
- **[SpikeLoRa](firmware-esp32/)** · `spike-esp32`<br>
  Controle as expressões por Wi-Fi e conecte o agente pelo painel e pela API HTTP `/api/v1`.

> A malha Meshtastic não depende do painel, do Gemini nem de uma conexão com a internet. O painel e o agente deste repositório usam a API do **SpikeLoRa**, não a API do Meshtastic.

## Pinagem

**ESP32-WROOM-32D** · **SX1278** via SPI · **SH1106** via I²C

| Componente | Sinal | GPIO |
| :--- | :--- | ---: |
| SX1278 | SCK | 18 |
| SX1278 | MISO | 19 |
| SX1278 | MOSI | 23 |
| SX1278 | NSS / CS | 5 |
| SX1278 | RESET | 14 |
| SX1278 | DIO0 / IRQ | 26 |
| SH1106 | SDA | 21 |
| SH1106 | SCL | 22 |
| BOOT | Botão ativo em nível baixo | 0 |

Antes de alimentar a placa, confira a [montagem e alimentação](hardware/PINOUT.md) e a [lista de peças](hardware/BOM.csv). Use antena adequada ao módulo antes de transmitir. Verifique as regras locais de frequência, potência e ocupação do canal. A região do Meshtastic deve corresponder ao local de operação.

## Meshtastic

Na tela inicial, `2/5` significa **2 nós online de 5 conhecidos**. A faixa superior também mostra a região. Abaixo do rosto aparece uma linha com o remetente, quando conhecido, e a mensagem mais recente. O texto é encurtado para caber no visor. Sem histórico, aparece `Sem mensagens`.

| Parte da variante | Onde conferir |
| :--- | :--- |
| Placa, rádio e GPIOs | [variant.h](meshtastic/variants/esp32/spike-lora/variant.h) e [ambiente PlatformIO](meshtastic/variants/esp32/spike-lora/platformio.ini) |
| Expressões e desenho | [SpikeFaceModule.cpp](meshtastic/src/modules/SpikeFaceModule.cpp) |
| Composição da tela inicial | [UIRenderer.cpp](meshtastic/src/graphics/draw/UIRenderer.cpp), bloco `SPIKE_LORA` |

### Compilar e verificar

Com [PlatformIO Core](https://docs.platformio.org/en/latest/core/installation/) e a [CLI Meshtastic](https://meshtastic.org/docs/software/python/cli/) instalados, execute na raiz do repositório:

```sh
pio run -d meshtastic -e spike-lora
pio device list
```

Confirme a placa, salve a configuração atual e substitua a porta do exemplo pela porta USB identificada. Feche outros monitores seriais antes da gravação.

```sh
PORT=/dev/ttyACM0
pio run -d meshtastic -e spike-lora -t upload --upload-port "$PORT"
meshtastic --port "$PORT" --nodes
```

Os arquivos `.bin` da raiz pertencem à variante Meshtastic. As imagens de aplicação, fábrica e LittleFS têm finalidades diferentes. Não use uma como substituta da outra. Para conferir o código mais recente, prefira compilar a partir da revisão desejada.

## SpikeLoRa

As instruções desta seção destinam-se a quem tem autorização para usar os [componentes independentes do Spike](LICENSE). O protótipo usa um protocolo de rádio próprio. Os parâmetros de referência estão em [SpikeConfig.h](firmware-esp32/src/SpikeConfig.h): 433,0 MHz, BW 125 kHz, SF7, CR 4/5 e palavra de sincronização `0x12`.

### 1. Preparar o ESP32

Na raiz, se ainda não existir um arquivo local de credenciais:

```sh
cp -n firmware-esp32/secrets.example.h firmware-esp32/src/secrets.h
```

Configure o Wi-Fi e uma senha exclusiva para o ponto de acesso. Não publique `secrets.h` nem distribua binários que contenham credenciais. O [projeto PlatformIO](firmware-esp32/platformio.ini) declara U8g2, RadioLib, ESP32-A2DP e uma tabela de partições própria.

```sh
pio run -d firmware-esp32 -e spike-esp32
```

Após a gravação do protótipo, confirme a conexão na rede local antes de iniciar o agente:

```sh
export SPIKE_URL=http://spike.local
curl -fsS --max-time 5 "$SPIKE_URL/api/v1/status"
```

### 2. Abrir o painel

Para explorar as expressões sem a placa, sirva apenas [dashboard/](dashboard/) e o [catálogo de expressões](data/faces.js). Em Linux ou macOS, execute na raiz:

```sh
PREVIEW=$(mktemp -d)
cp -R dashboard data "$PREVIEW/"
python3 -m http.server 8765 --bind 127.0.0.1 --directory "$PREVIEW"
```

Abra [127.0.0.1:8765/dashboard/](http://127.0.0.1:8765/dashboard/). A prévia permite editar expressões e importar ou exportar JSON. Para enviar comandos, conecte o painel à URL do ESP32 com o SpikeLoRa. Encerre o servidor com `Ctrl+C`.

### 3. Conectar o agente opcional

O [agente Python](agente-ia/spike_agent.py) roda no computador, não no ESP32. Ele lê mensagens por HTTP e pode enviar conteúdo ao Gemini. Não inclua informações confidenciais nas mensagens processadas.

```sh
python3 -m venv ~/.venvs/spike
. ~/.venvs/spike/bin/activate
python -m pip install -r agente-ia/requirements.txt
```

Disponibilize `GEMINI_API_KEY` no ambiente do processo, sem gravá-la no código. `GEMINI_MODEL` permite substituir o modelo padrão. Mantenha `SPIKE_URL` apontando para a placa e execute `python agente-ia/spike_agent.py`.

### API local

| Método e rota | Função |
| :--- | :--- |
| `GET /api/v1/status` | Consultar o estado do dispositivo |
| `POST /api/v1/commands` | Enviar comandos do painel ou do agente |
| `GET /api/v1/lora/messages` | Ler o histórico de mensagens |
| `POST /api/v1/lora/send` | Solicitar o envio de uma mensagem LoRa |

Consulte o [contrato HTTP](protocol/api-v1.md) e as [rotas no firmware](firmware-esp32/src/firmware-esp32.ino). Restrinja a API HTTP à rede de confiança. Não encaminhe a porta da placa para a internet.

## Diagnóstico

| Sintoma | Primeira verificação |
| :--- | :--- |
| A tela funciona, mas a API não responde | Confirme se o firmware instalado é o SpikeLoRa. Se `spike.local` não resolver, teste o IP local da placa. |
| O painel abre sem expressões | Verifique se `/data/faces.js` responde no mesmo servidor que `/dashboard/`. |
| Os nós não se encontram | Confira se ambos usam o mesmo protocolo. No Meshtastic, confira região, preset e canal. |
| A porta serial está ocupada | Feche o monitor serial e confira novamente a porta com `pio device list`. |

## Licenças

**O repositório é público, mas os componentes têm permissões diferentes.**

- **Spike autoral:** os [termos de uso restrito](LICENSE) reservam os direitos das criações independentes. Para solicitar autorização, escreva para [contato@gbottega.com](mailto:contato@gbottega.com).
- **Meshtastic:** o [firmware derivado](meshtastic/), a variante integrada `spike-lora` e os binários correspondentes permanecem sob a [GNU GPLv3](meshtastic/LICENSE). As restrições autorais acima não se aplicam a eles.
- **Outros componentes:** permanecem válidas as licenças e atribuições dos respectivos titulares.
