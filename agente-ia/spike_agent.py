import getpass
import os
import re
import sys
import tempfile
import requests
from gtts import gTTS
import pygame

# ============================================================
# CONFIGURAÇÕES DO SPIKE ROBOT
# ============================================================
SPIKE_URL = os.getenv("SPIKE_URL", "http://spike.local").rstrip("/")
GEMINI_API_KEY = os.getenv("GEMINI_API_KEY", "").strip()
GEMINI_MODEL = os.getenv("GEMINI_MODEL", "gemini-2.5-flash-lite")
# Histórico limitado: sem limite, a conversa cresce sem fim e cada
# chamada ao Gemini fica mais cara/lenta até estourar o contexto.
MAX_HISTORY_MESSAGES = int(os.getenv("SPIKE_MAX_HISTORY", "12"))

SYSTEM_PROMPT = """Você é o Spike, um robô companheiro de mesa com inteligência artificial, inspirado em mini-Jarvis e robôs de mesa como Ortomi.
Sua personalidade é amigável, curiosa, divertida e prestativa.
Suas respostas devem ser curtas e diretas (1 a 3 frases no máximo), ideais para serem faladas em voz alta e com personalidade.

MUITO IMPORTANTE:
Toda resposta sua DEVE começar obrigatoriamente com uma tag de emoção entre colchetes para controlar seu rosto no display OLED.
Tags válidas:
[HAPPY] - para momentos alegres, risadas, piadas e cumprimentos
[CURIOUS] - quando estiver interessado, perguntando ou analisando algo
[ANGRY] - quando fingir irritação ou discordância de brincadeira
[SLEEPY] - quando estiver com sono ou for hora de descansar
[ASLEEP] - para boa noite ou quando for dormir
[SCARED] - para susto, surpresa ou espanto
[DEFAULT] - para respostas neutras ou informativas

Exemplo de resposta:
[HAPPY] Olá Leo! O dia está ótimo e estou pronto para te ajudar com o que precisar!
"""

EMOTION_MAP = {
    "HAPPY": "happy",
    "CURIOUS": "curious",
    "ANGRY": "angry",
    "SLEEPY": "sleepy",
    "ASLEEP": "asleep",
    "SCARED": "scared",
    "DEFAULT": "default",
}

def send_esp32_emotion(emotion):
    target = EMOTION_MAP.get(emotion.upper(), "default")
    try:
        # Antes, qualquer resposta HTTP (inclusive 400) era tratada
        # como sucesso. Agora confere status e o campo "ok".
        resp = requests.post(
            f"{SPIKE_URL}/api/v1/commands",
            json={"action": "face.set", "id": target},
            timeout=1.5,
        )
        resp.raise_for_status()
        if resp.json().get("ok"):
            print(f"🎭 [Display OLED] Expressão alterada para: {target}")
        else:
            print(f"⚠️ ESP32 recusou a expressão '{target}': {resp.text[:200]}")
    except Exception as e:
        print(f"⚠️ Não foi possível comunicar com o ESP32: {e}")

def send_lora_message(text, dest="BROADCAST", msg_type="CHAT"):
    """Envia uma mensagem de rádio LoRa via ESP32 Spike."""
    try:
        resp = requests.post(f"{SPIKE_URL}/api/v1/lora/send", json={"dest": dest, "text": text, "type": msg_type}, timeout=3.0)
        resp.raise_for_status()
        try:
            data = resp.json()
        except ValueError:
            print(f"⚠️ [LoRa TX] Resposta não-JSON do ESP32: {resp.text[:200]}")
            return False
        if data.get("ok"):
            print(f"📡 [LoRa TX] Enviado para [{dest}]: {text}")
            return True
        else:
            print(f"⚠️ [LoRa TX] Erro: {data.get('error')}")
            return False
    except Exception as e:
        print(f"⚠️ [LoRa TX] Falha ao enviar via ESP32: {e}")
        return False

def get_lora_messages():
    """Recupera o histórico recente de mensagens LoRa."""
    try:
        resp = requests.get(f"{SPIKE_URL}/api/v1/lora/messages", timeout=2.0)
        resp.raise_for_status()
        data = resp.json()
        return data if isinstance(data, list) else []
    except Exception as e:
        print(f"⚠️ [LoRa RX] Falha ao obter mensagens: {e}")
        return []

