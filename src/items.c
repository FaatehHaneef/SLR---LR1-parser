#include "items.h"

// Helper function to add lookahead if not already present
void add_lookahead_if_new(LR1Item* item, const char* lookahead) {
    if (!item || !lookahead) return;
    
    for (int i = 0; i < item->num_lookaheads; i++) {
        if (strcmp(item->lookaheads[i], lookahead) == 0) {
            return;  // Already present
        }
    }
    
    if (item->num_lookaheads < MAX_LOOKAHEADS) {
        item->lookaheads[item->num_lookaheads] = (char*)malloc(strlen(lookahead) + 1);
        strcpy(item->lookaheads[item->num_lookaheads], lookahead);
        item->num_lookaheads++;
    }
}

LR0Item* lr0_create_item(int prod_idx, int dot_pos) {
    LR0Item* item = (LR0Item*)malloc(sizeof(LR0Item));
    if (!item) return NULL;
    item->production_index = prod_idx;
    item->dot_position = dot_pos;
    return item;
}

LR1Item* lr1_create_item(int prod_idx, int dot_pos, char** lookaheads, int num_lookaheads) {
    LR1Item* item = (LR1Item*)malloc(sizeof(LR1Item));
    if (!item) return NULL;
    
    item->production_index = prod_idx;
    item->dot_position = dot_pos;
    item->num_lookaheads = 0;
    
    for (int i = 0; i < num_lookaheads && i < MAX_LOOKAHEADS; i++) {
        if (lookaheads[i]) {
            item->lookaheads[item->num_lookaheads] = (char*)malloc(strlen(lookaheads[i]) + 1);
            strcpy(item->lookaheads[item->num_lookaheads], lookaheads[i]);
            item->num_lookaheads++;
        }
    }
    
    return item;
}

bool lr0_items_equal(LR0Item* a, LR0Item* b) {
    if (!a || !b) return false;
    return (a->production_index == b->production_index && 
            a->dot_position == b->dot_position);
}

bool lr1_items_equal(LR1Item* a, LR1Item* b) {
    if (!a || !b) return false;
    
    if (a->production_index != b->production_index || 
        a->dot_position != b->dot_position) {
        return false;
    }
    
    if (a->num_lookaheads != b->num_lookaheads) return false;
    
    for (int i = 0; i < a->num_lookaheads; i++) {
        bool found = false;
        for (int j = 0; j < b->num_lookaheads; j++) {
            if (strcmp(a->lookaheads[i], b->lookaheads[j]) == 0) {
                found = true;
                break;
            }
        }
        if (!found) return false;
    }
    
    return true;
}

bool lr0_itemset_contains(LR0ItemSet* set, LR0Item* item) {
    if (!set || !item) return false;
    
    for (int i = 0; i < set->num_items; i++) {
        if (lr0_items_equal(&set->items[i], item)) {
            return true;
        }
    }
    return false;
}

bool lr1_itemset_contains(LR1ItemSet* set, LR1Item* item) {
    if (!set || !item) return false;
    
    for (int i = 0; i < set->num_items; i++) {
        if (lr1_items_equal(&set->items[i], item)) {
            return true;
        }
    }
    return false;
}

bool lr0_itemsets_equal(LR0ItemSet* a, LR0ItemSet* b) {
    if (!a || !b) return false;
    if (a->num_items != b->num_items) return false;
    
    for (int i = 0; i < a->num_items; i++) {
        bool found = false;
        for (int j = 0; j < b->num_items; j++) {
            if (lr0_items_equal(&a->items[i], &b->items[j])) {
                found = true;
                break;
            }
        }
        if (!found) return false;
    }
    return true;
}

bool lr1_itemsets_equal(LR1ItemSet* a, LR1ItemSet* b) {
    if (!a || !b) return false;
    if (a->num_items != b->num_items) return false;
    
    for (int i = 0; i < a->num_items; i++) {
        bool found = false;
        for (int j = 0; j < b->num_items; j++) {
            if (lr1_items_equal(&a->items[i], &b->items[j])) {
                found = true;
                break;
            }
        }
        if (!found) return false;
    }
    return true;
}

