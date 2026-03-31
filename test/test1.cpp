#include "./../src/regex_cpp.h"
#include "shared_func.h"

bool _print_ast_node(void *p_node) {
    ASTNode *mp_node = (ASTNode *)p_node;
    printf("node: %s\n",
           ast_node_enum_names[mp_node->type]);
    return true;
}

// XXX: it use an static collector to delete memory, not good.
DArray *_pd_arr_delete_collector;

bool _del_ast_node(void *p_node) {
    ASTNode *mp_node = (ASTNode *)p_node;
    if (mp_node->type == AST_CONNECT) {
        array_push(
            _pd_arr_delete_collector,
            &mp_node->connect.p_connect_list, sizeof(void *));
    } else if (mp_node->type == AST_MEDIUMN_GROUP) {
        array_push(
            _pd_arr_delete_collector,
            &mp_node->mediumn_group.char_list, sizeof(void *));
    }
    free(p_node);
    return true;
}

DArray *_pd_arr_file_write_buffer1;
DArray *_pd_arr_file_write_buffer2;

bool _ast_to_mermaid_graph(void *p_node) {
    ASTNode *mp_node = (ASTNode *)p_node;
    char node_text_buff[512] = {};

    int write_bytes = sprintf_s(
        node_text_buff, sizeof(node_text_buff),
        "%#llX[\"node_type: %s<br>node_address: %#llX<br>",
        (uint64_t)p_node, ast_node_enum_names[mp_node->type], (uint64_t)p_node);
    assert(-1 != write_bytes);
    // write_bytes += 1; // add NULL character size.

    // switch (mp_node->type) {
    // case AST_OR:
    //     write_bytes = sprintf_s(
    //         &node_text_buff[write_bytes], sizeof(node_text_buff) - write_bytes,
    //         "p_left: %#llX<br>p_right: %#llX<br>",
    //         mp_node->or.p_left, mp_node->or.p_right);
    //     write_pd_arr_str(
    //         p_node, mp_node->or.p_left, _pd_arr_file_write_buffer2);
    //     write_pd_arr_str(
    //         p_node, mp_node->or.p_right, _pd_arr_file_write_buffer2);
    //     break;
    // // ...
    // default:
    //     break;
    // } // owner code.

    switch (mp_node->type) {
    case AST_OR:
        write_bytes = sprintf_s(
            &node_text_buff[write_bytes], sizeof(node_text_buff) - write_bytes,
            "p_left: %#llX<br>p_right: %#llX\"]\n",
            (uint64_t)mp_node->or.p_left, (uint64_t)mp_node->or.p_right);
        write_pd_arr_str(
            p_node, mp_node->or.p_left, _pd_arr_file_write_buffer2);
        write_pd_arr_str(
            p_node, mp_node->or.p_right, _pd_arr_file_write_buffer2);
        break;

    case AST_MEDIUMN_GROUP:
        write_bytes = sprintf_s(
            &node_text_buff[write_bytes], sizeof(node_text_buff) - write_bytes,
            "char_list: %s<br>size: %zu\"]\n",
            mp_node->mediumn_group.char_list,
            mp_node->mediumn_group.size);
        break;

    case AST_MIN_GROUP:
        write_bytes = sprintf_s(
            &node_text_buff[write_bytes], sizeof(node_text_buff) - write_bytes,
            "p_sub_regex: %#llX\"]\n",
            (uint64_t)mp_node->min_group.p_sub_regex);
        write_pd_arr_str(
            p_node, mp_node->min_group.p_sub_regex,
            _pd_arr_file_write_buffer2);
        break;

    case AST_QUANTIFIER:
        write_bytes = sprintf_s(
            &node_text_buff[write_bytes], sizeof(node_text_buff) - write_bytes,
            "p_main: %#llX<br>min: %u<br>max: %u\"]\n",
            (uint64_t)mp_node->quantifier.p_main,
            mp_node->quantifier.min_times,
            mp_node->quantifier.max_times);
        write_pd_arr_str(
            p_node, mp_node->quantifier.p_main,
            _pd_arr_file_write_buffer2);
        break;

    case AST_BASE_STRING:
        write_bytes = sprintf_s(
            &node_text_buff[write_bytes], sizeof(node_text_buff) - write_bytes,
            "begin: %#llX<br>end: %#llX\"]\n",
            (uint64_t)mp_node->base_string.begin,
            (uint64_t)mp_node->base_string.end);
        break;

    case AST_CONNECT:
        write_bytes = sprintf_s(
            &node_text_buff[write_bytes], sizeof(node_text_buff) - write_bytes,
            "size: %zu\"]\n",
            mp_node->connect.size);

        for (size_t i = 0; i < mp_node->connect.size; ++i) {
            ASTNode *child = mp_node->connect.p_connect_list[i];
            write_pd_arr_str(
                p_node, child, _pd_arr_file_write_buffer2);

            // 可选：把每个 child 地址也打印出来
            // int tmp = sprintf_s(
            //     &node_text_buff[write_bytes],
            //     sizeof(node_text_buff) - write_bytes,
            //     "child[%zu]: %#llX<br>", i, child);
            // if (tmp != -1) write_bytes += tmp;
        }
        break;

    case AST_REFERENCE:
        write_bytes = sprintf_s(
            &node_text_buff[write_bytes], sizeof(node_text_buff) - write_bytes,
            "reference_index: %u\"]\n",
            mp_node->reference.reference_index);
        break;

    default:
        break;
    } // AI coding. it used to make c struct string in mermaid graph.
    array_push(
        _pd_arr_file_write_buffer1, node_text_buff, strlen(node_text_buff) + 1);

    return -1 != write_bytes;
}

