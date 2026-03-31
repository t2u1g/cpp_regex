#ifndef __REGEX_SM_H__
#define __REGEX_SM_H__
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#include "regex_cpp.h"

struct SMNode;
struct SMStatus;

typedef char* (*p_node_cbk)(SMStatus* p_stat);

typedef struct SMStatus{
    char *cur, *end;
    DArray *p_ctl_stack;
    DArray *p_cap_stack;
    struct SMNode* p_node;
} SMStatus;

typedef struct SMNode
{
    int visited_tag;
    ASTNode* p_ast_node;
    p_node_cbk p_cbk;

    struct SMNode* p_first;
    struct SMNode* p_second;
} SMNode;

SMNode *create_sm_linking(ASTNode *p_tree_node);
bool regex_sm_match(char *begin, char *end, SMNode *p_sm_linking, DArray **cap_res);

bool travel_sm_linking(SMNode *p_sm_linking, bool (*pf)(void*), const int cur_tag);

#endif