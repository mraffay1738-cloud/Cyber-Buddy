#ifndef BACKEND_CLIENT_H
#define BACKEND_CLIENT_H

// Talks to the AI server. Which server depends on CONNECTION_MODE in config.h:
//   CONNECTION_LOCAL -> backend_client.cpp: HTTP POST /chat to the laptop server (server/).
//   CONNECTION_CLOUD -> cloud_link.cpp: secure WebSocket to the online web platform,
//                       with heartbeats, live status and website chat.
//
// Both run the network in a background FreeRTOS task, so the OLED, touch pads
// and servo keep working while the AI is thinking. Results are handed back to
// loop() through updateBackendClient(), which applies the emotion with the
// existing setChatEmotion() / resetChatEmotion().

// Call once in setup().
void initBackendClient();

// Queues a message for the AI. Returns false (and prints why) if a request is
// already in progress or there is no connection.
bool sendChatMessage(const char *message);

// True while waiting for a reply.
bool isBackendBusy();

// Call every loop(): prints the reply and shows the emotion when it arrives.
void updateBackendClient();

#endif
