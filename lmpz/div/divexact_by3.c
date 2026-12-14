#include "lmp.h"
#include "impl.h"

void lmpz_divexact_by3(lmpz_t q, const lmpz_t a, const pctx_t *pctx) {
    if (lmpz_size(a) <= 1) lmpz_set_signed_ui(q, lmpz_get_ui(a) * limb_inv3, lmpz_sign_bit(a));
    else {
        lmpz_reserve(q, lmpz_size(a), pctx);
        lmpn_divexact_by3(lmpz_getptr(q), lmpz_getptr(a), lmpz_size(a));
        q->size = lmpz_sign_bit(a) | (lmpz_size(a) - !lmpz_at(q, lmpz_size(a)-1));
    }
}