#include "parsing_table.h"
#include <ctype.h>

// Forward declarations for FOLLOW set computation
char* computed_follow_sets[MAX_NONTERMINALS][MAX_TERMINALS];
int follow_set_counts[MAX_NONTERMINALS];
static bool follow_computed = false;

ParsingTable* slr_create_parsing_table(Grammar* g, LR0CanonicalCollection* cc) {
    if (!g || !cc) return NULL;
    
    // Compute FOLLOW sets first
    grammar_compute_follow_sets(g);
    
    ParsingTable* table = (ParsingTable*)malloc(sizeof(ParsingTable));
    table->grammar = g;
    table->num_states = cc->num_item_sets;
    table->num_symbols = 0;
    table->shift_reduce_conflicts = 0;
    table->reduce_reduce_conflicts = 0;
    table->is_valid_slr = true;
    table->is_valid_lr1 = false;
    
    // Allocate tables
    table->action_table = (Action**)malloc(sizeof(Action*) * table->num_states);
    table->goto_table = (int**)malloc(sizeof(int*) * table->num_states);
    
    for (int i = 0; i < table->num_states; i++) {
        table->action_table[i] = (Action*)malloc(sizeof(Action) * (MAX_TERMINALS + 1));
        table->goto_table[i] = (int*)malloc(sizeof(int) * MAX_NONTERMINALS);
        
        // Initialize all entries to ERROR
        for (int j = 0; j < MAX_TERMINALS + 1; j++) {
            table->action_table[i][j].action_type = ACTION_ERROR;
            table->action_table[i][j].target_state = -1;
            table->action_table[i][j].production_index = -1;
        }
        
        for (int j = 0; j < MAX_NONTERMINALS; j++) {
            table->goto_table[i][j] = -1;
        }
    }
    
    // Build symbol table for indexing
    table->symbols = (char**)malloc(sizeof(char*) * (MAX_TERMINALS + MAX_NONTERMINALS));
    table->num_symbols_mapped = 0;
    
    // Add $ first (index 0)
    table->symbols[table->num_symbols_mapped] = (char*)malloc(2);
    strcpy(table->symbols[table->num_symbols_mapped], "$");
    int dollar_idx = table->num_symbols_mapped;
    table->num_symbols_mapped++;
    
    // Collect all terminals from productions
    char collected_terminals[MAX_TERMINALS][MAX_SYMBOL_LEN];
    int collected_term_count = 0;
    
    for (int p = 0; p < g->total_productions; p++) {
        Production* prod = g->all_productions[p];
        for (int s = 0; s < prod->length; s++) {
            const char* sym = prod->symbols[s];
            if (is_terminal(g, sym)) {
                // Check if already collected
                bool found = false;
                for (int t = 0; t < collected_term_count; t++) {
                    if (strcmp(collected_terminals[t], sym) == 0) {
                        found = true;
                        break;
                    }
                }
                if (!found && collected_term_count < MAX_TERMINALS) {
                    strcpy(collected_terminals[collected_term_count++], sym);
                }
            }
        }
    }
    
    // Add collected terminals to symbol table
    for (int t = 0; t < collected_term_count; t++) {
        table->symbols[table->num_symbols_mapped] = (char*)malloc(MAX_SYMBOL_LEN);
        strcpy(table->symbols[table->num_symbols_mapped], collected_terminals[t]);
        table->num_symbols_mapped++;
    }
    
    // Add all non-terminals
    for (int i = 0; i < g->num_nonterminals; i++) {
        table->symbols[table->num_symbols_mapped] = (char*)malloc(MAX_SYMBOL_LEN);
        strcpy(table->symbols[table->num_symbols_mapped], g->nonterminals[i].name);
        table->num_symbols_mapped++;
    }
    
    // Fill the parsing table
    for (int state_idx = 0; state_idx < cc->num_item_sets; state_idx++) {
        LR0ItemSet* state = cc->item_sets[state_idx];
        
        // For each item in the state
        for (int item_idx = 0; item_idx < state->num_items; item_idx++) {
            LR0Item* item = &state->items[item_idx];
            Production* prod = g->all_productions[item->production_index];
            
            // Get the non-terminal for this production
            char* nt_name = NULL;
            for (int nt_i = 0; nt_i < g->num_nonterminals; nt_i++) {
                for (int prod_i = 0; prod_i < g->nonterminals[nt_i].num_productions; prod_i++) {
                    if (&g->nonterminals[nt_i].productions[prod_i] == prod) {
                        nt_name = g->nonterminals[nt_i].name;
                        break;
                    }
                }
                if (nt_name) break;
            }
            
            // Check if dot is at end (reduce item)
            if (item->dot_position == prod->length) {
                // Check if this is the accept item (S' -> S •)
                if (prod == &g->nonterminals[g->num_nonterminals - 1].productions[0] && 
                    item->dot_position == 1) {
                    // This is S' -> S •, ACCEPT on $
                    table->action_table[state_idx][dollar_idx].action_type = ACTION_ACCEPT;
                } else {
                    // This is a reduce item
                    // For SLR(1), add reduce action for all terminals in FOLLOW(A)
                    char** follow = grammar_get_follow(nt_name);
                    int follow_count = 0;
                    
                    // Count FOLLOW items
                    if (follow && nt_name) {
                        for (int i = 0; i < MAX_TERMINALS && follow[i]; i++) {
                            follow_count++;
                        }
                    }
                    
                    // If we have FOLLOW set, use it
                    if (follow_count > 0 && follow) {
                        for (int f = 0; f < follow_count; f++) {
                            const char* term = follow[f];
                            
                            // Find symbol index
                            int sym_idx = -1;
                            for (int s = 0; s < table->num_symbols_mapped; s++) {
                                if (strcmp(table->symbols[s], term) == 0) {
                                    sym_idx = s;
                                    break;
                                }
                            }
                            
                            if (sym_idx < 0) continue;
                            
                            // Check for conflict
                            if (table->action_table[state_idx][sym_idx].action_type == ACTION_SHIFT) {
                                table->shift_reduce_conflicts++;
                                table->is_valid_slr = false;
                            } else if (table->action_table[state_idx][sym_idx].action_type == ACTION_REDUCE) {
                                table->reduce_reduce_conflicts++;
                                table->is_valid_slr = false;
                            }
                            
                            table->action_table[state_idx][sym_idx].action_type = ACTION_REDUCE;
                            
                            // Find production index
                            for (int prod_idx = 0; prod_idx < g->total_productions; prod_idx++) {
                                if (g->all_productions[prod_idx] == prod) {
                                    table->action_table[state_idx][sym_idx].production_index = prod_idx;
                                    break;
                                }
                            }
                        }
                    } else {
                        // No FOLLOW set, default to $
                        if (table->action_table[state_idx][dollar_idx].action_type == ACTION_ERROR) {
                            table->action_table[state_idx][dollar_idx].action_type = ACTION_REDUCE;
                            for (int prod_idx = 0; prod_idx < g->total_productions; prod_idx++) {
                                if (g->all_productions[prod_idx] == prod) {
                                    table->action_table[state_idx][dollar_idx].production_index = prod_idx;
                                    break;
                                }
                            }
                        }
                    }
                }
            } else {
                // Dot is not at end
                const char* next_symbol = prod->symbols[item->dot_position];
                
                // Try to find GOTO(state, next_symbol)
                LR0ItemSet* goto_set = lr0_goto(g, state, next_symbol);
                
                if (goto_set) {
                    // Find the state number of goto_set
                    int goto_state = -1;
                    for (int s = 0; s < cc->num_item_sets; s++) {
                        if (lr0_itemsets_equal(goto_set, cc->item_sets[s])) {
                            goto_state = s;
                            break;
                        }
                    }
                    
                    if (goto_state >= 0) {
                        if (is_terminal(g, next_symbol)) {
                            // Find symbol index
                            int sym_idx = -1;
                            for (int s = 0; s < table->num_symbols_mapped; s++) {
                                if (strcmp(table->symbols[s], next_symbol) == 0) {
                                    sym_idx = s;
                                    break;
                                }
                            }
                            
                            if (sym_idx >= 0) {
                                // Check for conflict
                                if (table->action_table[state_idx][sym_idx].action_type == ACTION_REDUCE) {
                                    table->shift_reduce_conflicts++;
                                    table->is_valid_slr = false;
                                }
                                
                                // Shift action
                                table->action_table[state_idx][sym_idx].action_type = ACTION_SHIFT;
                                table->action_table[state_idx][sym_idx].target_state = goto_state;
                            }
                        } else {
                            // GOTO action
                            // Find non-terminal index
                            for (int nt_idx = 0; nt_idx < g->num_nonterminals; nt_idx++) {
                                if (strcmp(g->nonterminals[nt_idx].name, next_symbol) == 0) {
                                    table->goto_table[state_idx][nt_idx] = goto_state;
                                    break;
                                }
                            }
                        }
                    }
                    
                    free(goto_set->items);
                    free(goto_set);
                }
            }
        }
    }
    
    return table;
}

