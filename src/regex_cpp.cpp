#include "regex_cpp.h"

DArray *create_array(size_t max_size) {
    DArray *ret = (DArray *)malloc(sizeof(DArray));
    ret->p_data = (uint8_t *)calloc(max_size, 1);
    ret->max_size = max_size;
    ret->size = 0;
    return ret;
}

void delete_array(DArray *p_arr) {
    if (NULL == p_arr) {
        return;
    }
    free(p_arr->p_data);
    free(p_arr);
}

size_t array_reverse(DArray *p_arr, size_t size) {
    size_t new_size = size + p_arr->max_size;
    uint8_t *mp_data =
        (uint8_t *)realloc(p_arr->p_data, new_size);
    if (NULL == mp_data) {
        return 0;
    }
    p_arr->p_data = mp_data;
    p_arr->max_size = new_size;
    return size;
}

size_t array_push(DArray *p_arr, void *p_data, size_t size) {
    if (p_arr->size + size > p_arr->max_size) {
        size_t ret = array_reverse(p_arr, size);
        if (0 == ret) {
            return ret;
        }
    }
    memcpy(p_arr->p_data + p_arr->size, p_data, size);
    size_t ret = p_arr->size;
    p_arr->size += size;
    return ret;
}

static inline bool in_char_list(char val, const char *list, size_t size) {
    bool ret = false;
    for (size_t i = 0; !ret && i < size; i++) {
        ret = list[i] == val;
    }
    return ret;
}

char *read_base_string(char *begin, char *end) {
    bool tag = (begin != end && !in_char_list(begin[0], &special_char_list[1], 11));
    assert(tag);
    while (begin < end) {
        if (begin[0] == '\\') {
            assert(&begin[1] < end);
            if (in_char_list(begin[1], special_char_list, 12)
                && (!(&begin[2] < end)
                    || !in_char_list(begin[2], &special_char_list[7], 5))) {
                begin += 2;
            } else {
                assert(!"not support syntax");
            }
            break;
        } else if (in_char_list(begin[0], &special_char_list[1], 5)) {
            break;
        } else if (!in_char_list(begin[0], &special_char_list[6], 6)) {
            begin++;
        } else {
            assert(!"error happend in read_base_string");
        }
    }
    return begin;
}

char *read_char_list(char *begin, char *end, size_t *number_out) {
    assert(begin != end && begin[0] == '[');
    begin += (begin[1] == '^' ? 2 : 1);
    char ascii_char_list[128] = {0};
    size_t numbers = 0;
    while (begin < end && begin[0] != ']') {
        if (begin[0] == '\\') {
            if (in_char_list(begin[1], special_char_list, 12)) {
                ascii_char_list[begin[1]] = 1;
                numbers++;
            }
            begin += 2;
        } else if (&begin[2] < end && begin[1] == '-') {
            for (char i = begin[0]; i <= begin[2]; i++) {
                ascii_char_list[i] = 1;
                numbers++;
            }
            begin += 3;
        } else {
            ascii_char_list[begin[0]] = 1;
            numbers++;
            begin++;
        }
    }
    if (begin[0] == ']') {
        char *ret = (char *)calloc(numbers + 1, 1);
        size_t m_numbers = 0;
        for (size_t i = 0; i < 128 && m_numbers < numbers; i++) {
            if (1 == ascii_char_list[i]) {
                ret[m_numbers] = i;
                m_numbers++;
            }
        }
        number_out[0] = numbers;
        return ret;
    }
    return NULL;
}

static inline uint32_t read_number(char *begin, char *end) {
    assert(in_char_list(begin[0], number_char_list, 10));
    char *copy_str = (char *)calloc(end - begin + 1, 1);
    memcpy(copy_str, begin, end - begin);
    copy_str[end - begin] = 0;
    uint32_t ret = (uint32_t)strtoull(copy_str, &end, 10);
    free(copy_str);
    return ret;
}

// {M,N} {,N} {M,} {M} * + ?
char *read_quantifier(char *begin, char *end,
                      uint32_t *min_size_out, uint32_t *max_size_out) {
    assert(in_char_list(begin[0], &special_char_list[7], 4));
    uint32_t min = 0, max = 0;
    switch (begin[0]) {
    case '+': min = 1;
    case '*':
        max = (uint32_t)-1;
        break;
    case '?':
        max = 2;
        break;
    case '{': {
        char *p_min_end = &begin[1];
        while (p_min_end < end
               && in_char_list(p_min_end[0], number_char_list, 10)) {
            p_min_end++;
        }
        char *p_max_begin = p_min_end;
        while (p_max_begin < end
               && !in_char_list(p_max_begin[0], number_char_list, 10)) {
            p_max_begin++;
        }
        if (!(p_max_begin < end) || !(p_min_end < end)) {
            return NULL;
        }
        min = read_number(&begin[1], p_min_end);
        max = read_number(p_max_begin, end);
        while (begin < end && begin[0] != '}') {
            begin++;
        }
    } break;
    default: break;
    }
    max_size_out[0] = max, min_size_out[0] = min;
    return begin < end ? begin : NULL;
}

