#include "expression_controller.h"
#include "app_state.h"
#include "chat_emotions.h"
#include "personality.h"

ActiveExpression expressionToDisplay = EXPR_IDLE;

// Priority: personality mode > touch moods > sleeping > thinking (waiting for AI) > chat emotion > idle.
// A personality face draws its own thinking and reaction states (face.cpp).
void updateExpression(){
    switch (getPersonality()) {
        case PERS_GF:    expressionToDisplay = EXPR_GF;    return;
        case PERS_ROAST: expressionToDisplay = EXPR_ROAST; return;
        case PERS_CRAZY: expressionToDisplay = EXPR_CRAZY; return;
        case PERS_KELA:  expressionToDisplay = EXPR_KELA;  return;
        case PERS_AMMI:  expressionToDisplay = EXPR_AMMI;  return;
        case PERS_SHAYAR: expressionToDisplay = EXPR_SHAYAR; return;
        case PERS_USTAD: expressionToDisplay = EXPR_USTAD; return;
        default: break;
    }

    switch (currentMood) {
        case HAPPY:    expressionToDisplay = EXPR_HAPPY;    return;
        case SAD:      expressionToDisplay = EXPR_SAD;      return;
        case ANGRY:    expressionToDisplay = EXPR_ANGRY;    return;
        case SLEEPING: expressionToDisplay = EXPR_SLEEPING; return;
        default: break;
    }

    if (isChatThinking()) {
        expressionToDisplay = EXPR_THINKING;
        return;
    }

    switch (getChatEmotion()) {
        case CHAT_HAPPY:      expressionToDisplay = EXPR_HAPPY;      break;
        case CHAT_SAD:        expressionToDisplay = EXPR_SAD;        break;
        case CHAT_ANGRY:      expressionToDisplay = EXPR_ANGRY;      break;
        case CHAT_CURIOUS:    expressionToDisplay = EXPR_CURIOUS;    break;
        case CHAT_SURPRISED:  expressionToDisplay = EXPR_SURPRISED;  break;
        case CHAT_CONFUSED:   expressionToDisplay = EXPR_CONFUSED;   break;
        case CHAT_EXCITED:    expressionToDisplay = EXPR_EXCITED;    break;
        case CHAT_EMPATHETIC: expressionToDisplay = EXPR_EMPATHETIC; break;
        default:              expressionToDisplay = EXPR_IDLE;       break;
    }
}