void slr_destroy_parsing_table(ParsingTable* table) {
    if (!table) return;
    
    for (int i = 0; i < table->num_states; i++) {
        free(table->action_table[i]);
        free(table->goto_table[i]);
    }
    
    free(table->action_table);
    free(table->goto_table);
    
    for (int i = 0; i < table->num_symbols_mapped; i++) {
        free(table->symbols[i]);
    }
    free(table->symbols);
    
    free(table);
}

int parsing_table_get_symbol_index(ParsingTable* table, const char* symbol) {
    if (!table || !symbol) return -1;
    
    for (int i = 0; i < table->num_symbols_mapped; i++) {
        if (strcmp(table->symbols[i], symbol) == 0) {
            return i;
        }
    }
    
    return -1;
}

Action* parsing_table_get_action(ParsingTable* table, int state, const char* symbol) {
    if (!table || state < 0 || state >= table->num_states || !symbol) {
        return NULL;
    }
    
    int sym_idx = parsing_table_get_symbol_index(table, symbol);
    if (sym_idx < 0) {
        sym_idx = 0;  // Use $ (end marker) as default
    }
    
    return &table->action_table[state][sym_idx];
}

int parsing_table_get_goto(ParsingTable* table, int state, const char* symbol) {
    if (!table || state < 0 || state >= table->num_states || !symbol) {
        return -1;
    }
    
    // Find non-terminal index
    for (int i = 0; i < table->grammar->num_nonterminals; i++) {
        if (strcmp(table->grammar->nonterminals[i].name, symbol) == 0) {
            return table->goto_table[state][i];
        }
    }
    
    return -1;
}

