# Aceitação de bancada SPIKE-433

Registre por nó: data, hash do binário, revisão, porta, ID, versão do aplicativo, antena e resultados. Não anexe QR, PIN, PSK, URL de canal ou exportação integral de configuração. Um teste de software não comprova a etapa física.

## 1. Hardware

1. Siga [PINOUT](PINOUT.md). Confirme 3,3 V, terra, polaridade, antena conectada, NSS e continuidade de RESET e DIO0. Verifique o modelo visualmente.
2. Em placa sem firmware faça primeiro a gravação da etapa 2 para obter os diagnósticos. No boot a 115200 8N1 procure I2C com 0x3C ou 0x3D, imagem Meshtastic seguida de SPIKE e versão. Com `display.auto_screen_carousel_secs` em 0, confirme que a página não muda sozinha após 8 s. Dê três toques curtos separados em BOOT: cada um deve avançar uma página disponível. Na página inicial segure por cerca de 0,6 s e solte para abrir o menu. Feche o menu e desconecte o cliente serial. Após `display.screen_on_secs`, confirme que o visor permanece aceso com brilho reduzido, olha para os dois lados e pisca em ciclos de 8 s. Um toque em BOOT deve restaurar a mesma página e o brilho anterior.
3. Confirme log SPI 18/19/23/5, reset 14, IRQ 26, RegVersion 0x12 típico e `RF95 init result 0`. Erro negativo não passa. Com instrumentação disponível confira pulso de RESET no boot e DIO0 em RxDone/TxDone na etapa 4; só inicializar o rádio não prova as interrupções.

## 2. Gravação e controle

Use [FLASH](FLASH.md) separadamente. Linux: `meshtastic --port /dev/ttyACM0 --nodes`; Windows: `meshtastic --port COM5 --nodes`. Feche o monitor antes. Confirme dois IDs distintos, sem reinício espontâneo por 10 min, `UNSET` e TX desligada em instalação limpa. Atualizações podem herdar configuração anterior. Confirme a presença de ambos os periféricos antes de prosseguir.

## 3. Aplicativo, região e segurança

1. Use [app oficial](https://meshtastic.org/docs/getting-started/) Android e depois iOS. Desconecte o CLI. Localize o nome com sufixo do nó, selecione-o e use o código mostrado no OLED. Não aceite emparelhamento inesperado. Nomeie SPIKE-A/SPA e SPIKE-B/SPB em User. Reconecte e confirme persistência. PRIVATE_HW pode aparecer como placa genérica, sem ilustração nem atualização automática específica. Não grave um alvo comercial similar.
2. O [Ato Anatel 14.448/2017, texto consolidado, item 4.1.5](https://informacoes.anatel.gov.br/legislacao/atos-de-certificacao-de-produtos/2017/1139-ato-14448) limita 433-435 MHz a 10 mW EIRP (10 dBm); fora da faixa exige menos de 250 nW EIRP até 1 GHz e 1 µW acima. Confirme vigência, homologação, emissões, aplicação e permissões locais antes de liberar TX. Potência conduzida + ganho de antena em dBi - perdas + incertezas deve respeitar o limite. Sem comprovação mantenha TX desligada. O firmware não mede EIRP, emissões nem conexão de antena.
3. Não há BR_433 nesta versão. BR_902 e outros planos incompatíveis são recusados. Somente se validado localmente, escolha manualmente `EU_433` como **grade técnica** de 433-434 MHz, não autorização brasileira. Deixe TX desligada, LongFast, frequência manual e offset zero, slot 2 explícito, 2 dBm inicialmente, CLIENT, hop limit 3. Confirme após salvar: LongFast 250 kHz, SF11, CR 4/5, 433 + 0,125 + 1 x 0,250 = 433,375 MHz. O slot automático depende do nome. O teto de firmware é 5 dBm, não uma garantia regulatória. O controle nativo de ocupação de 10% desta grade é adicional, não uma regra brasileira presumida. Não use modo licenciado nem override de duty cycle.
4. Em Channels, substitua o canal público padrão por primário privado, nome único e PSK aleatória de 256 bits gerada pelo cliente. Transfira o QR somente em ambiente privado para B. Confira novamente modem, slot, potência e TX nos dois, pois importar pode mudar LoRa. Não publique o QR. A PSK padrão é pública; PSK vazia deixa texto claro. AES-CTR de canal não autentica o remetente. Para mensagens privadas use o canal primário, aguarde NodeInfo com chaves e confira chaves públicas por meio independente. O fluxo PKI nativo usa X25519 e AES-CCM, sem sigilo futuro; não confunda DMs de controle com mensagens pessoais. Proteja o acesso USB e não habilite administração remota sem necessidade.
5. Somente após todas as verificações, habilite `lora.tx_enabled` separadamente nos dois via app ou `meshtastic --port /dev/ttyACM0 --set lora.tx_enabled true`. Para suspender use o mesmo comando com `false`. Não deixe o enlace ativo se ocorrer divergência de parâmetros.

## 4. Comunicação

Com o receptor em CLIENT, aguarde a animação de standby, sem monitor de API conectado. Envie do outro nó uma mensagem de canal, depois repita em standby com uma DM. Em ambos os casos confirme que o rosto dá lugar à conversa com brilho normal, remetente e texto mais recente, sem tocar em BOOT. Envie outra mensagem antes do prazo antigo e confira que a contagem reinicia. Teste também um canal silenciado sem alerta: não deve interromper a animação. Não use a saída do próprio nó como prova de recepção.

1. Separe as antenas por alguns metros. Aguarde anúncios NodeInfo, confirme A em B e B em A com `--nodes`. Anote RSSI/SNR no app/log, inclusive após cada sentido de envio.
2. Envie pelo canal `A-01: comunicação São Paulo` e responda `B-01: recepção`. Alternativa: `meshtastic --port /dev/ttyACM0 --sendtext "A-01: teste"`. Verifique texto, OLED, retorno à recepção e ausência de duplicação. Envie DMs nos dois sentidos. No CLI substitua o ID de exemplo: `meshtastic --port /dev/ttyACM0 --dest '!12345678' --sendtext "DM-01" --ack`. Confirme no destino; ACK não prova leitura e retransmissão de grupo não prova entrega a todos.
3. Desligue B e religue com antena; reconecte ao app e repita. Verifique PKI, canal e NodeDB. Para multissalto são necessários **três** nós: confirme que A e C não se alcançam sem B, ligue B intermediário e repita com traceroute e ACK; verifique salto observado, não presuma a rota.

## 5. Estabilidade

Por 24 h, faça envios numerados esparsos nos dois sentidos com ocupação abaixo do limite, incluindo períodos BLE conectado e reconexões. A cada hora registre heap livre/mínimo se disponível, uptime, resets, erros CAD/SPI, ocupação, RTT do ACK e mensagens únicas recebidas. Perda = 1 - recebidas únicas/enviadas por direção. Investigue qualquer reset, degradação contínua, alerta térmico ou perda em bancada. Depois suspenda TX.
