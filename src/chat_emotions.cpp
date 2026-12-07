#include <Arduino.h>
#include "chat_emotions.h"
#include "config.h"
#include "brain.h"

static ChatEmotion currentChatEmotion = CHAT_NEUTRAL;
static unsigned long chatEmotionSetAt = 0;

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
