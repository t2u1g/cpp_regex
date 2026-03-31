#include "regex_sm.h"
#include "regex_sm_node_cbks.h"

bool dynamic_arr_for_each(DArray *p_arr, bool (*pf)(void *), size_t stride) {
    assert(0 == p_arr->size % stride);
    uint8_t *p_cur = p_arr->p_data;
    size_t times = p_arr->size / stride;
    bool tag = true;

    for (size_t i = 0; tag && i < times; i++) {
        tag = pf(p_cur);
        p_cur += stride;
    }
    return tag;
}

DArray *dynamic_arr_copy(DArray *p_arr) {
    if (NULL == p_arr) {
        return NULL;
    }
    DArray *p_ret = create_array(p_arr->max_size);
    memcpy(p_ret->p_data, p_arr->p_data, p_arr->size);
    p_ret->size = p_arr->size;
    return p_ret;
}

static inline SMNode *create_e_sm_ndoe() {
    SMNode *ret = (SMNode *)malloc(sizeof(SMNode));
    assert(NULL != ret);
    memset(ret, 0, sizeof(SMNode));
    ret->p_cbk = e_node_cbk;
    return ret;
}

static inline SMNode *found_sm_linking_end(SMNode *p_node) {
    while (NULL != p_node->p_first) {
        p_node = p_node->p_first;
    }
    return p_node;
}

static inline SMNode *create_qtf_sm_node(SMNode *p_ret, ASTNode *p_tree_node) {
    p_ret->p_cbk = qtf_node_cbk_push;
    p_ret->p_first =
        create_sm_linking(p_tree_node->quantifier.p_main);

    SMNode *mp_end_node = found_sm_linking_end(p_ret->p_first);
    mp_end_node->p_first = create_e_sm_ndoe();
    mp_end_node->p_first->p_ast_node = p_tree_node;
    mp_end_node->p_first->p_cbk = qtf_node_cbk_pop;

    if (p_tree_node->quantifier.max_times != 2) {
        SMNode *mp_e_node = create_e_sm_ndoe();
        // mp_e_node->p_ast_node = p_tree_node;
        mp_e_node->p_cbk = qtf_node_cbk_check;

        SMNode *mp_e_node1 = create_e_sm_ndoe();
        // mp_e_node1->p_ast_node = p_tree_node;
        mp_e_node1->p_cbk = qtf_node_cbk_add;
        mp_e_node1->p_first = p_ret->p_first;

        mp_e_node->p_first = mp_e_node1;
        mp_end_node->p_second = mp_e_node;
    }
    if (p_tree_node->quantifier.min_times == 0) {
        SMNode *mp_e_node = create_e_sm_ndoe();
        // mp_e_node->p_ast_node = p_tree_node;
        mp_e_node->p_first = mp_end_node->p_first;
        p_ret->p_second = mp_e_node;
    }
    return p_ret;
}

SMNode *create_sm_linking(ASTNode *p_tree_node) {
    SMNode *p_ret = create_e_sm_ndoe();
    p_ret->p_ast_node = p_tree_node;

    switch (p_tree_node->type) {
    case AST_OR: {
        p_ret->p_first =
            create_sm_linking(p_tree_node->or.p_left);
        p_ret->p_second =
            create_sm_linking(p_tree_node->or.p_right);
        SMNode *mp_e_node = create_e_sm_ndoe();
        SMNode *mp_end_node =
            found_sm_linking_end(p_ret->p_first);
        mp_end_node->p_first = mp_e_node;
        mp_end_node =
            found_sm_linking_end(p_ret->p_second);
        mp_end_node->p_first = mp_e_node;
        break;
    }
    case AST_MEDIUMN_GROUP:
        p_ret->p_cbk = med_group_node_cbk;
        break;
    case AST_MIN_GROUP: {
        p_ret->p_cbk = min_group_node_cbk_push;
        p_ret->p_first =
            create_sm_linking(p_tree_node->min_group.p_sub_regex);
        SMNode *mp_e_node = create_e_sm_ndoe();
        // mp_e_node->p_ast_node = p_tree_node;
        mp_e_node->p_cbk = min_group_node_cbk_push;

        SMNode *mp_end_node =
            found_sm_linking_end(p_ret);
        mp_end_node->p_first = mp_e_node;
        break;
    }
    case AST_QUANTIFIER: {
        create_qtf_sm_node(p_ret, p_tree_node);
        break;
    }
    case AST_BASE_STRING:
        p_ret->p_cbk = base_str_sm_node_cbk;
        break;
    case AST_CONNECT: {
        SMNode *mp_node = p_ret;
        for (size_t i = 0;
             i < p_tree_node->connect.size; i++) {
            SMNode *mp_end_node =
                found_sm_linking_end(mp_node);
            mp_end_node->p_first =
                create_sm_linking(
                    p_tree_node->connect.p_connect_list[i]);
            mp_node = mp_end_node->p_first;
        }
        break;
    }
    case AST_REFERENCE:
        assert(!"not support node\"AST_REFERENCE\".");
    default:
        break;
    }

    return p_ret;
}

