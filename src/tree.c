#include "tree.h"

TreeNode* tree_node_create(const char* label, bool is_terminal) {
    TreeNode* node = (TreeNode*)malloc(sizeof(TreeNode));
    if (!node) return NULL;
    
    strncpy(node->label, label, 99);
    node->label[99] = '\0';
    node->is_terminal = is_terminal;
    node->num_children = 0;
    node->capacity = 10;
    node->children = (TreeNode**)malloc(sizeof(TreeNode*) * node->capacity);
    
    if (!node->children) {
        free(node);
        return NULL;
    }
    
    return node;
}

void tree_node_add_child(TreeNode* parent, TreeNode* child) {
    if (!parent || !child) return;
    
    if (parent->num_children >= parent->capacity) {
        parent->capacity *= 2;
        TreeNode** new_children = (TreeNode**)realloc(parent->children, sizeof(TreeNode*) * parent->capacity);
        if (!new_children) return;
        parent->children = new_children;
    }
    
    parent->children[parent->num_children++] = child;
}

void tree_node_destroy(TreeNode* node) {
    if (!node) return;
    
    for (int i = 0; i < node->num_children; i++) {
        tree_node_destroy(node->children[i]);
    }
    
    free(node->children);
    free(node);
}

ParseTree* parse_tree_create() {
    ParseTree* tree = (ParseTree*)malloc(sizeof(ParseTree));
    if (!tree) return NULL;
    tree->root = NULL;
    return tree;
}

void parse_tree_destroy(ParseTree* tree) {
    if (!tree) return;
    if (tree->root) tree_node_destroy(tree->root);
    free(tree);
}

void parse_tree_print_node(TreeNode* node, int depth, FILE* fp) {
    if (!node) return;
    
    for (int i = 0; i < depth; i++) fprintf(fp, "  ");
    
    if (node->is_terminal) {
        fprintf(fp, "[TERM] %s\n", node->label);
    } else {
        fprintf(fp, "[%s]\n", node->label);
    }
    
    for (int i = 0; i < node->num_children; i++) {
        parse_tree_print_node(node->children[i], depth + 1, fp);
    }
}

void parse_tree_print(ParseTree* tree) {
    if (!tree || !tree->root) {
        printf("Empty parse tree\n");
        return;
    }
    
    printf("\n===== PARSE TREE =====\n");
    parse_tree_print_node(tree->root, 0, stdout);
}

void parse_tree_print_to_file(ParseTree* tree, const char* filename) {
    if (!tree) return;
    
    FILE* fp = fopen(filename, "a");
    if (!fp) {
        fprintf(stderr, "Error: Cannot write to file %s\n", filename);
        return;
    }
    
    fprintf(fp, "\n===== PARSE TREE =====\n");
    if (tree->root) {
        parse_tree_print_node(tree->root, 0, fp);
    } else {
        fprintf(fp, "Empty parse tree\n");
    }
    
    fclose(fp);
}

TreeNode* tree_build_from_reduction(Grammar* g, int production_index, TreeNode** children, int num_children) {
    if (!g || production_index < 0 || production_index >= g->total_productions) {
        return NULL;
    }
    
    // Find the production
    Production* prod = g->all_productions[production_index];
    if (!prod) return NULL;
    
    // Determine the non-terminal for this production
    // We need to find which non-terminal owns this production
    char* nt_name = NULL;
    for (int i = 0; i < g->num_nonterminals; i++) {
        for (int j = 0; j < g->nonterminals[i].num_productions; j++) {
            if (&g->nonterminals[i].productions[j] == prod) {
                nt_name = g->nonterminals[i].name;
                break;
            }
        }
        if (nt_name) break;
    }
    
    if (!nt_name) return NULL;
    
    TreeNode* root = tree_node_create(nt_name, false);
    if (!root) return NULL;
    
    for (int i = 0; i < num_children; i++) {
        if (children[i]) {
            tree_node_add_child(root, children[i]);
        }
    }
    
    return root;
}
