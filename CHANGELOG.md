# SPIKE-433 0.1.8 | 2026-12-16

Olhos animados novamente centralizados no standby, sem as letras Z.

# SPIKE-433 0.1.7 | 2026-12-16

Três letras Z animadas aparecem em sequência ao lado dos olhos durante o standby.

# SPIKE-433 0.1.6 | 2026-12-16

Novo rosto de standby: dois olhos arredondados, pupilas móveis e piscadas simples e duplas, sem moldura nem barras.

# SPIKE-433 0.1.5 | 2026-12-16

O standby animado do CLIENT começa após 120 segundos sem interação, sem antecipar a animação. Para atualizar uma placa configurada, use `meshtastic --port COM5 --set display.screen_on_secs 120` com a porta correta.

Ao receber texto, o CLIENT sai do standby, recupera o brilho e abre a conversa no OLED. O tempo de inatividade reinicia também em alimentação USB. Canais silenciados não interrompem o visor, exceto alertas habilitados.

# SPIKE-433 0.1.4 | 2026-12-16

Visor angular em movimento contínuo no repouso: olhos acompanham os lados, piscam e o indicador inferior pulsa. Brilho reduzido e retorno por BOOT preservados.

# SPIKE-433 0.1.3 | 2026-12-16

O OLED mantém o rosto adormecido com brilho reduzido após o tempo de inatividade. O desenho muda de posição a cada 30 segundos. Um toque em BOOT volta à página anterior.

# SPIKE-433 0.1.2 | 2026-12-16

Rosto animado nos quatro segundos finais de inatividade do OLED, antes do apagamento normal. Não cobre alertas e não é exibido para temporizadores menores que oito segundos. BOOT continua controlando a navegação.

# SPIKE-433 0.1.1 | 2026-12-16

BOOT (GPIO0) acorda o OLED e controla as páginas e menus nativos. Instalações novas usam navegação manual. Para desativar o carrossel em uma placa atualizada use `meshtastic --port COM5 --set display.auto_screen_carousel_secs 0` com a porta correta.

# SPIKE-433 0.1.0 | 2026-12-16

Primeira variante DIY sobre Meshtastic 2.7.26.54e0d8d. SPI personalizado, SSD1306 com marca OEM e carrossel, DIO0 sem DIO1/2, CAD limitado por tempo, grade 433 restrita, ativação explícita de TX, redução de exposição de PIN, testes de host e empacotamento. Consulte UPSTREAM.md para os arquivos alterados e HARDWARE_TESTS.md para os critérios de aceitação. Não é uma release oficial Meshtastic.
