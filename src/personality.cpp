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
static bool forgiven = false;        // KELA: the AI said MAAN_GAYA

static Preferences prefs;

void initPersonality() {
#if CONNECTION_MODE == CONNECTION_CLOUD
    // Only the online server can switch modes, so only cloud mode restores one.
    prefs.begin("buddy", true);
    uint8_t saved = prefs.getUChar("persona", PERS_NORMAL);
    forgiven = prefs.getBool("forgiven", false);   // a restart doesn't undo a manao
    prefs.end();
    if (saved <= PERS_KELA) current = (Personality)saved;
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
    forgiven = false;                // Kela Kha Gya always starts out naraz

    prefs.begin("buddy", false);
    prefs.putUChar("persona", (uint8_t)personality);
    prefs.putBool("forgiven", false);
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
        default:         return "NORMAL";
    }
}

bool applyPersonalityName(const char *name) {
    if (name == nullptr) return false;
    static const Personality all[] = { PERS_NORMAL, PERS_GF, PERS_ROAST, PERS_CRAZY, PERS_KELA };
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

void applyPersonalityMood(const char *mood) {
    if (current != PERS_KELA || mood == nullptr || *mood == '\0') return;
    bool now = strcasecmp(mood, "MAAN_GAYA") == 0;
    if (now != forgiven) {
        Serial.println(now ? "[personality] Maan gaya! (forgiven)" : "[personality] Naraz again");
        prefs.begin("buddy", false);       // only written when it changes
        prefs.putBool("forgiven", now);
        prefs.end();
    }
    forgiven = now;
}

bool isPersonalityForgiven() {
    return current == PERS_KELA && forgiven;
}

const char *personalityMoodName() {
    if (current != PERS_KELA) return "";
    return forgiven ? "MAAN_GAYA" : "NARAZ";
}
