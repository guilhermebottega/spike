#pragma once
#include <Arduino.h>

// Web App HTML/CSS/JS embutido em PROGMEM (Flash)
const char SPIKE_INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="pt-BR">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0, user-scalable=no">
  <title>Spike Control & LoRa Chat</title>
  <style>
    :root {
      --bg: #0d1117;
      --card: #161b22;
      --border: #30363d;
      --accent: #58a6ff;
      --accent-glow: rgba(88, 166, 255, 0.2);
      --text: #f0f6fc;
      --text-dim: #8b949e;
      --green: #2ea043;
      --orange: #f0883e;
      --msg-in: #21262d;
      --msg-out: #1f6feb;
    }
    * { box-sizing: border-box; margin: 0; padding: 0; -webkit-tap-highlight-color: transparent; }
    body {
      background: var(--bg);
      color: var(--text);
      font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", Roboto, sans-serif;
      min-height: 100vh;
      display: flex;
      flex-direction: column;
    }
    header {
      background: var(--card);
      border-bottom: 1px solid var(--border);
      padding: 12px 16px;
      display: flex;
      align-items: center;
      justify-content: space-between;
      position: sticky;
      top: 0;
      z-index: 100;
    }
    .brand {
      display: flex;
      align-items: center;
      gap: 10px;
    }
    .brand h1 { font-size: 1.15rem; font-weight: 700; letter-spacing: 0.5px; }
    .badge {
      font-size: 0.72rem;
      padding: 3px 8px;
      border-radius: 12px;
      background: var(--border);
      color: var(--text-dim);
    }
    .badge.online { background: rgba(46, 160, 67, 0.2); color: #3fb950; border: 1px solid #2ea043; }
    
    .nav-tabs {
      display: flex;
      background: var(--card);
      border-bottom: 1px solid var(--border);
      padding: 4px;
    }
    .tab-btn {
      flex: 1;
      padding: 10px;
      background: none;
      border: none;
      color: var(--text-dim);
      font-weight: 600;
      font-size: 0.9rem;
      border-radius: 8px;
      cursor: pointer;
      transition: all 0.2s;
    }
    .tab-btn.active {
      background: var(--border);
      color: var(--text);
    }

    main {
      flex: 1;
      padding: 16px;
      max-width: 600px;
      width: 100%;
      margin: 0 auto;
      display: flex;
      flex-direction: column;
      gap: 16px;
    }
    .tab-pane { display: none; flex-direction: column; gap: 16px; }
    .tab-pane.active { display: flex; }

    /* Seção de Expressões */
    .card {
      background: var(--card);
      border: 1px solid var(--border);
      border-radius: 12px;
      padding: 16px;
    }
    .card h2 {
      font-size: 0.95rem;
      text-transform: uppercase;
      letter-spacing: 1px;
      color: var(--text-dim);
      margin-bottom: 12px;
      display: flex;
      align-items: center;
      justify-content: space-between;
    }
    .faces-grid {
      display: grid;
      grid-template-columns: repeat(3, 1fr);
      gap: 10px;
    }
    .face-btn {
      background: var(--bg);
      border: 1px solid var(--border);
      color: var(--text);
      padding: 14px 8px;
      border-radius: 10px;
      cursor: pointer;
      display: flex;
      flex-direction: column;
      align-items: center;
      gap: 6px;
      font-size: 0.82rem;
      font-weight: 600;
      transition: all 0.15s;
    }
    .face-btn:active {
      transform: scale(0.95);
      border-color: var(--accent);
      background: var(--accent-glow);
    }
    .face-icon { font-size: 1.5rem; }

    /* Custom Display Message */
    .input-group {
      display: flex;
      gap: 8px;
      margin-top: 8px;
    }
    input[type="text"] {
      flex: 1;
      background: var(--bg);
      border: 1px solid var(--border);
      padding: 12px 14px;
      border-radius: 8px;
      color: var(--text);
      font-size: 0.95rem;
      outline: none;
    }
    input[type="text"]:focus {
      border-color: var(--accent);
    }
    .btn-primary {
      background: var(--accent);
      color: #fff;
      border: none;
      padding: 0 18px;
      border-radius: 8px;
      font-weight: 600;
      cursor: pointer;
    }
    .btn-primary:active { opacity: 0.8; }

    /* LoRa Chat UI */
    .chat-box {
      background: var(--bg);
      border: 1px solid var(--border);
      border-radius: 10px;
      height: 380px;
      display: flex;
      flex-direction: column;
    }
    .chat-messages {
      flex: 1;
      overflow-y: auto;
      padding: 12px;
      display: flex;
      flex-direction: column;
      gap: 10px;
    }
    .chat-bubble {
      max-width: 82%;
      padding: 10px 14px;
      border-radius: 14px;
      font-size: 0.92rem;
      line-height: 1.35;
      position: relative;
      word-break: break-word;
    }
    .chat-bubble.in {
      align-self: flex-start;
      background: var(--msg-in);
      border-bottom-left-radius: 2px;
    }
    .chat-bubble.out {
      align-self: flex-end;
      background: var(--msg-out);
      color: white;
      border-bottom-right-radius: 2px;
    }
    .msg-meta {
      font-size: 0.68rem;
      opacity: 0.7;
      margin-top: 4px;
      display: flex;
      justify-content: space-between;
      gap: 8px;
    }
    .chat-footer {
      padding: 10px;
      border-top: 1px solid var(--border);
      display: flex;
      gap: 8px;
      background: var(--card);
      border-bottom-left-radius: 10px;
      border-bottom-right-radius: 10px;
    }
    .dest-select {
      background: var(--bg);
      border: 1px solid var(--border);
      color: var(--text);
      padding: 8px 10px;
      border-radius: 8px;
      font-size: 0.85rem;
      outline: none;
    }
  </style>
</head>
<body>
  <header>
    <div class="brand">
      <h1>⚡ Spike Robot</h1>
      <span id="loraBadge" class="badge">LoRa: ...</span>
    </div>
    <span id="wifiBadge" class="badge online">Wi-Fi AP</span>
  </header>

  <div class="nav-tabs">
    <button class="tab-btn active" onclick="showTab('chat')">📡 LoRa Chat</button>
    <button class="tab-btn" onclick="showTab('face')">🎭 Rosto & OLED</button>
    <button class="tab-btn" onclick="showTab('info')">ℹ️ Status</button>
  </div>

  <main>
    <!-- TAB 1: LoRa Chat -->
    <div id="tab-chat" class="tab-pane active">
      <div class="card">
        <h2>
          <span>Comunicação LoRa (433MHz)</span>
          <span style="font-size:0.75rem; text-transform:none;" id="targetSpike">Destino: Spike B</span>
        </h2>
        <div class="chat-box">
          <div class="chat-messages" id="messagesList">
            <div style="text-align:center; color:var(--text-dim); font-size:0.8rem; margin-top:20px;">
              Aguardando mensagens LoRa...
            </div>
          </div>
          <div class="chat-footer">
            <select id="chatDest" class="dest-select" onchange="updateDestLabel()">
              <option value="SPIKE_B">Spike B</option>
              <option value="SPIKE_A">Spike A</option>
              <option value="BROADCAST">Todos (Broadcast)</option>
            </select>
            <input type="text" id="chatInput" placeholder="Digite uma mensagem..." onkeydown="if(event.key==='Enter') sendChat()">
            <button class="btn-primary" onclick="sendChat()">Enviar</button>
          </div>
        </div>
      </div>
    </div>

    <!-- TAB 2: Expressões e Rosto -->
    <div id="tab-face" class="tab-pane">
      <div class="card">
        <h2>Expressões Rápidas no OLED</h2>
        <div class="faces-grid">
          <button class="face-btn" onclick="setFace('happy')">
            <span class="face-icon">😊</span>
            <span>Feliz</span>
          </button>
          <button class="face-btn" onclick="setFace('curious')">
            <span class="face-icon">🤔</span>
            <span>Curioso</span>
          </button>
          <button class="face-btn" onclick="setFace('angry')">
            <span class="face-icon">😠</span>
            <span>Bravo</span>
          </button>
          <button class="face-btn" onclick="setFace('sleepy')">
            <span class="face-icon">😴</span>
            <span>Sono</span>
          </button>
          <button class="face-btn" onclick="setFace('scared')">
            <span class="face-icon">😱</span>
            <span>Susto</span>
          </button>
          <button class="face-btn" onclick="setFace('default')">
            <span class="face-icon">🤖</span>
            <span>Padrão</span>
          </button>
          <button class="face-btn" onclick="setFace('qrcode')" style="background: #21262d; border-color: var(--accent);">
            <span class="face-icon">📱</span>
            <span>QR Code</span>
          </button>
          <button class="face-btn" onclick="triggerScan()" style="grid-column: span 2; background: #21262d; border-color: #2ea043;">
            <span class="face-icon">🔍</span>
            <span>Varredura LoRa (Buscar Spikes)</span>
          </button>
        </div>
      </div>

      <div class="card">
        <h2>Enviar Comando LoRa Remoto</h2>
        <p style="font-size:0.82rem; color:var(--text-dim); margin-bottom:8px;">Faz o Spike do seu amigo mudar de expressão via rádio!</p>
        <div class="input-group">
          <select id="remoteFace" class="dest-select" style="flex:1;">
            <option value="happy">Feliz 😊</option>
            <option value="curious">Curioso 🤔</option>
            <option value="angry">Bravo 😠</option>
            <option value="sleepy">Sono 😴</option>
            <option value="scared">Susto 😱</option>
          </select>
          <button class="btn-primary" onclick="sendRemoteCmd()">Mudar Remoto</button>
        </div>
      </div>
    </div>

    <!-- TAB 3: Status Geral -->
    <div id="tab-info" class="tab-pane">
      <div class="card">
        <h2>Informações do Spike</h2>
        <div id="statusContent" style="font-size:0.85rem; line-height:1.6; color:var(--text-dim);">
          Carregando status...
        </div>
      </div>
    </div>
  </main>

  <script>
    function showTab(name) {
      document.querySelectorAll('.tab-pane').forEach(el => el.classList.remove('active'));
      document.querySelectorAll('.tab-btn').forEach(el => el.classList.remove('active'));
      document.getElementById('tab-' + name).classList.add('active');
      event.target.classList.add('active');
    }

    function updateDestLabel() {
      const sel = document.getElementById('chatDest');
      document.getElementById('targetSpike').innerText = 'Destino: ' + sel.options[sel.selectedIndex].text;
    }

    async function setFace(mood) {
      try {
        await fetch('/api/v1/commands', {
          method: 'POST',
          headers: {'Content-Type': 'application/json'},
          body: JSON.stringify({action: mood, id: mood})
        });
      } catch (e) {
        console.error(e);
      }
    }

    async function sendRemoteCmd() {
      const mood = document.getElementById('remoteFace').value;
      const dest = document.getElementById('chatDest').value;
      try {
        await fetch('/api/v1/lora/send', {
          method: 'POST',
          headers: {'Content-Type': 'application/json'},
          body: JSON.stringify({dest: dest, text: mood, type: 'CMD'})
        });
        alert('Comando LoRa enviado para o Spike remoto!');
      } catch (e) {
        alert('Erro ao enviar comando LoRa');
      }
    }

    async function triggerScan() {
      try {
        await fetch('/api/v1/lora/scan', {method: 'POST'});
        alert('Varredura LoRa iniciada! Olhe para a telinha OLED.');
      } catch (e) {
        alert('Erro ao disparar varredura.');
      }
    }

    async function sendChat() {
      const input = document.getElementById('chatInput');
      const text = input.value.trim();
      const dest = document.getElementById('chatDest').value;
      if (!text) return;

      try {
        const resp = await fetch('/api/v1/lora/send', {
          method: 'POST',
          headers: {'Content-Type': 'application/json'},
          body: JSON.stringify({dest: dest, text: text, type: 'CHAT'})
        });
        const data = await resp.json();
        if (data.ok) {
          input.value = '';
          pollMessages();
        } else {
          alert('Erro LoRa: ' + (data.error || 'Falha no envio'));
        }
      } catch (e) {
        alert('Falha na rede ao enviar mensagem.');
      }
    }

    let lastCount = -1;
    async function pollMessages() {
      try {
        const resp = await fetch('/api/v1/lora/messages');
        const list = await resp.json();
        
        if (list.length !== lastCount) {
          lastCount = list.length;
          renderMessages(list);
        }
      } catch (e) {
        console.warn('Erro ao atualizar chat:', e);
      }
    }

    function renderMessages(list) {
      const container = document.getElementById('messagesList');
      if (list.length === 0) {
        container.innerHTML = '<div style="text-align:center; color:var(--text-dim); font-size:0.8rem; margin-top:20px;">Nenhuma mensagem recebida ou enviada ainda.</div>';
        return;
      }
      // Ordena cronologicamente para a conversa
      const sorted = [...list].reverse();
      let html = '';
      sorted.forEach(m => {
        const isOut = m.outgoing;
        const cls = isOut ? 'out' : 'in';
        const sender = isOut ? 'Você (' + m.src + ')' : m.src;
        let signal = '';
        if (!isOut && m.rssi) {
          signal = ' • ' + m.rssi + ' dBm';
        }
        html += '<div class="chat-bubble ' + cls + '">';
        html += '<div style="font-weight:600; font-size:0.75rem; margin-bottom:2px; opacity:0.85;">' + sender + '</div>';
        html += '<div>' + escapeHtml(m.payload) + '</div>';
        html += '<div class="msg-meta">';
        html += '<span>' + m.type + signal + '</span>';
        html += '</div>';
        html += '</div>';
      });
      container.innerHTML = html;
      container.scrollTop = container.scrollHeight;
    }

    function escapeHtml(s) {
      return s.replace(/&/g, '&amp;').replace(/</g, '&lt;').replace(/>/g, '&gt;');
    }

    async function updateStatus() {
      try {
        const resp = await fetch('/api/v1/status');
        const data = await resp.json();
        const badge = document.getElementById('loraBadge');
        if (data.lora && data.lora.ready) {
          badge.innerText = 'LoRa: ' + data.lora.frequency_mhz + 'MHz';
          badge.classList.add('online');
        } else {
          badge.innerText = 'LoRa: Off';
          badge.classList.remove('online');
        }

        let info = '<strong>Dispositivo:</strong> ' + data.device_name + ' (' + data.device_id + ')<br>';
        info += '<strong>Firmware:</strong> ' + data.firmware + '<br>';
        info += '<strong>Modelo:</strong> ' + data.model + '<br>';
        info += '<strong>Display:</strong> ' + data.display.driver + ' (' + data.display.width + 'x' + data.display.height + ')<br>';
        info += '<strong>Wi-Fi AP:</strong> Spike-Robot (IP 192.168.4.1)<br>';
        info += '<strong>LoRa Status:</strong> ' + (data.lora.ready ? 'Ativo e Escutando' : 'Falha') + '<br>';
        document.getElementById('statusContent').innerHTML = info;
      } catch (e) {}
    }

    updateStatus();
    pollMessages();
    setInterval(pollMessages, 2000);
    setInterval(updateStatus, 5000);
  </script>
</body>
</html>
)rawliteral";
