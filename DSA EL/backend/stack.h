#ifndef STACK_H
#define STACK_H

#include "event.h"

// Stack structure for undo operations
typedef struct {
    Operation* operations;  // Dynamic array of operations
    int top;                // Top index
    int capacity;           // Maximum capacity
} Stack;

// Core operations
Stack* stack_create(int capacity);
void stack_push(Stack* stack, const Operation* op);
Operation* stack_pop(Stack* stack);
Operation* stack_peek(Stack* stack);
int stack_is_empty(Stack* stack);
void stack_free(Stack* stack);

#endif // STACK_H