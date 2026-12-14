#include "lmp.h"
#include "impl.h"

void _lmpz_add_mpn_ui(lmpz_t z, size_t sign_bit, const limb_t *ap, size_t an, limb_t b, const pctx_t *pctx) {
    int ap_is_z = ap == lmpz_getptr(z);
    lmpz_reserve(z, an+1, pctx);
    limb_t *zp = lmpz_getptr(z);
    if (ap_is_z) ap = zp;
    limb_t carry = lmpn_add_1(zp, ap, an, b);
    if (carry) zp[an] = carry;
    z->size = lmpz_gen_size(an + carry, sign_bit);
}