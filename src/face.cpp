
// #include <Arduino.h>
// #include "app_state.h"
// #include "face.h"
// #include "expression_controller.h"


// void drawExpressionLabel() {
//     display.setTextSize(1);
//     display.setTextColor(WHITE);
//     display.setCursor(0, 0);

//     switch (expressionToDisplay) {
//         case EXPR_IDLE: display.print("IDLE"); break;
//         case EXPR_HAPPY: display.print("HAPPY"); break;
//         case EXPR_SAD: display.print("SAD"); break;
//         case EXPR_ANGRY: display.print("ANGRY"); break;
//         case EXPR_SLEEPING: display.print("SLEEPING"); break;
//         case EXPR_CURIOUS: display.print("CURIOUS"); break;
//         case EXPR_SURPRISED: display.print("SURPRISED"); break;
//         case EXPR_CONFUSED: display.print("CONFUSED"); break;
//         case EXPR_EXCITED: display.print("EXCITED"); break;
//         case EXPR_EMPATHETIC: display.print("EMPATHETIC"); break;
//     }
// }


// void drawFloatingZs();
// void drawEyes(int width, int height);
// void idleFace();
// void happyFace();
// void sadFace();
// void angryFace();
// void sleepingFace();
// void curiousFace();
// void surprisedFace();
// void confusedFace();
// void excitedFace();
// void empatheticFace();

// void updateFace() {
//     display.clearDisplay();

//     if (expressionToDisplay == EXPR_IDLE) idleFace();
//     else if (expressionToDisplay == EXPR_HAPPY) happyFace();
//     else if (expressionToDisplay == EXPR_SAD) sadFace();
//     else if (expressionToDisplay == EXPR_ANGRY) angryFace();
//     else if (expressionToDisplay == EXPR_SLEEPING) sleepingFace();
//     else if (expressionToDisplay == EXPR_CURIOUS) curiousFace();
//     else if (expressionToDisplay == EXPR_SURPRISED) surprisedFace();
//     else if (expressionToDisplay == EXPR_CONFUSED) confusedFace();
//     else if (expressionToDisplay == EXPR_EXCITED) excitedFace();
//     else if (expressionToDisplay == EXPR_EMPATHETIC) empatheticFace();

//     drawExpressionLabel();

//     display.display();
// }

// void drawEyes(int width, int height) {
//     int drawY = eyeY + eyeOffsetY + (eyeHeight - height) / 2;
//     display.fillRoundRect(leftEyeX + eyeOffsetX, drawY, width, height, eyeRadius, WHITE);
//     display.fillRoundRect(rightEyeX + eyeOffsetX, drawY, width, height, eyeRadius, WHITE);
// }

// void idleFace() {
//     drawEyes(eyeWidth, currentEyeHeight);
// }

// void happyFace() {
//     drawEyes(eyeWidth, 20);
// }

// void sadFace() {
//     int drawY = eyeY + eyeOffsetY + (eyeHeight - currentEyeHeight) / 2;

//     display.fillRoundRect(leftEyeX + eyeOffsetX, drawY, eyeWidth, currentEyeHeight, eyeRadius, WHITE);
//     display.fillRoundRect(rightEyeX + eyeOffsetX, drawY, eyeWidth, currentEyeHeight, eyeRadius, WHITE);

//     display.fillTriangle(leftEyeX + eyeOffsetX, drawY,
//         leftEyeX + eyeOffsetX + eyeWidth, drawY,
//         leftEyeX + eyeOffsetX, drawY + 18, BLACK);

//     display.fillTriangle(rightEyeX + eyeOffsetX, drawY,
//         rightEyeX + eyeOffsetX + eyeWidth, drawY,
//         rightEyeX + eyeOffsetX + eyeWidth, drawY + 18, BLACK);
// }

// void angryFace() {
//     int drawY = eyeY + eyeOffsetY + (eyeHeight - currentEyeHeight) / 2;

//     display.fillRoundRect(leftEyeX + eyeOffsetX, drawY, eyeWidth, currentEyeHeight, eyeRadius, WHITE);
//     display.fillRoundRect(rightEyeX + eyeOffsetX, drawY, eyeWidth, currentEyeHeight, eyeRadius, WHITE);

//     display.fillTriangle(leftEyeX + eyeOffsetX, drawY,
//         leftEyeX + eyeOffsetX + eyeWidth, drawY,
//         leftEyeX + eyeOffsetX + eyeWidth, drawY + 18, BLACK);

//     display.fillTriangle(rightEyeX + eyeOffsetX, drawY,
//         rightEyeX + eyeOffsetX + eyeWidth, drawY,
//         rightEyeX + eyeOffsetX, drawY + 18, BLACK);
// }

// void sleepingFace() {
//     drawEyes(eyeWidth, currentEyeHeight);
//     drawFloatingZs();
// }

