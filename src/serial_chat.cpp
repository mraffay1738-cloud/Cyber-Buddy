#include <Arduino.h>
#include "serial_chat.h"
#include "backend_client.h"
#include "config.h"

void updateSerialChat()
{
  static char line[CHAT_MESSAGE_MAX_LEN + 1];
  static size_t length = 0;

  while (Serial.available() > 0) {
    char c = (char)Serial.read();

    if (c == '\r' || c == '\n') {
      if (length == 0) continue;     // ignore empty lines and the \n after \r
      line[length] = '\0';
      length = 0;

      Serial.printf("You: %s\n", line);
      sendChatMessage(line);
    }
    else if (length < CHAT_MESSAGE_MAX_LEN) {
      line[length++] = c;
    }
    // characters past the limit are dropped
  }
}
