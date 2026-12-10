#include <Arduino.h>
#include "animations.h"
#include "app_state.h"
#include "timing.h"
#include "personality.h"

static const int sadStepInterval = 40;   // ms per pixel while drooping / recovering

void updateAnimation()
{
  // Personality faces animate themselves from millis(); keep the shared eye offsets at rest.
  if (isSpecialPersonality()) {
    eyeOffsetX = 0;
    eyeOffsetY = 0;
    currentEyeHeight = eyeHeight;
    return;
  }

  // Only the idle face draws currentEyeHeight with plain eyes, so only it blinks.
  // (Blinking during SAD used to undo the droop.)
  if (currentMood == IDLE) {
    updateBlink();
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

  static unsigned long lastZStep = 0;
  int steps = stepsDue(lastZStep, zStepInterval);

  for (int s = 0; s < steps; s++) {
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
}

// ANGRY: squint, shake for angryShakeDuration, hold still, then repeat
// until the mood times out.
void updateAngryAnimation() {
  switch (currentAngryAnimation) {
    case ANGRY_START:
      currentEyeHeight = 22;
      eyeOffsetX = 0;
      currentAngryAnimation = ANGRY_SHAKE;
      lastAngryAnimationTime = millis();
      break;

    case ANGRY_SHAKE: {
      unsigned long elapsed = millis() - lastAngryAnimationTime;
      if (elapsed >= (unsigned long)angryShakeDuration) {
        eyeOffsetX = 0;
        currentAngryAnimation = ANGRY_HOLD;
        lastAngryAnimationTime = millis();
      } else {
        eyeOffsetX = ((elapsed / angryShakeSpeed) % 2) ? 2 : -2;
      }
      break;
    }

    case ANGRY_HOLD:
      if (millis() - lastAngryAnimationTime >= (unsigned long)angryHoldTime) {
        currentAngryAnimation = ANGRY_RETURN;
      }
      break;

    case ANGRY_RETURN:
      eyeOffsetX = 0;
      currentAngryAnimation = ANGRY_START;
      break;
  }
}

void updateSadAnimation() {
  switch (currentSadAnimation) {
    case SAD_START:
      eyeOffsetY = 0;
      currentEyeHeight = eyeHeight;
      currentSadAnimation = SAD_LOWER;
      lastSadAnimationTime = millis();
      break;

    case SAD_LOWER: {
      int steps = stepsDue(lastSadAnimationTime, sadStepInterval);
      for (int s = 0; s < steps; s++) {
        if (eyeOffsetY < 7) eyeOffsetY++;
        if (currentEyeHeight > 22) currentEyeHeight--;
      }
      if (eyeOffsetY >= 7) {
        currentSadAnimation = SAD_HOLD;
        lastSadAnimationTime = millis();
      }
      break;
    }

    case SAD_HOLD:
      if (millis() - lastSadAnimationTime >= (unsigned long)sadHoldTime) {
        currentSadAnimation = SAD_RETURN;
        lastSadAnimationTime = millis();
      }
      break;

    case SAD_RETURN: {
      int steps = stepsDue(lastSadAnimationTime, sadStepInterval);
      for (int s = 0; s < steps; s++) {
        if (eyeOffsetY > 0) eyeOffsetY--;
        if (currentEyeHeight < eyeHeight) currentEyeHeight++;
      }
      if (eyeOffsetY == 0) {
        currentSadAnimation = SAD_START;
      }
      break;
    }
  }
}

void updateHappyAnimation() {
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

void updateBlink() {
  if (!isBlinking) {
    if (millis() - lastBlinkTime >= blinkInterval) {
      currentEyeHeight = 3;
      isBlinking = true;
      lastBlinkTime = millis();
    }
  } else {
    if (millis() - lastBlinkTime >= blinkDuration) {
      currentEyeHeight = eyeHeight;
      isBlinking = false;
      lastBlinkTime = millis();
    }
  }
}

void updateEyeTarget() {
  targetEyeOffsetX = 0;
  targetEyeOffsetY = 0;

  switch (currentEyeDirection) {
    case LEFT:  targetEyeOffsetX = -8; break;
    case RIGHT: targetEyeOffsetX = 8;  break;
    case UP:    targetEyeOffsetY = -8; break;
    case DOWN:  targetEyeOffsetY = 8;  break;
    default: break;
  }
}

void moveEyesSmoothly() {
  static unsigned long lastEyeStep = 0;
  int steps = stepsDue(lastEyeStep, eyeStepInterval);

  for (int s = 0; s < steps; s++) {
    if (eyeOffsetX < targetEyeOffsetX)      eyeOffsetX++;
    else if (eyeOffsetX > targetEyeOffsetX) eyeOffsetX--;

    if (eyeOffsetY < targetEyeOffsetY)      eyeOffsetY++;
    else if (eyeOffsetY > targetEyeOffsetY) eyeOffsetY--;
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
