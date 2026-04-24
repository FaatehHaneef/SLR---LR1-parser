#ifndef LR1_PARSER_H
#define LR1_PARSER_H

#include "grammar.h"
#include "items.h"
#include "parsing_table.h"
#include "stack.h"
#include "tree.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

typedef struct {
    Grammar* grammar;
    LR1CanonicalCollection* canonical_collection;
    ParsingTable* parsing_table;
} LR1Parser;

typedef struct {
    bool accepted;
    ParseTree* parse_tree;
    int steps;
    char** trace;  // Execution trace
} LR1ParseResult;

// Function declarations
LR1Parser* lr1_parser_create(Grammar* g);
void lr1_parser_destroy(LR1Parser* parser);
LR1ParseResult* lr1_parse(LR1Parser* parser, const char* input);
void lr1_parse_result_destroy(LR1ParseResult* result);
void lr1_print_parse_trace(LR1ParseResult* result, const char* input);
void lr1_print_parse_trace_to_file(LR1ParseResult* result, const char* input, const char* filename);

#endif
