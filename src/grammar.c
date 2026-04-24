#include "grammar.h"
#include <ctype.h>

// Global FIRST and FOLLOW sets
static char* first_sets[MAX_NONTERMINALS][MAX_TERMINALS];
static int first_counts[MAX_NONTERMINALS];
static char* follow_sets[MAX_NONTERMINALS][MAX_TERMINALS];
static int follow_counts[MAX_NONTERMINALS];
static bool first_computed = false;
static bool follow_computed = false;
static Grammar* grammar_for_sets = NULL;

// Helper: Add symbol to FIRST/FOLLOW set if not already present
static bool add_to_set(char** set, int* count, const char* symbol) {
    if (!symbol || *count >= MAX_TERMINALS) return false;
    
    for (int i = 0; i < *count; i++) {
        if (strcmp(set[i], symbol) == 0) return false;  // Already present
    }
    
    set[*count] = (char*)malloc(strlen(symbol) + 1);
    strcpy(set[*count], symbol);
    (*count)++;
    return true;
}

// Helper: Get index of non-terminal
static int get_nt_index(const char* nt_name) {
    if (!grammar_for_sets || !nt_name) return -1;
    
    for (int i = 0; i < grammar_for_sets->num_nonterminals; i++) {
        if (strcmp(grammar_for_sets->nonterminals[i].name, nt_name) == 0) {
            return i;
        }
    }
    return -1;
}

Grammar* grammar_create() {
    Grammar* g = (Grammar*)malloc(sizeof(Grammar));
    if (!g) return NULL;
    
    g->nonterminals = (NonTerminal*)malloc(sizeof(NonTerminal) * MAX_NONTERMINALS);
    g->num_nonterminals = 0;
    g->nt_count = 0;
    g->total_productions = 0;
    g->start_symbol = NULL;
    g->start_prime_symbol = NULL;
    
    memset(g->nt_table, 0, sizeof(g->nt_table));
    memset(g->all_productions, 0, sizeof(g->all_productions));
    memset(first_sets, 0, sizeof(first_sets));
    memset(follow_sets, 0, sizeof(follow_sets));
    memset(first_counts, 0, sizeof(first_counts));
    memset(follow_counts, 0, sizeof(follow_counts));
    
    return g;
}

void grammar_destroy(Grammar* g) {
    if (!g) return;
    
    for (int i = 0; i < g->num_nonterminals; i++) {
        if (g->nonterminals[i].productions) {
            for (int j = 0; j < g->nonterminals[i].num_productions; j++) {
                if (g->nonterminals[i].productions[j].symbols) {
                    for (int k = 0; k < g->nonterminals[i].productions[j].length; k++) {
                        free(g->nonterminals[i].productions[j].symbols[k]);
                    }
                    free(g->nonterminals[i].productions[j].symbols);
                }
            }
            free(g->nonterminals[i].productions);
        }
    }
    
    free(g->nonterminals);
    if (g->start_symbol) free(g->start_symbol);
    if (g->start_prime_symbol) free(g->start_prime_symbol);
    
    free(g);
}

bool is_nonterminal_name(const char* s) {
    if (!s || strlen(s) == 0) return false;
    if (!isupper(s[0])) return false;
    
    for (int i = 0; s[i]; i++) {
        if (!isalnum(s[i]) && s[i] != '_') return false;
    }
    return true;
}