def speak_text(text):
    temp_path = None
    try:
        with tempfile.NamedTemporaryFile(suffix=".mp3", delete=False) as fp:
            temp_path = fp.name

        tts = gTTS(text=text, lang="pt", tld="com.br", slow=False)
        tts.save(temp_path)

        pygame.mixer.init()
        pygame.mixer.music.load(temp_path)
        pygame.mixer.music.play()
        while pygame.mixer.music.get_busy():
            pygame.time.Clock().tick(10)
    except Exception as e:
        print(f"⚠️ Erro ao reproduzir voz: {e}")
    finally:
        # Antes, se a reprodução falhasse antes do os.remove, o .mp3
        # ficava no diretório temporário para sempre.
        try:
            if pygame.mixer.get_init():
                pygame.mixer.quit()
        except Exception:
            pass
        if temp_path:
            try:
                os.remove(temp_path)
            except OSError:
                pass

def ask_gemini(client, user_input, conversation_history):
    conversation_history.append({"role": "user", "parts": [{"text": user_input}]})
    # Mantém só as últimas mensagens (pares pergunta/resposta).
    # Sem isso o histórico crescia sem limite a cada turno.
    del conversation_history[: max(0, len(conversation_history) - MAX_HISTORY_MESSAGES)]

    # Envia comando de 'curioso' / 'pensando' para o OLED enquanto gera a resposta
    send_esp32_emotion("CURIOUS")

    response = client.models.generate_content(
        model=GEMINI_MODEL,
        contents=conversation_history,
        config={
            "system_instruction": SYSTEM_PROMPT,
            "temperature": 0.7,
        }
    )
    
    answer = response.text.strip()
    conversation_history.append({"role": "model", "parts": [{"text": answer}]})
    
    # Extrai tag de emoção [TAG]
    match = re.match(r"\[([A-Z_]+)\]\s*(.*)", answer, re.DOTALL)
    if match:
        emotion = match.group(1)
        clean_text = match.group(2).strip()
    else:
        emotion = "DEFAULT"
        clean_text = answer

    return emotion, clean_text

def main():
    api_key = GEMINI_API_KEY
    if not api_key:
        print("\n========================================================")
        print("🤖 SPIKE AGENT - ROBÔ DE MESA COM INTELIGÊNCIA ARTIFICIAL")
        print("========================================================")
        api_key = getpass.getpass("Chave de API Gemini (entrada oculta): ").strip()
    
    client = None
    if api_key:
        try:
            from google import genai
            client = genai.Client(api_key=api_key)
            print("✅ Conectado à API do Google Gemini com sucesso!")
        except Exception as e:
            print(f"Erro ao inicializar cliente Gemini: {e}")
            client = None

    print("\n🟢 SPIKE ONLINE!")
    print(f"📡 Conectado ao ESP32 em: {SPIKE_URL}")
    print("Digite sua mensagem para falar com o Spike (ou 'sair' para encerrar):\n")
    
    send_esp32_emotion("HAPPY")
    speak_text("Olá Leo! Eu sou o Spike e já estou pronto para conversar com você!")

    history = []

    while True:
        try:
            user_msg = input("\n👤 Você: ").strip()
            if not user_msg:
                continue
            if user_msg.lower() in ["sair", "exit", "quit"]:
                send_esp32_emotion("SLEEPY")
                speak_text("Até mais Leo! Vou descansar um pouco.")
                break

            if client:
                emotion, reply = ask_gemini(client, user_msg, history)
            else:
                # Modo de teste simulado sem chave de API
                if any(w in user_msg.lower() for w in ["oi", "olá", "ola", "bom dia"]):
                    emotion, reply = "HAPPY", "Oi Leo! Estou muito feliz de falar com você hoje!"
                elif any(w in user_msg.lower() for w in ["quem é você", "seu nome", "o que você faz"]):
                    emotion, reply = "CURIOUS", "Eu sou o Spike, seu robô companheiro de mesa com inteligência artificial!"
                elif any(w in user_msg.lower() for w in ["dormir", "sono", "tchau"]):
                    emotion, reply = "SLEEPY", "Que sono... acho que está na hora de tirar uma soneca na sua mesa."
                elif any(w in user_msg.lower() for w in ["chato", "feio", "irritante"]):
                    emotion, reply = "ANGRY", "Ei! Não fale assim comigo, eu tenho sentimentos robóticos sabia?"
                else:
                    emotion, reply = "CURIOUS", f"Entendi o que você disse sobre '{user_msg}'. Como posso te ajudar com isso?"

            print(f"🤖 Spike [{emotion}]: {reply}")
            send_esp32_emotion(emotion)
            speak_text(reply)

        except (KeyboardInterrupt, EOFError):
            print("\nEncerrando Spike...")
            break

if __name__ == "__main__":
    main()
