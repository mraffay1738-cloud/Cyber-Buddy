#include <Arduino.h>
#include "app_state.h"
#include "head.h"

void updateHead() {
  switch (currentEyeDirection) {
    case LEFT:
      targetHeadAngle = headCenter - 30;
      break;

    case RIGHT:
      targetHeadAngle = headCenter + 30;
      break;

    default:
      targetHeadAngle = headCenter;
      break;
  }

  if (headAngle < targetHeadAngle)
    headAngle++;
  else if (headAngle > targetHeadAngle)
    headAngle--;

  headServo.write(headAngle);
}