#include "shared_func.h"

/** // NOTE
 * this regex implements not support:
 * 1. match word extension such as \w, \s, \S.
 * --> if match world extension append in medium-group[], it will ignore it.
 * --> if match world extension append in base-string such as "asd \w bas", cause program error.
 * 2. reference barkward, such as \1, \2, \3.
 * --> The way to handle this writing is the same as the previous one
 * 3. special character "." (usually used to match all character in regex.)
 * 4. match times control syntax such as {N}, {N,} or {,N}, but support {M,N} or others.
 */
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

    ASTNode *p_tree = create_ast_tree(begin, end);
    // bool tag1 = travel_ast_tree(p_tree, _print_ast_node);
    // treavel_ast_tree init
    _pf_graph_write = fopen(argv[2], "w");
    assert(NULL != _pf_graph_write);
    _pd_arr_file_write_buffer1 = create_array(1024);
    _pd_arr_file_write_buffer2 = create_array(1024);

    bool tag1 = travel_ast_tree(p_tree, _ast_to_mermaid_graph);
    _write_file(_pd_arr_file_write_buffer1, _pd_arr_file_write_buffer2);

    delete_array(_pd_arr_file_write_buffer1);
    delete_array(_pd_arr_file_write_buffer2);
    _pd_arr_file_write_buffer1 = NULL;
    _pd_arr_file_write_buffer2 = NULL;
    fclose(_pf_graph_write);
    _pf_graph_write = NULL; // treavel_ast_tree deinit.

    _pd_arr_delete_collector = create_array(64);
    bool tag2 = travel_ast_tree(p_tree, _del_ast_node);

    ASTNode **mp_node = (ASTNode **)_pd_arr_delete_collector->p_data;
    for (size_t i = 0;
         i < _pd_arr_delete_collector->size / sizeof(void *); i++) {
        free(mp_node[i]);
    }

    printf("travel ast tree status: %s\n", (tag1 ? "SUCCESS" : "FAILED"));
    delete_array(_pd_arr_delete_collector);
    _pd_arr_delete_collector = NULL;
    return 0;
}