#include "lmp.h"
#include "impl.h"

void lmpz_submul_si(lmpz_t z, const lmpz_t a, slimb_t b, const pctx_t *pctx) {
    size_t an = lmpz_size(a);
    if (!an || !b) return;
    limb_t ab = limb_abs(b);
    size_t sign_bit = lmpz_sign_bit(a) ^ (b < 0 ? 0 : LMPZ_SIGN_BIT);
    if (an == 1) {
        limb_t product[2];
        limb_mul(&product[1], &product[0], lmpz_get_ui(a), ab);
        size_t bn = 1 + !!product[1];
        size_t zn = lmpz_size(z);
        if (zn > 1) {
            size_t n = zn > bn ? zn : bn;
            if (lmpz_sign_bit(z) == sign_bit) {
                if (n >= LMPN_MAX_LEN) {
                    pctx->throw(LMP_EOVERFLOW, "integer subtraction size overflow");
                    return;
                }
                ++n;
            }
            lmpz_reserve(z, n, pctx);
        }
        return _lmpz_aors_mpn(z, z, product, bn, sign_bit, pctx);
    }
    _lmpz_aorsmul_ui(z, lmpz_limbs(a), an, ab, sign_bit, pctx);
}
