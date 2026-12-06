#include <Wire.h>
#include "app_state.h"

// ================= HARDWARE OBJECTS =================

Servo headServo;

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

// ================= MOOD STATES =================

EyeDirection currentEyeDirection = CENTER;
LookState currentLookState = WAITING;
Mood currentMood = IDLE;

HappyAnimationState currentHappyAnimation = HAPPY_START;
SadAnimationState currentSadAnimation = SAD_START;
AngryAnimationState currentAngryAnimation = ANGRY_START;
SleepAnimationState currentSleepAnimation = SLEEP_START;

// ================= HEAD VARIABLES =================

int headAngle = 90;
int targetHeadAngle = 90;

const int headCenter = 90;
const int headLeft = 40;
const int headRight = 140;

// ================= EYE VARIABLES =================

const int eyeWidth = 40;
const int eyeHeight = 35;
const int eyeRadius = 5;

int currentEyeHeight = eyeHeight;

const int leftEyeX = 10;
const int rightEyeX = 80;
const int eyeY = 10;

int eyeOffsetX = 0;
int eyeOffsetY = 0;

int targetEyeOffsetX = 0;
int targetEyeOffsetY = 0;

// ================= HAPPY ANIMATION =================

unsigned long lastHappyAnimationTime = 0;
const int happyAnimationSpeed = 120;

unsigned long lastHappyMood = 0;
const int happyMoodDuration = 5000;

// ================= SAD ANIMATION =================

unsigned long lastSadAnimationTime = 0;
const int sadAnimationSpeed = 250;
const int sadHoldTime = 2000;

unsigned long lastSadMood = 0;
const int sadMoodDuration = 5000;

// ================= ANGRY ANIMATION =================

unsigned long lastAngryAnimationTime = 0;
const int angryShakeSpeed = 50;
const int angryHoldTime = 2500;

unsigned long lastAngryMood = 0;
const int angryMoodDuration = 5000;

// ================= SLEEP ANIMATION =================

unsigned long lastSleepAnimationTime = 0;
const int sleepAnimationSpeed = 120;

unsigned long lastInteractionTime = 0;
const unsigned long sleepTimeout = 60000;

// ================= FLOATING Z VARIABLES =================

FloatingZ zList[3];

unsigned long lastZSpawnTime = 0;
const int zSpawnInterval = 1000;

// ================= LOOK VARIABLES =================

unsigned long lastLookTime = 0;

const int lookInterval = 7000;
const int lookDuration = 3000;

// ================= BLINK VARIABLES =================

unsigned long lastBlinkTime = 0;

const int blinkInterval = 3000;
const int blinkDuration = 150;

bool isBlinking = false;