void parsing_table_set_action(ParsingTable* table, int state, const char* symbol, Action action) {
    if (!table || state < 0 || state >= table->num_states || !symbol) return;
    
    int sym_idx = parsing_table_get_symbol_index(table, symbol);
    if (sym_idx < 0) sym_idx = 0;
    
    table->action_table[state][sym_idx] = action;
}

void parsing_table_set_goto(ParsingTable* table, int state, const char* symbol, int next_state) {
    if (!table || state < 0 || state >= table->num_states || !symbol) return;
    
    for (int i = 0; i < table->grammar->num_nonterminals; i++) {
        if (strcmp(table->grammar->nonterminals[i].name, symbol) == 0) {
            table->goto_table[state][i] = next_state;
            break;
        }
    }
}

void parsing_table_print_action(Action* action, const char* symbol) {
    if (!action) return;
    
    switch (action->action_type) {
        case ACTION_SHIFT:
            printf("s%d", action->target_state);
            break;
        case ACTION_REDUCE:
            printf("r%d", action->production_index);
            break;
        case ACTION_ACCEPT:
            printf("acc");
            break;
        case ACTION_ERROR:
            printf("-");
            break;
    }
}

void slr_print_parsing_table(ParsingTable* table) {
    if (!table) return;
    
    bool use_lr1 = (table->reduce_reduce_conflicts > 0 || table->is_valid_lr1);
    printf("\n===== %s PARSING TABLE =====\n", use_lr1 ? "LR(1)" : "SLR(1)");
    printf("States: %d\n", table->num_states);
    printf("Shift/Reduce Conflicts: %d\n", table->shift_reduce_conflicts);
    printf("Reduce/Reduce Conflicts: %d\n", table->reduce_reduce_conflicts);
    if (use_lr1) {
        printf("Valid LR(1): %s\n\n", table->is_valid_lr1 ? "YES" : "NO");
    } else {
        printf("Valid SLR(1): %s\n\n", table->is_valid_slr ? "YES" : "NO");
    }
    
    // Print header
    printf("State |");
    // Action columns
    int num_terminals = 0;
    for (int i = 0; i < table->num_symbols_mapped; i++) {
        if (is_terminal(table->grammar, table->symbols[i])) {
            printf(" %-5s |", table->symbols[i]);
            num_terminals++;
        }
    }
    // Goto columns
    int num_nonterminals = 0;
    for (int i = 0; i < table->num_symbols_mapped; i++) {
        if (!is_terminal(table->grammar, table->symbols[i])) {
            printf(" %-5s |", table->symbols[i]);
            num_nonterminals++;
        }
    }
    printf("\n");
    
    printf("------|");
    for (int i = 0; i < num_terminals + num_nonterminals; i++) {
        printf("-------|");
    }
    printf("\n");
    
    // Print rows
    for (int state = 0; state < table->num_states; state++) {
        printf("  %2d  |", state);
        
        // Terminals (Action)
        for (int i = 0; i < table->num_symbols_mapped; i++) {
            if (is_terminal(table->grammar, table->symbols[i])) {
                printf(" ");
                int sym_idx = i;
                parsing_table_print_action(&table->action_table[state][sym_idx], table->symbols[i]);
                printf("     |");
            }
        }
        
        // Non-terminals (Goto)
        for (int i = 0; i < table->num_symbols_mapped; i++) {
            if (!is_terminal(table->grammar, table->symbols[i])) {
                printf(" ");
                int nt_idx = -1;
                for (int n = 0; n < table->grammar->num_nonterminals; n++) {
                    if (strcmp(table->grammar->nonterminals[n].name, table->symbols[i]) == 0) {
                        nt_idx = n;
                        break;
                    }
                }
                if (nt_idx >= 0 && table->goto_table[state][nt_idx] >= 0) {
                    printf("%-5d", table->goto_table[state][nt_idx]);
                } else {
                    printf("-    ");
                }
                printf(" |");
            }
        }
        printf("\n");
    }
}

