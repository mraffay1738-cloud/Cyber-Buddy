#include <Arduino.h>
#include "app_state.h"
#include "face.h"
#include "expression_controller.h"
#include "wifi_manager.h"
#include "personality.h"
#include "chat_emotions.h"

// Set to 1 to print the expression name in the top-left corner (debug only).
#define SHOW_EXPRESSION_LABEL 0

/* =====================================================================
 *  Small drawing helpers (128x64 SSD1306, Adafruit_GFX)
 * ===================================================================== */

// Eye centre positions follow your existing eyeX / eyeOffset variables,
// so the look-around movement keeps working on every face.
static int faceCX(bool left) { return (int)((left ? leftEyeX : rightEyeX) + eyeOffsetX + eyeWidth / 2); }
static int faceCY()          { return (int)(eyeY + eyeOffsetY + eyeHeight / 2); }
static int mouthY()          { int y = (int)(eyeY + eyeHeight) + 4; return y > 56 ? 56 : y; }

// Curved line from (cx-halfW) to (cx+halfW). depth > 0 = smile (U), depth < 0 = frown (n).
static void drawCurve(int cx, int y0, int halfW, int depth, int thick) {
    if (halfW < 1) return;
    for (int dx = -halfW; dx <= halfW; dx++) {
        long t = ((long)dx * dx * 1000L) / ((long)halfW * halfW);   // 0..1000
        int y = y0 + (int)((long)depth * (1000L - t) / 1000L);
        display.fillRect(cx + dx, y, 1, thick, WHITE);
    }
}

// 2-pixel thick line (eyebrows)
static void drawBrow(int x1, int y1, int x2, int y2) {
    display.drawLine(x1, y1, x2, y2, WHITE);
    display.drawLine(x1, y1 + 1, x2, y2 + 1, WHITE);
}

// Eye with a pupil and a shine dot -> looks "alive"
static void drawGlossyEye(int cx, int cy, int w, int h, int r, int px, int py, int pr) {
    display.fillRoundRect(cx - w / 2, cy - h / 2, w, h, r, WHITE);
    display.fillCircle(cx + px, cy + py, pr, BLACK);
    int hr = pr / 3;
    if (hr < 1) hr = 1;
    display.fillCircle(cx + px - pr / 3, cy + py - pr / 3, hr, WHITE);
}

// Four-point twinkle
static void drawSparkle(int x, int y, int r) {
    display.drawLine(x - r, y, x + r, y, WHITE);
    display.drawLine(x, y - r, x, y + r, WHITE);
}

static void drawHeart(int cx, int cy, int r) {
    display.fillCircle(cx - r, cy, r, WHITE);
    display.fillCircle(cx + r, cy, r, WHITE);
    display.fillTriangle(cx - 2 * r, cy + 1, cx + 2 * r, cy + 1, cx, cy + 3 * r, WHITE);
}

/* =====================================================================
 *  Wi-Fi status icon (top-left corner)
 * ===================================================================== */

// 11 x 8 Wi-Fi symbol, one row per entry. Bit 10 is the leftmost pixel.
static const uint16_t WIFI_ICON[8] = {
    0b00111111100,
    0b01000000010,
    0b10011111001,
    0b00100000100,
    0b00001110000,
    0b00010001000,
    0b00000000000,
    0b00000100000,
};

// Connected: the Wi-Fi symbol. Not connected: the same symbol plus a small "x".
// A black patch goes behind it so a moving eye or sparkle never hides it.
static void drawWifiStatus() {
    bool connected = isWifiConnected();
    display.fillRect(0, 0, connected ? 12 : 18, 9, BLACK);

    for (int row = 0; row < 8; row++) {
        for (int col = 0; col < 11; col++) {
            if (WIFI_ICON[row] & (1 << (10 - col))) display.drawPixel(col, row, WHITE);
        }
    }

    if (!connected) {
        display.drawLine(12, 3, 16, 7, WHITE);
        display.drawLine(16, 3, 12, 7, WHITE);
    }
}

/* =====================================================================
 *  Label (debug)
 * ===================================================================== */

void drawExpressionLabel() {
#if SHOW_EXPRESSION_LABEL
    display.setTextSize(1);
    display.setTextColor(WHITE);
    display.setCursor(20, 0);   // right of the Wi-Fi icon

    switch (expressionToDisplay) {
        case EXPR_IDLE: display.print("IDLE"); break;
        case EXPR_HAPPY: display.print("HAPPY"); break;
        case EXPR_SAD: display.print("SAD"); break;
        case EXPR_ANGRY: display.print("ANGRY"); break;
        case EXPR_SLEEPING: display.print("SLEEPING"); break;
        case EXPR_CURIOUS: display.print("CURIOUS"); break;
        case EXPR_SURPRISED: display.print("SURPRISED"); break;
        case EXPR_CONFUSED: display.print("CONFUSED"); break;
        case EXPR_EXCITED: display.print("EXCITED"); break;
        case EXPR_EMPATHETIC: display.print("EMPATHETIC"); break;
        case EXPR_THINKING: display.print("THINKING"); break;
        case EXPR_GF: display.print("GF"); break;
        case EXPR_ROAST: display.print("ROAST"); break;
        case EXPR_CRAZY: display.print("CRAZY"); break;
        case EXPR_KELA: display.print("KELA"); break;
        case EXPR_AMMI: display.print("AMMI"); break;
        case EXPR_SHAYAR: display.print("SHAYAR"); break;
        case EXPR_USTAD: display.print("USTAD"); break;
    }
#endif
}

void drawFloatingZs();
void drawEyes(int width, int height);
void idleFace();
void happyFace();
void sadFace();
void angryFace();
void sleepingFace();
void curiousFace();
void surprisedFace();
void confusedFace();
void excitedFace();
void empatheticFace();
void thinkingFace();
void gfFace();
void roastFace();
void crazyFace();
void kelaFace();
void ammiFace();
void shayarFace();
void ustadFace();
static void drawIrisWipe(unsigned long age);

void updateFace() {
    display.clearDisplay();

    if (expressionToDisplay == EXPR_IDLE) idleFace();
    else if (expressionToDisplay == EXPR_HAPPY) happyFace();
    else if (expressionToDisplay == EXPR_SAD) sadFace();
    else if (expressionToDisplay == EXPR_ANGRY) angryFace();
    else if (expressionToDisplay == EXPR_SLEEPING) sleepingFace();
    else if (expressionToDisplay == EXPR_CURIOUS) curiousFace();
    else if (expressionToDisplay == EXPR_SURPRISED) surprisedFace();
    else if (expressionToDisplay == EXPR_CONFUSED) confusedFace();
    else if (expressionToDisplay == EXPR_EXCITED) excitedFace();
    else if (expressionToDisplay == EXPR_EMPATHETIC) empatheticFace();
    else if (expressionToDisplay == EXPR_THINKING) thinkingFace();
    else if (expressionToDisplay == EXPR_GF) gfFace();
    else if (expressionToDisplay == EXPR_ROAST) roastFace();
    else if (expressionToDisplay == EXPR_CRAZY) crazyFace();
    else if (expressionToDisplay == EXPR_KELA) kelaFace();
    else if (expressionToDisplay == EXPR_AMMI) ammiFace();
    else if (expressionToDisplay == EXPR_SHAYAR) shayarFace();
    else if (expressionToDisplay == EXPR_USTAD) ustadFace();

    // A new personality opens like an iris (also back to normal, and at boot).
    unsigned long switchAge = personalitySwitchAge();
    if (switchAge < PERSONALITY_INTRO_MS) drawIrisWipe(switchAge);

    drawWifiStatus();
    drawExpressionLabel();

    display.display();
}

