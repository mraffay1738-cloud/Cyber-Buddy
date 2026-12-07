# 🤖 Cyber Buddy

### An ESP32-Powered Interactive AI Companion Robot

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
│   └── timing.h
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
│   └── expression_controller.cpp
│
├── server/                  ← Python AI backend (FastAPI)
│   ├── main.py
│   ├── requirements.txt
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

Physical touch interactions have priority over chat-based expressions.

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

Put your key in `server/.env`, then start the server:

```bash
uvicorn main:app --host 0.0.0.0 --port 8000
```

Send a message to `POST /chat` with `{"message": "hi"}`. The server replies with `{"reply": "...", "emotion": "HAPPY"}`. The emotion names match `ChatEmotion` in `chat_emotions.h`.

> **Never commit `.env`.** It is already listed in `.gitignore`. Keep the API key on the server only, never in the ESP32 firmware.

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