void slr_print_parsing_table_to_file(ParsingTable* table, const char* filename) {
    if (!table) return;
    
    FILE* fp = fopen(filename, "w");
    if (!fp) {
        fprintf(stderr, "Error: Cannot write to file %s\n", filename);
        return;
    }
    
    bool use_lr1 = (table->reduce_reduce_conflicts > 0 || table->is_valid_lr1);
    fprintf(fp, "===== %s PARSING TABLE =====\n", use_lr1 ? "LR(1)" : "SLR(1)");
    fprintf(fp, "States: %d\n", table->num_states);
    fprintf(fp, "Shift/Reduce Conflicts: %d\n", table->shift_reduce_conflicts);
    fprintf(fp, "Reduce/Reduce Conflicts: %d\n", table->reduce_reduce_conflicts);
    if (use_lr1) {
        fprintf(fp, "Valid LR(1): %s\n\n", table->is_valid_lr1 ? "YES" : "NO");
    } else {
        fprintf(fp, "Valid SLR(1): %s\n\n", table->is_valid_slr ? "YES" : "NO");
    }
    
    // Print header
    fprintf(fp, "State |");
    int num_terminals = 0;
    for (int i = 0; i < table->num_symbols_mapped; i++) {
        if (is_terminal(table->grammar, table->symbols[i])) {
            fprintf(fp, " %-5s |", table->symbols[i]);
            num_terminals++;
        }
    }
    int num_nonterminals = 0;
    for (int i = 0; i < table->num_symbols_mapped; i++) {
        if (!is_terminal(table->grammar, table->symbols[i])) {
            fprintf(fp, " %-5s |", table->symbols[i]);
            num_nonterminals++;
        }
    }
    fprintf(fp, "\n");
    
    fprintf(fp, "------|");
    for (int i = 0; i < num_terminals + num_nonterminals; i++) {
        fprintf(fp, "-------|");
    }
    fprintf(fp, "\n");
    
    // Print rows
    for (int state = 0; state < table->num_states; state++) {
        fprintf(fp, "  %2d  |", state);
        
        // Terminals
        for (int i = 0; i < table->num_symbols_mapped; i++) {
            if (is_terminal(table->grammar, table->symbols[i])) {
                fprintf(fp, " ");
                Action* action = &table->action_table[state][i];
                switch (action->action_type) {
                    case ACTION_SHIFT:
                        fprintf(fp, "s%-3d", action->target_state);
                        break;
                    case ACTION_REDUCE:
                        fprintf(fp, "r%-3d", action->production_index);
                        break;
                    case ACTION_ACCEPT:
                        fprintf(fp, "acc ");
                        break;
                    case ACTION_ERROR:
                        fprintf(fp, "-   ");
                        break;
                }
                fprintf(fp, " |");
            }
        }
        
        // Non-terminals
        for (int i = 0; i < table->num_symbols_mapped; i++) {
            if (!is_terminal(table->grammar, table->symbols[i])) {
                fprintf(fp, " ");
                int nt_idx = -1;
                for (int n = 0; n < table->grammar->num_nonterminals; n++) {
                    if (strcmp(table->grammar->nonterminals[n].name, table->symbols[i]) == 0) {
                        nt_idx = n;
                        break;
                    }
                }
                if (nt_idx >= 0 && table->goto_table[state][nt_idx] >= 0) {
                    fprintf(fp, "%-4d ", table->goto_table[state][nt_idx]);
                } else {
                    fprintf(fp, "-    ");
                }
                fprintf(fp, " |");
            }
        }
        fprintf(fp, "\n");
    }
    
    fclose(fp);
}