// LR(0) CLOSURE Operation
void lr0_closure(Grammar* g, LR0ItemSet* item_set) {
    if (!g || !item_set) return;
    
    int i = 0;
    while (i < item_set->num_items) {
        LR0Item* current = &item_set->items[i];
        
        // Get the production
        Production* prod = g->all_productions[current->production_index];
        
        // Check if there's a symbol after the dot
        if (current->dot_position < prod->length) {
            const char* next_symbol = prod->symbols[current->dot_position];
            
            // If it's a non-terminal, add all its productions to closure
            if (is_nonterminal(g, next_symbol)) {
                // Find the non-terminal
                for (int nt_idx = 0; nt_idx < g->num_nonterminals; nt_idx++) {
                    if (strcmp(g->nonterminals[nt_idx].name, next_symbol) == 0) {
                        // Add all productions of this non-terminal
                        for (int prod_idx = 0; prod_idx < g->nonterminals[nt_idx].num_productions; prod_idx++) {
                            // Find this production in all_productions
                            for (int j = 0; j < g->total_productions; j++) {
                                if (g->all_productions[j] == &g->nonterminals[nt_idx].productions[prod_idx]) {
                                    LR0Item new_item;
                                    new_item.production_index = j;
                                    new_item.dot_position = 0;
                                    
                                    if (!lr0_itemset_contains(item_set, &new_item)) {
                                        if (item_set->num_items < MAX_ITEMS_IN_STATE) {
                                            item_set->items[item_set->num_items++] = new_item;
                                        }
                                    }
                                    break;
                                }
                            }
                        }
                        break;
                    }
                }
            }
        }
        
        i++;
    }
}

// LR(0) GOTO Operation
LR0ItemSet* lr0_goto(Grammar* g, LR0ItemSet* item_set, const char* symbol) {
    if (!g || !item_set || !symbol) return NULL;
    
    LR0ItemSet* result = (LR0ItemSet*)malloc(sizeof(LR0ItemSet));
    result->items = (LR0Item*)malloc(sizeof(LR0Item) * MAX_ITEMS_IN_STATE);
    result->num_items = 0;
    result->state_number = -1;
    
    // Find all items with symbol after dot
    for (int i = 0; i < item_set->num_items; i++) {
        LR0Item* item = &item_set->items[i];
        Production* prod = g->all_productions[item->production_index];
        
        if (item->dot_position < prod->length) {
            if (strcmp(prod->symbols[item->dot_position], symbol) == 0) {
                // Move dot past the symbol
                LR0Item new_item;
                new_item.production_index = item->production_index;
                new_item.dot_position = item->dot_position + 1;
                
                if (!lr0_itemset_contains(result, &new_item)) {
                    result->items[result->num_items++] = new_item;
                }
            }
        }
    }
    
    if (result->num_items == 0) {
        free(result->items);
        free(result);
        return NULL;
    }
    
    // Apply closure
    lr0_closure(g, result);
    
    return result;
}

