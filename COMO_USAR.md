# Spike — uso do projeto

## Painel

No Windows, execute dashboard/serve.ps1 no PowerShell e abra http://localhost:8765/dashboard/. A prévia funciona sem o robô.

## Firmware ESP32 (protótipo)

1. Copie firmware-esp32/secrets.example.h para firmware-esp32/secrets.h.
2. Preencha SSID, senha Wi-Fi e `SPIKE_AP_PASSWORD` somente no arquivo local secrets.h, que é ignorado pelo Git.
3. Veja firmware-esp32/BUILD.md para placa e bibliotecas antes de compilar.
4. Siga docs/PLANO_TECNICO.md e hardware/PINOUT.md para conferir placa, alimentação, tela e pinos antes de ligar qualquer componente.
5. Compare o firmware com protocol/api-v1.md. O hardware ainda não foi testado neste pacote — as mudanças da 1.4.1 precisam de compilação e teste no ESP32.

## Firmware 1.4.1 (10/12/2026)

- Diagnóstico de boot e status completo, Wi-Fi com reconexão automática, watchdog de 5 s, QR de 10 s com `POST /api/v1/qr/hide`, LoRa com RSSI/SNR no status e comando por ID exato, 8 humores novos e rosto vivo (ver seção "Melhorias — firmware 1.4.1" no README.md e `protocol/api-v1.md`).
- **Não testado em hardware real — compilar no Arduino IDE e testar no ESP32 antes de merge para main.** Teste com o robô, item por item, na ordem do plano (anotar o log de boot, conferir o `/status`, testar a reconexão do Wi-Fi, cada humor novo e cada `params`, o PING LoRa e 30 min ligado sem reinício).

## Agente opcional de IA

Instale as dependências com `pip install -r agente-ia/requirements.txt` (requests, gTTS, pygame, google-genai). Configure GEMINI_API_KEY no ambiente ou informe a chave quando o programa pedir; a digitação é ocultada. SPIKE_URL é opcional e, sem ela, o agente tenta http://spike.local. GEMINI_MODEL é opcional (padrão `gemini-2.5-flash-lite`).

Não inclua chaves, credenciais Wi-Fi ou IPs privados em commits, capturas de tela ou relatórios.
