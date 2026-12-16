# Build do SPIKE-433

Use o diretório `spike` da árvore modificada (não a tag pura). Git, Python 3.11 e ambiente virtual. Internet apenas para ferramentas e dependências. Windows 11: caminho curto, habilite caminhos longos se necessário. Linux: acesso a serial pelo grupo dialout. Use `python3 -m venv .venv` e `source .venv/bin/activate` ou, no PowerShell, `py -3.11 -m venv .venv` e `.\.venv\Scripts\Activate.ps1`.

```sh
python -m pip install platformio==6.2.1 intelhex esptool==5.7.0 meshtastic==2.7.11
git submodule update --init --recursive
pio run -e spike-433
pio run -e spike-433 -t size
pio pkg list -e spike-433
git fetch --no-tags --depth=1 https://github.com/meshtastic/firmware.git refs/tags/v2.7.26.54e0d8d
python bin/package-spike.py
```

Use `pio run -e spike-433 -t clean` antes de trocar toolchain/tag. O alvo herda Espressif32 6.13.0, Arduino ESP32 2.0.17, RadioLib 7.6.0, NimBLE-Arduino 1.4.3 e o fork de SSD1306 do Meshtastic. Saída `.pio/build/spike-433/`, exportação `../dist/spike-433/`. O script verifica partições, identificação da app, conteúdo da imagem e ausência de alterações em Protobuf gerado, Router, StreamAPI e CryptoEngine. Requer checkout Git com o commit base. Não requer `uploadfs` para o uso por BLE/serial.

## Testes Linux

Para separar builds concorrentes, use `export PLATFORMIO_BUILD_DIR=.pio/spike-build` no terminal de firmware **antes** de compilar, empacotar e gravar. Este foi o diretório usado na bancada. Deixe o host em outro terminal sem essa variável. Em Debian 12 (glibc sem strlcpy), instale também `libbsd-dev` e use `PLATFORMIO_BUILD_FLAGS='-include bsd/string.h -lbsd' pio test -e native` somente no host.

```sh
g++ -std=c++17 -I.pio/libdeps/spike-433/RadioLib/src -Ivariants/esp32/diy/spike-433 bin/test-spike.cpp -o .pio/test-spike
.pio/test-spike
sudo apt install build-essential libbluetooth-dev libgpiod-dev libyaml-cpp-dev openssl libssl-dev libulfius-dev liborcania-dev libusb-1.0-0-dev libi2c-dev libuv1-dev
pio test -e native
```

No Windows use WSL para testes do host. O teste SPIKE usa os headers reais e um rádio de teste somente para sequências de registros; não simula sucesso na placa. Testes nativos upstream usam Portduino e não substituem o teste do alvo. Não dispare a suíte automática de provisionamento MCP: pode regravar, trocar região e transmitir.

## Recursos

`partition-table.csv` upstream: 4 MiB; nvs 20 KiB, otadata 8 KiB, app 2368 KiB, flashApp 640 KiB e spiffs 1 MiB para o FS. Sem dois slots de app simétricos. A imagem combinada não provisiona o utilitário flashApp nem o FS. Não conte com OTA sem instalar e testar o fluxo de atualização específico do projeto. Use USB. Sem PSRAM requerida. O uso estático do ELF não inclui heap, pilhas, conexões BLE nem picos TX. Escalonamento, watchdog e seleção de núcleos do ESP32 dual-core seguem upstream. Não há garantia de margem sem ensaio prolongado.

`esp32_base` exclui servidor HTTP para caber. Sem painel próprio, AP dedicado ou cliente web hospedado; o cliente oficial externo pode usar Web Serial em navegador compatível. Wi-Fi STA/API de rede são nativos, desligados por padrão. Prefira BLE ou serial, não dependa de coexistência com Wi-Fi: memória e rádio 2,4 GHz são compartilhados e a opção de rede pode desativar Bluetooth. Volte pelo USB se necessário. Não exponha a API TCP 4403 a redes não confiáveis.
