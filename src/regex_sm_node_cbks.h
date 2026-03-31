#ifndef __REGEX_SM_NODE_CBKS_H__
#define __REGEX_SM_NODE_CBKS_H__
#include "regex_cpp.h"
#include "regex_sm.h"

/*static inline */char *e_node_cbk(SMStatus *p_stat);
/*static inline */char *med_group_node_cbk(SMStatus *p_stat);
/*static inline */char *min_group_node_cbk_push(SMStatus *p_stat);
/*static inline */char *qtf_node_cbk_push(SMStatus *p_stat);
/*static inline */char *qtf_node_cbk_check(SMStatus *p_stat);
/*static inline */char *qtf_node_cbk_add(SMStatus *p_stat);
/*static inline */char *qtf_node_cbk_pop(SMStatus *p_stat);
/*static inline */char *base_str_sm_node_cbk(SMStatus *p_stat);

const size_t cbk_number = 8;
const char cbk_name[][25] = {
    "e_node_cbk",
    "med_group_node_cbk",
    "min_group_node_cbk_push",
    "qtf_node_cbk_push",
    "qtf_node_cbk_check",
    "qtf_node_cbk_add",
    "qtf_node_cbk_pop",
    "base_str_sm_node_cbk"};
const p_node_cbk cbk_list[] = {
    e_node_cbk,
    med_group_node_cbk,
    min_group_node_cbk_push,
    qtf_node_cbk_push,
    qtf_node_cbk_check,
    qtf_node_cbk_add,
    qtf_node_cbk_pop,
    base_str_sm_node_cbk};

static inline const char *get_cbk_names(p_node_cbk p_cbk) {
    for (size_t i = 0; i < cbk_number; i++) {
        if (p_cbk == cbk_list[i]) {
            return cbk_name[i];
        }
    }
    return NULL;
}
#endif // __REGEX_SM_NODE_CBKS_H__