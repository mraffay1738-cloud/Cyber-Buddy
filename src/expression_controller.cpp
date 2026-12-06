#include "expression_controller.h"
#include "app_state.h"
#include "chat_emotions.h"

ActiveExpression expressionToDisplay = EXPR_IDLE;

void updateExpression(){
    if(currentMood == HAPPY){
        expressionToDisplay = EXPR_HAPPY;
    }
    else if(currentMood == SAD){
        expressionToDisplay = EXPR_SAD;
    }
    else if(currentMood == ANGRY){
        expressionToDisplay = EXPR_ANGRY;
    }
    else if (currentChatEmotion == CHAT_HAPPY) {
        expressionToDisplay = EXPR_HAPPY;
    }
    else if (currentChatEmotion == CHAT_SAD) {
        expressionToDisplay = EXPR_SAD;
    }
    else if (currentChatEmotion == CHAT_ANGRY) {
        expressionToDisplay = EXPR_ANGRY;
    }
    else if (currentChatEmotion == CHAT_CURIOUS) {
        expressionToDisplay = EXPR_CURIOUS;
    }
    else if (currentChatEmotion == CHAT_SURPRISED) {
        expressionToDisplay = EXPR_SURPRISED;
    }
    else if (currentChatEmotion == CHAT_CONFUSED) {
        expressionToDisplay = EXPR_CONFUSED;
    }
    else if (currentChatEmotion == CHAT_EXCITED) {
        expressionToDisplay = EXPR_EXCITED;
    }
    else if (currentChatEmotion == CHAT_EMPATHETIC) {
        expressionToDisplay = EXPR_EMPATHETIC;
    } 
    else if (currentMood == SLEEPING) {
        expressionToDisplay = EXPR_SLEEPING;
    }
    else {
        expressionToDisplay = EXPR_IDLE;
    }
}