#include <Arduino.h>
#include "sensors.h"
#include "app_state.h"
#include "animations.h"

void readSensors()
{

//xdvwrfb

  static unsigned long lastDebug = 0;

if (millis() - lastDebug >= 500)
{
    Serial.print("HAPPY: ");
    Serial.print(touchRead(HAPPY_TOUCH_PIN));

    Serial.print(" | SAD: ");
    Serial.print(touchRead(SAD_TOUCH_PIN));

    Serial.print(" | ANGRY: ");
    Serial.println(touchRead(ANGRY_TOUCH_PIN));

    lastDebug = millis();
}

//sdvSBQEN

  if (currentMood == SLEEPING) {
    if (touchRead(HAPPY_TOUCH_PIN) < 1000 || touchRead(SAD_TOUCH_PIN) < 1000 || touchRead(ANGRY_TOUCH_PIN) < 1000) {
      currentMood = IDLE;
      currentEyeHeight = eyeHeight;
      currentSleepAnimation = SLEEP_START;
      resetEyePosition();
      lastInteractionTime = millis();
    }
    return;
  }
  if (touchRead(HAPPY_TOUCH_PIN) < 1000) {
    currentMood = HAPPY;
    lastHappyMood = millis();
    lastInteractionTime = millis();
    currentHappyAnimation = HAPPY_START;
    resetEyePosition();
  }
  if (touchRead(SAD_TOUCH_PIN) < 1000) {
    currentMood = SAD;
    lastSadMood = millis();
    lastInteractionTime = millis();
    currentSadAnimation = SAD_START;
    resetEyePosition();
  }
  if (touchRead(ANGRY_TOUCH_PIN) < 1000) {
    currentMood = ANGRY;
    lastAngryMood = millis();
    lastInteractionTime = millis();
    currentAngryAnimation = ANGRY_START;
    resetEyePosition();
  }
}