/* =====================================================================
 *  Faces
 * ===================================================================== */

void drawEyes(int width, int height) {
    int drawY = eyeY + eyeOffsetY + (eyeHeight - height) / 2;
    display.fillRoundRect(leftEyeX + eyeOffsetX, drawY, width, height, eyeRadius, WHITE);
    display.fillRoundRect(rightEyeX + eyeOffsetX, drawY, width, height, eyeRadius, WHITE);
}

// IDLE: clean rounded eyes (blink-able) + tiny friendly smile
void idleFace() {
    drawEyes(eyeWidth, currentEyeHeight);
    drawCurve(64, mouthY(), 7, 3, 2);
}

// HAPPY: smiling "^ ^" eyes, rosy cheeks, wide smile, gentle bounce
void happyFace() {
    int bob = (int)(1.5f * sinf(millis() / 280.0f));
    int cxL = faceCX(true), cxR = faceCX(false), cy = faceCY() + bob;
    int r = eyeWidth * 38 / 100;

    for (int k = 0; k < 2; k++) {
        int cx = k ? cxR : cxL;
        display.fillCircle(cx, cy, r, WHITE);
        display.fillCircle(cx, cy + 9, r, BLACK);       // cut the bottom -> arch
    }

    // cheeks (three small slashes under each eye)
    for (int i = 0; i < 3; i++) {
        display.drawLine(cxL - 12 + i * 4, cy + 16, cxL - 10 + i * 4, cy + 13, WHITE);
        display.drawLine(cxR - 2 + i * 4,  cy + 16, cxR + i * 4,      cy + 13, WHITE);
    }

    drawCurve(64, cy + 14, 13, 7, 3);                   // big smile
}

// SAD: drooping outer lids, falling tear, small frown
void sadFace() {
    int drawY = eyeY + eyeOffsetY + (eyeHeight - currentEyeHeight) / 2;
    int lx = leftEyeX + eyeOffsetX, rx = rightEyeX + eyeOffsetX;
    int drop = currentEyeHeight * 55 / 100;

    display.fillRoundRect(lx, drawY, eyeWidth, currentEyeHeight, eyeRadius, WHITE);
    display.fillRoundRect(rx, drawY, eyeWidth, currentEyeHeight, eyeRadius, WHITE);

    display.fillTriangle(lx, drawY, lx + eyeWidth, drawY, lx, drawY + drop, BLACK);
    display.fillTriangle(rx, drawY, rx + eyeWidth, drawY, rx + eyeWidth, drawY + drop, BLACK);

    // tear sliding down from the left eye
    int tx = lx + 9;
    int ty = drawY + currentEyeHeight + (int)((millis() / 90) % 14);
    if (ty < 61) {
        display.fillCircle(tx, ty, 2, WHITE);
        display.fillTriangle(tx - 2, ty, tx + 2, ty, tx, ty - 5, WHITE);
    }

    drawCurve(64, mouthY() + 4, 10, -4, 2);             // frown
}

// ANGRY: sharp inner-down lids, trembling eyes, jagged mouth
void angryFace() {
    int drawY = eyeY + eyeOffsetY + (eyeHeight - currentEyeHeight) / 2;
    int lx = leftEyeX + eyeOffsetX, rx = rightEyeX + eyeOffsetX;   // shake comes from eyeOffsetX
    int drop = currentEyeHeight * 60 / 100;

    display.fillRoundRect(lx, drawY, eyeWidth, currentEyeHeight, eyeRadius, WHITE);
    display.fillRoundRect(rx, drawY, eyeWidth, currentEyeHeight, eyeRadius, WHITE);

    display.fillTriangle(lx, drawY, lx + eyeWidth, drawY, lx + eyeWidth, drawY + drop, BLACK);
    display.fillTriangle(rx, drawY, rx + eyeWidth, drawY, rx, drawY + drop, BLACK);

    // zig-zag mouth
    int my = mouthY();
    for (int i = 0; i < 6; i++) {
        int y1 = my + ((i % 2) ? 0 : 4);
        int y2 = my + ((i % 2) ? 4 : 0);
        display.drawLine(46 + i * 6, y1, 52 + i * 6, y2, WHITE);
        display.drawLine(46 + i * 6, y1 + 1, 52 + i * 6, y2 + 1, WHITE);
    }
}

// SLEEPING: relaxed closed eyes, breathing mouth, floating Zs
void sleepingFace() {
    if (currentSleepAnimation != SLEEP_CLOSED) {
        drawEyes(eyeWidth, currentEyeHeight);            // eyes still closing
    } else {
        int cxL = faceCX(true), cxR = faceCX(false), cy = faceCY();
        int hw = eyeWidth / 2 - 4;
        drawCurve(cxL, cy, hw, 6, 3);
        drawCurve(cxR, cy, hw, 6, 3);
    }

    int br = 3 + (int)lroundf(sinf(millis() / 700.0f));  // 2..4 -> breathing
    display.drawCircle(64, mouthY() + 3, br, WHITE);

    drawFloatingZs();
}

// AI CHAT EXPRESSIONS

// CURIOUS: one big raised eye, one smaller eye, raised brow, wandering pupils
void curiousFace() {
    int cxL = faceCX(true), cxR = faceCX(false), cy = faceCY();
    int look = (int)(3.0f * sinf(millis() / 600.0f));

    drawGlossyEye(cxL, cy + 4, 36, 26, 10, look, -2, 6);
    drawGlossyEye(cxR, cy - 6, 40, 34, 12, look, -2, 8);

    int by = cy - 6 - 17 - 5;                            // above the big eye
    drawBrow(cxR - 13, by, cxR + 13, by - 3);

    drawBrow(56, 55, 72, 52);                            // small lopsided mouth
}

// SURPRISED: huge round eyes, tiny pupils, high brows, "O" mouth
void surprisedFace() {
    int cxL = faceCX(true), cxR = faceCX(false), cy = faceCY() - 1;

    display.fillRoundRect(cxL - 18, cy - 20, 36, 40, 18, WHITE);
    display.fillRoundRect(cxR - 18, cy - 20, 36, 40, 18, WHITE);
    display.fillCircle(cxL, cy + 1, 4, BLACK);
    display.fillCircle(cxR, cy + 1, 4, BLACK);
    display.drawPixel(cxL - 1, cy, WHITE);
    display.drawPixel(cxR - 1, cy, WHITE);

    drawCurve(cxL, cy - 24, 13, -3, 2);                  // raised brows
    drawCurve(cxR, cy - 24, 13, -3, 2);

    int mr = 5 + (int)lroundf(sinf(millis() / 120.0f));  // mouth pops 4..6
    display.fillCircle(64, 55, mr, WHITE);
    display.fillCircle(64, 55, mr - 2, BLACK);
}