// Create LR(0) Canonical Collection
LR0CanonicalCollection* lr0_create_canonical_collection(Grammar* g) {
    if (!g || !g->start_prime_symbol) return NULL;
    
    LR0CanonicalCollection* cc = (LR0CanonicalCollection*)malloc(sizeof(LR0CanonicalCollection));
    cc->grammar = g;
    cc->item_sets = (LR0ItemSet**)malloc(sizeof(LR0ItemSet*) * MAX_ITEM_SETS);
    cc->num_item_sets = 0;
    
    // Initialize with I0: CLOSURE({[S' -> • S]})
    LR0ItemSet* I0 = (LR0ItemSet*)malloc(sizeof(LR0ItemSet));
    I0->items = (LR0Item*)malloc(sizeof(LR0Item) * MAX_ITEMS_IN_STATE);
    I0->num_items = 1;
    I0->state_number = 0;
    
    // First production is S' -> S (added during augmentation)
    I0->items[0].production_index = 0;
    I0->items[0].dot_position = 0;
    
    lr0_closure(g, I0);
    
    cc->item_sets[0] = I0;
    cc->num_item_sets = 1;
    
    // Generate all other item sets
    int i = 0;
    while (i < cc->num_item_sets) {
        LR0ItemSet* current = cc->item_sets[i];
        
        // Collect all unique symbols that appear after dots
        char symbols[MAX_SYMBOLS][MAX_SYMBOL_LEN];
        int symbol_count = 0;
        
        for (int j = 0; j < current->num_items; j++) {
            Production* prod = g->all_productions[current->items[j].production_index];
            if (current->items[j].dot_position < prod->length) {
                const char* sym = prod->symbols[current->items[j].dot_position];
                
                // Check if already in symbols list
                bool found = false;
                for (int k = 0; k < symbol_count; k++) {
                    if (strcmp(symbols[k], sym) == 0) {
                        found = true;
                        break;
                    }
                }
                
                if (!found && symbol_count < MAX_SYMBOLS) {
                    strcpy(symbols[symbol_count++], sym);
                }
            }
        }
        
        // For each symbol, compute GOTO
        for (int j = 0; j < symbol_count; j++) {
            LR0ItemSet* new_set = lr0_goto(g, current, symbols[j]);
            
            if (new_set) {
                // Check if this set already exists
                bool exists = false;
                int existing_index = -1;
                
                for (int k = 0; k < cc->num_item_sets; k++) {
                    if (lr0_itemsets_equal(new_set, cc->item_sets[k])) {
                        exists = true;
                        existing_index = k;
                        break;
                    }
                }
                
                if (exists) {
                    // Free the new set as it's a duplicate
                    free(new_set->items);
                    free(new_set);
                } else if (cc->num_item_sets < MAX_ITEM_SETS) {
                    // Add new set
                    new_set->state_number = cc->num_item_sets;
                    cc->item_sets[cc->num_item_sets++] = new_set;
                }
            }
        }
        
        i++;
    }
    
    return cc;
}

void lr0_destroy_canonical_collection(LR0CanonicalCollection* cc) {
    if (!cc) return;
    
    for (int i = 0; i < cc->num_item_sets; i++) {
        if (cc->item_sets[i]) {
            free(cc->item_sets[i]->items);
            free(cc->item_sets[i]);
        }
    }
    
    free(cc->item_sets);
    free(cc);
}

void lr0_print_canonical_collection(LR0CanonicalCollection* cc) {
    if (!cc) return;
    
    printf("\n===== LR(0) CANONICAL COLLECTION =====\n");
    printf("Total Item Sets: %d\n\n", cc->num_item_sets);
    
    for (int i = 0; i < cc->num_item_sets; i++) {
        LR0ItemSet* set = cc->item_sets[i];
        printf("I%d:\n", i);
        
        for (int j = 0; j < set->num_items; j++) {
            LR0Item* item = &set->items[j];
            Production* prod = cc->grammar->all_productions[item->production_index];
            
            // Find non-terminal name
            char* nt_name = NULL;
            for (int k = 0; k < cc->grammar->num_nonterminals; k++) {
                for (int l = 0; l < cc->grammar->nonterminals[k].num_productions; l++) {
                    if (&cc->grammar->nonterminals[k].productions[l] == prod) {
                        nt_name = cc->grammar->nonterminals[k].name;
                        break;
                    }
                }
                if (nt_name) break;
            }
            
            if (!nt_name) nt_name = "UNKNOWN";
            
            printf("  %s -> ", nt_name);
            
            for (int k = 0; k < prod->length; k++) {
                if (k == item->dot_position) printf("• ");
                printf("%s ", prod->symbols[k]);
            }
            
            if (item->dot_position == prod->length) printf("•");
            printf("\n");
        }
        printf("\n");
    }
}