static inline void smstatus_push_(SMStatus *p_stat, SMNode *p_node, DArray *p_arr) {
    p_stat->p_node = p_node->p_first;
    array_push(p_arr, p_stat, sizeof(SMStatus));
    if (NULL != p_node->p_second) {
        p_stat->p_ctl_stack = dynamic_arr_copy(p_stat->p_ctl_stack);
        p_stat->p_node = p_node->p_second;
        array_push(p_arr, p_stat, sizeof(SMStatus));
    }
}
static inline void print_str_(char *begin, char* end) {
    while (begin < end)
    {
        if (NULL != begin) {
            putc(begin[0], stdout);
        } else {
            printf("NULL");
            break;
        }
        begin++;
    }
    putc(':', stdout);
}
// #define __REGEX_SM_DEBUG__

static inline void signal_next_e_closure(SMStatus *p_stat, DArray *p_arr, const int tag) {
    SMStatus t_stat;
    memcpy(&t_stat, p_stat, sizeof(SMStatus));
    p_stat = &t_stat;
    if (p_stat == NULL
        || tag == p_stat->p_node->visited_tag) {
        return;
    }
    SMNode *p_node = p_stat->p_node;
    p_node->visited_tag = tag;
    char *last_cur = p_stat->cur;
    char *cbk_ret = p_node->p_cbk(p_stat);
#ifdef __REGEX_SM_DEBUG__
    printf("\ntags: %d", tag);
    printf("\ncur-string: ");
    print_str_(last_cur, p_stat->end);
    printf("\ncbk-ret: ");
    print_str_(cbk_ret, p_stat->end);
    printf("\ncbk-called: %s", get_cbk_names(p_stat->p_node->p_cbk));
#endif

    if (last_cur == cbk_ret
        && !(NULL == p_node->p_first
             && NULL == p_node->p_second)) {
#ifdef __REGEX_SM_DEBUG__
        printf("\ntravel-son smnode!, right: %s", (NULL == p_node->p_second ? "NULL" : "TRUETH"));
#endif
        p_stat->p_node = p_node->p_first;
        if (NULL != p_node->p_second) {
            DArray *tp_ctl_stack = dynamic_arr_copy(p_stat->p_ctl_stack);
            signal_next_e_closure(p_stat, p_arr, tag);
            
            p_stat->p_ctl_stack = tp_ctl_stack;
            p_stat->p_node = p_node->p_second;
            signal_next_e_closure(p_stat, p_arr, tag);
        } else {
            signal_next_e_closure(p_stat, p_arr, tag);
        }
    } else if (NULL != cbk_ret){
#ifdef __REGEX_SM_DEBUG__
        printf("\npush match smnode!");
#endif
        array_push(p_arr, p_stat, sizeof(SMStatus));
    } else {
#ifdef __REGEX_SM_DEBUG__
        printf("\ndelete unmatch smnode!");
#endif
        delete_array(p_stat->p_ctl_stack);
    }
    return;
}

static inline void list_next_e_closure(DArray *p_stat_arr, DArray *p_stat_out_arr, int *tag) {
    SMStatus *p_stats = (SMStatus *)p_stat_arr->p_data;
    size_t p_stats_size = p_stat_arr->size / sizeof(SMStatus);

    for (size_t i = 0; i < p_stats_size; i++) {
        signal_next_e_closure(&p_stats[i], p_stat_out_arr, tag[0]);
        tag[0]++;
    }
    // avoid infinty loop in caller.
    // assert(0 != p_stat_out_arr->size);
    return;
}

