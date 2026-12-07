#include <Arduino.h>
#include "app_state.h"
#include "head.h"
#include "timing.h"

void updateHead() {
  switch (currentEyeDirection) {
    case LEFT:  targetHeadAngle = headLeft;   break;
    case RIGHT: targetHeadAngle = headRight;  break;
    default:    targetHeadAngle = headCenter; break;
  }

  static unsigned long lastHeadStep = 0;
  int steps = stepsDue(lastHeadStep, headStepInterval);
  if (steps == 0 || headAngle == targetHeadAngle) return;

  for (int s = 0; s < steps && headAngle != targetHeadAngle; s++) {
    headAngle += (headAngle < targetHeadAngle) ? 1 : -1;
  }

  headServo.write(headAngle);
}
