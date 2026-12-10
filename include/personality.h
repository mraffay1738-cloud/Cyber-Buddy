#ifndef PERSONALITY_H
#define PERSONALITY_H

// Cyber Buddy's personalities. The owner switches them on the website; the server
// sends "set_personality" and the robot stays in that mode until it is switched again
// (it is saved in flash, so it survives a reboot).
//
//   PERS_NORMAL  the original companion: touch moods, sleep, the 9 AI emotion faces.
//   PERS_GF      GF mode: heart eyes, blushing, floating hearts, gentle head sway.
//   PERS_ROAST   Roast mode: side-eye, smirk, flames, sunglasses after each burn.
//   PERS_CRAZY   Crazy mode: spinning spiral eyes, toothy grin, glitches, twitchy head.
//
// In every mode except NORMAL the touch pads, sleep and the emotion faces are off:
// the mode's own face is always shown. Names match backend/app/personalities.py.

enum Personality {
    PERS_NORMAL,
    PERS_GF,
    PERS_ROAST,
    PERS_CRAZY
};

// How long the face "reacts" after an AI reply arrives (wink, sunglasses, laughing).
#define PERSONALITY_REACT_MS 3500
// The iris-wipe transition shown when the mode changes.
#define PERSONALITY_INTRO_MS 900

// Loads the saved mode (call once in setup(), before the network starts).
void initPersonality();

void setPersonality(Personality personality);
Personality getPersonality();
bool isSpecialPersonality();            // any mode except NORMAL

// "NORMAL", "GF", "ROAST", "CRAZY" (case-insensitive). Returns false for unknown names.
bool applyPersonalityName(const char *name);
const char *personalityName(Personality personality);

// An AI reply arrived in a special mode: play the mode's reaction.
void personalityReact();
// Milliseconds since the reaction started, or -1 when none is playing.
long personalityReactAge();
// Milliseconds since the mode last changed (drives the transition).
unsigned long personalitySwitchAge();

#endif
