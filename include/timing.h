#ifndef TIMING_H
#define TIMING_H

#include <Arduino.h>

// Returns how many fixed-length steps of `interval` ms are due since `last`,
// and advances `last` by that many steps. Lets animations move at the same
// speed no matter how fast loop() runs. Capped so a long stall doesn't
// produce a huge jump.
inline int stepsDue(unsigned long &last, unsigned long interval, int maxSteps = 10)
{
  unsigned long now = millis();
  unsigned long elapsed = now - last;
  if (elapsed < interval) return 0;

  unsigned long steps = elapsed / interval;
  if (steps > (unsigned long)maxSteps) {
    last = now;
    return maxSteps;
  }
  last += steps * interval;
  return (int)steps;
}

#endif
