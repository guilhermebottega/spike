# Plano técnico do Spike

**Revisão inicial — 27/10/2026.** Esta revisão prepara a parte independente das peças. Os modelos comprados ainda não foram identificados; portanto pinagem, bateria, carregador, consumo real, firmware final e encaixes 3D continuam em aberto. Não é seguro transformar a proposta de terceiros em pinout do Spike sem ver os rótulos das suas placas.

## 1. Conceito e estado da entrega

O Spike será um companheiro de mesa modular. O microcontrolador cuida das expressões, do toque, dos temporizadores e dos movimentos em tempo real. O painel local escolhe expressões. Um serviço opcional no computador lida com voz, IA e integrações. Se a rede ou a IA cair, o rosto, o toque e as reações locais continuam funcionando.

Já estão preparados:
- Painel responsivo de prévia e edição, sem dependências de terceiros, com 76 definições faciais.
- Catálogo de IDs compartilhado pelo painel, em data/faces.js.
- Contrato inicial da API local do dispositivo em protocol/api-v1.md.
- Este plano e uma BOM com itens e referências de preço.
- Nenhum firmware foi compilado/flashed; nenhuma peça foi ligada; não foi criado STL. Esses passos dependem dos modelos e dimensões reais.

## 2. Pesquisa das referências