// CONFUSED: mismatched eyes, one brow up / one down, wavy mouth, darting pupils
void confusedFace() {
    int cxL = faceCX(true), cxR = faceCX(false), cy = faceCY();
    unsigned long t = millis();
    int px = (int)(4.0f * sinf(t / 400.0f));

    drawGlossyEye(cxL, cy - 2, 38, 30, 9, px, 0, 7);
    drawGlossyEye(cxR, cy + 4, 30, 20, 7, px, 0, 5);

    int topL = cy - 2 - 15 - 5;
    drawCurve(cxL, topL, 13, -3, 2);                     // raised brow (left)
    int topR = cy + 4 - 10 - 4;
    drawBrow(cxR - 12, topR + 1, cxR + 12, topR - 3);    // lowered brow (right)

    for (int dx = -14; dx <= 14; dx++) {                 // animated squiggle mouth
        int y = 55 + (int)(2.5f * sinf(dx * 0.45f + t / 160.0f));
        display.fillRect(64 + dx, y, 1, 2, WHITE);
    }
}

// EXCITED: big glossy eyes, open smile, bouncing, twinkling sparkles
void excitedFace() {
    unsigned long t = millis();
    int dy = (int)(2.5f * sinf(t / 90.0f));
    int sr = 2 + (int)((t / 150) % 3);
    int cxL = faceCX(true), cxR = faceCX(false), ey = faceCY() - 10 + dy;

    for (int k = 0; k < 2; k++) {
        int cx = k ? cxR : cxL;
        display.fillRoundRect(cx - 18, ey - 16, 36, 32, 14, WHITE);
        display.fillCircle(cx, ey + 1, 9, BLACK);
        display.fillCircle(cx - 4, ey - 5, 4, WHITE);
        display.fillCircle(cx + 4, ey + 5, 2, WHITE);
    }

    display.fillCircle(64, ey + 22, 13, WHITE);          // open mouth (half disc)
    display.fillRect(51, ey + 9, 27, 13, BLACK);

    drawSparkle(5, 8, sr);
    drawSparkle(123, 8, sr);
    drawSparkle(8, 46, 6 - sr);
    drawSparkle(120, 46, 6 - sr);
}

// EMPATHETIC: soft glassy eyes, caring brows, gentle smile, pulsing heart
void empatheticFace() {
    int cxL = faceCX(true), cxR = faceCX(false), cy = faceCY();

    drawGlossyEye(cxL, cy + 1, 40, 26, 12, 0, 3, 8);
    drawGlossyEye(cxR, cy + 1, 40, 26, 12, 0, 3, 8);

    int top = cy + 1 - 13;                               // soft drooping outer lids
    display.fillTriangle(cxL - 20, top, cxL, top, cxL - 20, top + 6, BLACK);
    display.fillTriangle(cxR + 20, top, cxR, top, cxR + 20, top + 6, BLACK);

    drawBrow(cxL - 16, top - 2, cxL + 14, top - 7);      // inner ends higher = sympathetic
    drawBrow(cxR - 14, top - 7, cxR + 16, top - 2);

    drawCurve(64, cy + 17, 9, 4, 2);                     // gentle smile

    int hr = 2 + (sinf(millis() / 250.0f) > 0.4f ? 1 : 0);
    drawHeart(64, 20, hr);
}

// THINKING: pupils glance up and drift side to side, one raised brow,
// and a "typing" mouth of three dots that light up one after another.
void thinkingFace() {
    int cxL = faceCX(true), cxR = faceCX(false), cy = faceCY() + 2;
    unsigned long t = millis();
    int px = (int)lroundf(4.0f * sinf(t / 700.0f));    // slow side-to-side drift

    drawGlossyEye(cxL, cy, 36, 26, 10, px, -5, 6);
    drawGlossyEye(cxR, cy, 36, 26, 10, px, -5, 6);

    drawBrow(cxL - 12, cy - 18, cxL + 12, cy - 18);      // left brow flat
    drawBrow(cxR - 12, cy - 18, cxR + 12, cy - 23);      // right brow raised

    int active = (int)((t / 250) % 3);                    // which dot is "lit"
    for (int i = 0; i < 3; i++) {
        int x = 56 + i * 8;
        if (i == active) display.fillCircle(x, 53, 2, WHITE);   // lifted, filled
        else             display.drawCircle(x, 55, 2, WHITE);   // resting, outline
    }
}

void drawFloatingZs() {
    for (int i = 0; i < 3; i++) {
        if (zList[i].active) {
            display.setTextSize(zList[i].size);
            display.setTextColor(WHITE);
            display.setCursor(zList[i].x, zList[i].y);
            display.print("Z");
        }
    }
}

/* =====================================================================
 *  Personality faces (personality.h)
 *
 *  Each mode has three states: idle, thinking (waiting for the AI) and a
 *  reaction for PERSONALITY_REACT_MS after every reply. Everything is drawn
 *  from millis(), so no extra animation state is needed.
 *  The website's oled.js draws the same pixels: keep both in sync.
 * ===================================================================== */

// 5x7 glyphs, columns of the classic Adafruit font (bit 0 = top row).
static const uint8_t GLYPH_H[5]    = {0x7F, 0x08, 0x08, 0x08, 0x7F};
static const uint8_t GLYPH_A[5]    = {0x7C, 0x12, 0x11, 0x12, 0x7C};
static const uint8_t GLYPH_Q[5]    = {0x02, 0x01, 0x59, 0x09, 0x06};   // ?
static const uint8_t GLYPH_EXCL[5] = {0x00, 0x00, 0x5F, 0x00, 0x00};   // !
static const uint8_t GLYPH_M[5]    = {0x7F, 0x02, 0x0C, 0x02, 0x7F};
static const uint8_t GLYPH_P[5]    = {0x7F, 0x09, 0x09, 0x09, 0x06};
static const uint8_t GLYPH_O[5]    = {0x3E, 0x41, 0x41, 0x41, 0x3E};
static const uint8_t GLYPH_Y[5]    = {0x07, 0x08, 0x70, 0x08, 0x07};
static const uint8_t GLYPH_E[5]    = {0x7F, 0x49, 0x49, 0x49, 0x41};
static const uint8_t GLYPH_W[5]    = {0x3F, 0x40, 0x38, 0x40, 0x3F};

static void drawGlyph(int x, int y, const uint8_t cols[5]) {
    for (int c = 0; c < 5; c++)
        for (int r = 0; r < 8; r++)
            if (cols[c] & (1 << r)) display.drawPixel(x + c, y + r, WHITE);
}

// Opening iris: black outside a growing circle, with a bright rim.
static void drawIrisWipe(unsigned long age) {
    int r = 4 + (int)(age * 72 / PERSONALITY_INTRO_MS);
    for (int y = 0; y < SCREEN_HEIGHT; y++) {
        int dy = y - 32;
        if (dy * dy >= r * r) { display.drawFastHLine(0, y, SCREEN_WIDTH, BLACK); continue; }
        int dx = (int)sqrtf((float)(r * r - dy * dy));
        if (64 - dx > 0) display.drawFastHLine(0, y, 64 - dx, BLACK);
        if (64 + dx < SCREEN_WIDTH) display.drawFastHLine(64 + dx, y, SCREEN_WIDTH - (64 + dx), BLACK);
    }
    display.drawCircle(64, 32, r, WHITE);
}

