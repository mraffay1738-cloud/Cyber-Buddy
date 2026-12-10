#include <Arduino.h>
#include "brain.h"
#include "app_state.h"
#include "animations.h"
#include "chat_emotions.h"
#include "personality.h"

static void clearFloatingZs()
{
  for (int i = 0; i < 3; i++) {
    zList[i].active = false;
  }
}

void setMood(Mood mood)
{
  // ---- leave whatever we were doing ----
  resetEyePosition();
  currentEyeHeight = eyeHeight;
  isBlinking = false;
  lastBlinkTime = millis();
  clearFloatingZs();

  currentHappyAnimation = HAPPY_START;
  currentSadAnimation = SAD_START;
  currentAngryAnimation = ANGRY_START;
  currentSleepAnimation = SLEEP_START;

  // ---- enter the new mood ----
  currentMood = mood;
  moodStartTime = millis();

  if (mood == SLEEPING) {
    resetChatEmotion();
    lastZSpawnTime = millis();
  }
}

void registerInteraction()
{
  lastInteractionTime = millis();
  if (currentMood == SLEEPING) {
    setMood(IDLE);
  }
}

static unsigned long moodDuration(Mood mood)
{
  switch (mood) {
    case HAPPY: return happyMoodDuration;
    case SAD:   return sadMoodDuration;
    case ANGRY: return angryMoodDuration;
    default:    return 0;   // IDLE and SLEEPING don't time out by themselves
  }
}

void updateBrain()
{
  // Personality modes: no touch moods, no looking around, no sleep. The mode's
  // own face and head movement (face.cpp, head.cpp) take over completely.
  if (isSpecialPersonality()) {
    if (currentMood != IDLE) setMood(IDLE);
    lastInteractionTime = millis();
    return;
  }

  if (currentMood == IDLE) {
    randomLook();
  }

  unsigned long duration = moodDuration(currentMood);
  if (duration > 0 && millis() - moodStartTime > duration) {
    setMood(IDLE);
  }

  if (currentMood != SLEEPING && millis() - lastInteractionTime > sleepTimeout) {
    setMood(SLEEPING);
  }
}

void randomLook() {
  if (currentLookState == WAITING) {
    if (millis() - lastLookTime >= lookInterval) {
      currentEyeDirection = (EyeDirection) random(1, 5);
      currentLookState = LOOKING;
      lastLookTime = millis();
    }
  }
  else if (currentLookState == LOOKING) {
    if (millis() - lastLookTime >= lookDuration) {
      currentEyeDirection = CENTER;
      currentLookState = WAITING;
      lastLookTime = millis();
    }
  }
}
