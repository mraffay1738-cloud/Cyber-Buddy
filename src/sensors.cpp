#include <Arduino.h>
#include "sensors.h"
#include "app_state.h"
#include "brain.h"
#include "personality.h"

struct TouchPad
{
  const char *name;
  uint8_t pin;
  Mood mood;

  uint16_t threshold;       // touched when reading < threshold
  bool stableTouched;       // debounced state
  bool rawTouched;          // last raw state
  unsigned long rawChangedAt;
};

static TouchPad pads[] = {
  { "HAPPY", HAPPY_TOUCH_PIN, HAPPY, 0, false, false, 0 },
  { "SAD",   SAD_TOUCH_PIN,   SAD,   0, false, false, 0 },
  { "ANGRY", ANGRY_TOUCH_PIN, ANGRY, 0, false, false, 0 },
};

static const int PAD_COUNT = sizeof(pads) / sizeof(pads[0]);

void initSensors()
{
  for (int i = 0; i < PAD_COUNT; i++) {
    uint32_t sum = 0;
    for (int s = 0; s < TOUCH_CALIBRATION_SAMPLES; s++) {
      sum += touchRead(pads[i].pin);
      delay(2);
    }
    uint32_t baseline = sum / TOUCH_CALIBRATION_SAMPLES;
    pads[i].threshold = (uint16_t)(baseline * TOUCH_THRESHOLD_PERCENT / 100);

    Serial.printf("Touch %s: baseline %lu, threshold %u\n",
                  pads[i].name, (unsigned long)baseline, pads[i].threshold);
  }
}

// Returns true once, on the moment a pad becomes (debounced) touched.
static bool pressedNow(TouchPad &pad, uint16_t reading)
{
  bool raw = reading < pad.threshold;
  unsigned long now = millis();

  if (raw != pad.rawTouched) {
    pad.rawTouched = raw;
    pad.rawChangedAt = now;
  }

  if (raw != pad.stableTouched && now - pad.rawChangedAt >= TOUCH_DEBOUNCE_MS) {
    pad.stableTouched = raw;
    return raw;   // only a new touch triggers, not a release
  }
  return false;
}

void readSensors()
{
  uint16_t readings[PAD_COUNT];
  for (int i = 0; i < PAD_COUNT; i++) {
    readings[i] = touchRead(pads[i].pin);
  }

#if DEBUG_TOUCH
  static unsigned long lastDebug = 0;
  if (millis() - lastDebug >= 500) {
    for (int i = 0; i < PAD_COUNT; i++) {
      Serial.printf("%s: %u/%u  ", pads[i].name, readings[i], pads[i].threshold);
    }
    Serial.println();
    lastDebug = millis();
  }
#endif

  for (int i = 0; i < PAD_COUNT; i++) {
    if (!pressedNow(pads[i], readings[i])) continue;
    // Personality modes switch the pads off (still read above, so the debounce
    // state stays right and a finger already on a pad doesn't fire on exit).
    if (isSpecialPersonality()) continue;

    bool wasSleeping = (currentMood == SLEEPING);
    registerInteraction();       // restarts the sleep timer, wakes if asleep
    if (!wasSleeping) {          // a touch while asleep only wakes the robot
      setMood(pads[i].mood);
    }
  }
}