/* ---------------- Mehbooba mode (id GF): heart eyes, blush, floating hearts ---------------- */

static void drawFloatingHearts(unsigned long t, int count) {
    static const int xs[3]  = {5, 123, 64};
    static const int y0s[3] = {58, 58, 42};
    static const int y1s[3] = {14, 14, 6};
    for (int i = 0; i < count; i++) {
        unsigned long p = (t + i * 1000UL) % 3000UL;
        int y = y0s[i] - (int)((long)(y0s[i] - y1s[i]) * (long)p / 3000L);
        int x = xs[i] + (int)lroundf(2.0f * sinf((t + i * 700UL) / 300.0f));
        drawHeart(x, y, p < 2000 ? 2 : 1);
    }
}

static void drawBlush(int cxL, int cxR, int y) {
    for (int i = 0; i < 3; i++) {
        display.drawLine(cxL - 14 + i * 4, y + 3, cxL - 12 + i * 4, y, WHITE);
        display.drawLine(cxR + 2 + i * 4, y + 3, cxR + 4 + i * 4, y, WHITE);
    }
}

// drawHeart(cx, top, r) spans top-r .. top+3r, so this centres it on cy.
static void drawHeartEye(int cx, int cy, int r) {
    drawHeart(cx, cy - r, r);
}

void gfFace() {
    unsigned long t = millis();
    long react = personalityReactAge();
    int cxL = faceCX(true), cxR = faceCX(false);
    const int cy = 27;

    drawFloatingHearts(t, react >= 0 ? 2 : 3);   // the kiss uses the middle lane

    if (isChatThinking()) {
        // Daydreaming: closed happy eyes, little hearts "typing".
        drawCurve(cxL, cy + 2, 13, -6, 3);
        drawCurve(cxR, cy + 2, 13, -6, 3);
        drawBlush(cxL, cxR, 44);
        int active = (int)((t / 250) % 3);
        for (int i = 0; i < 3; i++) drawHeart(56 + i * 8, 51, i == active ? 2 : 1);
        return;
    }

    if (react >= 0) {
        // Wink and blow a kiss that floats up between the eyes.
        drawHeartEye(cxL, cy, 9 + (int)((t / 150) % 2));
        drawCurve(cxR, cy + 2, 13, -6, 3);
        drawBlush(cxL, cxR, 44);
        display.drawCircle(64, 51, 3, WHITE);                 // puckered lips
        display.drawCircle(64, 51, 2, WHITE);
        if (react < 1800) {
            int hx = 64 + (int)lroundf(3.0f * sinf(react / 120.0f));
            int hy = 44 - (int)(react * 40 / 1800);
            drawHeart(hx, hy, 1 + (int)(react * 3 / 1800));
        }
        return;
    }

    // Idle: heart eyes beating "lub-dub", blushing, cat smile.
    unsigned long beat = t % 1200;
    int r = 7 + (beat < 120 ? 2 : (beat >= 240 && beat < 360) ? 1 : 0);
    drawHeartEye(cxL, cy, r);
    drawHeartEye(cxR, cy, r);
    drawBlush(cxL, cxR, 44);
    drawCurve(60, 49, 4, 3, 2);
    drawCurve(68, 49, 4, 3, 2);
}

/* ---------------- Roast mode: side-eye, smirk, flames, sunglasses ---------------- */

// A flame: round base, a tall tongue, a small side tongue and a dark core.
static void drawFlame(int x, int base, int h, int lean) {
    display.fillCircle(x, base - 3, 4, WHITE);
    display.fillTriangle(x - 4, base - 3, x + 4, base - 3, x + lean, base - 3 - h, WHITE);
    display.fillTriangle(x - 4, base - 4, x - 1, base - 4, x - 3 - lean, base - 4 - h / 2, WHITE);
    display.fillCircle(x, base - 2, 1, BLACK);
    display.fillTriangle(x - 1, base - 2, x + 1, base - 2, x + lean / 2, base - 3 - h / 3, BLACK);
}

static void drawFlames(unsigned long t, int extra) {
    int f = (int)((t / 90) % 3);
    int lean = (int)((t / 120) % 3) - 1;
    drawFlame(7, 64, 10 + f * 2 + extra, lean);
    drawFlame(16, 64, 6 + ((f + 1) % 3) * 2 + extra / 2, -lean);
    drawFlame(121, 64, 10 + ((f + 2) % 3) * 2 + extra, -lean);
    drawFlame(112, 64, 6 + f * 2 + extra / 2, lean);
}

// Half-closed, deeply unimpressed eye.
static void drawBoredEye(int cx, int cy, int px, int py) {
    display.fillRoundRect(cx - 19, cy - 11, 38, 22, 8, WHITE);
    display.fillCircle(cx + px, cy + py, 5, BLACK);
    display.fillRect(cx - 20, cy - 12, 40, 10, BLACK);          // heavy lid
    display.drawLine(cx - 19, cy - 2, cx + 19, cy - 2, WHITE);  // lid edge
}

static void drawSunglasses(int cxL, int cxR, int gy) {
    for (int k = 0; k < 2; k++) {
        int cx = k ? cxR : cxL;
        display.fillRoundRect(cx - 19, gy - 10, 38, 20, 5, WHITE);
        display.drawLine(cx - 12, gy - 6, cx - 5, gy + 5, BLACK);    // glare
        display.drawLine(cx - 9, gy - 6, cx - 2, gy + 5, BLACK);
    }
    display.fillRect(cxL + 19, gy - 8, cxR - cxL - 38, 3, WHITE);    // bridge
    display.drawLine(cxL - 19, gy - 7, 1, gy - 11, WHITE);            // arms
    display.drawLine(cxR + 19, gy - 7, 126, gy - 11, WHITE);
}

void roastFace() {
    unsigned long t = millis();
    long react = personalityReactAge();
    int cxL = faceCX(true), cxR = faceCX(false);
    const int cy = 27;

    if (isChatThinking()) {
        // Eye roll: pupils circle under the lids, flat "ugh" mouth, dots.
        int px = (int)lroundf(10.0f * cosf(t / 260.0f));
        drawBoredEye(cxL, cy, px, 0);
        drawBoredEye(cxR, cy, px, 0);
        drawBrow(cxL - 16, 12, cxL + 15, 12);
        drawBrow(cxR - 15, 12, cxR + 16, 12);
        display.fillRect(55, 50, 18, 2, WHITE);
        int active = (int)((t / 250) % 3);
        for (int i = 0; i < 3; i++) {
            if (i == active) display.fillCircle(56 + i * 8, 57, 1, WHITE);
            else display.drawPixel(56 + i * 8, 57, WHITE);
        }
        drawFlames(t, -3);
        return;
    }

    if (react >= 0) {
        // "Deal with it": sunglasses drop in, smug grin, flames flare up.
        int gy = react < 600 ? -12 + (int)(react * 41 / 600) : 29;
        drawBoredEye(cxL, cy, 0, 4);
        drawBoredEye(cxR, cy, 0, 4);
        drawSunglasses(cxL, cxR, gy);
        drawCurve(64, 48, 12, 5, 3);
        drawFlames(t, 6);
        return;
    }

    // Idle: side-eye that switches sides, one raised brow, smirk.
    int side = sinf(t / 1800.0f) > 0 ? 10 : -10;
    drawBoredEye(cxL, cy, side, 4);
    drawBoredEye(cxR, cy, side, 4);
    drawBrow(cxL - 16, 12, cxL + 15, 15);                 // low, flat
    drawCurve(cxR, 11, 15, -4, 2);                         // raised, skeptical
    display.fillRect(52, 51, 13, 2, WHITE);                // smirk
    drawBrow(64, 51, 74, 46);
    display.drawPixel(76, 45, WHITE);
    drawFlames(t, 0);
}

