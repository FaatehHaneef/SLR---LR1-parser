#include "lr1_parser.h"

LR1Parser* lr1_parser_create(Grammar* g) {
    if (!g) return NULL;
    
    LR1Parser* parser = (LR1Parser*)malloc(sizeof(LR1Parser));
    parser->grammar = g;
    
    // Create canonical LR(1) collection
    parser->canonical_collection = lr1_create_canonical_collection(g);
    if (!parser->canonical_collection) {
        free(parser);
        return NULL;
    }
    
    // Create LR(1) parsing table
    parser->parsing_table = lr1_create_parsing_table(g, parser->canonical_collection);
    if (!parser->parsing_table) {
        lr1_destroy_canonical_collection(parser->canonical_collection);
        free(parser);
        return NULL;
    }
    
    return parser;
}

void lr1_parser_destroy(LR1Parser* parser) {
    if (!parser) return;
    
    if (parser->parsing_table) {
        lr1_destroy_parsing_table(parser->parsing_table);
    }
    
    if (parser->canonical_collection) {
        lr1_destroy_canonical_collection(parser->canonical_collection);
    }
    
    free(parser);
}

LR1ParseResult* lr1_parse(LR1Parser* parser, const char* input) {
    if (!parser || !input) return NULL;
    
    LR1ParseResult* result = (LR1ParseResult*)malloc(sizeof(LR1ParseResult));
    result->accepted = false;
    result->parse_tree = NULL;
    result->steps = 0;
    result->trace = (char**)malloc(sizeof(char*) * 1000);
    
    // Tokenize input
    char input_copy[2000];
    strcpy(input_copy, input);
    
    char* tokens[500];
    int token_count = 0;
    
    // Simple tokenization: split by whitespace
    char* token = strtok(input_copy, " \t\n");
    while (token && token_count < 500) {
        tokens[token_count] = (char*)malloc(strlen(token) + 1);
        strcpy(tokens[token_count], token);
        token_count++;
        token = strtok(NULL, " \t\n");
    }
    
    // Add $ at end
    tokens[token_count] = (char*)malloc(2);
    strcpy(tokens[token_count], "$");
    token_count++;
    
    // Initialize stack with state 0
    Stack* stack = stack_create(100);
    stack_push(stack, "0", 0, NULL);
    
    int current_token = 0;
    int step = 0;
    
    // Main parsing loop
    while (step < 1000) {
        int state = stack_top_state(stack);
        const char* current_symbol = tokens[current_token];
        
        // Find symbol index
        int sym_idx = -1;
        for (int i = 0; i < parser->parsing_table->num_symbols_mapped; i++) {
            if (strcmp(parser->parsing_table->symbols[i], current_symbol) == 0) {
                sym_idx = i;
                break;
            }
        }
        
        if (sym_idx < 0) {
            // Unknown token
            char trace_msg[200];
            snprintf(trace_msg, sizeof(trace_msg), "ERROR: Unknown token '%s'\n", current_symbol);
            result->trace[result->steps] = (char*)malloc(strlen(trace_msg) + 1);
            strcpy(result->trace[result->steps], trace_msg);
            result->steps++;
            break;
        }
        
        // Get action from table
        Action action = parser->parsing_table->action_table[state][sym_idx];
        
        if (action.action_type == ACTION_SHIFT) {
            // Shift action
            TreeNode* leaf = tree_node_create(current_symbol, true);
            stack_push(stack, current_symbol, action.target_state, leaf);
            
            char trace_msg[300];
            snprintf(trace_msg, sizeof(trace_msg), "Step %d: SHIFT state %d (symbol='%s')\n",
                     step, action.target_state, current_symbol);
            result->trace[result->steps] = (char*)malloc(strlen(trace_msg) + 1);
            strcpy(result->trace[result->steps], trace_msg);
            result->steps++;
            
            current_token++;
        } 
        else if (action.action_type == ACTION_REDUCE) {
            // Reduce action
            Production* prod = parser->grammar->all_productions[action.production_index];
            int pop_count = prod->length;  // Stack elements to pop
            
            // Find non-terminal name
            char* nt_name = NULL;
            for (int i = 0; i < parser->grammar->num_nonterminals; i++) {
                for (int j = 0; j < parser->grammar->nonterminals[i].num_productions; j++) {
                    if (&parser->grammar->nonterminals[i].productions[j] == prod) {
                        nt_name = parser->grammar->nonterminals[i].name;
                        break;
                    }
                }
                if (nt_name) break;
            }
            
            char trace_msg[300];
            snprintf(trace_msg, sizeof(trace_msg), "Step %d: REDUCE by %s -> ", step, nt_name ? nt_name : "?");
            for (int i = 0; i < prod->length; i++) {
                strncat(trace_msg, prod->symbols[i], sizeof(trace_msg) - strlen(trace_msg) - 1);
                strncat(trace_msg, " ", sizeof(trace_msg) - strlen(trace_msg) - 1);
            }
            strncat(trace_msg, "\n", sizeof(trace_msg) - strlen(trace_msg) - 1);
            
            result->trace[result->steps] = (char*)malloc(strlen(trace_msg) + 1);
            strcpy(result->trace[result->steps], trace_msg);
            result->steps++;
            
            // Pop symbols and collect nodes in correct order
            TreeNode** children = (TreeNode**)malloc(sizeof(TreeNode*) * pop_count);
            for (int i = 0; i < pop_count; i++) {
                StackElement* el = stack_peek_at(stack, pop_count - 1 - i);
                children[i] = (TreeNode*)el->node;
            }
            
            // Pop from stack
            stack_pop(stack, pop_count);
            
            // Create a new branch node
            TreeNode* nt_node = tree_build_from_reduction(parser->grammar, action.production_index, children, pop_count);
            free(children);
            
            // Get new state
            int prev_state = stack_top_state(stack);
            int next_state = -1;
            
            // Find correct GOTO state
            if (nt_name) {
                for (int i = 0; i < parser->grammar->num_nonterminals; i++) {
                    if (strcmp(parser->grammar->nonterminals[i].name, nt_name) == 0) {
                        next_state = parser->parsing_table->goto_table[prev_state][i];
                        break;
                    }
                }
            }
            
            if (next_state >= 0) {
                stack_push(stack, nt_name ? nt_name : "?", next_state, nt_node);
            }
        }
        else if (action.action_type == ACTION_ACCEPT) {
            // Check for end of input
            if (current_token >= token_count - 1) {
                char trace_msg[100];
                snprintf(trace_msg, sizeof(trace_msg), "Step %d: ACCEPT\n", step);
                result->trace[result->steps] = (char*)malloc(strlen(trace_msg) + 1);
                strcpy(result->trace[result->steps], trace_msg);
                result->steps++;
                
                // Assign tree root
                StackElement top = stack_top(stack);
                result->parse_tree = parse_tree_create();
                result->parse_tree->root = (TreeNode*)top.node;
                
                result->accepted = true;
            } else {
                char trace_msg[150];
                snprintf(trace_msg, sizeof(trace_msg), "Step %d: ERROR - Trailing characters after acceptance\n", step);
                result->trace[result->steps] = (char*)malloc(strlen(trace_msg) + 1);
                strcpy(result->trace[result->steps], trace_msg);
                result->steps++;
                result->accepted = false;
            }
            break;
        }
        else {
            char trace_msg[200];
            snprintf(trace_msg, sizeof(trace_msg), "Step %d: ERROR - No action for state %d, symbol '%s'\n",
                     step, state, current_symbol);
            result->trace[result->steps] = (char*)malloc(strlen(trace_msg) + 1);
            strcpy(result->trace[result->steps], trace_msg);
            result->steps++;
            
            break;
        }
        
        step++;
    }
    
    // Clean up tokens
    for (int i = 0; i < token_count; i++) {
        free(tokens[i]);
    }
    
    // Clean up stack
    stack_destroy(stack);
    
    return result;
}

