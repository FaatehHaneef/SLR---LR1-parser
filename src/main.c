#include "grammar.h"
#include "slr_parser.h"
#include "lr1_parser.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define OUTPUT_DIR "output"

// Extract grammar number from filename (grammar1.txt -> Q1, grammar2.txt -> Q2, etc.)
char* get_question_dir(const char* grammar_file) {
    static char question_dir[100];
    
    // Find the grammar number
    const char* start = grammar_file;
    while (*start && !isdigit(*start)) start++;
    
    if (*start) {
        int num = atoi(start);
        snprintf(question_dir, sizeof(question_dir), "output/Q%d", num);
        return question_dir;
    }
    
    return OUTPUT_DIR;
}

void create_output_dir() {
    // Create output directory if it doesn't exist
    #ifdef _WIN32
        system("if not exist output mkdir output");
    #else
        system("mkdir -p output");
    #endif
}

void create_question_dir(const char* question_dir) {
    // Create question-specific directory
    char mkdir_cmd[200];
    #ifdef _WIN32
        snprintf(mkdir_cmd, sizeof(mkdir_cmd), "if not exist \"%s\" mkdir \"%s\"", question_dir, question_dir);
    #else
        snprintf(mkdir_cmd, sizeof(mkdir_cmd), "mkdir -p \"%s\"", question_dir);
    #endif
    system(mkdir_cmd);
}