static inline void list_next_clousure(DArray *p_stat_arr, DArray *p_stat_out_arr) {
    SMStatus *p_stats = (SMStatus *)p_stat_arr->p_data;
    size_t p_stats_size = p_stat_arr->size / sizeof(SMStatus);

    for (size_t i = 0; i < p_stats_size; i++) {
        SMNode *p_node = p_stats[i].p_node;
        char *cbk_ret = p_node->p_cbk(&p_stats[i]);

        if (NULL == p_node->p_first
            && NULL == p_node->p_second) {
            array_push(p_stat_out_arr, &p_stats[i], sizeof(SMStatus));
        } else if (NULL != cbk_ret) {
            smstatus_push_(&p_stats[i], p_node, p_stat_out_arr);
        } else {
            delete_array(p_stats[i].p_ctl_stack);
        }
    }
    // avoid infinty loop in caller.
    // assert(0 != p_stat_out_arr->size);
    return;
}

static inline void list_next_closure_1(DArray *p_stat_arr, DArray *p_stat_out_arr) {
    SMStatus *p_stats = (SMStatus *)p_stat_arr->p_data;
    size_t p_stats_size = p_stat_arr->size / sizeof(SMStatus);

    for (size_t i = 0; i < p_stats_size; i++) {
        SMNode *p_node = p_stats[i].p_node;
        if (NULL == p_node->p_first
            && NULL == p_node->p_second) {
            array_push(p_stat_out_arr, &p_stats[i], sizeof(SMStatus));
        } else {
            smstatus_push_(&p_stats[i], p_node, p_stat_out_arr);
        }
    }
}

static inline bool check_stat_list(DArray *p_arr) {
    SMStatus *p_stats = (SMStatus *)p_arr->p_data;
    size_t p_stats_size = p_arr->size / sizeof(SMStatus);

    for (size_t i = 0; i < p_stats_size; i++) {
        ASTNode *mp_ast_node = (ASTNode *)p_stats[i].p_node->p_ast_node;
        if (NULL == p_stats[i].p_node->p_first
            && NULL == p_stats[i].p_node->p_second) {
            return true;
        }
    }
    return false;
}

bool travel_sm_linking(SMNode *p_sm_linking, bool (*pf)(void *), const int tag) {
    bool ret = true;
    if (NULL == p_sm_linking
        || p_sm_linking->visited_tag == tag) {
        return ret;
    }
    ret = pf(p_sm_linking);
    p_sm_linking->visited_tag = tag;
    if (true == ret) {
        ret = travel_sm_linking(p_sm_linking->p_first, pf, tag);
        if (true == ret) {
            ret = travel_sm_linking(p_sm_linking->p_second, pf, tag);
        }
    }

    return ret;
}

static inline void swap_arr_ptr(DArray **p_arr1, DArray **p_arr2) {
    DArray *tp_arr = p_arr1[0];
    p_arr1[0] = p_arr2[0];
    p_arr2[0] = tp_arr;
}

bool regex_sm_match(char *begin, char *end, SMNode *p_sm_linking, DArray **cap_res) {
    int visited_tag = 1;
    bool ret = false;
    SMStatus mt_stat;
    mt_stat.cur = begin;
    mt_stat.end = end;
    mt_stat.p_node = p_sm_linking;
    mt_stat.p_ctl_stack = NULL;
    mt_stat.p_cap_stack = create_array(sizeof(void *) * 10);

    DArray *p_arr_cur = create_array(sizeof(mt_stat) * 32);
    DArray *p_arr_next = create_array(sizeof(mt_stat) * 32);
    signal_next_e_closure(&mt_stat, p_arr_next, visited_tag);
    visited_tag++;
    while (true) {
        // swap_arr_ptr(&p_arr_cur, &p_arr_next);
        // p_arr_next->size = 0;
        // list_next_e_closure(p_arr_cur, p_arr_next, &visited_tag);
        // p_arr_cur->size = 0;

        p_arr_cur->size = 0;
        list_next_closure_1(p_arr_next, p_arr_cur);
        ret = check_stat_list(p_arr_cur);
        if (ret || 0 == p_arr_cur->size) {
            ret = !(0 == p_arr_cur->size);
            break;
        }

        p_arr_next->size = 0;
        list_next_e_closure(p_arr_cur, p_arr_next, &visited_tag);
    }

    delete_array(p_arr_cur);
    delete_array(p_arr_next);
    cap_res[0] = mt_stat.p_cap_stack;
    return ret;
}