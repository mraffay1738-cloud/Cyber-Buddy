#include <Arduino.h>
#include "app_state.h"
#include "face.h"
#include "expression_controller.h"
#include "wifi_manager.h"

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