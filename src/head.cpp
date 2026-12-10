#include <Arduino.h>
#include "app_state.h"
#include "head.h"
#include "timing.h"
#include "personality.h"

// Where the head should point in a personality mode, and how many degrees it may
// move per step (faster = livelier, but keep it gentle on the servo's power supply).
static int personalityHeadTarget(int &degreesPerStep) {
  unsigned long t = millis();
  long react = personalityReactAge();
  degreesPerStep = 1;

  switch (getPersonality()) {
    case PERS_GF:
      // Slow, shy sway; a happy little wiggle while she answers.
      if (react >= 0 && react < 1500) return headCenter + ((react / 300) % 2 ? 8 : -8);
      return headCenter + (int)lroundf(12.0f * sinf(t / 1400.0f));

    case PERS_ROAST:
      // Still and judging, slightly tilted; a slow "tsk tsk" shake after each burn.
      degreesPerStep = 2;
      if (react >= 0 && react < 1800) return headCenter + ((react / 300) % 2 ? 14 : -14);
      return headCenter + 6;

    case PERS_CRAZY: {
      // Random twitches; shaking with laughter while it answers.
      degreesPerStep = 3;
      if (react >= 0 && react < 2000) return headCenter + ((react / 150) % 2 ? 18 : -18);
      static unsigned long nextTwitch = 0;
      static int twitchTarget = 90;
      if ((long)(t - nextTwitch) >= 0) {
        twitchTarget = headCenter + (int)random(-25, 26);
        nextTwitch = t + 600 + random(0, 1600);
      }
      return twitchTarget;
    }

    default:
      return headCenter;
  }
}

void updateHead() {
  int degreesPerStep = 1;

  if (isSpecialPersonality()) {
    targetHeadAngle = personalityHeadTarget(degreesPerStep);
  } else {
    switch (currentEyeDirection) {
      case LEFT:  targetHeadAngle = headLeft;   break;
      case RIGHT: targetHeadAngle = headRight;  break;
      default:    targetHeadAngle = headCenter; break;
    }
  }
  targetHeadAngle = constrain(targetHeadAngle, 55, 125);

  static unsigned long lastHeadStep = 0;
  int steps = stepsDue(lastHeadStep, headStepInterval);
  if (steps == 0 || headAngle == targetHeadAngle) return;

  for (int s = 0; s < steps * degreesPerStep && headAngle != targetHeadAngle; s++) {
    headAngle += (headAngle < targetHeadAngle) ? 1 : -1;
  }

  headServo.write(headAngle);
}
