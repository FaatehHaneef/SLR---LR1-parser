#ifndef TREE_H
#define TREE_H

#include "grammar.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct TreeNode {
    char label[100];           // Non-terminal or terminal
    struct TreeNode** children;
    int num_children;
    int capacity;
    bool is_terminal;          // Is this a leaf node (terminal)?
} TreeNode;

typedef struct {
    TreeNode* root;
} ParseTree;

// Function declarations
TreeNode* tree_node_create(const char* label, bool is_terminal);
void tree_node_add_child(TreeNode* parent, TreeNode* child);
void tree_node_destroy(TreeNode* node);

ParseTree* parse_tree_create();
void parse_tree_destroy(ParseTree* tree);
void parse_tree_print(ParseTree* tree);
void parse_tree_print_to_file(ParseTree* tree, const char* filename);
void parse_tree_print_node(TreeNode* node, int depth, FILE* fp);

// Utility for building trees during parsing
TreeNode* tree_build_from_reduction(Grammar* g, int production_index, TreeNode** children, int num_children);

#endif
