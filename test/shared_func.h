#ifndef __SHARED_FUNC_H__
#define __SHARED_FUNC_H__

static inline bool input_check(char *begin, char *end) {
    size_t tag1 = 0, tag2 = 0, tag3 = 0;
    while (begin < end) {
        switch (begin[0]) {
        case '(':
            tag1++;
            break;
        case ')':
            tag1--;
            break;
        case '[':
            tag2++;
            break;
        case ']':
            tag2--;
            break;
        case '{':
            tag3++;
            break;
        case '}':
            tag3--;
            break;
        default:
            break;
        }
        begin++;
    }
    return tag1 == 0 && tag2 == 0 && tag3 == 0;
}

FILE *_pf_graph_write;

static inline void _write_file(DArray* p_arr1, DArray* p_arr2) {
    static const char str1[] = "```mermaid\nflowchart TD\n";
    static const char str2[] = "```\n    ";
    size_t ret = fwrite(str1, 1, sizeof(str1) - 1, _pf_graph_write);
    assert(sizeof(str1) - 1 == ret);
    for (size_t i = 0; i < 2; i++) {
        DArray *mp_arr = i == 0 ? p_arr1 : p_arr2;
        uint8_t* p_str_arr = mp_arr->p_data;
        while (p_str_arr - mp_arr->p_data < mp_arr->size)
        {
            size_t str_len = strlen((char*)p_str_arr);
            assert(4 == fwrite(&str2[4], 1, 4, _pf_graph_write));
            ret = fwrite(p_str_arr, 1, str_len, _pf_graph_write);
            assert(str_len == ret);
            p_str_arr += str_len + 1;
        }
    }
    assert(4 == fwrite(str2, 1, 4, _pf_graph_write));
}

static inline bool write_pd_arr_str(void *p1, void *p2, DArray *p_arr) {
    char buff[43] = {};
    int write_bytes = sprintf_s(
        buff, sizeof(buff),
        "%#llX --> %#llX\n", (uint64_t)p1, (uint64_t)p2);
    assert(-1 != write_bytes);
    write_bytes += 1;
    return 0 != array_push(p_arr, buff, write_bytes);
}

#endif