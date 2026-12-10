# 🤖 Cyber Buddy

### An ESP32-Powered Interactive AI Companion Robot

[![CI](https://github.com/mraffay1738-cloud/Cyber-Buddy/actions/workflows/ci.yml/badge.svg)](https://github.com/mraffay1738-cloud/Cyber-Buddy/actions/workflows/ci.yml)
[![Web platform](https://img.shields.io/badge/web%20platform-Cyber--Buddy--Web-e8742a)](https://github.com/mraffay1738-cloud/Cyber-Buddy-Web)
[![Live demo](https://img.shields.io/badge/live-cyber--buddy--marx.onrender.com-e8742a)](https://cyber-buddy-marx.onrender.com)

Cyber Buddy is an interactive companion robot built around the ESP32 microcontroller. It combines embedded systems programming, physical interaction, animated OLED expressions, servo-based movement, and AI-powered conversational capabilities.

The goal is to create a robot that can interact with humans through touch, express emotions using animated eyes, move its head, and eventually communicate through an AI backend.

---

## ✨ Features

### Currently Implemented

- **Touch-Based Interaction:** Three touch sensors allow users to trigger different emotional responses.
- **OLED Facial Expressions:** A 0.96-inch OLED display renders animated eyes and emotional expressions.
- **Servo-Based Head Movement:** An MG90 servo controls the robot's head movement.
- **Multiple Emotions:** Happy, Sad, Angry, Sleeping, and Idle states.
- **Eye Animations:** Animated eye movements, blinking, and emotion-based expressions.
- **Modular Software Architecture:** Code is divided into separate header and source files for easier development and maintenance.
- **Separate Chat Emotion System:** A dedicated emotion controller separates AI-generated emotions from physical touch interactions.
- **Personality Modes:** Switch the robot into a different character from the website. Each has its own AI voice, its own animated face (idle, thinking and a reaction after every reply) and its own head movement:
  - **Mehbooba Mode ❤️** (hidden): heart eyes that beat, blushing cheeks, floating hearts; winks and blows a kiss.
  - **Roast Mode:** unimpressed side-eye, smirk, flames; drops deal-with-it sunglasses after every burn.
  - **Crazy Mode:** spinning spiral eyes, toothy grin, screen glitches; laughs "HA HA" with a shaking head.
  - **Shayar Mode 🌙:** answers with a two-line sher under a moon and twinkling stars; a quill writes while it thinks, "WAH WAH!" after every couplet.
  - **Ustad Mode 📚:** a teacher with square glasses and a graduation cap who explains topics and quizzes you; a tick with sparkles when you're right, a raised eyebrow and a cross when you're wrong.
  - **Ammi Mode 👩‍🍳** (hidden): lectures over half-moon reading glasses inside a dupatta; "OYE!" and a flying chappal after every reply.
  - **Kela Kha Gya Mode 🍌** (hidden): the desi friend who gets naraz over nothing (Roman Urdu + English). Glares away with puffed cheeks, a pout and an anger vein, turns its head away and goes "HMPH". You have to manao it: the AI decides when it forgives you, and then the face turns shy and smiling, with a peeled banana.
  
  While a mode is on, the touch pads, sleep and emotion faces are switched off. The mode is saved in flash, so it survives a reboot.

### AI Integration (In Development)

- Python-based backend using FastAPI.
- AI API integration for generating conversational responses.
- Emotion extraction from AI responses.
- Planned ESP32-to-backend communication over Wi-Fi.

---

## 🔧 Hardware Components

| Component                       | Purpose                     |
| ------------------------------- | --------------------------- |
| ESP32 DevKit V1 (38-pin)        | Main microcontroller        |
| 0.96-inch OLED Display (128×64) | Animated facial expressions |
| MG90 Servo Motor                | Head movement               |
| Touch Sensors                   | Physical interaction        |
| Jumper Wires                    | Hardware connections        |

### Planned Hardware Upgrades

- Microphone for voice input.
- Speaker for voice output.
- Audio amplifier.
- Custom 3D-printed enclosure.
- Improved mechanical head movement.

---

## 💻 Software & Technologies

- **C++ / Arduino Framework** – Embedded firmware.
- **PlatformIO** – Embedded development environment.
- **Visual Studio Code** – Code editor.
- **ESP32Servo** – Servo motor control.
- **Adafruit GFX** – Graphics rendering.
- **Adafruit SSD1306** – OLED display control.
- **Python** – AI backend.
- **FastAPI** – Backend API framework.
- **Git & GitHub** – Version control.

---

## 🏗️ Software Architecture

Cyber Buddy uses a modular architecture to keep different functionalities independent.

```text
Cyber Buddy
│
├── include/
│   ├── app_state.h
│   ├── config.h
│   ├── sensors.h
│   ├── brain.h
│   ├── animations.h
│   ├── face.h
│   ├── head.h
│   ├── chat_emotions.h
│   ├── expression_controller.h
│   ├── timing.h
│   ├── wifi_manager.h
│   ├── backend_client.h
│   ├── serial_chat.h
│   └── secrets.example.h   ← copy to secrets.h (Wi-Fi + token, not committed)
│
├── src/
│   ├── main.cpp
│   ├── app_state.cpp
│   ├── sensors.cpp
│   ├── brain.cpp
│   ├── animations.cpp
│   ├── face.cpp
│   ├── head.cpp
│   ├── chat_emotions.cpp
│   ├── expression_controller.cpp
│   ├── wifi_manager.cpp
│   ├── backend_client.cpp   ← LOCAL mode: HTTP to the laptop server
│   ├── cloud_link.cpp       ← CLOUD mode: secure WebSocket to the web platform
│   └── serial_chat.cpp
│
├── server/                  ← Python AI backend (FastAPI)
│   ├── main.py
│   ├── requirements.txt
│   ├── start_server.bat     ← double-click to start the backend
│   ├── start_server.ps1
│   └── .env.example         ← copy to .env and add your API key
│
├── platformio.ini
├── .gitignore
└── README.md
```

*The file structure may evolve as new modules are introduced.*

### Emotion Management

Cyber Buddy uses separate systems for physical and conversational emotions.

1. **Physical Emotion System:** Touch sensors trigger immediate emotional responses.
2. **Chat Emotion System:** AI-generated responses can provide emotional states.
3. **Expression Controller:** Determines which expression should be displayed on the OLED.

Physical touch interactions have priority over chat-based expressions, and an active personality mode (`personality.cpp`) has priority over everything.

---

## ⚡ Getting Started

### Requirements

- Visual Studio Code
- PlatformIO IDE extension
- ESP32 DevKit V1
- Required hardware components
- USB data cable

### Installation

**1. Clone the repository**

```bash
git clone https://github.com/mraffay1738-cloud/Cyber-Buddy.git
```

**2. Open the project**

Open the downloaded `Cyber-Buddy` folder in Visual Studio Code.

**3. Install dependencies**

Open PlatformIO and allow it to install the required libraries specified in `platformio.ini`.

**4. Connect the ESP32**

Connect your ESP32 DevKit V1 to your computer using USB.

**5. Build and upload**

Use PlatformIO to build the project and upload the firmware to the ESP32.

### Running the AI Backend

The backend lives in `server/`. It needs Python 3 and an [OpenRouter](https://openrouter.ai) API key.

```bash
cd server
python -m venv venv
venv\Scripts\activate          # macOS/Linux: source venv/bin/activate
pip install -r requirements.txt
copy .env.example .env         # macOS/Linux: cp .env.example .env
```

Put your OpenRouter key and a robot token in `server/.env` (see `.env.example`).

**Start the server** (Windows): double-click `server\start_server.bat`, or run `.\start_server.ps1` in PowerShell. It checks `.env`, the venv and your network, shows your laptop's IP, and starts the server on port 8000. Use `.\start_server.ps1 -Reload` while editing `main.py`.

Manual start: `python -m uvicorn main:app --host 0.0.0.0 --port 8000`

`POST /chat` needs the `X-Robot-Token` header and `{"message": "hi"}`. The server replies with `{"reply": "...", "emotion": "HAPPY"}`. The emotion names match `ChatEmotion` in `chat_emotions.h`.

### Connecting the ESP32

1. Copy `include/secrets.example.h` to `include/secrets.h` and fill in the Wi-Fi name and password, `BACKEND_HOSTNAME` (your computer name: `echo $env:COMPUTERNAME`), a fallback `BACKEND_URL`, and the same token as `ROBOT_TOKEN`.
2. The laptop and ESP32 must be on the **same 2.4 GHz network** (a phone hotspot works well), and Windows must have that network set to **Private**.
3. Allow port 8000 through the firewall once (PowerShell **as administrator**):

   ```powershell
   New-NetFirewallRule -DisplayName "Cyber Buddy backend (TCP 8000, Private)" -Direction Inbound -Protocol TCP -LocalPort 8000 -Action Allow -Profile Private
   ```

4. Upload the firmware, open the PlatformIO Serial Monitor, type a message and press Enter.

The ESP32 finds the laptop by name (`<computer name>.local`, via mDNS), so a new IP from the hotspot does not need a re-upload.

> **Never commit `.env`.** It is already listed in `.gitignore`. Keep the API key on the server only, never in the ESP32 firmware.

### Cloud mode (the web platform)

Cyber Buddy can also connect to the online **[Cyber Buddy Web Platform](https://github.com/mraffay1738-cloud/Cyber_Buddy_Web)**, a live dashboard with website chat. The robot then works on any Wi-Fi with internet, not only next to the laptop.

| `CONNECTION_MODE` in `config.h` | Robot talks to | Code |
|---|---|---|
| `CONNECTION_LOCAL` (default) | the laptop server in `server/` | `backend_client.cpp` |
| `CONNECTION_CLOUD` | the web platform, over a secure WebSocket | `cloud_link.cpp` |

In cloud mode the robot:
- dials out to the server,
- sends a heartbeat every 10 s,
- reconnects by itself with growing waits (2 s → 60 s),
- keeps a free Render server awake.

The setup steps are in the web platform's `docs/ESP32_SETUP.md`.

---

## 🧠 Project Development Goals

Cyber Buddy is an ongoing project. The next development stages include:

- [ ] Complete ESP32 Wi-Fi connectivity.
- [ ] Integrate ESP32 with the AI backend.
- [ ] Implement real-time AI-generated emotional expressions.
- [ ] Add microphone and speaker functionality.
- [ ] Implement voice-based conversations.
- [ ] Synchronize head movement with facial expressions.
- [ ] Design and manufacture a custom 3D-printed enclosure.
- [ ] Improve the robot's conversational personality.

---

## 🎯 Project Vision

The long-term vision of Cyber Buddy is to build a compact, expressive, and interactive AI companion that combines artificial intelligence with physical robotics.

Rather than functioning as just a chatbot, Cyber Buddy aims to create a more natural interaction experience through facial expressions, physical movement, touch responses, and voice communication.

---

## 👨‍💻 Developer

**Raffay Sabir**

GitHub: [@mraffay1738-cloud](https://github.com/mraffay1738-cloud)

Project Repository: [Cyber Buddy](https://github.com/mraffay1738-cloud/Cyber-Buddy)

---

*Cyber Buddy — Bringing personality to embedded systems.* 🤖