/* ---------------- Crazy mode: spiral eyes, toothy grin, glitches ---------------- */

static void drawSpiral(int cx, int cy, int radius, float spin) {
    const int N = 40;
    int lastX = cx, lastY = cy;
    for (int k = 1; k <= N; k++) {
        float a = k * 0.42f + spin;
        float rr = (float)radius * k / N;
        int x = cx + (int)lroundf(rr * cosf(a));
        int y = cy + (int)lroundf(rr * sinf(a));
        display.drawLine(lastX, lastY, x, y, WHITE);
        display.drawLine(lastX + 1, lastY, x + 1, y, WHITE);
        lastX = x;
        lastY = y;
    }
    display.drawCircle(cx, cy, radius + 3, WHITE);
}

// Torn scanlines and stray pixels, like a broken screen.
static void drawGlitch(int amount) {
    for (int i = 0; i < amount; i++) {
        display.fillRect(0, random(0, SCREEN_HEIGHT), SCREEN_WIDTH, 1 + random(0, 2), BLACK);
        display.fillRect(random(0, 120), random(0, SCREEN_HEIGHT), random(4, 20), 1, WHITE);
    }
}

void crazyFace() {
    unsigned long t = millis();
    long react = personalityReactAge();
    int cxL = faceCX(true), cxR = faceCX(false);
    const int cy = 27;
    bool glitch = (t % 1700) < 140;
    int ox = glitch ? ((t / 30) % 2 ? 3 : -3) : 0;

    if (react >= 0) {
        // Maniac laugh: squeezed > < eyes, huge open mouth, HA HA, shaking.
        ox = (t / 60) % 2 ? 2 : -2;
        for (int d = 0; d < 3; d++) {
            display.drawLine(cxL - 10 + d + ox, cy - 9, cxL + 8 + d + ox, cy, WHITE);
            display.drawLine(cxL + 8 + d + ox, cy, cxL - 10 + d + ox, cy + 9, WHITE);
            display.drawLine(cxR + 10 - d + ox, cy - 9, cxR - 8 - d + ox, cy, WHITE);
            display.drawLine(cxR - 8 - d + ox, cy, cxR + 10 - d + ox, cy + 9, WHITE);
        }
        display.fillCircle(64 + ox, 44, 15, WHITE);           // wide-open laughing mouth
        display.fillRect(48 + ox, 28, 33, 16, BLACK);
        display.fillCircle(64 + ox, 44, 12, BLACK);
        display.fillRect(51 + ox, 44, 27, 3, WHITE);          // top teeth
        display.fillCircle(64 + ox, 56, 5, WHITE);            // tongue
        static const int hx[4] = {3, 113, 3, 113};
        static const int hy[4] = {14, 14, 40, 40};
        for (int i = 0; i < 4; i++) {
            if ((t / 250 + i) % 2 == 0) {
                drawGlyph(hx[i], hy[i], GLYPH_H);
                drawGlyph(hx[i] + 6, hy[i], GLYPH_A);
            }
        }
        if (glitch) drawGlitch(3);
        return;
    }

    bool thinking = isChatThinking();
    float spin = t / (thinking ? 60.0f : 180.0f);
    int twitch = ((t / 100) % 13 == 0) ? 3 : 0;
    drawSpiral(cxL + ox, cy, 13, spin);
    drawSpiral(cxR + ox + twitch, cy - 1, 10, -spin * 1.4f);

    if (thinking) {
        // Processing... badly: frantic squiggle mouth and a bouncing "?".
        for (int dx = -14; dx <= 14; dx++) {
            int y = 53 + (int)(3.0f * sinf(dx * 0.6f + t / 70.0f));
            display.fillRect(64 + dx + ox, y, 1, 2, WHITE);
        }
        drawGlyph(61 + (int)lroundf(4.0f * sinf(t / 200.0f)), 1, GLYPH_Q);
    } else {
        // Manic toothy grin that wobbles side to side.
        int mx = 42 + ox + (int)lroundf(2.0f * sinf(t / 130.0f));
        display.fillRoundRect(mx, 46, 44, 15, 6, WHITE);
        display.fillRoundRect(mx + 2, 48, 40, 11, 4, BLACK);
        for (int i = 0; i < 7; i++) display.drawFastVLine(mx + 4 + i * 6, 48, 11, WHITE);
        display.drawFastHLine(mx + 2, 53, 40, WHITE);
        if (twitch) drawGlyph(120, 2, GLYPH_EXCL);
    }

    if (glitch) drawGlitch(4);
}


/* ---------------- Kela Kha Gya mode: sulking, puffed cheeks, HMPH ----------------
 *
 * NARAZ (the AI hasn't forgiven you): glares away under lowered lids, puffed cheeks,
 * a pout and a throbbing anger vein; peeks back at you, then turns its whole face
 * away: HMPH. Thinking: slit eyes and a thought bubble. After a reply: a teary
 * guilt trip with HMPH!
 * MAAN_GAYA (you managed to manao it): shy glance, blush, small smile, one eyebrow
 * still raised ("lekin yaad rahega"), and the banana is finally peeled.
 */

// "HMPH" (and "!" when shouting), 6 px per letter.
static void drawHmph(int x, int y, bool bang) {
    drawGlyph(x, y, GLYPH_H);
    drawGlyph(x + 6, y, GLYPH_M);
    drawGlyph(x + 12, y, GLYPH_P);
    drawGlyph(x + 18, y, GLYPH_H);
    if (bang) drawGlyph(x + 24, y, GLYPH_EXCL);
}

// Anime anger vein: four corners pointing at the centre.
static void drawVein(int x, int y, int s) {
    for (int k = 0; k < 2; k++) {   // 2 px thick
        display.drawLine(x - s, y - 1 - k, x - 1 - k, y - 1 - k, WHITE);
        display.drawLine(x - 1 - k, y - 1 - k, x - 1 - k, y - s, WHITE);
        display.drawLine(x + 1 + k, y - s, x + 1 + k, y - 1 - k, WHITE);
        display.drawLine(x + 1 + k, y - 1 - k, x + s, y - 1 - k, WHITE);
        display.drawLine(x - s, y + 1 + k, x - 1 - k, y + 1 + k, WHITE);
        display.drawLine(x - 1 - k, y + 1 + k, x - 1 - k, y + s, WHITE);
        display.drawLine(x + 1 + k, y + s, x + 1 + k, y + 1 + k, WHITE);
        display.drawLine(x + 1 + k, y + 1 + k, x + s, y + 1 + k, WHITE);
    }
}

