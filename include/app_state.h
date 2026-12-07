
#ifndef APP_STATE_H
#define APP_STATE_H

#include <Arduino.h>
#include <ESP32Servo.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#include "config.h"

// ================= ENUMS =================

enum EyeDirection
{
    CENTER,
    LEFT,
    RIGHT,
    UP,
    DOWN
};

enum LookState
{
    WAITING,
    LOOKING
};

enum Mood
{
    IDLE,
    HAPPY,
    SAD,
    ANGRY,
    SLEEPING
};

enum HappyAnimationState
{
    HAPPY_START,
    HAPPY_UP,
    HAPPY_DOWN
};

enum SadAnimationState
{
    SAD_START,
    SAD_LOWER,
    SAD_HOLD,
    SAD_RETURN
};

enum AngryAnimationState
{
    ANGRY_START,
    ANGRY_SHAKE,
    ANGRY_HOLD,
    ANGRY_RETURN
};

enum SleepAnimationState
{
    SLEEP_START,
    SLEEP_HALF,
    SLEEP_CLOSED
};

// ================= STRUCTURES =================

struct FloatingZ
{
    int x;
    int y;
    int size;
    bool active;
};

// ================= HARDWARE OBJECTS =================

extern Servo headServo;

extern Adafruit_SSD1306 display;

// ================= MOOD STATES =================

extern EyeDirection currentEyeDirection;
extern LookState currentLookState;
extern Mood currentMood;

extern HappyAnimationState currentHappyAnimation;
extern SadAnimationState currentSadAnimation;
extern AngryAnimationState currentAngryAnimation;
extern SleepAnimationState currentSleepAnimation;

// ================= HEAD VARIABLES =================

extern int headAngle;
extern int targetHeadAngle;

extern const int headCenter;
extern const int headLeft;
extern const int headRight;
extern const int headStepInterval;

// ================= EYE VARIABLES =================

extern const int eyeWidth;
extern const int eyeHeight;
extern const int eyeRadius;

extern int currentEyeHeight;

extern const int leftEyeX;
extern const int rightEyeX;
extern const int eyeY;

extern int eyeOffsetX;
extern int eyeOffsetY;

extern int targetEyeOffsetX;
extern int targetEyeOffsetY;

extern const int eyeStepInterval;

// ================= MOOD TIMING =================

// When the current touch mood (HAPPY / SAD / ANGRY) started.
extern unsigned long moodStartTime;

// ================= HAPPY ANIMATION =================

extern unsigned long lastHappyAnimationTime;
extern const int happyAnimationSpeed;

extern const int happyMoodDuration;

// ================= SAD ANIMATION =================

extern unsigned long lastSadAnimationTime;
extern const int sadAnimationSpeed;
extern const int sadHoldTime;

extern const int sadMoodDuration;

// ================= ANGRY ANIMATION =================

extern unsigned long lastAngryAnimationTime;
extern const int angryShakeSpeed;
extern const int angryShakeDuration;
extern const int angryHoldTime;

extern const int angryMoodDuration;

// ================= SLEEP ANIMATION =================

extern unsigned long lastSleepAnimationTime;
extern const int sleepAnimationSpeed;

extern unsigned long lastInteractionTime;
extern const unsigned long sleepTimeout;

// ================= FLOATING Z VARIABLES =================

extern FloatingZ zList[3];

extern unsigned long lastZSpawnTime;
extern const int zSpawnInterval;
extern const int zStepInterval;

// ================= LOOK VARIABLES =================

extern unsigned long lastLookTime;
extern const int lookInterval;
extern const int lookDuration;

// ================= BLINK VARIABLES =================

extern unsigned long lastBlinkTime;
extern const int blinkInterval;
extern const int blinkDuration;

extern bool isBlinking;

#endif
