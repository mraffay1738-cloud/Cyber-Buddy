#ifndef BRAIN_H
#define BRAIN_H

#include "app_state.h"

void updateBrain();
void randomLook();

// The one place moods change. Leaves the face in a clean state
// (eye height, offsets, blink, animation steps, Zs) and starts the new mood.
void setMood(Mood mood);

// Counts as user activity: restarts the sleep timer and wakes the robot.
void registerInteraction();

#endif