| Referência | O que pude confirmar | O que aproveitar / limite |
|---|---|---|
| [Desktop Companion Robot, Hackster](https://www.hackster.io/roboattic_Lab/desktop-companion-robot-7c0276) | ESP32-S3 XIAO, OLED SSD1306 128×64, olhos animados, painel Wi-Fi por HTTP e script Python de atividade do PC. A página disponibiliza peças CAD e informa licença CC BY-NC-SA. | Boa referência para separar animação local de comandos do computador. Não copiar pinos ou CAD como se fossem dos seus componentes. A licença do CAD não permite presumir uso comercial livre. |
| [Projeto Wokwi indicado](https://wokwi.com/projects/445401561227948033) | O link de simulação não abriu na ferramenta de pesquisa. O repositório de origem o referencia, mas não pude inspecionar o circuito/simulador diretamente. | Usar como simulação funcional quando estiver acessível; simulação não valida corrente de servo, bateria, carregador, montagem ou ruído. |
| [ESP32-Pet-Robot, GitHub](https://github.com/SukunDev/ESP32-Pet-Robot) | O README descreve ESP32-C3-DevKitM-1, OLED I2C, TTP223 e MPU6050, reações a toque/inclinação e estados de sono/curiosidade; licença MIT. A página associa o Wokwi acima. | Aproveitar a ideia de eventos locais. O código e a pinagem são de outra placa e outra lista de módulos. |
| [Robô de bolso, Schumaker](https://produtos.schumaker.com.br/robo-de-bolso) | A página não ficou acessível na pesquisa; não verifiquei seu conteúdo. | Não atribuo recursos, mecânica ou circuito à página. Se você tiver fotos do produto, posso comparar visualmente depois. |
| [Desktop Companion V2, Hackster](https://www.hackster.io/roboattic_Lab/diy-smart-desktop-companion-016aed) | Outra versão do mesmo autor: XIAO ESP32-S3, OLED 1,3", TTP223, servo e controle standalone/por computador. A página chama atenção para a corrente do servo e terra comum. | Boa referência de montagem e reação física; ligações publicadas são específicas daquela placa e devem ser conferidas. |
| [QBIT, GitHub](https://github.com/SeanChangX/QBIT) | ESP32-C3, OLED monocromática, painel, upload de animações e MQTT; o firmware oficial se conecta a serviço próprio, com opção documentada de auto-hospedagem. | Inspiração para catálogo/painel e separação de protocolo. Para o Spike, começar na rede local sem conta/servidor de terceiros. |

A [biblioteca FluxGarage RoboEyes](https://github.com/FluxGarage/RoboEyes) fornece formas de olhos, piscadas, transições e humores usando Adafruit GFX. É uma boa referência técnica, mas sua licença é GPL-3.0; antes de incorporá-la, precisamos escolher conscientemente se o firmware será distribuído sob licença compatível. O painel e o catálogo deste pacote são próprios e não importam código dessa biblioteca.

## 3. Arquiteturas consideradas

| Opção | Divisão | Vantagens | Limites |
|---|---|---|---|
| A — ESP32 e IA na internet | ESP32 desenha e envia pedidos à nuvem. | Menos computadores ligados. | Voz, credenciais e resposta dependem de rede; MCU não roda um assistente generativo geral. |
| B — ESP32 + computador | ESP32 mantém o rosto e recebe eventos; PC faz STT/TTS/IA e hospeda integrações. | Reaproveita computador existente, fácil de depurar e trocar serviços. | Recursos avançados param quando o PC desliga. |
| C — ESP32 + computador compacto | SBC roda assistente, áudio e serviços sempre ligados; ESP32 controla hardware. | Mais autônomo, permite processamento local maior. | Custo, armazenamento, fonte, manutenção e aquecimento extras. |
| D — híbrida | Eventos e animações essenciais locais; computador/API só para recursos avançados. | Reações continuam sem internet e a IA não bloqueia o rosto. | Exige API clara e validação entre camadas. |

**Recomendação:** D, implementada primeiro como ESP32 para controle determinístico e painel local; o computador que você já usa pode ser o gateway opcional de voz/IA. Se a placa tiver flash suficiente, pode servir arquivos pequenos do painel e a API na LAN. Se não tiver, o computador hospeda o painel. Não comprar Raspberry Pi para a primeira versão: um Pi 5 de 4 GB apareceu por R$ 1.350 em uma loja consultada; um PC existente cobre essa função sem custo de hardware.

A tela é atualizada por loop/timer local, sem esperar rede. Sensores geram eventos; a fila de expressão seleciona o evento de maior prioridade. A resposta da IA é uma solicitação estruturada, como face.set com ID existente, nunca PWM arbitrário, shell ou acesso irrestrito.

## 4. Materiais e o que reaproveitar

A BOM detalhada está em hardware/BOM.csv. Preços são anúncios consultados em lojas brasileiras em 27/10/2026; podem mudar e não incluem frete. Como você já comprou peças, a coluna de propriedade só poderá ser fechada com fotos ou a lista de compra.

| Item / proposta para V1 | Estimativa observada | Função e nota de compatibilidade |
|---|---:|---|
| Placa ESP32 de desenvolvimento | R$ 54,90–62,90 | Vendedores listam DevKit V1 e DevKitC; não são equivalentes em formato/pinos. Ler nome do módulo e placa antes de selecionar o ambiente. |
| OLED monocromática 0,96", 128×64, SSD1306 I2C | R$ 26,99–29,90 | Apenas referência. Pode ser SH1106, 128×32, SPI ou outro tamanho. Confirmar controlador, resolução, endereço, dimensões e alimentação. |
| TTP223 | R$ 4,61 | Toque digital; conferir saída de 3,3 V antes de conectar ao GPIO. |
| Microservo SG90 | R$ 16,90–25,90 | Um movimento leve no protótipo. Um vendedor declara corrente 0,1–1,2 A; dimensionar a fonte pelo servo real, sem alimentá-lo pelo pino 3V3. |
| Fonte de bancada 5 V / 3 A | R$ 39,87 | Para os primeiros testes, não é bateria/carregador; conector precisa corresponder. Fontes separadas compartilham GND segundo o esquema final. |
| PIR HC-SR501, opcional | R$ 9,80–11,90 | Detecta movimento amplo, não direção. Usar após conferir alimentação e saída. |
| Microfone INMP441 I²S, etapa de voz | R$ 35,90 | Um anúncio especifica 1,8–3,3 V e I²S. Pinos e capacidade dependem da placa. |
| MAX98357A + alto-falante, etapa de voz | R$ 93,35 pelo módulo em anúncio consultado; alto-falante a cotar | Amostra importada; conferir versão, tensão e impedância do alto-falante. |
| Bateria / carregador / regulador | **Pendente de identificação** | Não comprar nem conectar por recomendação genérica. Conferir química, células, tensão, corrente e proteção. |
| Fios, conectores, chave, fusível e fixadores | Reserva R$ 20–60 | Fios curtos, polarizados e com alívio de tração; dimensionar fusível após conhecer a corrente total. |
| Filamento e computador atual | Já disponíveis segundo informado / custo marginal R$ 0 | Modelagem do corpo aguarda dimensões da tela, placa, servo, bateria e conector. |

**Reaproveitável:** filamento; computador de desenvolvimento; ferramentas e cabos que você já tiver; peças compradas após conferir identificação/estado. **Ainda não dá para marcar o que falta comprar** porque não conheço a sua caixa de componentes. Para o primeiro teste de mesa, prefiro fonte 5 V regulada com corrente suficiente; a bateria entra após inspeção.

### Faixas de orçamento para planejamento

Custo total se ainda faltasse comprar o núcleo, sem frete, ferramentas, filamento ou bateria não identificada:
- **Spike Básico — R$ 165–240:** ESP32, OLED, TTP223, um SG90, fios/fixadores e fonte de bancada; PIR opcional (+ R$ 10–12). Bateria final não incluída.
- **Spike Interativo — R$ 290–430:** básico + microfone I²S, amplificador e alto-falante, usando PC existente para reconhecimento/voz/IA. Cotação de alto-falante e uso de APIs não incluídos.
- **Spike Assistente — R$ 1.500–2.500+:** se comprar computador compacto novo, periféricos e movimentos extras. Pi 5 4 GB apareceu por R$ 1.350; usar PC existente reduz bastante o total. Armazenamento, fonte, áudio e modelo de IA podem alterar o valor.

São envelopes de planejamento, não lista de compra. O saldo será “itens necessários menos itens já comprados” depois da identificação.

## 5. Diagrama de blocos

    CELULAR/NAVEGADOR <---- Wi-Fi local/API ----> ESP32
                                                  |-- fila de eventos/prioridades
    toque / botão / PIR --------------------------|-- renderizador de rosto ----> OLED
                                                  |-- ações de movimento permitidas -> servo
    PC opcional <---- API estruturada ------------|-- status/bateria
       |-- STT / TTS / IA / lembretes
       |-- integrações autorizadas

Bateria e servo são dimensionados separadamente da linha lógica. A placa ESP32 não alimenta servo pelo pino 3V3. Se houver fontes separadas, unir GND de acordo com o esquema final; não ligar saídas de fontes/carregadores em paralelo sem circuito projetado.

## 6. Rosto e animações

A prévia usa 128×64 monocromático apenas como referência, sem afirmar que essa é a sua tela. O rosto combina tipo de olho, pupila, direção, sobrancelha, boca, proporção, animação e temporização. Os 76 IDs estão em data/faces.js.

Uma tela mono 128×64 precisa de 128×64/8 = **1.024 bytes por framebuffer**. Não armazenaremos 76 imagens duplicadas: o catálogo contém parâmetros compactos; um renderizador desenha os componentes sobre o mesmo buffer. Definição de expressão nova pode ser configuração em LittleFS sem recompilar, se usar componentes e valores aceitos. Um novo formato de desenho ou comportamento exige firmware.

O agendador usa millis/ticks ou timers não bloqueantes. Prioridade proposta: falha/bateria crítica (3), interação explícita (2), conversa/atenção (1), ociosidade (0). Piscadas não substituem estado superior. Cada estado expira ou retorna ao anterior. Cada definição tem ID, categoria, componentes, duração, prioridade, animação e flags manual/automática; sons e poses de servo entram em allowlist.

### Catálogo inicial (76 expressões)

- **Positivas (16):** Feliz, Muito feliz, Empolgado, Eufórico, Sorriso discreto, Sorriso malicioso, Orgulhoso, Aliviado, Carinhoso, Grato, Apaixonado, Rindo, Gargalhando, Piscadela, Satisfeito e Encantado.
- **Atenção (16):** Neutro, Piscando, Observando, Prestando atenção, Concentrado, Pensando, Analisando, Curioso, Interessado, Escutando, Olhando à esquerda, Olhando à direita, Esperando resposta, Explicando, Lendo e Distraído.
- **Reações (16):** Triste, Decepcionado, Desanimado, Sonolento, Muito cansado, Entediado, Irritado de brincadeira, Frustrado, Confuso, Desconfiado, Assustado, Surpreso, Envergonhado, Preocupado, Chorando cartoon e Reclamando.
- **Especiais (28):** Olhos arregalados, Semicerrados, Olhar de lado, Olhos girando, Julgamento, Não entendi nada, Bocejo, Estrela, Cifrões, Coração, Olhos fechados com sorriso, Língua de fora, Susto exagerado, Risada maligna, Falha simulada, Modo robô, Festa, Gamer, Silencioso, Foco, Carregando, Bateria fraca, Atualizando, Despedida, Comemoração, Aguardando conexão, Abraço e Espiadinha curiosa.

Piscada, olhar lateral, espera, escuta, fala, sono e transições serão sequências de quadros com temporizador. Manteremos olhos grandes e boca legível; não converteremos emoji colorido em bitmap e perder contraste.

### OLED monocromática ou TFT colorida?

| | OLED mono 0,96 polegada 128×64 | TFT colorida 1,8 polegada 128×160 |
|---|---|---|
| Preço de referência observado | R$ 26,99–29,90 | R$ 36,62–54,90 em anúncios de módulo ST7735 |
| Visual | Alto contraste e linguagem de pixel-art; adequada a olhos e boca grandes | Cor, mais área e detalhes; útil para moldura, status e animação rica |
| Integração | I2C usa poucos fios; SSD1306/SH1106 ainda precisam ser identificados | SPI usa mais sinais, driver/backlight e maior quantidade de dados |
| Memória de imagem | 1 KiB para 128×64 monocromático | Frame RGB565 pode pedir cerca de 40 KiB para 128×160; buffer parcial é possível |
| Energia e mecânica | Pixels emitem luz, tela pequena | LCD usa backlight; módulo costuma ser maior e exige recorte/apoio compatível |

Para o Spike inicial, OLED mono é o melhor custo e mantém o rosto legível com poucas animações. A TFT agrega cor real e área, porém quase dobra o preço de tela em anúncios observados, aumenta fios, memória de desenho e consumo da iluminação. Só vale trocar se a tela já comprada for TFT ou se cor for prioridade definida. Preços consultados em [MakerHero OLED](https://www.makerhero.com/produto/display-oled-0-96-polegadas-i2c-branco/) e [UsinaInfo TFT](https://www.usinainfo.com.br/display-arduino/display-tft-lcd-18-spi-128x160-com-slot-sd-9224.html).
## 7. Painel, ferramentas e comunicação

O painel incluído tem galeria, busca, filtros por categoria (incluindo Personalizadas), favoritos, prévia 128×64 **animada em tempo real**, sliders para escala/olhar/boca, cópia local, exclusão de cópias, importação/exportação JSON e teste de piscada. A animação é desenhada por parâmetros no navegador (sem sprites): toda carinha respira e pisca sozinha e cada ID aplica o seu traço do catálogo — olhar varrendo, tremida, bocejo, lágrimas, giro, piscadela, boca falando, bateria descarregando. A grade inteira anima junto em ritmo mais leve, as prévias em ritmo cheio, tudo em um único loop de `requestAnimationFrame` que respeita `prefers-reduced-motion` (amplitude reduzida) e pausa sozinho com a aba oculta. A interface é responsiva e funciona sem o Spike, começando desconectada. Favoritos e cópias ficam no armazenamento local do navegador. A importação/exportação é um backup do catálogo pessoal, não instala automaticamente expressões no dispositivo; o firmware ainda precisa implementar um mecanismo validado para isso. Os mesmos campos `animation` e `durationMs` do catálogo são a base para a animação no firmware, sem depender do navegador.

[Piskel](https://www.piskelapp.com/) cria frames e exporta PNG/sprite sheet; [Pixelorama](https://pixelorama.org/) edita sprites/animação. São úteis para arte, mas não enviam comando validado ao ESP32. Para o rosto, o editor próprio de parâmetros combina melhor as expressões; editores de pixel art podem ajudar com ícones/quadros especiais. [RoboEyes](https://github.com/FluxGarage/RoboEyes) é referência para animação, respeitando licença GPL-3.0.

API HTTP JSON na LAN: consultar estado e faces instaladas; pedir face por ID; iniciar rotina de nome permitido; alternar modo manual/automático; volume apenas se houver áudio. O painel valida a versão e a lista de IDs retornada pelo status, usa timeout para chamadas e mostra erro se a API não confirmar a ação. Resposta confirma ou rejeita. servo.pose recebe nomes seguros como center ou curious_left, não graus arbitrários. Endereço sugerido spike.local se roteador suportar mDNS; painel também aceita IP local. Sem Wi-Fi, expressões automáticas continuam; painel e IA ficam offline.

Uma PWA instalável pode ser acrescentada depois de estabilizar endpoints/hospedagem. Não será publicada na internet pública. O modo de instalação do celular depende de HTTPS ou do comportamento do navegador na rede local.

## 8. Voz, IA e integrações

O ESP32 envia/recebe I²S se a placa tiver os periféricos/pinos necessários, mas reconhecimento aberto e modelo generativo não são alvo razoável para MCU simples. Primeira conversa: push-to-talk por botão ou microfone do computador; PC faz captura, transcrição/IA e síntese; ESP32 recebe estados listening, thinking e speaking sem parar o display. Wake word contínua, cancelamento de eco e voz totalmente local ficam para fase posterior.

A camada de assistente no PC separa provedor de IA, transcrição, voz e ferramentas. Histórico opt-in; schemas e validação para cada ferramenta. Chaves em variável de ambiente/armazenador do sistema, nunca no catálogo ou firmware. Em falha de rede, retorna a comandos locais.

- **Calendário/lembretes:** viável por API oficial, OAuth e consentimento; escolher provedor antes.
- **Clima/pesquisa:** serviço web opcional; depende de rede e pode exigir chave/cota.
- **Home Assistant:** integração local adequada após definir permissões.
- **Computador:** eventos selecionados pelo usuário, sem monitorar teclas/tela sem necessidade.
- **WhatsApp:** não prometo ler WhatsApp pessoal. Rota autorizada a investigar: WhatsApp Business Platform/Cloud API com conta empresarial, opt-in, webhooks e políticas/tarifas Meta. A documentação Meta bloqueou a consulta automatizada nesta pesquisa (HTTP 429); revisar regras e preços atuais antes de desenvolver. Nada de roubo de sessão ou credenciais.

## 9. Movimento, bateria e desenho mecânico

Primeira etapa física: um servo SG90 movendo eixo leve de inclinação/base, com fim mecânico calibrado, movimento gradual e posição neutra. Não comandar curso completo sem inspeção; medir movimento sem carcaça e interromper se bater/roncar. Segundo servo só depois de confirmar torque/espaço. PCA9685 só se quantidade de servos justificar.

PIR detecta movimento, mas não direção; seguir usuário exigiria outro sensor e mais consumo. TTP223 resolve toque. Um botão é útil para push-to-talk e desligamento.

A modelagem 3D aguarda medidas da tela, placa incluindo conector USB, servo, bateria e chave. Depois criamos peças paramétricas: faceira, bandeja eletrônica, tampa de serviço e suporte articulado. Não gerar STL sem medidas; encaixe no chute pode danificar a tela ou apertar bateria/fios.

Não conectar bateria ao ESP32 até identificar tensão. Carregador precisa corresponder à química, série/paralelo e proteção. Em bancada, usar fonte regulada. Para uso portátil, calcular regulador e proteção; separar picos do servo da linha lógica e prever chave/fusível.

## 10. Software, ambiente e riscos

Proposta de firmware: PlatformIO com Arduino-ESP32 para iniciar com bibliotecas de display e servo mais acessíveis; ESP-IDF tem controle mais direto de tarefas, periféricos e áudio, com maior curva de configuração. Escolher depois de identificar placa, tela e áudio; o Catálogo é fonte única. Gateway em Python; painel HTML/CSS/JS sem dependências externas no primeiro corte; integração por JSON versionado. Não instalamos toolchain/biblioteca porque falta o modelo exato da placa.

Ambiente acessível: Windows/PowerShell 7.6.5; Python 3.13.15, Node 24.22.1 e Git 2.53.0 disponíveis; PlatformIO, Arduino CLI e OpenSCAD não encontrados. Consulta CIM da edição/build do Windows foi bloqueada. A pasta inicial não é repositório Git.

| Risco | Mitigação |
|---|---|
| Pinagem/driver errados | Inventariar placa/tela; varredura I²C e teste mínimo antes da montagem. |
| Reset por pico do servo | Fonte própria dimensionada; GND comum; capacitor/driver conforme medição. |
| Bateria ou carregador incompatível | Ler rótulos/datasheet; não carregar antes de confirmar química, série, proteção e corrente. |
| UI sugerir ação não executada | Offline por padrão; exigir resposta de API e confirmação. |
| IA paralisar o rosto | Loop independente, fila local e timeout; IDs/actions permitidos. |
| Exposição da API | Rede local, pareamento; sem port-forward/publicação. |
| Privacidade de áudio | Push-to-talk, indicador de escuta, retenção opt-in e desligamento físico. |
| Impressão não encaixar | Medir, imprimir encaixe de teste, então a carcaça. |

## 11. Etapas para deixar pronto para ligar

1. **Inventário:** receber fotos/lista; ler modelos, tensões e rótulos. Marcar comprado, faltante ou incompatível.
2. **Fechar hardware:** driver/orientação da tela, pinout, alimentação, conector e medições; calcular BOM residual.
3. **Prova de bancada:** ESP32 por USB, teste OLED, entrada de toque e serial; sem bateria nem servo conectado.
4. **Firmware básico:** desenhador + 76 IDs, timers não bloqueantes, toque, prioridades e API local. Compilar para placa exata.
5. **Servo e alimentação:** testar sem carga com fonte adequada, calibrar curso, desenhar mecanismo.
6. **Painel físico:** instalar API/painel no host disponível, conectar pelo celular, verificar respostas e autenticação local.
7. **Impressão:** medir, gerar CAD, imprimir encaixe, instalar eletrônica aberta, validar calor/fios, fechar carcaça.
8. **Voz/IA:** push-to-talk no gateway, estados faciais, validação, logs e privacidade.
9. **Integrações:** depois de escolher API/conta/permissões; sem automação pessoal não autorizada.

**Próxima ação concreta:** envie foto de frente e verso da placa ESP32, frente e verso da tela e rótulos da bateria/carregador; pode completar com links/foto dos demais módulos. Depois substituo as partes pendentes por pinout, BOM residual, firmware compilável e ordem de ligação própria para suas peças.