// The banana in the corner: whole while naraz, peeled once forgiven.
static void drawBanana(int x, int y, bool peeled) {
    display.fillCircle(x, y, 8, WHITE);
    display.fillCircle(x + 4, y - 4, 8, BLACK);                // crescent; tips at (x-3,y-7) and (x+7,y+3)
    if (peeled) {
        display.fillCircle(x - 4, y - 10, 2, WHITE);           // the fruit pokes out
        display.drawLine(x - 3, y - 7, x - 9, y - 3, WHITE);   // peel flaps hanging down
        display.drawLine(x - 2, y - 7, x + 2, y - 3, WHITE);
    } else {
        display.drawLine(x - 3, y - 7, x - 5, y - 10, WHITE);  // stem
        display.drawLine(x - 2, y - 7, x - 4, y - 10, WHITE);
    }
}

// Cross, sulky eye: lid lowered towards the nose, pupil pushed to one side.
static void drawSulkEye(int cx, int cy, int px, bool leftEye) {
    display.fillRoundRect(cx - 18, cy - 9, 36, 20, 8, WHITE);
    display.fillCircle(cx + px, cy + 3, 6, BLACK);
    display.fillCircle(cx + px - 2, cy + 1, 1, WHITE);
    if (leftEye) display.fillTriangle(cx - 19, cy - 10, cx + 19, cy - 10, cx + 19, cy + 1, BLACK);
    else         display.fillTriangle(cx - 19, cy - 10, cx + 19, cy - 10, cx - 19, cy + 1, BLACK);
}

// Face turned away, nose in the air: both eyes squeezed to one side, the far one
// smaller, lids half shut, and a puff of "hmph" air drifting off.
static void drawTurnedAway(unsigned long phase) {
    static const int ex[2] = {74, 106};
    static const int ew[2] = {24, 16};
    for (int k = 0; k < 2; k++) {
        int cx = ex[k], w = ew[k];
        display.fillRoundRect(cx - w / 2, 18, w, 18, 6, WHITE);
        display.fillCircle(cx + w / 2 - 5, 30, 4, BLACK);            // looking even further away
        display.fillRect(cx - w / 2 - 1, 17, w + 2, 7, BLACK);       // haughty, half-shut lids
    }
    drawBrow(62, 13, 86, 10);                                         // raised: nose in the air
    drawBrow(98, 10, 114, 12);
    display.drawCircle(70, 45, 7, WHITE);                             // puffed cheek
    int x = 52 - (int)(phase / 40);                                    // the hmph puff drifts off
    display.drawCircle(x, 40, 3, WHITE);
    display.drawCircle(x - 6, 37, 2, WHITE);
    display.drawCircle(x - 9, 43, 2, WHITE);
}

// Suspicious slit eyes: side-eye, then a quick glance at you.
static void drawSlitEyes(int cxL, int cxR, int cy, unsigned long t) {
    int px = (t % 2000) < 1400 ? 9 : -6;
    for (int k = 0; k < 2; k++) {
        int cx = k ? cxR : cxL;
        display.fillRoundRect(cx - 18, cy - 1, 36, 9, 4, WHITE);
        display.fillCircle(cx + px, cy + 3, 3, BLACK);
    }
    drawBrow(cxL - 16, cy - 8, cxL + 14, cy - 4);
    drawBrow(cxR - 14, cy - 4, cxR + 16, cy - 8);
}

// Thought bubble with "..." lighting up: "sun rahi hoon, par ignore kar rahi hoon".
static void drawThoughtBubble(unsigned long t) {
    display.fillCircle(80, 15, 1, WHITE);
    display.fillCircle(86, 11, 2, WHITE);
    display.fillRoundRect(92, 0, 32, 14, 6, WHITE);
    display.fillRoundRect(94, 2, 28, 10, 4, BLACK);
    int active = (int)((t / 300) % 3);
    for (int i = 0; i < 3; i++) {
        if (i == active) display.fillCircle(100 + i * 8, 7, 1, WHITE);
        else display.drawPixel(100 + i * 8, 7, WHITE);
    }
}

// Guilt trip: big teary eyes, sad-angry brows, tears running down.
static void drawTearyEyes(int cxL, int cxR, int cy, long react) {
    for (int k = 0; k < 2; k++) {
        int cx = k ? cxR : cxL;
        drawGlossyEye(cx, cy + 1, 34, 28, 12, 0, 2, 9);
        display.fillCircle(cx + 4, cy + 6, 2, WHITE);                 // watery second shine
        int tx = k ? cx + 14 : cx - 14;
        int ty = cy + 14 + (int)((react / 60) % 10);
        display.fillCircle(tx, ty, 2, WHITE);
        display.fillTriangle(tx - 2, ty, tx + 2, ty, tx, ty - 5, WHITE);
    }
    drawBrow(cxL - 14, cy - 17, cxL + 10, cy - 22);                   // inner ends up: hurt
    drawBrow(cxR - 10, cy - 22, cxR + 12, cy - 17);
}

// Pursed, pushed-out lips.
static void drawPout(int mx) {
    display.fillRoundRect(mx - 7, 47, 14, 10, 4, WHITE);
    display.fillRoundRect(mx - 5, 49, 10, 6, 2, BLACK);
    display.drawLine(mx - 4, 52, mx + 3, 52, WHITE);
}

void kelaFace() {
    unsigned long t = millis();
    long react = personalityReactAge();
    bool forgiven = isPersonalityForgiven();
    int cxL = faceCX(true), cxR = faceCX(false);
    const int cy = 27;

    drawBanana(120, 56, forgiven);

    if (forgiven) {
        if (react >= 0) {
            // "Chalo theek hai, maaf kiya": happy closed eyes, blush, smile, a little heart.
            drawCurve(cxL, cy + 2, 13, -6, 3);
            drawCurve(cxR, cy + 2, 13, -6, 3);
            drawBlush(cxL, cxR, 42);
            drawCurve(64, 47, 10, 5, 3);
            drawHeart(64, 10, 2 + (int)((t / 200) % 2));
            return;
        }
        bool thinking = isChatThinking();
        unsigned long c = t % KELA_CYCLE_MS;
        bool glance = c >= KELA_PEEK_AT && c < KELA_HMPH_AT;
        int px = thinking ? 0 : (glance ? 0 : 7);
        int py = thinking ? -5 : 3;
        drawGlossyEye(cxL, cy + 2, 34, 26, 10, px, py, 6);
        drawGlossyEye(cxR, cy + 2, 34, 26, 10, px, py, 6);
        drawBrow(cxL - 13, 12, cxL + 13, 12);
        drawCurve(cxR, 11, 13, -3, 2);                // "lekin yaad rahega"
        drawBlush(cxL, cxR, 42);
        if (thinking) {
            int active = (int)((t / 250) % 3);
            for (int i = 0; i < 3; i++) {
                if (i == active) display.fillCircle(56 + i * 8, 52, 1, WHITE);
                else display.drawPixel(56 + i * 8, 52, WHITE);
            }
        } else {
            drawCurve(64, 49, 7, 3, 2);
        }
        return;
    }

    if (react >= 0) {
        // HMPH! "Dekha? Tumne mujhe rula diya": teary eyes, trembling pout, throbbing vein.
        drawTearyEyes(cxL, cxR, cy, react);
        drawPout(64 + ((t / 80) % 2 ? 1 : -1));
        drawVein(121, 7, 5 + (int)((t / 150) % 2) * 2);
        drawHmph(49, 1, true);
        return;
    }

    if (isChatThinking()) {
        // Listening while pretending not to: slit eyes, a thought bubble.
        drawSlitEyes(cxL, cxR, cy, t);
        display.drawCircle(cxL - 6, 45, 5, WHITE);
        display.drawCircle(cxR + 6, 45, 5, WHITE);
        drawPout(70);
        drawThoughtBubble(t);
        return;
    }

    unsigned long c = t % KELA_CYCLE_MS;
    int puff = (int)((t / 400) % 2);
    if (c < KELA_HMPH_AT) {
        // Glaring away; peeking back at you for a moment.
        int px = c < KELA_PEEK_AT ? 10 : -3;
        drawSulkEye(cxL, cy, px, true);
        drawSulkEye(cxR, cy, px, false);
        drawBrow(cxL - 16, 12, cxL + 14, 17);
        drawBrow(cxR - 14, 17, cxR + 16, 12);
        display.drawCircle(cxL - 6, 45, 5 + puff, WHITE);
        display.drawCircle(cxR + 6, 45, 5 + puff, WHITE);
        drawPout(70);
    } else {
        // Turns its whole face away: HMPH.
        drawTurnedAway(c - KELA_HMPH_AT);
        drawPout(92);
        drawHmph(16, 2, false);
    }
    drawVein(121, 7, 4 + puff);
}