void lr0_print_canonical_collection_to_file(LR0CanonicalCollection* cc, const char* filename) {
    if (!cc) return;
    
    FILE* fp = fopen(filename, "w");
    if (!fp) {
        fprintf(stderr, "Error: Cannot write to file %s\n", filename);
        return;
    }
    
    fprintf(fp, "===== LR(0) CANONICAL COLLECTION =====\n");
    fprintf(fp, "Total Item Sets: %d\n\n", cc->num_item_sets);
    
    for (int i = 0; i < cc->num_item_sets; i++) {
        LR0ItemSet* set = cc->item_sets[i];
        fprintf(fp, "I%d:\n", i);
        
        for (int j = 0; j < set->num_items; j++) {
            LR0Item* item = &set->items[j];
            Production* prod = cc->grammar->all_productions[item->production_index];
            
            char* nt_name = NULL;
            for (int k = 0; k < cc->grammar->num_nonterminals; k++) {
                for (int l = 0; l < cc->grammar->nonterminals[k].num_productions; l++) {
                    if (&cc->grammar->nonterminals[k].productions[l] == prod) {
                        nt_name = cc->grammar->nonterminals[k].name;
                        break;
                    }
                }
                if (nt_name) break;
            }
            
            if (!nt_name) nt_name = "UNKNOWN";
            
            fprintf(fp, "  %s -> ", nt_name);
            
            for (int k = 0; k < prod->length; k++) {
                if (k == item->dot_position) fprintf(fp, "• ");
                fprintf(fp, "%s ", prod->symbols[k]);
            }
            
            if (item->dot_position == prod->length) fprintf(fp, "•");
            fprintf(fp, "\n");
        }
        fprintf(fp, "\n");
    }
    
    fclose(fp);
}

// ===== LR(1) ITEMS IMPLEMENTATION =====

// ============= LR(1) CLOSURE and GOTO =============

void lr1_closure(Grammar* g, LR1ItemSet* item_set) {
    if (!g || !item_set) return;
    
    // First compute FIRST sets if not done
    grammar_compute_first_sets(g);
    
    int i = 0;
    while (i < item_set->num_items) {
        LR1Item* current = &item_set->items[i];
        
        // Get the production
        Production* prod = g->all_productions[current->production_index];
        
        // Check if there's a symbol after the dot
        if (current->dot_position < prod->length) {
            const char* next_symbol = prod->symbols[current->dot_position];
            
            // If it's a non-terminal, add all its productions to closure
            if (is_nonterminal(g, next_symbol)) {
                // Find the non-terminal
                for (int nt_idx = 0; nt_idx < g->num_nonterminals; nt_idx++) {
                    if (strcmp(g->nonterminals[nt_idx].name, next_symbol) == 0) {
                        // Add all productions of this non-terminal
                        for (int prod_idx = 0; prod_idx < g->nonterminals[nt_idx].num_productions; prod_idx++) {
                            // Find this production in all_productions
                            for (int j = 0; j < g->total_productions; j++) {
                                if (g->all_productions[j] == &g->nonterminals[nt_idx].productions[prod_idx]) {
                                    // Compute lookahead: FIRST(β·a)
                                    char** lookaheads = (char**)malloc(sizeof(char*) * MAX_LOOKAHEADS);
                                    int lookahead_count = 0;
                                    
                                    // For each symbol after next_symbol in current production
                                    bool all_nullable = true;
                                    for (int sym_idx = current->dot_position + 1; sym_idx < prod->length; sym_idx++) {
                                        const char* sym = prod->symbols[sym_idx];
                                        
                                        if (is_terminal(g, sym)) {
                                            lookaheads[lookahead_count] = (char*)malloc(strlen(sym) + 1);
                                            strcpy(lookaheads[lookahead_count], sym);
                                            lookahead_count++;
                                            all_nullable = false;
                                            break;
                                        } else {
                                            // Add FIRST(sym) to lookaheads
                                            char** first = grammar_get_first(sym);
                                            if (first) {
                                                bool has_epsilon = false;
                                                for (int f = 0; first[f] && f < MAX_LOOKAHEADS; f++) {
                                                    if (strcmp(first[f], "epsilon") != 0) {
                                                        // Check if already in lookaheads
                                                        bool found = false;
                                                        for (int l = 0; l < lookahead_count; l++) {
                                                            if (strcmp(lookaheads[l], first[f]) == 0) {
                                                                found = true;
                                                                break;
                                                            }
                                                        }
                                                        if (!found && lookahead_count < MAX_LOOKAHEADS) {
                                                            lookaheads[lookahead_count] = (char*)malloc(strlen(first[f]) + 1);
                                                            strcpy(lookaheads[lookahead_count], first[f]);
                                                            lookahead_count++;
                                                        }
                                                    } else {
                                                        has_epsilon = true;
                                                    }
                                                }
                                                
                                                if (!has_epsilon) {
                                                    all_nullable = false;
                                                    break;
                                                }
                                            }
                                        }
                                    }
                                    
                                    // If all following symbols nullable, add current item's lookaheads
                                    if (all_nullable) {
                                        for (int l = 0; l < current->num_lookaheads && lookahead_count < MAX_LOOKAHEADS; l++) {
                                            // Check if already added
                                            bool found = false;
                                            for (int k = 0; k < lookahead_count; k++) {
                                                if (strcmp(lookaheads[k], current->lookaheads[l]) == 0) {
                                                    found = true;
                                                    break;
                                                }
                                            }
                                            if (!found) {
                                                lookaheads[lookahead_count] = (char*)malloc(strlen(current->lookaheads[l]) + 1);
                                                strcpy(lookaheads[lookahead_count], current->lookaheads[l]);
                                                lookahead_count++;
                                            }
                                        }
                                    }
                                    
                                    // Create new LR(1) item
                                    LR1Item new_item;
                                    new_item.production_index = j;
                                    new_item.dot_position = 0;
                                    new_item.num_lookaheads = lookahead_count;
                                    for (int l = 0; l < lookahead_count; l++) {
                                        new_item.lookaheads[l] = lookaheads[l];
                                    }
                                    
                                    // Check if item already exists
                                    if (!lr1_itemset_contains(item_set, &new_item)) {
                                        if (item_set->num_items < MAX_ITEMS_IN_STATE) {
                                            item_set->items[item_set->num_items++] = new_item;
                                        }
                                    } else {
                                        // Item exists, merge lookaheads
                                        for (int k = 0; k < item_set->num_items; k++) {
                                            if (item_set->items[k].production_index == j && item_set->items[k].dot_position == 0) {
                                                for (int l = 0; l < lookahead_count; l++) {
                                                    add_lookahead_if_new(&item_set->items[k], lookaheads[l]);
                                                }
                                                break;
                                            }
                                        }
                                        // Free lookaheads
                                        for (int l = 0; l < lookahead_count; l++) {
                                            free(lookaheads[l]);
                                        }
                                    }
                                    free(lookaheads);
                                    break;
                                }
                            }
                        }
                        break;
                    }
                }
            }
        }
        
        i++;
    }
}

