<p align="center">
  <img src="docs/spike.svg" width="100%" alt="SPIKE-433, um robô de mesa com ESP32, rádio LoRa de 433 MHz e tela OLED">
</p>

<p align="center">
  <a href="PINOUT.md">Montagem</a> · <a href="BUILD.md">Compilação</a> · <a href="FLASH.md">Gravação</a> · <a href="HARDWARE_TESTS.md">Primeiro enlace</a> · <a href="TROUBLESHOOTING.md">Diagnóstico</a>
</p>

# SPIKE-433

O Spike é um robô de mesa que também é um nó de rádio. Na mesa, ele mostra as mensagens da rede no próprio OLED. Fora do alcance de Wi-Fi ou de uma operadora, dois Spikes podem trocar textos por LoRa usando o protocolo do [Meshtastic](https://meshtastic.org/docs/).

Esta é a variante **0.1.8** para ESP32 clássico com **4 MB de flash**, XL1278-SMT e **SSD1306**. Um único firmware serve para os dois nós. Cada placa mantém sua identidade, seus vínculos Bluetooth e suas chaves.

## O que aparece na tela

<p align="center">
  <img src="docs/spike-olhos.gif" width="384" alt="No OLED, dois olhos se movem de um lado para o outro e piscam">
  <br><sub>Prévia gerada pelo mesmo código que desenha no OLED de 128 × 64 pixels.</sub>
</p>

| Quando | O que o Spike faz |
| :--- | :--- |
| Você toca em **BOOT** | Avança uma página. Em espera, o primeiro toque recupera a página anterior. |
| Passam **2 minutos** sem interação | Reduz o brilho e mantém os olhos animados. O ciclo de oito segundos inclui piscadas simples e duplas. |
| Chega uma mensagem privada ou de canal não silenciado | No modo `CLIENT`, sai da espera e abre a conversa com o remetente e o texto. |

O [desenho dos olhos](variants/esp32/diy/spike-433/SpikeFace.h) usa os pixels do próprio display. A animação não depende do celular, de um painel web ou de serviços externos.

## Montagem

Para cada nó: um ESP32-WROOM-32, um XL1278-SMT com SX1278 de 433 MHz, uma antena compatível, um SSD1306 I²C de 0,96″ e um cabo USB de dados.

| Módulo | Sinal → GPIO do ESP32 |
| :--- | :--- |
| SX1278 · SPI | SCK → `18` · MISO → `19` · MOSI → `23` · NSS → `5` |
| SX1278 · controle | RESET → `14` · DIO0 → `26` · DIO1 e DIO2 desconectados |
| SSD1306 · I²C | SDA → `21` · SCL → `22` · endereços `0x3C` e `0x3D` |
| Botão da placa | BOOT → `0` · deixe solto durante a inicialização |

> [!IMPORTANT]
> Desligue a USB antes de montar. Alimente os dois módulos com **3,3 V**, use GND comum e conecte a antena de 433 MHz antes de energizar. Consulte a [pinagem e os cuidados com GPIO5](PINOUT.md).

## Da bancada à primeira mensagem

Com Git e [PlatformIO Core](https://docs.platformio.org/en/latest/core/installation/) instalados, clone com os submódulos. O ambiente `spike-433` está na raiz do projeto.

```sh
git clone --recurse-submodules https://github.com/guilhermebottega/spike.git
cd spike
pio run -e spike-433
pio device list
```

Confirme o modelo, a flash e a porta, e faça [backup antes de gravar](FLASH.md). Exemplo para Linux; no Windows, substitua `/dev/ttyACM0` pela porta identificada, como `COM5`.

```sh
pio run -e spike-433 -t upload --upload-port /dev/ttyACM0
pio device monitor -p /dev/ttyACM0 -b 115200
```

1. Confira a detecção do OLED e `RF95 init result 0` na serial. Feche o monitor antes de usar a CLI.
2. Repita na segunda placa, sem copiar a memória do primeiro nó. Configure nomes distintos pelo aplicativo Meshtastic.
3. Configure o mesmo modem, slot e canal privado nos dois dispositivos. Não publique a chave ou o QR do canal.
4. Siga o [roteiro de validação de rádio e mensagens](HARDWARE_TESTS.md) antes de liberar a transmissão.

> [!WARNING]
> Uma instalação limpa inicia com **TX desativada**. Atualizações podem preservar configurações antigas. `EU_433` é uma grade de frequências, não uma autorização para transmitir no Brasil. Verifique homologação, potência irradiada e exigências locais. Esta montagem não é para 868 ou 915 MHz.

## Estado do projeto

| Verificação | Resultado |
| :--- | :--- |
| Bancada com um ESP32 | Gravação USB, OLED em `0x3C`, SX127x em `0x12`, inicialização BLE e leitura pela API serial. |
| Animação | 80 quadros testados nos limites de 128 × 64. A prévia corresponde aos pixels da versão 0.1.8. |
| Firmware | 85,3% da partição de aplicação e 33,9% de RAM estática no build de bancada. |
| Ainda em validação | Pareamento Android/iOS, troca de mensagens entre dois rádios, saída da espera por mensagem real e estabilidade prolongada. Multissalto exige ao menos três nós. |

## Código e licença

A [variante SPIKE](variants/esp32/diy/spike-433/) usa `PRIVATE_HW` e deriva do [Meshtastic 2.7.26.54e0d8d](https://github.com/meshtastic/firmware/tree/54e0d8d0ab2ff56b3a9ce967e53f79e49af560fb). O roteamento, o Protobuf, os canais, o Bluetooth e a criptografia são os do projeto original. Esta variante é independente e não é uma versão oficial do Meshtastic.

[Alterações na base](UPSTREAM.md) · [Versões](CHANGELOG.md) · [Testes da variante](bin/test-spike.cpp) · [Licença GNU GPL v3](LICENSE)
