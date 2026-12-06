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

void setup() {
  Serial.begin(115200);

  Wire.begin(OLED_SDA, OLED_SCL);

  headServo.attach(SERVO_PIN);
  headServo.write(headCenter);

  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("OLED NOT FOUND!");
    while (true);
  }

  display.clearDisplay();
  delay(500);

  lastInteractionTime = millis();

  for (int i = 0; i < 3; i++) {
    zList[i].active = false;
  }
}

void loop() {
  static unsigned long timer = 0;
static int emotion = 0;

if (millis() - timer >= 3000) {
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
  readSensors();
  updateBrain();
  updateExpression();
  updateAnimation();
  updateHead();
  updateFace();
}