/* ---------------- Ammi mode: dupatta, reading glasses, the chappal ----------------
 * Idle: a stern look over her reading glasses, lecturing non-stop. Thinking: reading
 * your message through the glasses. After a reply: OYE! and a chappal flies across.
 */

static const int AMMI_EYE_L = 38, AMMI_EYE_R = 90;

static void drawDupatta() {
    drawCurve(64, 12, 62, -11, 2);                       // over the head
    display.fillRect(2, 12, 2, 52, WHITE);               // falling down both sides
    display.fillRect(124, 12, 2, 52, WHITE);
}

// Half-moon reading glasses low on the nose: she looks at you over the top.
static void drawReadingGlasses(int y) {
    for (int k = 0; k < 2; k++) {
        int cx = k ? AMMI_EYE_R : AMMI_EYE_L;
        display.fillRect(cx - 13, y, 26, 2, WHITE);
        drawCurve(cx, y + 1, 13, 8, 2);
    }
    display.drawLine(AMMI_EYE_L + 13, y + 1, AMMI_EYE_R - 13, y + 1, WHITE);
}

static void drawChappal(int x, int y) {
    display.fillRoundRect(x - 2, y - 8, 26, 15, 5, BLACK);    // clear space so it reads
    display.fillRoundRect(x, y - 2, 22, 8, 4, WHITE);          // sole
    drawCurve(x + 11, y - 1, 6, -6, 2);                        // strap
}

void ammiFace() {
    unsigned long t = millis();
    long react = personalityReactAge();
    drawDupatta();

    if (react >= 0) {
        // OYE! Wide angry eyes, shouting, and the chappal flies across the screen.
        for (int k = 0; k < 2; k++) {
            int cx = k ? AMMI_EYE_R : AMMI_EYE_L;
            display.fillRoundRect(cx - 12, 22, 24, 16, 6, WHITE);
            display.fillCircle(cx, 30, 4, BLACK);
        }
        drawBrow(AMMI_EYE_L - 13, 14, AMMI_EYE_L + 11, 19);
        drawBrow(AMMI_EYE_R - 11, 19, AMMI_EYE_R + 13, 14);
        display.fillCircle(64, 52, 7, WHITE);
        display.fillCircle(64, 52, 4, BLACK);
        drawGlyph(53, 5, GLYPH_O); drawGlyph(59, 5, GLYPH_Y);
        drawGlyph(65, 5, GLYPH_E); drawGlyph(71, 5, GLYPH_EXCL);
        if (react < 1000) {
            float p = react / 1000.0f;
            drawChappal(128 - (int)(react * 150 / 1000), 34 - (int)(20.0f * sinf(p * 3.1416f)));
        }
        return;
    }

    bool thinking = isChatThinking();
    // Thinking: reading your message (looking down through the glasses).
    // Idle: looking at you over the glasses.
    int py = thinking ? 4 : -3;
    for (int k = 0; k < 2; k++) {
        int cx = k ? AMMI_EYE_R : AMMI_EYE_L;
        display.fillRoundRect(cx - 12, 20, 24, 15, 6, WHITE);
        display.fillCircle(cx, 27 + py, 4, BLACK);
    }
    drawBrow(AMMI_EYE_L - 13, 14, AMMI_EYE_L + 11, 16);
    drawBrow(AMMI_EYE_R - 11, 16, AMMI_EYE_R + 13, 14);
    drawReadingGlasses(36);

    if (thinking) {
        display.fillRect(58, 55, 12, 2, WHITE);                 // "hmm"
        int active = (int)((t / 300) % 3);
        for (int i = 0; i < 3; i++) {
            if (i == active) display.fillCircle(56 + i * 8, 16, 1, WHITE);
            else display.drawPixel(56 + i * 8, 16, WHITE);
        }
    } else if ((t / 150) % 2) {
        display.fillRoundRect(58, 52, 12, 8, 3, WHITE);          // lecturing non-stop
        display.fillRoundRect(60, 54, 8, 4, 2, BLACK);
    } else {
        display.fillRect(57, 55, 14, 2, WHITE);
    }
}

/* ---------------- Shayar mode: moon, stars, quill, WAH WAH ---------------- */

static void drawMoonAndStars(unsigned long t) {
    display.fillCircle(110, 12, 8, WHITE);
    display.fillCircle(114, 9, 8, BLACK);                     // crescent
    static const int sx[4] = {22, 46, 76, 92};
    static const int sy[4] = {12, 4, 8, 20};
    for (int i = 0; i < 4; i++) {
        int r = 1 + (int)(((t / 400) + i) % 2);
        drawSparkle(sx[i], sy[i], r);
    }
}

// Half-closed, dreamy eyes gazing upwards, with lashes.
static void drawDreamyEye(int cx, int cy) {
    display.fillRoundRect(cx - 17, cy - 6, 34, 18, 8, WHITE);
    display.fillCircle(cx - 5, cy + 3, 5, BLACK);
    display.fillRect(cx - 18, cy - 7, 36, 7, BLACK);           // heavy, dreamy lids
    display.drawLine(cx - 17, cy, cx - 21, cy - 3, WHITE);     // lashes
    display.drawLine(cx + 17, cy, cx + 21, cy - 3, WHITE);
}

