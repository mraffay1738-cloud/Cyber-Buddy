#ifndef CHAT_EMOTIONS_H
#define CHAT_EMOTIONS_H

enum ChatEmotion {
    CHAT_NEUTRAL,
    CHAT_HAPPY,
    CHAT_SAD,
    CHAT_ANGRY,
    CHAT_CURIOUS,
    CHAT_SURPRISED,
    CHAT_CONFUSED,
    CHAT_EXCITED,
    CHAT_EMPATHETIC
};

extern ChatEmotion currentChatEmotion;

void setChatEmotion(ChatEmotion emotion);
void resetChatEmotion();
ChatEmotion getChatEmotion();

#endif