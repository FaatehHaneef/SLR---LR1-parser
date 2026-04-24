#ifndef ITEMS_H
#define ITEMS_H

#include "grammar.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

#define MAX_ITEMS_IN_STATE 1000
#define MAX_ITEM_SETS 5000
#define MAX_LOOKAHEADS 50
#define MAX_SYMBOLS 200

// LR(0) Item: position (dot) in a production
typedef struct {
    int production_index;  // Which production from all_productions
    int dot_position;      // Position of dot (0 to length of production)
} LR0Item;

// LR(1) Item: LR(0) item + lookahead terminal(s)
typedef struct {
    int production_index;
    int dot_position;
    char* lookaheads[MAX_LOOKAHEADS];  // Lookahead symbols
    int num_lookaheads;
} LR1Item;

// Item Set (Canonical Collection item)
typedef struct {
    LR0Item* items;
    int num_items;
    int state_number;
} LR0ItemSet;

typedef struct {
    LR1Item* items;
    int num_items;
    int state_number;
} LR1ItemSet;

// Canonical Collections
typedef struct {
    LR0ItemSet** item_sets;
    int num_item_sets;
    Grammar* grammar;
} LR0CanonicalCollection;

typedef struct {
    LR1ItemSet** item_sets;
    int num_item_sets;
    Grammar* grammar;
} LR1CanonicalCollection;

// Function declarations for LR(0) items
LR0CanonicalCollection* lr0_create_canonical_collection(Grammar* g);
void lr0_destroy_canonical_collection(LR0CanonicalCollection* cc);
void lr0_closure(Grammar* g, LR0ItemSet* item_set);
LR0ItemSet* lr0_goto(Grammar* g, LR0ItemSet* item_set, const char* symbol);
void lr0_print_canonical_collection(LR0CanonicalCollection* cc);
void lr0_print_canonical_collection_to_file(LR0CanonicalCollection* cc, const char* filename);

// Function declarations for LR(1) items
LR1CanonicalCollection* lr1_create_canonical_collection(Grammar* g);
void lr1_destroy_canonical_collection(LR1CanonicalCollection* cc);
void lr1_closure(Grammar* g, LR1ItemSet* item_set);
LR1ItemSet* lr1_goto(Grammar* g, LR1ItemSet* item_set, const char* symbol);
void lr1_print_canonical_collection(LR1CanonicalCollection* cc);
void lr1_print_canonical_collection_to_file(LR1CanonicalCollection* cc, const char* filename);

// Utility functions
LR0Item* lr0_create_item(int prod_idx, int dot_pos);
LR1Item* lr1_create_item(int prod_idx, int dot_pos, char** lookaheads, int num_lookaheads);
bool lr0_items_equal(LR0Item* a, LR0Item* b);
bool lr1_items_equal(LR1Item* a, LR1Item* b);
bool lr0_itemsets_equal(LR0ItemSet* a, LR0ItemSet* b);
bool lr1_itemsets_equal(LR1ItemSet* a, LR1ItemSet* b);
bool lr0_itemset_contains(LR0ItemSet* set, LR0Item* item);
bool lr1_itemset_contains(LR1ItemSet* set, LR1Item* item);
void add_lookahead_if_new(LR1Item* item, const char* lookahead);

#endif
