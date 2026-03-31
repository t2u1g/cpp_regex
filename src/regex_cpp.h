#ifndef __REGEX_CPP_H__
#define __REGEX_CPP_H__
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <stdlib.h>
#include <assert.h>

typedef struct dynamic_array {
    uint8_t *p_data;
    size_t size, max_size;
} DArray;

typedef enum {
    AST_OR = 1,
    AST_MEDIUMN_GROUP,
    AST_MIN_GROUP,
    AST_QUANTIFIER,

    AST_BASE_STRING,
    AST_CONNECT,
    AST_REFERENCE
} ASTNodeType;

const char ast_node_enum_names[8][18] = {
    "AST_EMPTY",
    "AST_OR",
    "AST_MEDIUMN_GROUP",
    "AST_MIN_GROUP",
    "AST_QUANTIFIER",

    "AST_BASE_STRING",
    "AST_CONNECT",
    "AST_REFERENCE"};

typedef struct ASTNode {
    uint8_t type;
    union {
        struct {
            struct ASTNode *p_left;
            struct ASTNode *p_right;
        } or ;
        struct {
            char *char_list;
            size_t size;
        } mediumn_group;
        struct {
            struct ASTNode *p_sub_regex;
        } min_group; // an sub new regex.
        struct {
            struct ASTNode *p_main;
            uint32_t min_times, max_times;
        } quantifier; // match in range [min, max) times main_pattern.

        struct {
            char *begin, *end;
        } base_string; // match an base string.
        struct {
            ASTNode **p_connect_list;
            size_t size;
        } connect; // connect ASTNodes.
        struct {
            uint8_t reference_index;
        } reference; // reference last match.
    };

} ASTNode;

const char special_char_list[] = "\\[]()|.*?+{}";
const char number_char_list[] = "0123456789";

DArray *create_array(size_t max_size);
void delete_array(DArray *p_arr);

size_t array_reverse(DArray *p_arr, size_t size);
size_t array_push(DArray *p_arr, void *p_data, size_t size);

ASTNode *create_ast_tree(char *begin, char *end);
bool travel_ast_tree(ASTNode *p_tree, bool (*pf)(void *));

#endif