// ===== LR(1) PARSING TABLE (TODO) =====

ParsingTable* lr1_create_parsing_table(Grammar* g, LR1CanonicalCollection* cc) {
    if (!g || !cc) return NULL;
    
    ParsingTable* table = (ParsingTable*)malloc(sizeof(ParsingTable));
    table->grammar = g;
    table->num_states = cc->num_item_sets;
    table->num_symbols = 0;
    table->shift_reduce_conflicts = 0;
    table->reduce_reduce_conflicts = 0;
    table->is_valid_slr = false;
    table->is_valid_lr1 = true;
    
    // Allocate tables
    table->action_table = (Action**)malloc(sizeof(Action*) * table->num_states);
    table->goto_table = (int**)malloc(sizeof(int*) * table->num_states);
    
    for (int i = 0; i < table->num_states; i++) {
        table->action_table[i] = (Action*)malloc(sizeof(Action) * (MAX_TERMINALS + 1));
        table->goto_table[i] = (int*)malloc(sizeof(int) * MAX_NONTERMINALS);
        
        // Initialize all entries to ERROR
        for (int j = 0; j < MAX_TERMINALS + 1; j++) {
            table->action_table[i][j].action_type = ACTION_ERROR;
            table->action_table[i][j].target_state = -1;
            table->action_table[i][j].production_index = -1;
        }
        
        for (int j = 0; j < MAX_NONTERMINALS; j++) {
            table->goto_table[i][j] = -1;
        }
    }
    
    // Build symbol table for indexing
    table->symbols = (char**)malloc(sizeof(char*) * (MAX_TERMINALS + MAX_NONTERMINALS));
    table->num_symbols_mapped = 0;
    
    // Add $ first (index 0)
    table->symbols[table->num_symbols_mapped] = (char*)malloc(2);
    strcpy(table->symbols[table->num_symbols_mapped], "$");
    int dollar_idx = table->num_symbols_mapped;
    table->num_symbols_mapped++;
    
    // Collect all terminals from productions
    char collected_terminals[MAX_TERMINALS][MAX_SYMBOL_LEN];
    int collected_term_count = 0;
    
    for (int p = 0; p < g->total_productions; p++) {
        Production* prod = g->all_productions[p];
        for (int s = 0; s < prod->length; s++) {
            const char* sym = prod->symbols[s];
            if (is_terminal(g, sym)) {
                // Check if already collected
                bool found = false;
                for (int t = 0; t < collected_term_count; t++) {
                    if (strcmp(collected_terminals[t], sym) == 0) {
                        found = true;
                        break;
                    }
                }
                if (!found && collected_term_count < MAX_TERMINALS) {
                    strcpy(collected_terminals[collected_term_count++], sym);
                }
            }
        }
    }
    
    // Add collected terminals to symbol table
    for (int t = 0; t < collected_term_count; t++) {
        table->symbols[table->num_symbols_mapped] = (char*)malloc(MAX_SYMBOL_LEN);
        strcpy(table->symbols[table->num_symbols_mapped], collected_terminals[t]);
        table->num_symbols_mapped++;
    }
    
    // Add all non-terminals
    for (int i = 0; i < g->num_nonterminals; i++) {
        table->symbols[table->num_symbols_mapped] = (char*)malloc(MAX_SYMBOL_LEN);
        strcpy(table->symbols[table->num_symbols_mapped], g->nonterminals[i].name);
        table->num_symbols_mapped++;
    }
    
    // Fill the parsing table
    for (int state_idx = 0; state_idx < cc->num_item_sets; state_idx++) {
        LR1ItemSet* state = cc->item_sets[state_idx];
        
        // For each item in the state
        for (int item_idx = 0; item_idx < state->num_items; item_idx++) {
            LR1Item* item = &state->items[item_idx];
            Production* prod = g->all_productions[item->production_index];
            
            // Get the non-terminal for this production
            char* nt_name = NULL;
            for (int nt_i = 0; nt_i < g->num_nonterminals; nt_i++) {
                for (int prod_i = 0; prod_i < g->nonterminals[nt_i].num_productions; prod_i++) {
                    if (&g->nonterminals[nt_i].productions[prod_i] == prod) {
                        nt_name = g->nonterminals[nt_i].name;
                        break;
                    }
                }
                if (nt_name) break;
            }
            
            // Check if dot is at end (reduce item)
            if (item->dot_position == prod->length) {
                // Check if this is the accept item (S' -> S •, $)
                if (prod == &g->nonterminals[g->num_nonterminals - 1].productions[0] && 
                    item->dot_position == 1) {
                    // This is S' -> S •, set ACCEPT on lookahead $
                    for (int l = 0; l < item->num_lookaheads; l++) {
                        if (strcmp(item->lookaheads[l], "$") == 0) {
                            table->action_table[state_idx][dollar_idx].action_type = ACTION_ACCEPT;
                            break;
                        }
                    }
                } else {
                    // This is a reduce item
                    // For LR(1), add reduce action only for lookaheads in this item
                    for (int la = 0; la < item->num_lookaheads; la++) {
                        const char* lookahead = item->lookaheads[la];
                        
                        // Find symbol index
                        int sym_idx = -1;
                        for (int s = 0; s < table->num_symbols_mapped; s++) {
                            if (strcmp(table->symbols[s], lookahead) == 0) {
                                sym_idx = s;
                                break;
                            }
                        }
                        
                        if (sym_idx < 0) continue;
                        
                        // Check for conflict
                        if (table->action_table[state_idx][sym_idx].action_type == ACTION_SHIFT) {
                            table->shift_reduce_conflicts++;
                            table->is_valid_lr1 = false;
                        } else if (table->action_table[state_idx][sym_idx].action_type == ACTION_REDUCE) {
                            // Reduce/reduce conflict
                            if (table->action_table[state_idx][sym_idx].production_index != item->production_index) {
                                table->reduce_reduce_conflicts++;
                                table->is_valid_lr1 = false;
                            }
                        }
                        
                        table->action_table[state_idx][sym_idx].action_type = ACTION_REDUCE;
                        
                        // Find production index
                        for (int prod_idx = 0; prod_idx < g->total_productions; prod_idx++) {
                            if (g->all_productions[prod_idx] == prod) {
                                table->action_table[state_idx][sym_idx].production_index = prod_idx;
                                break;
                            }
                        }
                    }
                }
            } else {
                // Dot is not at end
                const char* next_symbol = prod->symbols[item->dot_position];
                
                // Try to find GOTO(state, next_symbol)
                LR1ItemSet* goto_set = lr1_goto(g, state, next_symbol);
                
                if (goto_set) {
                    // Find the state number of goto_set
                    int goto_state = -1;
                    for (int s = 0; s < cc->num_item_sets; s++) {
                        if (lr1_itemsets_equal(goto_set, cc->item_sets[s])) {
                            goto_state = s;
                            break;
                        }
                    }
                    
                    if (goto_state >= 0) {
                        if (is_terminal(g, next_symbol)) {
                            // Find symbol index
                            int sym_idx = -1;
                            for (int s = 0; s < table->num_symbols_mapped; s++) {
                                if (strcmp(table->symbols[s], next_symbol) == 0) {
                                    sym_idx = s;
                                    break;
                                }
                            }
                            
                            if (sym_idx >= 0) {
                                // Check for conflict
                                if (table->action_table[state_idx][sym_idx].action_type == ACTION_REDUCE) {
                                    table->shift_reduce_conflicts++;
                                    table->is_valid_lr1 = false;
                                }
                                
                                // Shift action
                                table->action_table[state_idx][sym_idx].action_type = ACTION_SHIFT;
                                table->action_table[state_idx][sym_idx].target_state = goto_state;
                            }
                        } else {
                            // GOTO action
                            // Find non-terminal index
                            for (int nt_idx = 0; nt_idx < g->num_nonterminals; nt_idx++) {
                                if (strcmp(g->nonterminals[nt_idx].name, next_symbol) == 0) {
                                    table->goto_table[state_idx][nt_idx] = goto_state;
                                    break;
                                }
                            }
                        }
                    }
                    
                    // Clean up goto_set
                    for (int item_i = 0; item_i < goto_set->num_items; item_i++) {
                        for (int l = 0; l < goto_set->items[item_i].num_lookaheads; l++) {
                            free(goto_set->items[item_i].lookaheads[l]);
                        }
                    }
                    free(goto_set->items);
                    free(goto_set);
                }
            }
        }
    }
    
    return table;
}

void lr1_destroy_parsing_table(ParsingTable* table) {
    slr_destroy_parsing_table(table);
}

void lr1_print_parsing_table(ParsingTable* table) {
    slr_print_parsing_table(table);
}

void lr1_print_parsing_table_to_file(ParsingTable* table, const char* filename) {
    slr_print_parsing_table_to_file(table, filename);
}
