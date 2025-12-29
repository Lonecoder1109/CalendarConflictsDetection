#include "stack.h"
#include <stdlib.h>
#include <string.h>

// Create stack
Stack* stack_create(int capacity) {
    Stack* stack = (Stack*)malloc(sizeof(Stack));
    stack->operations = (Operation*)malloc(capacity * sizeof(Operation));
    stack->top = -1;
    stack->capacity = capacity;
    return stack;
}

// Push operation - O(1)
void stack_push(Stack* stack, const Operation* op) {
    // Expand if needed
    if (stack->top >= stack->capacity - 1) {
        stack->capacity *= 2;
        stack->operations = (Operation*)realloc(stack->operations, 
                                                 stack->capacity * sizeof(Operation));
    }
    
    stack->top++;
    stack->operations[stack->top] = *op;
}

// Pop operation - O(1)
Operation* stack_pop(Stack* stack) {
    if (stack->top < 0) return NULL;
    
    Operation* op = (Operation*)malloc(sizeof(Operation));
    *op = stack->operations[stack->top];
    stack->top--;
    return op;
}

// Peek at top - O(1)
Operation* stack_peek(Stack* stack) {
    if (stack->top < 0) return NULL;
    return &stack->operations[stack->top];
}

// Check if empty
int stack_is_empty(Stack* stack) {
    return stack->top < 0;
}

// Free stack
void stack_free(Stack* stack) {
    free(stack->operations);
    free(stack);
}