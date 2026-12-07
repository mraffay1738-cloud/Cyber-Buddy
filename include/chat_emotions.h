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

// Shows a chat emotion. Counts as interaction, so it wakes the robot and
// restarts the sleep timer. Fades back to neutral after
// CHAT_EMOTION_DURATION_MS (see config.h).
void setChatEmotion(ChatEmotion emotion);
void resetChatEmotion();
ChatEmotion getChatEmotion();

// Applies an emotion name from the backend ("HAPPY", "SAD", ... "NEUTRAL").
// NEUTRAL calls resetChatEmotion(). Unknown names are ignored.
// Returns true if the name was recognised.
bool applyChatEmotionName(const char *name);

// "Thinking" is shown while waiting for the AI to reply. It is a flag, not a
// ChatEmotion, so it can't time out in the middle of a slow request.
// Turning it on counts as interaction (wakes the robot).
void setChatThinking(bool thinking);
bool isChatThinking();

#endif