LR1ItemSet* lr1_goto(Grammar* g, LR1ItemSet* item_set, const char* symbol) {
    if (!g || !item_set || !symbol) return NULL;
    
    LR1ItemSet* result = (LR1ItemSet*)malloc(sizeof(LR1ItemSet));
    result->items = (LR1Item*)malloc(sizeof(LR1Item) * MAX_ITEMS_IN_STATE);
    result->num_items = 0;
    result->state_number = -1;
    
    // Find all items with symbol after dot
    for (int i = 0; i < item_set->num_items; i++) {
        LR1Item* item = &item_set->items[i];
        Production* prod = g->all_productions[item->production_index];
        
        if (item->dot_position < prod->length) {
            if (strcmp(prod->symbols[item->dot_position], symbol) == 0) {
                // Move dot past the symbol
                LR1Item new_item;
                new_item.production_index = item->production_index;
                new_item.dot_position = item->dot_position + 1;
                new_item.num_lookaheads = item->num_lookaheads;
                
                for (int l = 0; l < item->num_lookaheads; l++) {
                    new_item.lookaheads[l] = (char*)malloc(strlen(item->lookaheads[l]) + 1);
                    strcpy(new_item.lookaheads[l], item->lookaheads[l]);
                }
                
                if (!lr1_itemset_contains(result, &new_item)) {
                    result->items[result->num_items++] = new_item;
                } else {
                    // Item exists, merge lookaheads
                    for (int k = 0; k < result->num_items; k++) {
                        if (result->items[k].production_index == new_item.production_index && 
                            result->items[k].dot_position == new_item.dot_position) {
                            for (int l = 0; l < new_item.num_lookaheads; l++) {
                                add_lookahead_if_new(&result->items[k], new_item.lookaheads[l]);
                            }
                            break;
                        }
                    }
                    // Free the new item's lookaheads
                    for (int l = 0; l < new_item.num_lookaheads; l++) {
                        free(new_item.lookaheads[l]);
                    }
                }
            }
        }
    }
    
    if (result->num_items == 0) {
        free(result->items);
        free(result);
        return NULL;
    }
    
    // Apply closure
    lr1_closure(g, result);
    
    return result;
}

