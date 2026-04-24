#ifndef SLR_PARSER_H
#define SLR_PARSER_H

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
    LR0CanonicalCollection* canonical_collection;
    ParsingTable* parsing_table;
} SLRParser;

typedef struct {
    bool accepted;
    ParseTree* parse_tree;
    int steps;
    char** trace;  // Execution trace
} SLRParseResult;

// Function declarations
SLRParser* slr_parser_create(Grammar* g);
void slr_parser_destroy(SLRParser* parser);
SLRParseResult* slr_parse(SLRParser* parser, const char* input);
void slr_parse_result_destroy(SLRParseResult* result);
void slr_print_parse_trace(SLRParseResult* result, const char* input);
void slr_print_parse_trace_to_file(SLRParseResult* result, const char* input, const char* filename);

#endif
