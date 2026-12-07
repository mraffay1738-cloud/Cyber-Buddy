#include <Arduino.h>
#include "chat_emotions.h"
#include "config.h"
#include "brain.h"

static ChatEmotion currentChatEmotion = CHAT_NEUTRAL;
static unsigned long chatEmotionSetAt = 0;
static bool chatThinking = false;

void setChatEmotion(ChatEmotion emotion){
    registerInteraction();
    currentChatEmotion = emotion;
    chatEmotionSetAt = millis();
}

void resetChatEmotion(){
    currentChatEmotion = CHAT_NEUTRAL;
}

ChatEmotion getChatEmotion(){
#if CHAT_EMOTION_DURATION_MS > 0
    if (currentChatEmotion != CHAT_NEUTRAL &&
        millis() - chatEmotionSetAt >= CHAT_EMOTION_DURATION_MS) {
        currentChatEmotion = CHAT_NEUTRAL;
    }
#endif
    return currentChatEmotion;
}

void setChatThinking(bool thinking){
    if (thinking) registerInteraction();
    chatThinking = thinking;
}

bool isChatThinking(){
    return chatThinking;
}

bool applyChatEmotionName(const char *name){
    if (name == nullptr) return false;

    struct NamedEmotion { const char *name; ChatEmotion emotion; };
    static const NamedEmotion table[] = {
        { "HAPPY",      CHAT_HAPPY },
        { "SAD",        CHAT_SAD },
        { "ANGRY",      CHAT_ANGRY },
        { "CURIOUS",    CHAT_CURIOUS },
        { "SURPRISED",  CHAT_SURPRISED },
        { "CONFUSED",   CHAT_CONFUSED },
        { "EXCITED",    CHAT_EXCITED },
        { "EMPATHETIC", CHAT_EMPATHETIC },
    };

    if (strcasecmp(name, "NEUTRAL") == 0) {
        registerInteraction();   // a reply is still activity, keep the robot awake
        resetChatEmotion();
        return true;
    }

    for (const NamedEmotion &entry : table) {
        if (strcasecmp(name, entry.name) == 0) {
            setChatEmotion(entry.emotion);
            return true;
        }
    }
    return false;
}