void lr1_parse_result_destroy(LR1ParseResult* result) {
    if (!result) return;
    
    for (int i = 0; i < result->steps; i++) {
        if (result->trace[i]) free(result->trace[i]);
    }
    free(result->trace);
    
    if (result->parse_tree) {
        parse_tree_destroy(result->parse_tree);
    }
    
    free(result);
}

void lr1_print_parse_trace(LR1ParseResult* result, const char* input) {
    if (!result) return;
    
    printf("\n===== LR(1) PARSE TRACE =====\n");
    printf("Input: %s\n\n", input);
    printf("Result: %s\n\n", result->accepted ? "ACCEPTED" : "REJECTED");
    
    for (int i = 0; i < result->steps; i++) {
        if (result->trace[i]) {
            printf("%s", result->trace[i]);
        }
    }
}

void lr1_print_parse_trace_to_file(LR1ParseResult* result, const char* input, const char* filename) {
    if (!result) return;
    
    FILE* fp = fopen(filename, "a");
    if (!fp) {
        fprintf(stderr, "Error: Cannot write to file %s\n", filename);
        return;
    }
    
    fprintf(fp, "\n===== LR(1) PARSE TRACE =====\n");
    fprintf(fp, "Input: %s\n\n", input);
    fprintf(fp, "Result: %s\n\n", result->accepted ? "ACCEPTED" : "REJECTED");
    
    for (int i = 0; i < result->steps; i++) {
        if (result->trace[i]) {
            fprintf(fp, "%s", result->trace[i]);
        }
    }
    
    fclose(fp);
}
