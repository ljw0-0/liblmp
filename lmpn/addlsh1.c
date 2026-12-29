#include "lmp-impl.h"
#include <assert.h>

limb_t lmpn_addlsh1(limb_t *c, const limb_t *a, size_t n, const limb_t *b, size_t m) {
    assert(n >= m);
    return (n ^ m) ? (limb_t)lmpn_add_1(c+m, a+m, n-m, lmpn_addlsh1_n(c, a, b, m)) : lmpn_addlsh1_n(c, a, b, m);
}