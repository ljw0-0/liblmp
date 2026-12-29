#include "lmp-impl.h"

int lmpz_cmp(const lmpz_t a, const lmpz_t b) {
    if (a == b) return 0;
    if (a->size == b->size) {
        if (lmpz_sign_bit(a)) {const lmpz *tmp = a; a = b; b = tmp;}
        return lmpz_size(a) <= 1 ? limb_cmp(lmpz_get_ui(a), lmpz_get_ui(b)) : lmpn_cmp(lmpz_getptr(a), lmpz_getptr(b), lmpz_size(a));
    } else {
        size_t msk, sa, sb;
        #ifdef SIZE_WIDTH
        # define get(s) msk = -(size_t)((s) >> (SIZE_WIDTH - 1));
        #elif defined(__SIZE_WIDTH__)
        # define get(s) msk = -(size_t)((s) >> (__SIZE_WIDTH__ - 1));
        #else
        # define get(s) msk = -(size_t)((s) > (LIMB_MAX >> 1));
        #endif
        get(a->size)
        sa = (a->size ^ msk) + ((SIZE_MAX >> 1) & ~msk);
        get(b->size)
        sb = (b->size ^ msk) + ((SIZE_MAX >> 1) & ~msk);
        return (sa > sb) - (sa < sb);
    }
}