// // AI CHAT EXPRESSIONS

// void curiousFace() {
//     display.fillRoundRect(10, 14, 40, 30, 10, WHITE);
//     display.fillRoundRect(80, 6, 40, 30, 10, WHITE);
//     display.fillCircle(30, 28, 5, BLACK);
//     display.fillCircle(100, 20, 5, BLACK);
// }


// void surprisedFace() {
//     // Large surprised eyes
//     display.fillRoundRect(13, 12, 36, 39, 18, WHITE);
//     display.fillRoundRect(79, 12, 36, 39, 18, WHITE);

//     // Pupils
//     display.fillCircle(31, 30, 8, BLACK);
//     display.fillCircle(97, 30, 8, BLACK);

//     // Open mouth
//     display.drawCircle(64, 55, 5, WHITE);
// }

// void confusedFace() {
//     display.fillRoundRect(10, 15, 40, 28, 8, WHITE);
//     display.fillRoundRect(80, 15, 40, 28, 8, WHITE);
//     display.fillCircle(32, 29, 5, BLACK);
//     display.fillCircle(92, 25, 5, BLACK);
//     display.drawLine(10, 9, 45, 5, WHITE);
// }

// // Small 4-point twinkle
// void sparkle(int x, int y, int r) {
//   display.drawLine(x - r, y, x + r, y, WHITE);
//   display.drawLine(x, y - r, x, y + r, WHITE);
// }

// void excitedFace() {
//   // Big rounded eyes
//   display.fillRoundRect(14, 6, 36, 32, 14, WHITE);
//   display.fillRoundRect(78, 6, 36, 32, 14, WHITE);

//   // Large pupils
//   display.fillCircle(32, 23, 11, BLACK);
//   display.fillCircle(96, 23, 11, BLACK);

//   // Shiny highlights (big + small) make the eyes look alive
//   display.fillCircle(28, 18, 4, WHITE);
//   display.fillCircle(92, 18, 4, WHITE);
//   display.fillCircle(36, 27, 2, WHITE);
//   display.fillCircle(100, 27, 2, WHITE);

//   // Open smile: white circle, then black rect hides the top half
//   display.fillCircle(64, 44, 13, WHITE);
//   display.fillRect(51, 31, 27, 13, BLACK);

//   // Corner sparkles
//   sparkle(5, 8, 3);
//   sparkle(123, 8, 3);
//   sparkle(8, 46, 2);
//   sparkle(120, 46, 2);
// }

// void empatheticFace() {
//     // Soft, half-closed eyes
//     display.fillRoundRect(10, 21, 40, 23, 11, WHITE);
//     display.fillRoundRect(80, 21, 40, 23, 11, WHITE);

//     // Lowered pupils
//     display.fillCircle(30, 35, 5, BLACK);
//     display.fillCircle(100, 35, 5, BLACK);

//     // Gentle eyebrows
//     display.drawLine(12, 15, 30, 19, WHITE);
//     display.drawLine(30, 19, 48, 15, WHITE);

//     display.drawLine(82, 15, 100, 19, WHITE);
//     display.drawLine(100, 19, 118, 15, WHITE);

//     // Gentle smile
//     display.drawLine(55, 52, 64, 48, WHITE);
//     display.drawLine(64, 48, 73, 52, WHITE);
// }

// void drawFloatingZs() {
//     for (int i = 0; i < 3; i++) {
//         if (zList[i].active) {
//             display.setTextSize(zList[i].size);
//             display.setTextColor(WHITE);
//             display.setCursor(zList[i].x, zList[i].y);
//             display.print("Z");
//         }
//     }
// }




















#include <Arduino.h>
#include "app_state.h"
#include "face.h"
#include "expression_controller.h"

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
 *  Label (debug)
 * ===================================================================== */

void drawExpressionLabel() {
#if SHOW_EXPRESSION_LABEL
    display.setTextSize(1);
    display.setTextColor(WHITE);
    display.setCursor(0, 0);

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
    int shake = ((millis() / 50) % 2) ? 1 : -1;
    int drawY = eyeY + eyeOffsetY + (eyeHeight - currentEyeHeight) / 2;
    int lx = leftEyeX + eyeOffsetX + shake, rx = rightEyeX + eyeOffsetX + shake;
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
    int cxL = faceCX(true), cxR = faceCX(false), cy = faceCY();
    int hw = eyeWidth / 2 - 4;

    drawCurve(cxL, cy, hw, 6, 3);
    drawCurve(cxR, cy, hw, 6, 3);

    int br = 2 + (int)(1.0f + sinf(millis() / 700.0f));  // 2..4 -> breathing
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

    int mr = 5 + (int)sinf(millis() / 120.0f);           // mouth pops 4..6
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