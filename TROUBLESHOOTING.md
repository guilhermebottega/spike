# Falhas de bancada

Ao migrar de outro firmware, esqueça o vínculo antigo no telefone e pareie novamente. O SPIKE isola os vínculos anteriores para evitar reset durante a leitura de dados NVS incompatíveis. Configurações de tela antigas também persistem: habilite o carrossel com `meshtastic --port COM5 --set display.auto_screen_carousel_secs 8` se necessário.

| Sintoma | Verificação e ação |
|---|---|
| Sem porta | Teste cabo de dados e USB direto, driver WCH correspondente ao VID/PID no Windows, permissões dialout no Linux, nova sessão e apenas um cliente. |
| Connecting ou boot loop | Feche monitor, reduza baud de gravação para 115200, confira DTR/RTS, queda de 3,3 V, strapping GPIO5, tipo do ESP e tabela. Registre primeiro erro e reset reason. |
| OLED apagado | Meça VCC, confirme SDA/SCL 21/22, 0x3C ou 0x3D e SSD1306 real. Confira tempo de tela pelo CLI. Se o display não for detectado, revise segurança do PIN de fallback antes de parear. |
| RF95 negativo ou versão 00/ff | Suspenda TX. Confira alimentação, GND, CS5, MISO19, MOSI23, clock18, RESET14. Não altere a biblioteca para ignorar erro. |
| RX/TX travado | Confira DIO0 26 e ausência de curto. CAD timeout repetido exige verificar SPI e oscilador. Registre erros, não force transmissão com canal ocupado. |
| Sem pares | Compare TX, região, slot real, preset, offset, canal e PSK. Em UNSET só recebe. Não use BR_902 neste hardware. Aguarde NodeInfo; valide identidade e chaves após reset. |
| Sem BLE | Encerre CLI e outra conexão, confira Wi-Fi desligado e Bluetooth habilitado. Refaça vínculo no sistema e no app. Evite modo gerenciado sem chave de administração. |
| Build falha | Use ambiente virtual e intelhex. Confira submódulos e tag, espaço, acesso a dependências e versões em BUILD.md. |

Restauração é destrutiva. Somente após autorização do proprietário e backup privado, com porta exclusiva, `meshtastic --port COM5 --factory-reset` restaura configurações preservando identidade PKI no firmware desta versão. `meshtastic --port COM5 --factory-reset-device` também apaga vínculos e chaves: remova pareamentos antigos, configure região novamente e valide novas chaves nos pares. Substitua COM5 pela porta real. Não use como diagnóstico inicial.
