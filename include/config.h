
#ifndef CONFIG_H
#define CONFIG_H

// OLED Configuration
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64

// I2C Configuration
#define OLED_SDA 21
#define OLED_SCL 22

// Servo Configuration
#define SERVO_PIN 18

// Touch Sensor Configuration
#define HAPPY_TOUCH_PIN T5
#define SAD_TOUCH_PIN T4
#define ANGRY_TOUCH_PIN T0

// At boot each pad's untouched reading is averaged to get a baseline.
// A pad counts as touched when its reading drops below
// baseline * TOUCH_THRESHOLD_PERCENT / 100.
// Don't touch the pads for the first moment after power-on.
#define TOUCH_THRESHOLD_PERCENT 65
#define TOUCH_CALIBRATION_SAMPLES 32
// A pad must stay in its new state this long before it counts (debounce).
#define TOUCH_DEBOUNCE_MS 30

// Set to 1 to print raw touch readings and thresholds to Serial every 500 ms.
#define DEBUG_TOUCH 0

// Set to 1 to cycle through the chat emotions every 3 s (for testing faces).
#define CHAT_DEMO 0

// How long a chat emotion stays on screen before it fades back to neutral.
// 0 = stay until resetChatEmotion() is called.
#define CHAT_EMOTION_DURATION_MS 8000

// ================= NETWORK =================
// Wi-Fi name/password, backend URL and token live in secrets.h (not committed).

#define FIRMWARE_VERSION "2.0.0"

// Where the AI lives:
//   CONNECTION_LOCAL: the Python server in server/ on your laptop (HTTP, same Wi-Fi only).
//   CONNECTION_CLOUD: the online Cyber Buddy web platform (secure WebSocket, works from
//                     any Wi-Fi, and the website shows the robot live). Needs the CLOUD_*
//                     values in secrets.h.
#define CONNECTION_LOCAL 1
#define CONNECTION_CLOUD 2
#ifndef CONNECTION_MODE
#define CONNECTION_MODE CONNECTION_CLOUD   // CONNECTION_LOCAL = old laptop server in server/
#endif

// ---- Cloud mode only ----
// After a lost connection the robot waits CLOUD_RECONNECT_MIN_MS, then twice as long
// after each failure, up to CLOUD_RECONNECT_MAX_MS. A sleeping free server is reached
// this way without anyone opening the website.
#define CLOUD_RECONNECT_MIN_MS 2000
#define CLOUD_RECONNECT_MAX_MS 60000
// WebSocket ping; after 2 missing answers the connection counts as dead and is rebuilt.
#define CLOUD_PING_INTERVAL_MS 15000
#define CLOUD_PONG_TIMEOUT_MS 8000
// Free hosts (Render Free) sleep after 15 min without web requests. The robot pings
// /api/health this often to keep the server awake. 0 = off (paid host or VPS).
#define CLOUD_KEEP_AWAKE_MIN 10

// How long setup() waits for Wi-Fi before starting anyway (it keeps retrying).
// Phone hotspots can take ~10-15 s to accept a quickly restarted ESP32.
#define WIFI_CONNECT_TIMEOUT_MS 25000
// How often to nudge a reconnect while Wi-Fi stays down (auto-reconnect does most of the work).
#define WIFI_RETRY_INTERVAL_MS 30000
// Lower transmit power = smaller current spikes. Helps prevent brownout resets
// while the servo is powered from the ESP32's 5V pin.
// 11 dBm is plenty indoors (the robot sees about -30 to -45 dBm) and draws less per burst.
#define WIFI_TX_POWER WIFI_POWER_11dBm

// Free AI models can be slow; give up after this long.
#define BACKEND_TIMEOUT_MS 30000
// Longest message / reply the ESP32 will handle (backend limit is 500).
#define CHAT_MESSAGE_MAX_LEN 500
#define CHAT_REPLY_MAX_LEN 1024

#endif
