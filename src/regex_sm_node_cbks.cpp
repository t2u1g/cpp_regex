#include "regex_sm_node_cbks.h"

/*static inline */char *e_node_cbk(SMStatus *p_stat) {
    return p_stat->cur;
}

/*static inline */char *med_group_node_cbk(SMStatus *p_stat) {
    ASTNode *p_node = p_stat->p_node->p_ast_node;
    if (!(p_stat->cur < p_stat->end)) {
        return NULL;
    }

    for (size_t i = 0;
         i < p_node->mediumn_group.size; i++) {
        if (p_stat->cur[0] == p_node->mediumn_group.char_list[i]) {
            p_stat->cur = &p_stat->cur[1];
            return p_stat->cur;
        }
    }
    return NULL;
}

/*static inline */char *min_group_node_cbk_push(SMStatus *p_stat) {
    array_push(p_stat->p_cap_stack, &p_stat->cur, sizeof(void *));
    return p_stat->cur;
}

/*static inline */char *qtf_node_cbk_push(SMStatus *p_stat) {
    if (NULL == p_stat->p_ctl_stack) {
        p_stat->p_ctl_stack = create_array(sizeof(int) * 4);
    }
    ASTNode *p_ast_node = p_stat->p_node->p_ast_node;
    array_push(p_stat->p_ctl_stack, &p_ast_node->quantifier.min_times, sizeof(int));
    array_push(p_stat->p_ctl_stack, &p_ast_node->quantifier.max_times, sizeof(int));
    int t_times = 0;
    array_push(p_stat->p_ctl_stack, &t_times, sizeof(int));
    return p_stat->cur;
}
/*static inline */char *qtf_node_cbk_check(SMStatus *p_stat) {
    int *p_arr_ctl = (int *)p_stat->p_ctl_stack->p_data;
    size_t size = p_stat->p_ctl_stack->size / sizeof(int);
    assert(size >= 3);
    int cur_time = p_arr_ctl[size - 1] + 1;
    int max = p_arr_ctl[size - 2], min = p_arr_ctl[size - 3];
    return min <= cur_time && cur_time < max ? p_stat->cur : NULL;
}
/*static inline */char *qtf_node_cbk_add(SMStatus *p_stat) {
    int *p_arr_ctl = (int *)p_stat->p_ctl_stack->p_data;
    size_t size = p_stat->p_ctl_stack->size / sizeof(int);
    p_arr_ctl[size - 1]++;
    return p_stat->cur;
}
/*static inline */char *qtf_node_cbk_pop(SMStatus *p_stat) {
    size_t size = p_stat->p_ctl_stack->size / sizeof(int);
    assert(size >= 3);
    p_stat->p_ctl_stack->size -= (3 * sizeof(int));
    return p_stat->cur;
}

/*static inline */char *base_str_sm_node_cbk(SMStatus *p_stat) {
    ASTNode *p_node = p_stat->p_node->p_ast_node;
    char *tp_str = p_node->base_string.begin;
    char *tp_str_end = p_node->base_string.end;
    char *tp_cur = p_stat->cur;
    char *tp_end = p_stat->end;

    if (!(p_stat->cur < p_stat->end)
        || (tp_end - tp_cur < tp_str_end - tp_str)) {
        return NULL;
    }

    while (tp_str < tp_str_end && tp_cur < tp_end) {
        if (tp_cur[0] != tp_str[0]) {
            return NULL;
        }
        tp_cur++, tp_str++;
    }
    p_stat->cur = tp_cur;
    return tp_cur;
}
