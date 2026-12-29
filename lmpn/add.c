#include "lmp-impl.h"
#include <assert.h>

int lmpn_add(limb_t *c, const limb_t *a, size_t n, const limb_t *b, size_t m) {
    assert(n >= m);
    return (n ^ m) ? lmpn_add_1(c+m, a+m, n-m, lmpn_add_n(c, a, b, m)) : lmpn_add_n(c, a, b, m);
}
