#include "lmp.h"
#include "impl.h"

int _lmpz_sub_mpn_mpn(lmpz_t z, size_t sign_bit, const limb_t *ap, size_t an, const limb_t *bp, size_t bn) {
    int r = lmpz_reserve(z, an);
    if (unlikely(r)) return r;
    lmpn_sub(lmpz_getptr(z), ap, an, bp, bn);
    z->size = lmpn_norm(lmpz_getptr(z), an) | sign_bit;
    return 0;
}