bool grammar_read_from_file(Grammar* g, const char* filename) {
    FILE* fp = fopen(filename, "r");
    if (!fp) {
        fprintf(stderr, "Error: Cannot open file %s\n", filename);
        return false;
    }
    
    char line[MAX_SYMBOLS_PER_PROD * MAX_SYMBOL_LEN];
    
    while (fgets(line, sizeof(line), fp)) {
        // Skip empty lines and comments
        if (line[0] == '\n' || line[0] == '#' || line[0] == '\r') continue;
        
        // Remove trailing newline
        size_t len = strlen(line);
        if (line[len - 1] == '\n') line[len - 1] = '\0';
        if (line[len - 2] == '\r') line[len - 2] = '\0';
        
        // Parse line: NonTerminal -> prod1 | prod2 | ...
        char* arrow = strstr(line, "->");
        if (!arrow) continue;
        
        // Extract non-terminal
        char nt_name[MAX_SYMBOL_LEN];
        int nt_len = arrow - line;
        strncpy(nt_name, line, nt_len);
        nt_name[nt_len] = '\0';
        
        // Trim whitespace
        for (int i = strlen(nt_name) - 1; i >= 0 && isspace(nt_name[i]); i--) {
            nt_name[i] = '\0';
        }
        
        if (!is_nonterminal_name(nt_name)) {
            fprintf(stderr, "Error: Invalid non-terminal name '%s' (must start with uppercase letter)\n", nt_name);
            fclose(fp);
            return false;
        }
        
        // Find or create non-terminal
        NonTerminal* nt = NULL;
        for (int i = 0; i < g->num_nonterminals; i++) {
            if (strcmp(g->nonterminals[i].name, nt_name) == 0) {
                nt = &g->nonterminals[i];
                break;
            }
        }
        
        if (!nt) {
            nt = &g->nonterminals[g->num_nonterminals];
            strcpy(nt->name, nt_name);
            nt->productions = (Production*)malloc(sizeof(Production) * MAX_PRODUCTIONS_PER_NT);
            nt->num_productions = 0;
            g->num_nonterminals++;
            
            // Set first non-terminal as start symbol
            if (g->start_symbol == NULL) {
                g->start_symbol = (char*)malloc(strlen(nt_name) + 1);
                strcpy(g->start_symbol, nt_name);
            }
        }
        
        // Parse productions separated by |
        char* prod_start = arrow + 2;
        char* pipe = prod_start;
        
        while (*pipe || pipe == prod_start) {
            char* prod_end = strchr(pipe, '|');
            if (!prod_end) prod_end = pipe + strlen(pipe);
            
            // Extract one production
            char prod[MAX_SYMBOLS_PER_PROD * MAX_SYMBOL_LEN];
            int prod_len = prod_end - pipe;
            strncpy(prod, pipe, prod_len);
            prod[prod_len] = '\0';
            
            // Trim whitespace
            int start = 0, end = strlen(prod) - 1;
            while (start <= end && isspace(prod[start])) start++;
            while (end >= start && isspace(prod[end])) end--;
            prod[end + 1] = '\0';
            strncpy(prod, prod + start, end - start + 1);
            prod[end - start + 1] = '\0';
            
            if (strlen(prod) > 0) {
                // Parse production symbols
                Production p;
                p.symbols = (char**)malloc(sizeof(char*) * MAX_SYMBOLS_PER_PROD);
                p.length = 0;
                
                char* sym_ptr = prod;
                while (*sym_ptr) {
                    // Skip spaces
                    while (*sym_ptr && isspace(*sym_ptr)) sym_ptr++;
                    if (!*sym_ptr) break;
                    
                    // Extract symbol
                    char symbol[MAX_SYMBOL_LEN];
                    int sym_idx = 0;
                    while (*sym_ptr && !isspace(*sym_ptr)) {
                        symbol[sym_idx++] = *sym_ptr++;
                    }
                    symbol[sym_idx] = '\0';
                    
                    if (sym_idx > 0) {
                        p.symbols[p.length] = (char*)malloc(strlen(symbol) + 1);
                        strcpy(p.symbols[p.length], symbol);
                        p.length++;
                    }
                }
                
                nt->productions[nt->num_productions] = p;
                g->all_productions[g->total_productions] = &nt->productions[nt->num_productions];
                nt->num_productions++;
                g->total_productions++;
            }
            
            if (!*prod_end) break;
            pipe = prod_end + 1;
        }
    }
    
    fclose(fp);
    return g->num_nonterminals > 0;
}

void grammar_augment(Grammar* g) {
    if (!g || !g->start_symbol) return;
    
    // Create S' non-terminal
    char prime_name[MAX_SYMBOL_LEN];
    snprintf(prime_name, sizeof(prime_name), "%sPrime", g->start_symbol);
    
    g->start_prime_symbol = (char*)malloc(strlen(prime_name) + 1);
    strcpy(g->start_prime_symbol, prime_name);
    
    // Add S' -> S production at the beginning
    NonTerminal* nt_prime = &g->nonterminals[g->num_nonterminals];
    strcpy(nt_prime->name, prime_name);
    nt_prime->productions = (Production*)malloc(sizeof(Production) * MAX_PRODUCTIONS_PER_NT);
    nt_prime->num_productions = 1;
    
    Production p;
    p.symbols = (char**)malloc(sizeof(char*) * 2);
    p.symbols[0] = (char*)malloc(strlen(g->start_symbol) + 1);
    strcpy(p.symbols[0], g->start_symbol);
    p.length = 1;
    
    nt_prime->productions[0] = p;
    
    g->num_nonterminals++;
    
    // Shift all production indices
    for (int i = g->total_productions; i > 0; i--) {
        g->all_productions[i] = g->all_productions[i - 1];
    }
    g->all_productions[0] = &nt_prime->productions[0];
    g->total_productions++;
}

bool is_nonterminal(Grammar* g, const char* symbol) {
    if (!symbol || !g) return false;
    for (int i = 0; i < g->num_nonterminals; i++) {
        if (strcmp(g->nonterminals[i].name, symbol) == 0) {
            return true;
        }
    }
    return false;
}

bool is_terminal(Grammar* g, const char* symbol) {
    if (!symbol) return false;
    if (strcmp(symbol, "epsilon") == 0 || strcmp(symbol, "@") == 0) return true;
    if (!is_nonterminal(g, symbol)) return true;
    return false;
}

