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
    EXPR_EMPATHETIC
};

extern ActiveExpression expressionToDisplay;
void updateExpression();

#endif