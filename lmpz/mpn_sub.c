#include "lmp.h"
#include "impl.h"

void lmpz_mpn_sub(lmpz_t z, const limb_t *ap, size_t an, const lmpz_t b, const pctx_t *pctx) {
    if (lmpz_sign_bit(b)) return lmpz_add_mpn(z, b, ap, an, pctx);
    if (b->size > an) return _lmpz_sub_mpn_mpn(z, LMPZ_SIGN_BIT, lmpz_limbs(b), b->size, ap, an, pctx);
    if (b->size < an) return _lmpz_sub_mpn_mpn(z, 0, ap, an, lmpz_limbs(b), b->size, pctx);
    lmpz_reserve(z, an, pctx);
    if (lmpn_sub_n(lmpz_getptr(z), ap, lmpz_get_mpn(z), an)) {
        lmpn_neg(lmpz_getptr(z), lmpz_getptr(z), an);
        z->size = lmpn_norm(lmpz_getptr(z), an) | LMPZ_SIGN_BIT;
    } else z->size = lmpn_norm(lmpz_getptr(z), an);
}