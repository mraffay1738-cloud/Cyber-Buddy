#ifndef BACKEND_CLIENT_H
#define BACKEND_CLIENT_H

// Talks to the Cyber Buddy backend (POST /chat).
//
// Requests run in a background FreeRTOS task, so the OLED, touch pads and
// servo keep working while the AI is thinking. Results are handed back to
// loop() through updateBackendClient(), which applies the emotion with the
// existing setChatEmotion() / resetChatEmotion().

// Call once in setup().
void initBackendClient();

// Queues a message for the backend. Returns false (and prints why) if a
// request is already in progress or Wi-Fi is down.
bool sendChatMessage(const char *message);

// True while waiting for a reply.
bool isBackendBusy();

// Call every loop(): prints the reply and shows the emotion when it arrives.
void updateBackendClient();

#endif
