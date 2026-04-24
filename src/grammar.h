#ifndef GRAMMAR_H
#define GRAMMAR_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

#define MAX_PRODUCTIONS 500
#define MAX_SYMBOLS_PER_PROD 50
#define MAX_SYMBOL_LEN 50
#define MAX_PRODUCTIONS_PER_NT 100
#define MAX_NONTERMINALS 100
#define MAX_TERMINALS 100

typedef struct {
    char** symbols;      // Array of symbols in this production
    int length;          // Number of symbols in this production
} Production;

typedef struct {
    char name[MAX_SYMBOL_LEN];
    Production* productions;
    int num_productions;
} NonTerminal;

typedef struct {
    NonTerminal* nonterminals;
    int num_nonterminals;
    
    char* start_symbol;
    char* start_prime_symbol;
    
    // For quick lookup
    NonTerminal* nt_table[MAX_NONTERMINALS];
    int nt_count;
    
    // All productions in order
    Production* all_productions[MAX_PRODUCTIONS];
    int total_productions;
    
} Grammar;

// Function declarations
Grammar* grammar_create();
void grammar_destroy(Grammar* g);
bool grammar_read_from_file(Grammar* g, const char* filename);
void grammar_augment(Grammar* g);
bool is_nonterminal(Grammar* g, const char* symbol);
bool is_terminal(Grammar* g, const char* symbol);
void grammar_print(Grammar* g);
void grammar_print_to_file(Grammar* g, const char* filename);
void grammar_compute_first_sets(Grammar* g);
void grammar_compute_follow_sets(Grammar* g);
char** grammar_get_first(const char* symbol);
char** grammar_get_follow(const char* symbol);

#endif
