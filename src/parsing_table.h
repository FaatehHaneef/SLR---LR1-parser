#ifndef PARSING_TABLE_H
#define PARSING_TABLE_H

#include "grammar.h"
#include "items.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#define ACTION_SHIFT 1
#define ACTION_REDUCE 2
#define ACTION_ACCEPT 3
#define ACTION_ERROR 0

typedef struct {
    int action_type;  // SHIFT, REDUCE, ACCEPT, ERROR
    int target_state; // For SHIFT/GOTO
    int production_index; // For REDUCE (which production to reduce by)
} Action;

typedef struct {
    Action** action_table;  // [state][symbol]
    int** goto_table;       // [state][nonterminal]
    int num_states;
    int num_symbols;
    Grammar* grammar;
    
    // Symbol mapping for indexing
    char** symbols;
    int num_symbols_mapped;
    
    // Conflict tracking
    int shift_reduce_conflicts;
    int reduce_reduce_conflicts;
    bool is_valid_slr;
    bool is_valid_lr1;
} ParsingTable;

typedef struct {
    int num_conflicts;
    int type;  // 1 for shift/reduce, 2 for reduce/reduce
    int state;
    char* symbol;
    int production1;
    int production2;
} Conflict;

// SLR(1) Parsing Table
ParsingTable* slr_create_parsing_table(Grammar* g, LR0CanonicalCollection* cc);
void slr_destroy_parsing_table(ParsingTable* table);
void slr_print_parsing_table(ParsingTable* table);
void slr_print_parsing_table_to_file(ParsingTable* table, const char* filename);

// LR(1) Parsing Table
ParsingTable* lr1_create_parsing_table(Grammar* g, LR1CanonicalCollection* cc);
void lr1_destroy_parsing_table(ParsingTable* table);
void lr1_print_parsing_table(ParsingTable* table);
void lr1_print_parsing_table_to_file(ParsingTable* table, const char* filename);

// Utility functions
int parsing_table_get_symbol_index(ParsingTable* table, const char* symbol);
Action* parsing_table_get_action(ParsingTable* table, int state, const char* symbol);
int parsing_table_get_goto(ParsingTable* table, int state, const char* symbol);
void parsing_table_set_action(ParsingTable* table, int state, const char* symbol, Action action);
void parsing_table_set_goto(ParsingTable* table, int state, const char* symbol, int next_state);
void parsing_table_print_action(Action* action, const char* symbol);

#endif