void grammar_print(Grammar* g) {
    if (!g) return;
    printf("\n===== GRAMMAR =====\n");
    printf("Start Symbol: %s\n", g->start_symbol);
    printf("Augmented Start: %s\n", g->start_prime_symbol ? g->start_prime_symbol : "Not augmented");
    printf("\nProductions:\n");
    
    for (int i = 0; i < g->num_nonterminals; i++) {
        NonTerminal* nt = &g->nonterminals[i];
        for (int j = 0; j < nt->num_productions; j++) {
            printf("%s -> ", nt->name);
            for (int k = 0; k < nt->productions[j].length; k++) {
                printf("%s ", nt->productions[j].symbols[k]);
            }
            printf("\n");
        }
    }
    printf("Total Productions: %d\n", g->total_productions);
}

void grammar_print_to_file(Grammar* g, const char* filename) {
    if (!g) return;
    
    FILE* fp = fopen(filename, "w");
    if (!fp) {
        fprintf(stderr, "Error: Cannot write to file %s\n", filename);
        return;
    }
    
    fprintf(fp, "===== AUGMENTED GRAMMAR =====\n");
    fprintf(fp, "Start Symbol: %s\n", g->start_symbol);
    fprintf(fp, "Augmented Start: %s\n", g->start_prime_symbol ? g->start_prime_symbol : "Not augmented");
    fprintf(fp, "\nProductions:\n");
    
    for (int i = 0; i < g->total_productions; i++) {
        Production* prod = g->all_productions[i];
        
        // Find non-terminal name for this production
        char* nt_name = NULL;
        for (int nt_idx = 0; nt_idx < g->num_nonterminals; nt_idx++) {
            for (int p_idx = 0; p_idx < g->nonterminals[nt_idx].num_productions; p_idx++) {
                if (&g->nonterminals[nt_idx].productions[p_idx] == prod) {
                    nt_name = g->nonterminals[nt_idx].name;
                    break;
                }
            }
            if (nt_name) break;
        }
        
        fprintf(fp, "[%d] %s -> ", i, nt_name ? nt_name : "UNKNOWN");
        for (int k = 0; k < prod->length; k++) {
            fprintf(fp, "%s ", prod->symbols[k]);
        }
        fprintf(fp, "\n");
    }
    fprintf(fp, "\nTotal Productions: %d\n", g->total_productions);
    
    fclose(fp);
}

char** grammar_get_first(const char* symbol) {
    if (!symbol || !first_computed) return NULL;
    
    int nt_idx = get_nt_index(symbol);
    if (nt_idx < 0) return NULL;
    
    return first_sets[nt_idx];
}

char** grammar_get_follow(const char* symbol) {
    if (!symbol || !follow_computed) return NULL;
    
    int nt_idx = get_nt_index(symbol);
    if (nt_idx < 0) return NULL;
    
    return follow_sets[nt_idx];
}

// Helper to get count of items in FIRST/FOLLOW
static int get_first_count(const char* symbol) {
    if (!symbol || !first_computed) return 0;
    
    int nt_idx = get_nt_index(symbol);
    if (nt_idx < 0) return 0;
    
    return first_counts[nt_idx];
}

static int get_follow_count(const char* symbol) {
    if (!symbol || !follow_computed) return 0;
    
    int nt_idx = get_nt_index(symbol);
    if (nt_idx < 0) return 0;
    
    return follow_counts[nt_idx];
}

