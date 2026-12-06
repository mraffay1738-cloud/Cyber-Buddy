
#include <Arduino.h>
#include "animations.h"
#include "app_state.h"

void updateAnimation()
{
  if (currentMood != SLEEPING && currentMood != ANGRY) {
    updateBlink();
  }

  if (currentMood == IDLE) {
    updateEyeTarget();
    moveEyesSmoothly();
  }
  else if (currentMood == HAPPY) {
    updateHappyAnimation();
  }
  else if (currentMood == SAD) {
    updateSadAnimation();
  }
  else if (currentMood == ANGRY) {
    updateAngryAnimation();
  }
  else if (currentMood == SLEEPING) {
    updateSleepAnimation();
  }
}

void updateSleepAnimation() {
  if (currentMood == SLEEPING) {
    if (currentSleepAnimation == SLEEP_START) {
      currentEyeHeight = 25;
      currentSleepAnimation = SLEEP_HALF;
      lastSleepAnimationTime = millis();
    }
    else if (currentSleepAnimation == SLEEP_HALF && millis() - lastSleepAnimationTime >= sleepAnimationSpeed) {
      currentEyeHeight = 3;
      currentSleepAnimation = SLEEP_CLOSED;
      lastSleepAnimationTime = millis();
    }

    updateFloatingZs();
  }
}

void updateFloatingZs() {
  if (millis() - lastZSpawnTime >= zSpawnInterval) {
    for (int i = 0; i < 3; i++) {
      if (!zList[i].active) {
        zList[i].x = 60 + random(-3, 4);
        zList[i].y = 50;
        zList[i].size = 1;
        zList[i].active = true;
        lastZSpawnTime = millis();
        break;
      }
    }
  }

  for (int i = 0; i < 3; i++) {
    if (zList[i].active) {
      zList[i].y -= 1;
      zList[i].x += (random(0, 2) == 0) ? 1 : 0;

      if (zList[i].y < 35) zList[i].size = 2;

      if (zList[i].y < 5) {
        zList[i].active = false;
      }
    }
  }
}

void updateAngryAnimation() {
  if (currentMood != ANGRY) return;

  switch (currentAngryAnimation) {
    case ANGRY_START:
      currentEyeHeight = 22;
      currentAngryAnimation = ANGRY_SHAKE;
      lastAngryAnimationTime = millis();
      break;

    case ANGRY_SHAKE:
      if (millis() - lastAngryAnimationTime >= angryShakeSpeed) {
        eyeOffsetX = (eyeOffsetX == 2) ? -2 : 2;
        lastAngryAnimationTime = millis();
      }
      break;

    case ANGRY_HOLD:
      if (millis() - lastAngryAnimationTime >= angryHoldTime) {
        currentAngryAnimation = ANGRY_RETURN;
      }
      break;

    case ANGRY_RETURN:
      eyeOffsetX = 0;
      currentEyeHeight = eyeHeight;
      currentAngryAnimation = ANGRY_START;
      break;
  }
}

void updateSadAnimation() {
  if (currentMood != SAD) return;

  switch (currentSadAnimation) {
    case SAD_START:
      eyeOffsetY = 0;
      currentEyeHeight = eyeHeight;
      currentSadAnimation = SAD_LOWER;
      lastSadAnimationTime = millis();
      break;

    case SAD_LOWER:
      if (millis() - lastSadAnimationTime >= 40) {
        if (eyeOffsetY < 7)
          eyeOffsetY++;

        if (currentEyeHeight > 22)
          currentEyeHeight--;

        if (eyeOffsetY >= 7) {
          currentSadAnimation = SAD_HOLD;
          lastSadAnimationTime = millis();
        }
      }
      break;

    case SAD_HOLD:
      if (millis() - lastSadAnimationTime >= sadHoldTime) {
        currentSadAnimation = SAD_RETURN;
      }
      break;

    case SAD_RETURN:
      if (millis() - lastSadAnimationTime >= 40) {
        if (eyeOffsetY > 0)
          eyeOffsetY--;

        if (currentEyeHeight < eyeHeight)
          currentEyeHeight++;

        if (eyeOffsetY == 0) {
          currentSadAnimation = SAD_START;
        }
      }
      break;
  }
}

void updateHappyAnimation() {
  if (currentMood == HAPPY) {
    if (currentHappyAnimation == HAPPY_START) {
      eyeOffsetY = 0;
      currentHappyAnimation = HAPPY_UP;
      lastHappyAnimationTime = millis();
    }
    else if (currentHappyAnimation == HAPPY_UP && millis() - lastHappyAnimationTime >= happyAnimationSpeed) {
      eyeOffsetY = -3;
      currentHappyAnimation = HAPPY_DOWN;
      lastHappyAnimationTime = millis();
    }
    else if (currentHappyAnimation == HAPPY_DOWN && millis() - lastHappyAnimationTime >= happyAnimationSpeed) {
      eyeOffsetY = 0;
      currentHappyAnimation = HAPPY_START;
      lastHappyAnimationTime = millis();
    }
  }
}

void updateBlink() {
  if (!isBlinking) {
    if (millis() - lastBlinkTime >= blinkInterval) {
      currentEyeHeight = 3;
      isBlinking = true;
      lastBlinkTime = millis();
    }
  } else if (isBlinking) {
    if (millis() - lastBlinkTime >= blinkDuration) {
      currentEyeHeight = eyeHeight;
      isBlinking = false;
      lastBlinkTime = millis();
    }
  }
}

void updateEyeTarget() {
  if (currentEyeDirection == CENTER) {
    targetEyeOffsetX = 0;
    targetEyeOffsetY = 0;
  }
  else if (currentEyeDirection == LEFT) {
    targetEyeOffsetX = -8;
    targetEyeOffsetY = 0;
  }
  else if (currentEyeDirection == RIGHT) {
    targetEyeOffsetX = 8;
    targetEyeOffsetY = 0;
  }
  else if (currentEyeDirection == UP) {
    targetEyeOffsetX = 0;
    targetEyeOffsetY = -8;
  }
  else if (currentEyeDirection == DOWN) {
    targetEyeOffsetX = 0;
    targetEyeOffsetY = 8;
  }
}

void moveEyesSmoothly() {
  if (eyeOffsetX < targetEyeOffsetX) {
    eyeOffsetX++;
  }
  else if (eyeOffsetX > targetEyeOffsetX) {
    eyeOffsetX--;
  }

  if (eyeOffsetY < targetEyeOffsetY) {
    eyeOffsetY++;
  }
  else if (eyeOffsetY > targetEyeOffsetY) {
    eyeOffsetY--;
  }
}

void resetEyePosition() {
  eyeOffsetX = 0;
  eyeOffsetY = 0;
  targetEyeOffsetX = 0;
  targetEyeOffsetY = 0;
  currentEyeDirection = CENTER;
  currentLookState = WAITING;
}