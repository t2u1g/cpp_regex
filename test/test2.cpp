#include "./../src/regex_sm.h"
#include "./../src/regex_sm_node_cbks.h"
#include "shared_func.h"

static inline void print_dynamic_array(DArray *p_arr) {
    char **str_list = (char **)p_arr->p_data;
    size_t str_list_size = p_arr->size / sizeof(void *);
    if (false && 0 != str_list_size % 2) {
        // assert(!"invalid dynamic array.");
        return;
    }

    // for (size_t i = 0; i < str_list_size; i+=2) {
    //     char *mp_c = str_list[i];
    //     char *mp_c_end = str_list[i + 1];
    //     while (mp_c < mp_c_end) {
    //         putc(mp_c[0], stdout);
    //         mp_c++;
    //     }
    //     putc(':', stdout);
    //     putc(':', stdout);
    // }
    for (size_t i = 0; i < str_list_size; i++) {
        putc(str_list[i][0], stdout);
        putc(':', stdout);
    }
}

static DArray *_p_arr_delete_sm_collector;
static int _delete_sm_tag = INT_MAX;
static inline bool _push_sm_node(void *p_data) {
    array_push(_p_arr_delete_sm_collector, &p_data, sizeof(void *));
    return true;
}

static inline void _delete_sm_linking(SMNode *p_sm_linking) {
    _p_arr_delete_sm_collector = create_array(sizeof(void *) * 64);

    travel_sm_linking(p_sm_linking, _push_sm_node, _delete_sm_tag);
    assert(0 != _delete_sm_tag);
    _delete_sm_tag--;
    SMNode **p_arr_del =
        (SMNode **)_p_arr_delete_sm_collector->p_data;
    size_t p_arr_del_size =
        _p_arr_delete_sm_collector->size / sizeof(void *);
    for (size_t i = 0; i < p_arr_del_size; i++) {
        free(p_arr_del[i]);
    }

    delete_array(_p_arr_delete_sm_collector);
    _p_arr_delete_sm_collector = NULL;
}

DArray *_p_arr_node_str;
DArray *_p_arr_connect_str;

static inline bool _sm_to_mermaid_graph(void *p_data) {
    SMNode *p_node = (SMNode*)p_data;
    char node_buffer[160] = {};
    size_t write_bytes = 0;
    write_bytes =
        sprintf_s(node_buffer, sizeof(node_buffer),
                  "%llX[\"p_ast_node: %llX<br>p_cbk: %s<br>p_first: %llX<br>p_second: %llX<br>\"]\n",
                  (uint64_t)p_node, (uint64_t)p_node->p_ast_node, 
                  get_cbk_names(p_node->p_cbk),
                  (uint64_t)p_node->p_first, (uint64_t)p_node->p_second);
    array_push(_p_arr_node_str, node_buffer, write_bytes + 1);
    if (NULL != p_node->p_first) {
        write_pd_arr_str(p_node, p_node->p_first, _p_arr_connect_str);
    }
    if (NULL != p_node->p_second) {
        write_pd_arr_str(p_node, p_node->p_second, _p_arr_connect_str);
    }
    return true;
}

// doing state machine test.
int main(int argc, char **argv) {
    if (argc == 1) {
        return 0;
    }
    char *begin = argv[1];
    char *end = begin + strlen(begin);
    if (false == input_check(begin, end)) {
        printf("invalid regex expression, have illegal brackets\n");
        return 0;
    }

    ASTNode *ast_tree = create_ast_tree(begin, end);
    SMNode *nfa_linking = create_sm_linking(ast_tree);

    if (argc > 3) {
        _pf_graph_write = fopen(argv[3], "w");
        assert(NULL != _pf_graph_write);
        _p_arr_node_str = create_array(1024);
        _p_arr_connect_str = create_array(1024);
    
        travel_sm_linking(nfa_linking, _sm_to_mermaid_graph, _delete_sm_tag);
        _delete_sm_tag--;
        _write_file(_p_arr_node_str, _p_arr_connect_str);
    
        delete_array(_p_arr_node_str);
        delete_array(_p_arr_connect_str);
        _p_arr_node_str = NULL;
        _p_arr_connect_str = NULL;
        fclose(_pf_graph_write);
        _pf_graph_write = NULL; // treavel_ast_tree deinit.
    }

    char *begin_match = argv[2];
    char *end_match = begin_match + strlen(begin_match);
    DArray *p_arr_cap = NULL;
    bool ret =
        regex_sm_match(begin_match, end_match, nfa_linking, &p_arr_cap);

    printf("match status: %s\n", (ret ? "SUCCESS" : "FAILED"));
    if (true == ret) {
        print_dynamic_array(p_arr_cap);
        delete_array(p_arr_cap);
    }
    _delete_sm_linking(nfa_linking);
    return 0;
}