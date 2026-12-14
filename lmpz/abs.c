#include "lmp.h"
#include "impl.h"
#include <string.h>

void lmpz_abs(lmpz_t z, const lmpz_t a, const pctx_t *pctx) {
    if (likely(z != a)) {
        if (!lmpz_cap(a) && !lmpz_cap(z)) z->limb = a->limb;
        else {
            lmpz_reserve(z, lmpz_size(a), pctx);
            memcpy(lmpz_getptr(z), lmpz_get_mpn(a), lmpz_size(a)*sizeof(limb_t));
        }
        z->size = lmpz_size(a);
    } else z->size &= (SIZE_MAX >> 1);
}
