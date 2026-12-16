# Instalação USB

Monte conforme PINOUT.md; mantenha antena 433 MHz conectada. Grave **uma placa por vez** com o mesmo arquivo. Não transfira o dump nem NVS de uma placa para outra. Feche CLI, PuTTY e monitores concorrentes. Confirme ESP32 clássico e 4 MB antes de gravar. Faça backup privado. Atualização pode reter região, TX, credenciais e canal antigos: desative TX antes, não prossiga com configurações desconhecidas. Uma instalação limpa começa em UNSET.

## Linux

Na pasta `dist/spike-433`, com esptool 5 e PlatformIO no PATH:

```sh
pio device list
sha256sum -c SHA256SUMS
esptool --port /dev/ttyACM0 flash-id
esptool --port /dev/ttyACM0 -b 460800 read-flash 0 0x400000 backup-A-privado.bin
esptool --chip esp32 --port /dev/ttyACM0 -b 460800 write-flash 0x0 spike-433.factory.bin
```

Para B repita em sua porta (por exemplo `/dev/ttyACM1` ou `/dev/ttyUSB0`), usando outro nome de backup. Mova backups para local privado fora da distribuição.

## Windows 11

Abra Gerenciador de Dispositivos > Portas (COM e LPT). Desconecte e reconecte para identificar a COM correta. Use PowerShell na pasta de distribuição, ajustando COM5:

```powershell
pio device list
Get-FileHash .\spike-433.factory.bin -Algorithm SHA256
Get-Content .\SHA256SUMS
esptool --port COM5 flash-id
esptool --port COM5 -b 460800 read-flash 0 0x400000 backup-A-privado.bin
esptool --chip esp32 --port COM5 -b 460800 write-flash 0x0 spike-433.factory.bin
```

Compare o SHA antes da gravação. Aguarde verificação do hash e reset. PuTTY: Serial, porta COM correta, 115200, 8N1, Flow control None. O mesmo canal carrega frames binários; não digite comandos de texto. Use CLI separado.

## Alternativas

Em `spike/` com fontes, o upload normal PlatformIO grava componentes separados e não faz erase total:

```sh
pio run -e spike-433 -t upload --upload-port /dev/ttyACM0
pio device monitor -p /dev/ttyACM0 -b 115200
```

Windows: substitua `/dev/ttyACM0` por `COM5`. Com a mesma tabela e bootloader já instalados, atualização somente da aplicação: `esptool --chip esp32 --port COM5 write-flash 0x10000 spike-433.bin`. Alternativa por componentes:

```sh
esptool --chip esp32 --port COM5 write-flash 0x1000 bootloader.bin 0x8000 partitions.bin 0xe000 boot_app0.bin 0x10000 spike-433.bin
```

Offsets conforme `extra_scripts/esp32_extra.py`, `FLASH_EXTRA_IMAGES`, tabela compilada e conferência da imagem pelo empacotador. Não grave a app avulsa em 0. A factory contém preenchimento que sobrescreve NVS, não equivale a erase total e pode deixar FS anterior. Não misture os métodos. Confirme versão, IDs e rádio conforme HARDWARE_TESTS.md. Nunca publique a saída integral de `--info`.