LR1CanonicalCollection* lr1_create_canonical_collection(Grammar* g) {
    if (!g || !g->start_prime_symbol) return NULL;
    
    LR1CanonicalCollection* cc = (LR1CanonicalCollection*)malloc(sizeof(LR1CanonicalCollection));
    cc->grammar = g;
    cc->item_sets = (LR1ItemSet**)malloc(sizeof(LR1ItemSet*) * MAX_ITEM_SETS);
    cc->num_item_sets = 0;
    
    // Initialize with I0: CLOSURE({[S' -> • S, $]})
    LR1ItemSet* I0 = (LR1ItemSet*)malloc(sizeof(LR1ItemSet));
    I0->items = (LR1Item*)malloc(sizeof(LR1Item) * MAX_ITEMS_IN_STATE);
    I0->num_items = 1;
    I0->state_number = 0;
    
    // First production is S' -> S (added during augmentation)
    I0->items[0].production_index = 0;
    I0->items[0].dot_position = 0;
    I0->items[0].num_lookaheads = 1;
    I0->items[0].lookaheads[0] = (char*)malloc(2);
    strcpy(I0->items[0].lookaheads[0], "$");
    
    lr1_closure(g, I0);
    
    cc->item_sets[0] = I0;
    cc->num_item_sets = 1;
    
    // Generate all other item sets
    int i = 0;
    while (i < cc->num_item_sets) {
        LR1ItemSet* current = cc->item_sets[i];
        
        // Collect all unique symbols that appear after dots
        char symbols[MAX_SYMBOLS][MAX_SYMBOL_LEN];
        int symbol_count = 0;
        
        for (int j = 0; j < current->num_items; j++) {
            Production* prod = g->all_productions[current->items[j].production_index];
            if (current->items[j].dot_position < prod->length) {
                const char* sym = prod->symbols[current->items[j].dot_position];
                
                // Check if already in symbols list
                bool found = false;
                for (int k = 0; k < symbol_count; k++) {
                    if (strcmp(symbols[k], sym) == 0) {
                        found = true;
                        break;
                    }
                }
                
                if (!found && symbol_count < MAX_SYMBOLS) {
                    strcpy(symbols[symbol_count++], sym);
                }
            }
        }
        
        // For each symbol, compute GOTO
        for (int j = 0; j < symbol_count; j++) {
            LR1ItemSet* new_set = lr1_goto(g, current, symbols[j]);
            
            if (new_set) {
                // Check if this set already exists
                bool exists = false;
                
                for (int k = 0; k < cc->num_item_sets; k++) {
                    if (lr1_itemsets_equal(new_set, cc->item_sets[k])) {
                        exists = true;
                        break;
                    }
                }
                
                if (exists) {
                    // Free the new set as it's a duplicate
                    for (int item_i = 0; item_i < new_set->num_items; item_i++) {
                        for (int l = 0; l < new_set->items[item_i].num_lookaheads; l++) {
                            free(new_set->items[item_i].lookaheads[l]);
                        }
                    }
                    free(new_set->items);
                    free(new_set);
                } else if (cc->num_item_sets < MAX_ITEM_SETS) {
                    // Add new set
                    new_set->state_number = cc->num_item_sets;
                    cc->item_sets[cc->num_item_sets++] = new_set;
                }
            }
        }
        
        i++;
    }
    
    return cc;
}