void shayarFace() {
    unsigned long t = millis();
    long react = personalityReactAge();
    int cxL = faceCX(true), cxR = faceCX(false);
    const int cy = 30;

    if (react >= 0) {
        // WAH WAH! Eyes closed in bliss, big smile, sparkles.
        drawCurve(cxL, cy + 2, 13, -5, 3);
        drawCurve(cxR, cy + 2, 13, -5, 3);
        drawCurve(64, 48, 10, 5, 3);
        int x = 40;
        const uint8_t *word[3] = {GLYPH_W, GLYPH_A, GLYPH_H};
        for (int w = 0; w < 2; w++) {
            for (int i = 0; i < 3; i++) drawGlyph(x + i * 6, 2, word[i]);
            x += 24;
        }
        drawGlyph(x - 6, 2, GLYPH_EXCL);
        int sr = 2 + (int)((t / 150) % 2);
        drawSparkle(8, 40, sr);
        drawSparkle(120, 40, sr);
        drawSparkle(16, 56, 4 - sr);
        drawSparkle(112, 56, 4 - sr);
        return;
    }

    drawMoonAndStars(t);

    if (isChatThinking()) {
        // Lost in thought, eyes closed, while a quill writes the couplet.
        drawCurve(cxL, cy + 2, 13, -5, 3);
        drawCurve(cxR, cy + 2, 13, -5, 3);
        int len = (int)((t / 40) % 50);
        for (int dx = 0; dx < len; dx++) {
            int y = 58 + (int)(2.0f * sinf(dx * 0.7f));
            display.drawPixel(38 + dx, y, WHITE);
        }
        int qx = 38 + len;
        display.drawLine(qx, 58, qx + 9, 44, WHITE);           // quill
        display.drawLine(qx + 1, 58, qx + 10, 44, WHITE);
        display.fillTriangle(qx + 6, 47, qx + 14, 38, qx + 11, 49, WHITE);
        return;
    }

    drawDreamyEye(cxL, cy);
    drawDreamyEye(cxR, cy);
    drawCurve(64, 50, 8, 3, 2);
}

/* ---------------- Ustad mode: graduation cap, square glasses, tick / cross ---------------- */

static const int USTAD_EYE_L = 36, USTAD_EYE_R = 92, USTAD_EYE_Y = 34;

static void drawGradCap() {
    display.fillTriangle(40, 6, 64, 0, 88, 6, WHITE);
    display.fillTriangle(40, 6, 64, 12, 88, 6, WHITE);
    display.fillRect(54, 10, 20, 5, WHITE);
    display.drawLine(64, 6, 86, 8, WHITE);                    // tassel
    display.drawLine(86, 8, 86, 15, WHITE);
    display.fillRect(85, 15, 3, 4, WHITE);
}

static void drawSquareGlasses() {
    for (int k = 0; k < 2; k++) {
        int cx = k ? USTAD_EYE_R : USTAD_EYE_L;
        display.drawRect(cx - 15, USTAD_EYE_Y - 10, 30, 21, WHITE);
        display.drawRect(cx - 14, USTAD_EYE_Y - 9, 28, 19, WHITE);
    }
    display.drawLine(USTAD_EYE_L + 15, USTAD_EYE_Y - 4, USTAD_EYE_R - 15, USTAD_EYE_Y - 4, WHITE);
}

static void drawUstadEyes(int px, int py) {
    for (int k = 0; k < 2; k++) {
        int cx = k ? USTAD_EYE_R : USTAD_EYE_L;
        display.fillRoundRect(cx - 10, USTAD_EYE_Y - 6, 20, 14, 5, WHITE);
        display.fillCircle(cx + px, USTAD_EYE_Y + 1 + py, 4, BLACK);
    }
}

void ustadFace() {
    unsigned long t = millis();
    long react = personalityReactAge();
    const int ey = USTAD_EYE_Y;
    drawGradCap();

    if (react >= 0 && personalityMoodIs("CORRECT")) {
        // Shabash! Happy eyes, big smile and a tick with sparkles.
        drawCurve(USTAD_EYE_L, ey + 2, 9, -4, 2);
        drawCurve(USTAD_EYE_R, ey + 2, 9, -4, 2);
        drawSquareGlasses();
        drawCurve(64, 49, 10, 5, 3);
        for (int k = 0; k < 3; k++) {
            display.drawLine(108, 38 + k, 114, 46 + k, WHITE);
            display.drawLine(114, 46 + k, 125, 26 + k, WHITE);
        }
        int sr = 1 + (int)((t / 150) % 2);
        drawSparkle(10, 50, sr + 1);
        drawSparkle(118, 56, 3 - sr);
        return;
    }
    if (react >= 0 && personalityMoodIs("WRONG")) {
        // Hmm, not quite: one eyebrow way up, wavy mouth, and a cross.
        drawUstadEyes(0, 0);
        drawSquareGlasses();
        drawBrow(USTAD_EYE_L - 12, ey - 13, USTAD_EYE_L + 12, ey - 11);
        drawCurve(USTAD_EYE_R, ey - 15, 12, -4, 2);
        for (int dx = -9; dx <= 9; dx++) {
            int y = 53 + (int)(2.0f * sinf(dx * 0.7f));
            display.fillRect(64 + dx, y, 1, 2, WHITE);
        }
        for (int k = 0; k < 3; k++) {
            display.drawLine(110 + k, 26, 124 + k, 42, WHITE);
            display.drawLine(124 + k, 26, 110 + k, 42, WHITE);
        }
        return;
    }
    if (react >= 0) {
        // Explained something: an idea lights up next to the teacher.
        drawUstadEyes(3, -2);
        drawSquareGlasses();
        drawCurve(USTAD_EYE_R, ey - 14, 12, -2, 2);
        drawBrow(USTAD_EYE_L - 12, ey - 14, USTAD_EYE_L + 12, ey - 14);
        drawCurve(64, 50, 8, 4, 2);
        display.drawCircle(117, 32, 6, WHITE);                     // light bulb
        display.fillRect(115, 39, 5, 4, WHITE);
        if ((t / 200) % 2) {
            display.drawLine(117, 22, 117, 19, WHITE);
            display.drawLine(108, 27, 106, 25, WHITE);
            display.drawLine(126, 27, 127, 25, WHITE);
        }
        return;
    }

    if (isChatThinking()) {
        // Pondering your answer: eyes up and to the side, "hmm", chalk dots.
        drawUstadEyes(4, -3);
        drawSquareGlasses();
        drawBrow(USTAD_EYE_L - 12, ey - 14, USTAD_EYE_L + 12, ey - 14);
        drawBrow(USTAD_EYE_R - 12, ey - 16, USTAD_EYE_R + 12, ey - 13);
        drawCurve(64, 52, 5, -1, 2);
        int active = (int)((t / 250) % 3);
        for (int i = 0; i < 3; i++) {
            if (i == active) display.fillCircle(56 + i * 8, 60, 1, WHITE);
            else display.drawPixel(56 + i * 8, 60, WHITE);
        }
        return;
    }

    // Teaching: friendly look, one eyebrow slightly up, and a glint on the glasses now and then.
    drawUstadEyes(0, 0);
    drawSquareGlasses();
    drawBrow(USTAD_EYE_L - 12, ey - 14, USTAD_EYE_L + 12, ey - 14);
    drawCurve(USTAD_EYE_R, ey - 14, 12, -2, 2);
    drawCurve(64, 51, 7, 3, 2);
    if (t % 3000 < 300) {
        display.drawLine(USTAD_EYE_R - 8, ey + 5, USTAD_EYE_R - 2, ey - 5, BLACK);
        display.drawLine(USTAD_EYE_R - 5, ey + 5, USTAD_EYE_R + 1, ey - 5, BLACK);
    }
}