int main(int argc, char* argv[]) {
    printf("=========================================\n");
    printf("   SLR(1) AND LR(1) PARSER GENERATOR\n");
    printf("   Roll Numbers: i230688, i230840 (Section E)\n");
    printf("=========================================\n\n");
    
    if (argc < 2) {
        printf("Usage: %s <grammar_file> [input_file]\n", argv[0]);
        printf("Example: %s input/grammar1.txt\n", argv[0]);
        return 1;
    }
    
    create_output_dir();
    
    // Read grammar
    const char* grammar_file = argv[1];
    const char* question_dir = get_question_dir(grammar_file);
    create_question_dir(question_dir);
    
    Grammar* grammar = grammar_create();
    
    printf("Reading grammar from: %s\n", grammar_file);
    if (!grammar_read_from_file(grammar, grammar_file)) {
        fprintf(stderr, "Error: Failed to read grammar file\n");
        grammar_destroy(grammar);
        return 1;
    }
    
    printf("Grammar loaded successfully!\n");
    grammar_print(grammar);
    
    // Augment grammar
    printf("\nAugmenting grammar...\n");
    grammar_augment(grammar);
    printf("Augmented grammar created.\n");
    
    // Save augmented grammar
    char augmented_path[200];
    snprintf(augmented_path, sizeof(augmented_path), "%s/augmented_grammar.txt", question_dir);
    grammar_print_to_file(grammar, augmented_path);
    printf("Saved to: %s\n", augmented_path);
    
    // Create SLR(1) parser
    printf("\n========== SLR(1) PARSER ==========\n");
    printf("Creating SLR(1) parser...\n");
    
    SLRParser* slr_parser = slr_parser_create(grammar);
    if (!slr_parser) {
        fprintf(stderr, "Error: Failed to create SLR(1) parser\n");
        grammar_destroy(grammar);
        return 1;
    }
    
    printf("SLR(1) parser created successfully!\n");
    printf("Number of states: %d\n", slr_parser->canonical_collection->num_item_sets);
    
    // Print LR(0) items
    lr0_print_canonical_collection(slr_parser->canonical_collection);
    char slr_items_path[200];
    snprintf(slr_items_path, sizeof(slr_items_path), "%s/slr_items.txt", question_dir);
    lr0_print_canonical_collection_to_file(slr_parser->canonical_collection, slr_items_path);
    printf("Saved to: %s\n", slr_items_path);
    
    // Print SLR(1) parsing table
    slr_print_parsing_table(slr_parser->parsing_table);
    char slr_table_path[200];
    snprintf(slr_table_path, sizeof(slr_table_path), "%s/slr_parsing_table.txt", question_dir);
    slr_print_parsing_table_to_file(slr_parser->parsing_table, slr_table_path);
    printf("Saved to: %s\n", slr_table_path);
    
    // Parse test inputs if provided
    char slr_trace_path[250];
    const char* input_base = "";
    if (argc >= 3) {
        input_base = strrchr(argv[2], '/');
        input_base = input_base ? input_base + 1 : argv[2];
        snprintf(slr_trace_path, sizeof(slr_trace_path), "%s/slr_trace_%s", question_dir, input_base);
    } else {
        snprintf(slr_trace_path, sizeof(slr_trace_path), "%s/slr_trace.txt", question_dir);
    }
    
    FILE* trace_file = fopen(slr_trace_path, "w");
    if (trace_file) {
        fprintf(trace_file, "===== SLR(1) PARSING TRACES =====\n\n");
        fclose(trace_file);
    }
    
    if (argc >= 3) {
        const char* input_file = argv[2];
        FILE* fp = fopen(input_file, "r");
        
        if (fp) {
            char input_line[1000];
            int input_count = 0;
            
            printf("\nParsing inputs from: %s\n\n", input_file);
            
            while (fgets(input_line, sizeof(input_line), fp)) {
                // Skip empty lines and comments
                if (input_line[0] == '\n' || input_line[0] == '#') continue;
                
                // Remove newline
                size_t len = strlen(input_line);
                if (input_line[len - 1] == '\n') input_line[len - 1] = '\0';
                
                printf("Input %d: %s\n", ++input_count, input_line);
                
                SLRParseResult* result = slr_parse(slr_parser, input_line);
                printf("Result: %s\n", result->accepted ? "ACCEPTED" : "REJECTED");
                
                slr_print_parse_trace(result, input_line);
                slr_print_parse_trace_to_file(result, input_line, slr_trace_path);
                
                // Save parse tree to its own file
                if (result->parse_tree) {
                    char tree_path[250];
                    snprintf(tree_path, sizeof(tree_path), "%s/slr_parse_tree_%d.txt", question_dir, input_count);
                    parse_tree_print_to_file(result->parse_tree, tree_path);
                    printf("Parse tree saved to: %s\n", tree_path);
                }
                
                slr_parse_result_destroy(result);
                printf("\n");
            }
            
            fclose(fp);
        }
    } else {
        // Test with some example inputs
        printf("\nTesting with sample inputs:\n\n");
        
        const char* test_inputs[] = {
            "id",
            "id + id",
            "id * id"
        };
        
        FILE* trace_fp = fopen(slr_trace_path, "a");
        
        for (int i = 0; i < 3; i++) {
            printf("Test %d: %s\n", i + 1, test_inputs[i]);
            
            SLRParseResult* result = slr_parse(slr_parser, test_inputs[i]);
            printf("Result: %s\n", result->accepted ? "ACCEPTED" : "REJECTED");
            
            slr_print_parse_trace(result, test_inputs[i]);
            if (trace_fp) {
                slr_print_parse_trace_to_file(result, test_inputs[i], slr_trace_path);
            }
            
            slr_parse_result_destroy(result);
            printf("\n");
        }
        
        if (trace_fp) fclose(trace_fp);
    }
    
    // Create LR(1) parser
    printf("\n========== LR(1) PARSER ==========\n");
    printf("Creating LR(1) parser...\n");
    
    LR1Parser* lr1_parser = lr1_parser_create(grammar);
    if (!lr1_parser) {
        printf("Note: LR(1) implementation in progress\n");
    } else {
        printf("LR(1) parser created successfully!\n");
        printf("Number of states: %d\n", lr1_parser->canonical_collection->num_item_sets);
        
        // Print LR(1) item sets
        char lr1_items_path[200];
        snprintf(lr1_items_path, sizeof(lr1_items_path), "%s/lr1_items.txt", question_dir);
        lr1_print_canonical_collection_to_file(lr1_parser->canonical_collection, lr1_items_path);
        printf("Saved LR(1) item sets to: %s\n", lr1_items_path);
        
        // Print LR(1) parsing table
        char lr1_table_path[200];
        snprintf(lr1_table_path, sizeof(lr1_table_path), "%s/lr1_parsing_table.txt", question_dir);
        lr1_print_parsing_table_to_file(lr1_parser->parsing_table, lr1_table_path);
        printf("Saved LR(1) parsing table to: %s\n", lr1_table_path);
        
        // Test LR(1) parsing if input file exists
        if (argc >= 3) {
            char lr1_trace_path[250];
            const char* input_base_lr1 = strrchr(argv[2], '/');
            input_base_lr1 = input_base_lr1 ? input_base_lr1 + 1 : argv[2];
            snprintf(lr1_trace_path, sizeof(lr1_trace_path), "%s/lr1_trace_%s", question_dir, input_base_lr1);
            FILE* lr1_trace_file = fopen(lr1_trace_path, "w");
            const char* input_file_name = argv[2];
            FILE* input_fp2 = fopen(input_file_name, "r");
            
            if (input_fp2 && lr1_trace_file) {
                fprintf(lr1_trace_file, "===== LR(1) PARSING TRACES =====\n\n");
                
                char line[1000];
                while (fgets(line, sizeof(line), input_fp2)) {
                    // Skip empty lines and comments
                    if (line[0] == '\n' || line[0] == '#') continue;
                    
                    // Remove newline
                    line[strcspn(line, "\n")] = '\0';
                    
                    if (strlen(line) == 0) continue;
                    
                    printf("LR(1) parsing: %s\n", line);
                    
                    LR1ParseResult* lr1_result = lr1_parse(lr1_parser, line);
                    if (lr1_result) {
                        fprintf(lr1_trace_file, "Input: %s\n", line);
                        fprintf(lr1_trace_file, "Result: %s\n\n", lr1_result->accepted ? "ACCEPTED" : "REJECTED");
                        
                        for (int i = 0; i < lr1_result->steps; i++) {
                            if (lr1_result->trace[i]) {
                                fprintf(lr1_trace_file, "%s", lr1_result->trace[i]);
                            }
                        }
                        fprintf(lr1_trace_file, "\n");
                        
                        lr1_parse_result_destroy(lr1_result);
                    }
                }
                
                if (lr1_trace_file) fclose(lr1_trace_file);
                if (input_fp2) fclose(input_fp2);
            }
        }
    }
    
    // Cleanup
    if (lr1_parser) lr1_parser_destroy(lr1_parser);
    slr_parser_destroy(slr_parser);
    grammar_destroy(grammar);
    
    printf("\n========== SUMMARY ==========\n");
    printf("All output files saved to '%s/' directory\n", question_dir);
    printf("- augmented_grammar.txt\n");
    printf("- slr_items.txt (LR(0) item sets)\n");
    printf("- slr_parsing_table.txt\n");
    printf("- slr_trace.txt\n");
    printf("- lr1_items.txt (LR(1) item sets)\n");
    printf("- lr1_trace.txt\n");
    
    printf("\nExecution completed successfully!\n");
    
    return 0;
}