void lr1_destroy_canonical_collection(LR1CanonicalCollection* cc) {
    if (!cc) return;
    
    for (int i = 0; i < cc->num_item_sets; i++) {
        if (cc->item_sets[i]) {
            for (int j = 0; j < cc->item_sets[i]->num_items; j++) {
                for (int k = 0; k < cc->item_sets[i]->items[j].num_lookaheads; k++) {
                    if (cc->item_sets[i]->items[j].lookaheads[k]) {
                        free(cc->item_sets[i]->items[j].lookaheads[k]);
                    }
                }
            }
            if (cc->item_sets[i]->items) {
                free(cc->item_sets[i]->items);
            }
            free(cc->item_sets[i]);
        }
    }
    
    if (cc->item_sets) {
        free(cc->item_sets);
    }
    
    free(cc);
}

void lr1_print_canonical_collection(LR1CanonicalCollection* cc) {
    if (!cc) return;
    
    printf("\n===== LR(1) CANONICAL COLLECTION =====\n");
    printf("Total Item Sets: %d\n\n", cc->num_item_sets);
    
    for (int i = 0; i < cc->num_item_sets; i++) {
        LR1ItemSet* set = cc->item_sets[i];
        printf("I%d:\n", i);
        
        for (int j = 0; j < set->num_items; j++) {
            LR1Item* item = &set->items[j];
            Production* prod = cc->grammar->all_productions[item->production_index];
            
            // Find non-terminal name
            char* nt_name = NULL;
            for (int k = 0; k < cc->grammar->num_nonterminals; k++) {
                for (int l = 0; l < cc->grammar->nonterminals[k].num_productions; l++) {
                    if (&cc->grammar->nonterminals[k].productions[l] == prod) {
                        nt_name = cc->grammar->nonterminals[k].name;
                        break;
                    }
                }
                if (nt_name) break;
            }
            
            if (!nt_name) nt_name = "UNKNOWN";
            
            printf("  %s -> ", nt_name);
            
            for (int k = 0; k < prod->length; k++) {
                if (k == item->dot_position) printf("• ");
                printf("%s ", prod->symbols[k]);
            }
            
            if (item->dot_position == prod->length) printf("•");
            
            // Print lookaheads
            printf("  [");
            for (int k = 0; k < item->num_lookaheads; k++) {
                if (k > 0) printf(", ");
                printf("%s", item->lookaheads[k]);
            }
            printf("]\n");
        }
        printf("\n");
    }
}

void lr1_print_canonical_collection_to_file(LR1CanonicalCollection* cc, const char* filename) {
    if (!cc) return;
    
    FILE* fp = fopen(filename, "w");
    if (!fp) {
        fprintf(stderr, "Error: Cannot write to file %s\n", filename);
        return;
    }
    
    fprintf(fp, "===== LR(1) CANONICAL COLLECTION =====\n");
    fprintf(fp, "Total Item Sets: %d\n\n", cc->num_item_sets);
    
    for (int i = 0; i < cc->num_item_sets; i++) {
        LR1ItemSet* set = cc->item_sets[i];
        fprintf(fp, "I%d:\n", i);
        
        for (int j = 0; j < set->num_items; j++) {
            LR1Item* item = &set->items[j];
            Production* prod = cc->grammar->all_productions[item->production_index];
            
            char* nt_name = NULL;
            for (int k = 0; k < cc->grammar->num_nonterminals; k++) {
                for (int l = 0; l < cc->grammar->nonterminals[k].num_productions; l++) {
                    if (&cc->grammar->nonterminals[k].productions[l] == prod) {
                        nt_name = cc->grammar->nonterminals[k].name;
                        break;
                    }
                }
                if (nt_name) break;
            }
            
            if (!nt_name) nt_name = "UNKNOWN";
            
            fprintf(fp, "  %s -> ", nt_name);
            
            for (int k = 0; k < prod->length; k++) {
                if (k == item->dot_position) fprintf(fp, "• ");
                fprintf(fp, "%s ", prod->symbols[k]);
            }
            
            if (item->dot_position == prod->length) fprintf(fp, "•");
            
            fprintf(fp, "  [");
            for (int k = 0; k < item->num_lookaheads; k++) {
                if (k > 0) fprintf(fp, ", ");
                fprintf(fp, "%s", item->lookaheads[k]);
            }
            fprintf(fp, "]\n");
        }
        fprintf(fp, "\n");
    }
    
    fclose(fp);
}
