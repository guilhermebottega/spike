# SPIKE-433: montagem

ESP32-WROOM-32 / ESP32-S clássico, sem PSRAM obrigatória. Ligue com USB desconectado. Todos os GND comuns.

| Periférico | Sinais no ESP32 | Alimentação |
|---|---|---|
| XL1278-SMT SX1278 433 MHz | SCK 18, MISO 19, MOSI 23, NSS 5, RESET 14, DIO0 26 | 3,3 V e GND |
| SSD1306 128x64 I2C | SDA 21, SCL 22 | 3,3 V e GND |

O botão BOOT integrado (GPIO0, ativo em nível baixo) controla a tela após a inicialização. Deixe-o solto ao ligar ou reiniciar, pois GPIO0 baixo durante o reset seleciona o modo de gravação. EN/RESET não é botão de navegação.

DIO1 e DIO2 ficam abertos. Sem GPS, botão adicional, TCXO, SD ou buzzer. GPIO5 é um strapping pin amostrado no reset, com pull-up interno; preserve NSS alto no boot, sem carga que o prenda em zero. Não aplique 5 V ao módulo nem aos sinais. Garanta regulador estável sob pico combinado, cabo USB de dados e ligações curtas. Verifique tensão no módulo sob carga, não apenas na USB.

Confirme marcação, ficha da revisão, saída PA_BOOST e casamento do XL1278-SMT para 433 MHz. O registro 0x42 não identifica o filtro RF nem diferencia sozinho todos os SX127x. Conecte antena adequada de 433 MHz antes de energizar; nunca transmita sem antena. Verifique também inscrição SSD1306: ACK em 0x3C ou 0x3D não identifica sozinho o controlador. Orientação invertida se corrige por `display.flip_screen`.
