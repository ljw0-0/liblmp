#include "lmp.h"

#define MUL_TOOM22_THRESHOLD 20
#define MUL_TOOM33_THRESHOLD 41
#define MUL_TOOM44_THRESHOLD 58

/* toom22 的 ws 大小：4l+4 + W22(l+1)，l = ceil(n/2)，低于阈值返回 0 */
static size_t toom22_ws_size(size_t n) {
    size_t l;
    if (n < MUL_TOOM22_THRESHOLD) return 0;
    l = n - (n >> 1);
    return 4 * l + 4 + toom22_ws_size(l + 1);
}

/* toom33 的 ws 大小：12l+11 + W33(l+1)，l = (n+2)/3，低于阈值降级到 toom22 */
static size_t toom33_ws_size(size_t n) {
    size_t l;
    if (n < MUL_TOOM33_THRESHOLD) return toom22_ws_size(n);
    l = (n + 2) / 3;
    return 14 * l + 13 + toom33_ws_size(l + 1);
}

static size_t toom44_ws_size(size_t n) {
    size_t l;
    if (n < MUL_TOOM44_THRESHOLD) return toom33_ws_size(n);
    l = (n + 3) >> 2;
    return 10 * l + 6 + toom44_ws_size(l + 1);
}

size_t lmpn_mul_n_ws_size(size_t n) {
    return toom44_ws_size(n);
}

size_t lmpn_mul_ws_size(size_t n, size_t m) {
    /**/
}

