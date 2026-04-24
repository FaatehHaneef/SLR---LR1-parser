#include "stack.h"

Stack* stack_create(int initial_capacity) {
    Stack* s = (Stack*)malloc(sizeof(Stack));
    if (!s) return NULL;
    
    s->capacity = initial_capacity > 0 ? initial_capacity : 100;
    s->elements = (StackElement*)malloc(sizeof(StackElement) * s->capacity);
    s->top = -1;
    
    if (!s->elements) {
        free(s);
        return NULL;
    }
    
    return s;
}

void stack_destroy(Stack* s) {
    if (!s) return;
    if (s->elements) free(s->elements);
    free(s);
}

void stack_push(Stack* s, const char* symbol, int state, void* node) {
    if (!s || !symbol) return;
    
    // Resize if needed
    if (s->top + 1 >= s->capacity) {
        s->capacity *= 2;
        StackElement* new_elements = (StackElement*)realloc(s->elements, sizeof(StackElement) * s->capacity);
        if (!new_elements) return;
        s->elements = new_elements;
    }
    
    s->top++;
    strncpy(s->elements[s->top].symbol, symbol, MAX_SYMBOL_LEN - 1);
    s->elements[s->top].symbol[MAX_SYMBOL_LEN - 1] = '\0';
    s->elements[s->top].state = state;
    s->elements[s->top].node = node;
}

bool stack_pop(Stack* s, int count) {
    if (!s || count < 0 || s->top + 1 < count) return false;
    s->top -= count;
    return true;
}

StackElement stack_top(Stack* s) {
    StackElement empty = {"", -1};
    if (!s || s->top < 0) return empty;
    return s->elements[s->top];
}

int stack_top_state(Stack* s) {
    if (!s || s->top < 0) return -1;
    return s->elements[s->top].state;
}

char* stack_top_symbol(Stack* s) {
    if (!s || s->top < 0) return "";
    return s->elements[s->top].symbol;
}

int stack_size(Stack* s) {
    if (!s) return 0;
    return s->top + 1;
}

bool stack_is_empty(Stack* s) {
    if (!s) return true;
    return s->top < 0;
}

void stack_print(Stack* s) {
    if (!s) return;
    printf("Stack (size=%d): [ ", s->top + 1);
    for (int i = 0; i <= s->top; i++) {
        printf("%s(%d) ", s->elements[i].symbol, s->elements[i].state);
    }
    printf("]\n");
}

void stack_clear(Stack* s) {
    if (!s) return;
    s->top = -1;
}

StackElement* stack_peek_at(Stack* s, int from_top) {
    if (!s || from_top < 0 || s->top - from_top < 0) return NULL;
    return &s->elements[s->top - from_top];
}
