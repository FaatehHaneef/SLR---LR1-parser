#ifndef STACK_H
#define STACK_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

#define MAX_STACK_SIZE 10000
#define MAX_SYMBOL_LEN 50

typedef struct {
    char symbol[MAX_SYMBOL_LEN];  // The grammar symbol (terminal or non-terminal)
    int state;                     // The state number on top of stack
    void* node;                    // Pointer to TreeNode (cast to void* to avoid circular dependency or use forward decl)
} StackElement;

typedef struct {
    StackElement* elements;
    int top;
    int capacity;
} Stack;

// Function declarations
Stack* stack_create(int initial_capacity);
void stack_destroy(Stack* s);
void stack_push(Stack* s, const char* symbol, int state, void* node);
bool stack_pop(Stack* s, int count);
StackElement stack_top(Stack* s);
int stack_top_state(Stack* s);
char* stack_top_symbol(Stack* s);
int stack_size(Stack* s);
bool stack_is_empty(Stack* s);
void stack_print(Stack* s);
void stack_clear(Stack* s);
StackElement* stack_peek_at(Stack* s, int from_top);

#endif