static inline char *read_to_next_brackets1(char *begin, char *end) {
    assert(begin[0] == '[' || begin[0] == '{');
    char char_end = (begin[0] == '[' ? ']' : '}');
    while (begin[0] != char_end && begin < end) {
        begin++;
    }
    return begin[0] == char_end ? begin : NULL;
}

static inline char *read_to_next_brackets(char *begin, char *end) {
    assert(begin[0] == '(');
    size_t tag = 0;
    do {
        if (begin[0] == '(') {
            tag++;
        } else if (begin[0] == ')') {
            tag--;
        }
        begin++;
    } while (0 != tag && begin < end);
    return 0 == tag ? begin : NULL;
}

// const char special_char_list[] = "\\[]()|.*?+{}";
ASTNode *create_ast_tree(char *begin, char *end) {
    assert(begin < end);
    DArray *p_arr = create_array(32);

    char *current = begin;
    while (current < end) {
        ASTNode *p_node = (ASTNode *)malloc(sizeof(ASTNode));
        memset(p_node, 0, sizeof(ASTNode));

        switch (current[0]) {
        case '[': {
            char *m_end = read_to_next_brackets1(current, end);
            size_t char_list_size = 0;

            p_node->type = AST_MEDIUMN_GROUP;
            char *char_list =
                read_char_list(current, m_end, &char_list_size);
            p_node->mediumn_group.char_list = char_list;
            p_node->mediumn_group.size = char_list_size;
            current = &m_end[1];
        } break;
        case '(': {
            char *m_end = read_to_next_brackets(current, end);

            p_node->type = AST_MIN_GROUP;
            p_node->min_group.p_sub_regex =
                create_ast_tree(&current[1], &m_end[-1]);
            current = m_end;
        } break;
        case '|': {
            ASTNode *mp_node = (ASTNode *)malloc(sizeof(ASTNode));
            mp_node->type = AST_CONNECT;
            mp_node->connect.p_connect_list =
                (ASTNode **)calloc(p_arr->size, 1);
            memcpy(mp_node->connect.p_connect_list,
                   p_arr->p_data, p_arr->size);
            mp_node->connect.size = p_arr->size / sizeof(void *);

            p_node->type = AST_OR;
            p_node->or.p_left = mp_node;
            p_node->or.p_right =
                create_ast_tree(&current[1], end);
            delete_array(p_arr);
            return p_node;
        } break;
        case '.': {
            current++;
        } break;
        case '\\': {
            if (!in_char_list(current[1], special_char_list, 12)) {
                current += 2;
                assert(!"not support syntax");
                break;
            }
        }
        default:
            if (in_char_list(current[0], &special_char_list[7], 5)) {
                assert(p_arr->size / sizeof(void *) != 0);
                ASTNode *mp_node =
                    ((ASTNode **)p_arr->p_data)[p_arr->size / sizeof(void *) - 1];
                p_arr->size -= sizeof(void *);

                p_node->type = AST_QUANTIFIER;
                p_node->quantifier.p_main = mp_node;
                current =
                    read_quantifier(current, end,
                                    &p_node->quantifier.min_times,
                                    &p_node->quantifier.max_times);
                current++;
            } else {
                p_node->type = AST_BASE_STRING;
                p_node->base_string.begin = current;
                p_node->base_string.end =
                    read_base_string(current, end);
                current = p_node->base_string.end;
            }
            break;
        }
        array_push(p_arr, &p_node, sizeof(void *));
    }

    assert(current == end);
    ASTNode *ret = (ASTNode *)malloc(sizeof(ASTNode));
    ret->type = AST_CONNECT;
    ret->connect.p_connect_list =
        (ASTNode **)calloc(p_arr->size, 1);
    memcpy(ret->connect.p_connect_list, p_arr->p_data, p_arr->size);
    ret->connect.size = p_arr->size / sizeof(void *);
    delete_array(p_arr);
    return ret;
}

bool travel_ast_tree(ASTNode *p_tree, bool (*pf)(void *)) {
    ASTNode t_node;
    memcpy(&t_node, p_tree, sizeof(ASTNode));
    bool tag = pf(p_tree);
    p_tree = &t_node;
    if (!tag) {
        return tag;
    }
    switch (p_tree->type) {
    case AST_OR:
        tag =
            travel_ast_tree(p_tree->or.p_left, pf);
        tag =
            tag ? travel_ast_tree(p_tree->or.p_right, pf) : tag;
        break;
    case AST_MIN_GROUP:
        tag = travel_ast_tree(p_tree->min_group.p_sub_regex, pf);
        break;
    case AST_QUANTIFIER:
        tag = travel_ast_tree(p_tree->quantifier.p_main, pf);
        break;
    case AST_CONNECT:
        for (size_t i = 0;
             tag && i < p_tree->connect.size; i++) {
            tag =
                travel_ast_tree(p_tree->connect.p_connect_list[i], pf);
        }
    default:
        break;
    }
    return tag;
}