void grammar_compute_first_sets(Grammar* g) {
    if (!g || first_computed) return;
    
    grammar_for_sets = g;
    
    // Initialize FIRST sets
    for (int i = 0; i < g->num_nonterminals; i++) {
        first_counts[i] = 0;
        memset(first_sets[i], 0, sizeof(first_sets[i]));
    }
    
    // Iterate until no changes
    bool changed = true;
    int iterations = 0;
    
    while (changed && iterations < 100) {
        changed = false;
        iterations++;
        
        // For each non-terminal
        for (int nt_idx = 0; nt_idx < g->num_nonterminals; nt_idx++) {
            NonTerminal* nt = &g->nonterminals[nt_idx];
            
            // For each production of this non-terminal
            for (int prod_idx = 0; prod_idx < nt->num_productions; prod_idx++) {
                Production* prod = &nt->productions[prod_idx];
                
                if (prod->length == 0) {
                    // Epsilon production
                    if (add_to_set(first_sets[nt_idx], &first_counts[nt_idx], "epsilon")) {
                        changed = true;
                    }
                    continue;
                }
                
                // For each symbol in production
                bool all_nullable = true;
                for (int sym_idx = 0; sym_idx < prod->length; sym_idx++) {
                    const char* sym = prod->symbols[sym_idx];
                    
                    if (is_terminal(g, sym)) {
                        // Terminal: add to FIRST and stop
                        if (add_to_set(first_sets[nt_idx], &first_counts[nt_idx], sym)) {
                            changed = true;
                        }
                        all_nullable = false;
                        break;
                    } else {
                        // Non-terminal: add its FIRST except epsilon
                        int sym_nt_idx = get_nt_index(sym);
                        if (sym_nt_idx >= 0) {
                            bool has_epsilon = false;
                            for (int i = 0; i < first_counts[sym_nt_idx]; i++) {
                                if (strcmp(first_sets[sym_nt_idx][i], "epsilon") == 0) {
                                    has_epsilon = true;
                                } else {
                                    if (add_to_set(first_sets[nt_idx], &first_counts[nt_idx], 
                                                  first_sets[sym_nt_idx][i])) {
                                        changed = true;
                                    }
                                }
                            }
                            
                            if (!has_epsilon) {
                                all_nullable = false;
                                break;
                            }
                        } else {
                            all_nullable = false;
                            break;
                        }
                    }
                }
                
                // If all symbols are nullable, add epsilon
                if (all_nullable) {
                    if (add_to_set(first_sets[nt_idx], &first_counts[nt_idx], "epsilon")) {
                        changed = true;
                    }
                }
            }
        }
    }
    
    first_computed = true;
}

void grammar_compute_follow_sets(Grammar* g) {
    if (!g || follow_computed) return;
    
    // First compute FIRST sets if not done
    if (!first_computed) {
        grammar_compute_first_sets(g);
    }
    
    grammar_for_sets = g;
    
    // Initialize FOLLOW sets
    for (int i = 0; i < g->num_nonterminals; i++) {
        follow_counts[i] = 0;
        memset(follow_sets[i], 0, sizeof(follow_sets[i]));
    }
    
    // FOLLOW(start symbol) = {$}
    int start_nt_idx = get_nt_index(g->start_prime_symbol ? g->start_prime_symbol : g->start_symbol);
    if (start_nt_idx >= 0) {
        add_to_set(follow_sets[start_nt_idx], &follow_counts[start_nt_idx], "$");
    }
    
    // Iterate until no changes
    bool changed = true;
    int iterations = 0;
    
    while (changed && iterations < 100) {
        changed = false;
        iterations++;
        
        // For each production
        for (int nt_idx = 0; nt_idx < g->num_nonterminals; nt_idx++) {
            NonTerminal* nt = &g->nonterminals[nt_idx];
            
            for (int prod_idx = 0; prod_idx < nt->num_productions; prod_idx++) {
                Production* prod = &nt->productions[prod_idx];
                
                // For each symbol in production
                for (int sym_idx = 0; sym_idx < prod->length; sym_idx++) {
                    const char* sym = prod->symbols[sym_idx];
                    
                    if (is_nonterminal(g, sym)) {
                        int sym_nt_idx = get_nt_index(sym);
                        if (sym_nt_idx < 0) continue;
                        
                        // For each symbol after this one
                        bool all_nullable = true;
                        for (int next_idx = sym_idx + 1; next_idx < prod->length; next_idx++) {
                            const char* next_sym = prod->symbols[next_idx];
                            
                            if (is_terminal(g, next_sym)) {
                                // Add terminal to FOLLOW(sym)
                                if (add_to_set(follow_sets[sym_nt_idx], &follow_counts[sym_nt_idx], next_sym)) {
                                    changed = true;
                                }
                                all_nullable = false;
                                break;
                            } else {
                                // Add FIRST(next_sym) - epsilon to FOLLOW(sym)
                                int next_nt_idx = get_nt_index(next_sym);
                                if (next_nt_idx >= 0) {
                                    bool has_epsilon = false;
                                    for (int i = 0; i < first_counts[next_nt_idx]; i++) {
                                        if (strcmp(first_sets[next_nt_idx][i], "epsilon") == 0) {
                                            has_epsilon = true;
                                        } else {
                                            if (add_to_set(follow_sets[sym_nt_idx], &follow_counts[sym_nt_idx],
                                                          first_sets[next_nt_idx][i])) {
                                                changed = true;
                                            }
                                        }
                                    }
                                    
                                    if (!has_epsilon) {
                                        all_nullable = false;
                                        break;
                                    }
                                } else {
                                    all_nullable = false;
                                    break;
                                }
                            }
                        }
                        
                        // If all following symbols are nullable, add FOLLOW(A) to FOLLOW(sym)
                        if (all_nullable) {
                            for (int i = 0; i < follow_counts[nt_idx]; i++) {
                                if (add_to_set(follow_sets[sym_nt_idx], &follow_counts[sym_nt_idx],
                                              follow_sets[nt_idx][i])) {
                                    changed = true;
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    
    follow_computed = true;
}
