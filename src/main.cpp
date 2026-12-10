#include <Arduino.h>
#include <Wire.h>

#include "app_state.h"
#include "sensors.h"
#include "brain.h"
#include "animations.h"
#include "face.h"
#include "head.h"
#include "expression_controller.h"
#include "chat_emotions.h"
#include "wifi_manager.h"
#include "backend_client.h"
#include "serial_chat.h"
#include "personality.h"

#if CHAT_DEMO
// Cycles through the chat emotions so every face can be checked on the screen.
static void runChatDemo() {
  static unsigned long timer = 0;
  static int emotion = 0;

  if (millis() - timer < 3000) return;
  timer = millis();

  switch (emotion) {
    case 0: setChatEmotion(CHAT_CURIOUS); break;
    case 1: setChatEmotion(CHAT_SURPRISED); break;
    case 2: setChatEmotion(CHAT_CONFUSED); break;
    case 3: setChatEmotion(CHAT_EXCITED); break;
    case 4: setChatEmotion(CHAT_EMPATHETIC); break;
    case 5: resetChatEmotion(); break;
  }
  emotion = (emotion + 1) % 6;
}
#endif

void setup() {
  Serial.begin(115200);

  Wire.begin(OLED_SDA, OLED_SCL);

  headServo.attach(SERVO_PIN);
  headServo.write(headCenter);
  // Let the head reach the centre, then release the servo before Wi-Fi starts:
  // both at once is the biggest current spike of all (brownout reset loops).
  delay(500);
  headServo.detach();

  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("OLED NOT FOUND!");
    while (true) {
      delay(1000);
    }
  }

  // Show a message while Wi-Fi connects (can take a few seconds).
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(WHITE);
  display.setCursor(16, 28);
  display.print("Connecting Wi-Fi...");
  display.display();

  initWifi();            // keeps retrying in the background if this times out
  initPersonality();     // before the network: the server is told which mode we're in
  initBackendClient();

  display.clearDisplay();
  display.display();

  // Measure the touch pads after Wi-Fi is on, so the baseline includes any
  // Wi-Fi noise. Pads must not be touched during this.
  initSensors();

  Serial.println("Ready. Type a message in the Serial Monitor and press Enter.");

  lastInteractionTime = millis();
  setMood(IDLE);
}

void loop() {
#if CHAT_DEMO
  runChatDemo();
#endif

  updateWifi();
  updateSerialChat();
  updateBackendClient();   // applies the AI emotion when a reply arrives

  readSensors();
  updateBrain();
  updateExpression();
  updateAnimation();
  updateHead();
  updateFace();
}
