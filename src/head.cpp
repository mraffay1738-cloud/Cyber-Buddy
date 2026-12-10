#include <Arduino.h>
#include "app_state.h"
#include "head.h"
#include "timing.h"
#include "personality.h"
#include "chat_emotions.h"

// Where the head should point in a personality mode.
//
// Kept slow (1 degree per step) and small on purpose: the servo is powered from the
// ESP32's 5 V pin, and fast or wide swings during Wi-Fi traffic dipped the supply
// enough to trigger brownout resets. With a separate 5 V supply for the servo these
// could be made bigger again.
static int personalityHeadTarget() {
  unsigned long t = millis();
  long react = personalityReactAge();

  switch (getPersonality()) {
    case PERS_GF:
      // Slow, shy sway; a happy little wiggle while she answers.
      if (react >= 0 && react < 1500) return headCenter + ((react / 400) % 2 ? 6 : -6);
      return headCenter + (int)lroundf(10.0f * sinf(t / 1400.0f));

    case PERS_ROAST:
      // Still and judging, slightly tilted; a slow "tsk tsk" shake after each burn.
      if (react >= 0 && react < 1800) return headCenter + ((react / 450) % 2 ? 10 : -10);
      return headCenter + 6;

    case PERS_CRAZY: {
      // Random twitches; shaking with laughter while it answers.
      if (react >= 0 && react < 2000) return headCenter + ((react / 300) % 2 ? 10 : -10);
      static unsigned long nextTwitch = 0;
      static int twitchTarget = 90;
      if ((long)(t - nextTwitch) >= 0) {
        twitchTarget = headCenter + (int)random(-15, 16);
        nextTwitch = t + 900 + random(0, 1600);
      }
      return twitchTarget;
    }

    case PERS_KELA: {
      if (isPersonalityForgiven()) {
        // Forgiven: a small happy wiggle after replies, otherwise a calm, gentle sway.
        if (react >= 0 && react < 1500) return headCenter + ((react / 400) % 2 ? 5 : -5);
        return headCenter + (int)lroundf(5.0f * sinf(t / 1100.0f));
      }
      // Naraz: face turned away, peeks back for a moment, turns away again with an HMPH.
      if (react >= 0 && react < 1500) return headCenter - 22;
      if (isChatThinking()) return headCenter - 18;
      unsigned long c = t % KELA_CYCLE_MS;
      if (c < KELA_PEEK_AT) return headCenter - 18;
      if (c < KELA_HMPH_AT) return headCenter - 6;
      return headCenter - 22;
    }

    case PERS_AMMI: {
      // "Nahin nahin": a slow head shake every few seconds while she lectures.
      if (react >= 0 && react < 1500) return headCenter + ((react / 300) % 2 ? 10 : -10);
      unsigned long c = t % 5000;
      if (c < 1600) return headCenter + ((c / 400) % 2 ? 8 : -8);
      return headCenter;
    }

    case PERS_SHAYAR:
      // Slow, dreamy sway, a little livelier after a couplet.
      if (react >= 0 && react < 2000) return headCenter + (int)lroundf(6.0f * sinf(react / 300.0f));
      return headCenter + (int)lroundf(8.0f * sinf(t / 2000.0f));

    case PERS_USTAD:
      if (react >= 0 && react < 1600) {
        if (personalityMoodIs("CORRECT")) return headCenter + ((react / 250) % 2 ? 6 : -6);   // happy wiggle
        if (personalityMoodIs("WRONG"))   return headCenter + ((react / 450) % 2 ? 10 : -10); // slow "no"
        return headCenter + ((react / 500) % 2 ? 4 : -4);
      }
      return headCenter + 4;   // attentive, slightly turned to you

    default:
      return headCenter;
  }
}

// A powered servo keeps drawing current just to hold its angle. The servo runs off the
// ESP32's 5 V pin, so switch its signal off once the head has been still for a moment
// (the metal gears hold it in place) and back on only when it has to move.
#define HEAD_RELEASE_MS 400
static unsigned long lastMoveAt = 0;

void updateHead() {
  if (isSpecialPersonality()) {
    targetHeadAngle = personalityHeadTarget();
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

  if (headAngle == targetHeadAngle) {
    if (headServo.attached() && millis() - lastMoveAt > HEAD_RELEASE_MS) headServo.detach();
    return;
  }
  if (steps == 0) return;

  for (int s = 0; s < steps && headAngle != targetHeadAngle; s++) {
    headAngle += (headAngle < targetHeadAngle) ? 1 : -1;
  }

  if (!headServo.attached()) headServo.attach(SERVO_PIN);
  headServo.write(headAngle);
  lastMoveAt = millis();
}
