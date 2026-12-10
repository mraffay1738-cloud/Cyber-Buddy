#include <Arduino.h>
#include <Preferences.h>

#include "personality.h"
#include "config.h"
#include "brain.h"
#include "chat_emotions.h"

static Personality current = PERS_NORMAL;
static unsigned long switchedAt = 0;
static unsigned long reactStartedAt = 0;
static bool reacting = false;

// Moods the AI can pick (string literals, so the network task can compare pointers).
static const char *const MOOD_NAMES[] = {"", "NARAZ", "MAAN_GAYA", "TEACHING", "CORRECT", "WRONG"};
static const uint8_t MOOD_COUNT = sizeof(MOOD_NAMES) / sizeof(MOOD_NAMES[0]);
static uint8_t mood = 0;             // index into MOOD_NAMES

static uint8_t defaultMood(Personality p) {
    if (p == PERS_KELA) return 1;    // NARAZ: Kela Kha Gya always starts out naraz
    if (p == PERS_USTAD) return 3;   // TEACHING
    return 0;
}

static bool moodAllowed(Personality p, uint8_t m) {
    if (p == PERS_KELA) return m == 1 || m == 2;
    if (p == PERS_USTAD) return m >= 3 && m <= 5;
    return m == 0;
}

static Preferences prefs;

void initPersonality() {
#if CONNECTION_MODE == CONNECTION_CLOUD
    // Only the online server can switch modes, so only cloud mode restores one.
    prefs.begin("buddy", true);
    uint8_t saved = prefs.getUChar("persona", PERS_NORMAL);
    uint8_t savedMood = prefs.getUChar("pmood", 0);   // a restart doesn't undo a manao
    prefs.end();
    if (saved <= PERS_USTAD) current = (Personality)saved;
    mood = moodAllowed(current, savedMood) ? savedMood : defaultMood(current);
#endif
    switchedAt = millis();
    if (current != PERS_NORMAL) {
        Serial.printf("[personality] Restored %s mode\n", personalityName(current));
    }
}

void setPersonality(Personality personality) {
    if (personality == current) return;
    current = personality;
    switchedAt = millis();
    reacting = false;
    mood = defaultMood(personality);

    prefs.begin("buddy", false);
    prefs.putUChar("persona", (uint8_t)personality);
    prefs.putUChar("pmood", mood);
    prefs.end();

    // Leave any touch mood, sleep or AI emotion behind.
    resetChatEmotion();
    registerInteraction();
    setMood(IDLE);

    Serial.printf("[personality] %s mode %s\n", personalityName(personality),
                  personality == PERS_NORMAL ? "(touch pads and emotions back on)"
                                             : "on: touch pads, sleep and emotion faces are off");
}

Personality getPersonality() {
    return current;
}

bool isSpecialPersonality() {
    return current != PERS_NORMAL;
}

const char *personalityName(Personality personality) {
    switch (personality) {
        case PERS_GF:    return "GF";
        case PERS_ROAST: return "ROAST";
        case PERS_CRAZY: return "CRAZY";
        case PERS_KELA:  return "KELA";
        case PERS_AMMI:  return "AMMI";
        case PERS_SHAYAR: return "SHAYAR";
        case PERS_USTAD: return "USTAD";
        default:         return "NORMAL";
    }
}

bool applyPersonalityName(const char *name) {
    if (name == nullptr) return false;
    static const Personality all[] = { PERS_NORMAL, PERS_GF, PERS_ROAST, PERS_CRAZY, PERS_KELA,
                                       PERS_AMMI, PERS_SHAYAR, PERS_USTAD };
    for (Personality p : all) {
        if (strcasecmp(name, personalityName(p)) == 0) {
            setPersonality(p);
            return true;
        }
    }
    return false;
}

void personalityReact() {
    reacting = true;
    reactStartedAt = millis();
    registerInteraction();
}

long personalityReactAge() {
    if (!reacting) return -1;
    unsigned long age = millis() - reactStartedAt;
    if (age >= PERSONALITY_REACT_MS) {
        reacting = false;
        return -1;
    }
    return (long)age;
}

unsigned long personalitySwitchAge() {
    return millis() - switchedAt;
}

void applyPersonalityMood(const char *name) {
    if (name == nullptr || *name == '\0') return;
    for (uint8_t m = 1; m < MOOD_COUNT; m++) {
        if (strcasecmp(name, MOOD_NAMES[m]) != 0) continue;
        if (!moodAllowed(current, m) || m == mood) return;
        mood = m;
        Serial.printf("[personality] Mood: %s\n", MOOD_NAMES[m]);
        prefs.begin("buddy", false);       // only written when it changes
        prefs.putUChar("pmood", m);
        prefs.end();
        return;
    }
}

bool isPersonalityForgiven() {
    return current == PERS_KELA && mood == 2;
}

bool personalityMoodIs(const char *name) {
    return name != nullptr && strcasecmp(name, MOOD_NAMES[mood]) == 0 && mood != 0;
}

const char *personalityMoodName() {
    return MOOD_NAMES[mood];
}
