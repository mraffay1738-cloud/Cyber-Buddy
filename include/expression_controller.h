#ifndef EXPRESSION_CONTROLLER_H
#define EXPRESSION_CONTROLLER_H

enum ActiveExpression {
    EXPR_IDLE,
    EXPR_HAPPY,
    EXPR_SAD,
    EXPR_ANGRY,
    EXPR_SLEEPING,
    EXPR_CURIOUS,
    EXPR_SURPRISED,
    EXPR_CONFUSED,
    EXPR_EXCITED,
    EXPR_EMPATHETIC,
    EXPR_THINKING,     // waiting for the AI backend to reply
    EXPR_GF,           // personality modes (personality.h)
    EXPR_ROAST,
    EXPR_CRAZY,
    EXPR_KELA,
    EXPR_AMMI,
    EXPR_SHAYAR,
    EXPR_USTAD
};

extern ActiveExpression expressionToDisplay;
void updateExpression();

#endif