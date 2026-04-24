#include "slr_parser.h"
#include <ctype.h>

SLRParser* slr_parser_create(Grammar* g) {
    if (!g) return NULL;
    
    SLRParser* parser = (SLRParser*)malloc(sizeof(SLRParser));
    parser->grammar = g;
    
    // Create canonical LR(0) collection
    parser->canonical_collection = lr0_create_canonical_collection(g);
    if (!parser->canonical_collection) {
        free(parser);
        return NULL;
    }
    
    // Create SLR(1) parsing table
    parser->parsing_table = slr_create_parsing_table(g, parser->canonical_collection);
    if (!parser->parsing_table) {
        lr0_destroy_canonical_collection(parser->canonical_collection);
        free(parser);
        return NULL;
    }
    
    return parser;
}

void slr_parser_destroy(SLRParser* parser) {
    if (!parser) return;
    
    if (parser->parsing_table) {
        slr_destroy_parsing_table(parser->parsing_table);
    }
    
    if (parser->canonical_collection) {
        lr0_destroy_canonical_collection(parser->canonical_collection);
    }
    
    free(parser);
}

SLRParseResult* slr_parse(SLRParser* parser, const char* input) {
    if (!parser || !input) return NULL;
    
    SLRParseResult* result = (SLRParseResult*)malloc(sizeof(SLRParseResult));
    result->accepted = false;
    result->parse_tree = NULL;
    result->steps = 0;
    result->trace = (char**)malloc(sizeof(char*) * 1000);
    
    // Tokenize input
    char* input_copy = (char*)malloc(strlen(input) + 2);
    strcpy(input_copy, input);
    strcat(input_copy, "$");
    
    char* tokens[MAX_SYMBOLS_PER_PROD];
    int token_count = 0;
    
    char* token_start = input_copy;
    while (*token_start) {
        // Skip spaces
        while (*token_start && isspace(*token_start)) token_start++;
        if (!*token_start || *token_start == '$') break;
        
        char token[MAX_SYMBOL_LEN];
        int token_idx = 0;
        
        // Read token until whitespace or $ or end
        while (*token_start && !isspace(*token_start) && *token_start != '$') {
            token[token_idx++] = *token_start++;
        }
        token[token_idx] = '\0';
        
        if (token_idx > 0) {
            tokens[token_count] = (char*)malloc(strlen(token) + 1);
            strcpy(tokens[token_count], token);
            token_count++;
        }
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
    
    // Parsing loop
    while (step < 1000) {  // Prevent infinite loops
        int state = stack_top_state(stack);
        const char* current_symbol = tokens[current_token];
        
        // Get action from parsing table
        Action* action = parsing_table_get_action(parser->parsing_table, state, current_symbol);
        
        if (!action || action->action_type == ACTION_ERROR) {
            result->trace[result->steps] = (char*)malloc(200);
            snprintf(result->trace[result->steps], 200, "Step %d: ERROR - No action for state %d, symbol '%s'\n",
                     step, state, current_symbol);
            result->steps++;
            break;
        }
        
        if (action->action_type == ACTION_SHIFT) {
            // Shift action: create a leaf node for terminal
            TreeNode* leaf = tree_node_create(current_symbol, true);
            stack_push(stack, current_symbol, action->target_state, leaf);
            
            result->trace[result->steps] = (char*)malloc(300);
            snprintf(result->trace[result->steps], 300, "Step %d: SHIFT %d (symbol='%s')\n",
                     step, action->target_state, current_symbol);
            result->steps++;
            
            current_token++;
            
        } else if (action->action_type == ACTION_REDUCE) {
            // Reduce action
            Production* prod = parser->grammar->all_productions[action->production_index];
            int pop_count = prod->length;  // Stack elements to pop
            
            result->trace[result->steps] = (char*)malloc(300);
            
            char prod_str[200];
            snprintf(prod_str, sizeof(prod_str), "Reduce by production %d: ", action->production_index);
            
            // Find non-terminal for this production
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
            
            char symbols_str[200] = "";
            for (int i = 0; i < prod->length; i++) {
                strncat(symbols_str, prod->symbols[i], 199 - strlen(symbols_str));
                strncat(symbols_str, " ", 199 - strlen(symbols_str));
            }
            
            snprintf(result->trace[result->steps], 300, "Step %d: REDUCE by %s -> %s\n", 
                     step, nt_name ? nt_name : "?", symbols_str);
            result->steps++;
            
            // Pop symbols and collect their tree nodes in correct order (oldest first)
            TreeNode** children = (TreeNode**)malloc(sizeof(TreeNode*) * pop_count);
            for (int i = 0; i < pop_count; i++) {
                // Symbols were pushed in order: S1, S2, ..., SN
                // So SN is at peek(0), SN-1 at peek(1), ..., S1 at peek(N-1)
                StackElement* el = stack_peek_at(stack, pop_count - 1 - i);
                children[i] = (TreeNode*)el->node;
            }
            
            // Pop from stack
            stack_pop(stack, pop_count);
            
            // Create a new branch node for the non-terminal
            TreeNode* nt_node = tree_build_from_reduction(parser->grammar, action->production_index, children, pop_count);
            free(children);
            
            // Get new state
            int prev_state = stack_top_state(stack);
            int next_state = parsing_table_get_goto(parser->parsing_table, prev_state, nt_name);
            
            // Push non-terminal and new state
            stack_push(stack, nt_name, next_state, nt_node);
            
        } else if (action->action_type == ACTION_ACCEPT) {
            // Must have consumed all tokens to truly accept
            if (current_token >= token_count - 1) { // token_count includes "$"
                result->trace[result->steps] = (char*)malloc(100);
                snprintf(result->trace[result->steps], 100, "Step %d: ACCEPT\n", step);
                result->steps++;
                
                StackElement top = stack_top(stack);
                result->parse_tree = parse_tree_create();
                result->parse_tree->root = (TreeNode*)top.node;
                
                result->accepted = true;
            } else {
                result->trace[result->steps] = (char*)malloc(150);
                snprintf(result->trace[result->steps], 150, "Step %d: ERROR - Trailing characters after acceptance\n", step);
                result->steps++;
                result->accepted = false;
            }
            break;
        }
        
        step++;
    }
    
    stack_destroy(stack);
    free(input_copy);
    
    for (int i = 0; i < token_count; i++) {
        free(tokens[i]);
    }
    
    return result;
}

void slr_parse_result_destroy(SLRParseResult* result) {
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

void slr_print_parse_trace(SLRParseResult* result, const char* input) {
    if (!result) return;
    
    printf("\n===== SLR(1) PARSE TRACE =====\n");
    printf("Input: %s\n\n", input);
    printf("Result: %s\n\n", result->accepted ? "ACCEPTED" : "REJECTED");
    
    for (int i = 0; i < result->steps; i++) {
        if (result->trace[i]) {
            printf("%s", result->trace[i]);
        }
    }
}

void slr_print_parse_trace_to_file(SLRParseResult* result, const char* input, const char* filename) {
    if (!result) return;
    
    FILE* fp = fopen(filename, "a");
    if (!fp) {
        fprintf(stderr, "Error: Cannot write to file %s\n", filename);
        return;
    }
    
    fprintf(fp, "\n===== SLR(1) PARSE TRACE =====\n");
    fprintf(fp, "Input: %s\n\n", input);
    fprintf(fp, "Result: %s\n\n", result->accepted ? "ACCEPTED" : "REJECTED");
    
    for (int i = 0; i < result->steps; i++) {
        if (result->trace[i]) {
            fprintf(fp, "%s", result->trace[i]);
        }
    }
    
    fclose(fp);
}
