#include <Arduino.h>
#include "brain.h"
#include "app_state.h"
#include "animations.h"

void updateBrain()
{
  if (currentMood == IDLE) {
    randomLook();
  }

  if (currentMood == HAPPY) {
    if (millis() - lastHappyMood > happyMoodDuration) {
      currentMood = IDLE;
      currentHappyAnimation = HAPPY_START;
      resetEyePosition();
    }
  }

  if (currentMood == SAD) {
    if (millis() - lastSadMood > sadMoodDuration) {
      currentMood = IDLE;
      currentSadAnimation = SAD_START;
      resetEyePosition();
    }
  }

  if (currentMood == ANGRY) {
    if (millis() - lastAngryMood > angryMoodDuration) {
      currentMood = IDLE;
      currentAngryAnimation = ANGRY_START;
      resetEyePosition();
    }
  }

  if (currentMood != SLEEPING) {
    if (millis() - lastInteractionTime > sleepTimeout) {
      currentMood = SLEEPING;
      currentEyeHeight = eyeHeight;
      currentSleepAnimation = SLEEP_START;
      resetEyePosition();
    }
  }
}

void randomLook() {
  if (currentLookState == WAITING) {
    if (millis() - lastLookTime >= lookInterval) {
      currentEyeDirection = (EyeDirection) random(1, 5);
      currentLookState = LOOKING;
      lastLookTime = millis();
    }
  }
  else if (currentLookState == LOOKING) {
    if (millis() - lastLookTime >= lookDuration) {
      currentEyeDirection = CENTER;
      currentLookState = WAITING;
      lastLookTime = millis();
    }
  }
}