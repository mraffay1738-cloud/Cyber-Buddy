#include "chat_emotions.h"

ChatEmotion currentChatEmotion = CHAT_NEUTRAL;

void setChatEmotion(ChatEmotion emotion){
    currentChatEmotion = emotion;
}

void resetChatEmotion(){
    currentChatEmotion = CHAT_NEUTRAL;
}

ChatEmotion getChatEmotion(){
    return currentChatEmotion;
}