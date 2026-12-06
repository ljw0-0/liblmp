#include "lmp.h"
#include "impl.h"

int _lmpz_add_mpn_mpn(lmpz_t z, size_t sign_bit, const limb_t *ap, size_t an, const limb_t *bp, size_t bn) {
    int r = lmpz_reserve(z, an+1);
    if (unlikely(r)) return r;
    int carry = lmpn_add(lmpz_getptr(z), ap, an, bp, bn);
    if (carry) lmpz_at(z, an) = carry;
    z->size = lmpz_gen_size(an + carry, sign_bit);
    return 0;
}
