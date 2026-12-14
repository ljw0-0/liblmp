#include "lmp.h"
#include "impl.h"
#include <assert.h>

void lmpz_divexact(lmpz_t q, const lmpz_t a, const lmpz_t b, const pctx_t *pctx) {
    if (unlikely(lmpz_is_zero(b))) {
        pctx->throw(LMP_EDIVZERO, "division by zero");
        return;
    }
    if (lmpz_is_zero(a)) {
        lmpz_zero(q);
        return;
    }

    size_t sa = lmpz_size(a), sb = lmpz_size(b);
    assert(sa >= sb);

    if (sa == 1) {
        lmpz_set_signed_ui(q, lmpz_get_ui(a) / lmpz_get_ui(b), lmpz_sign_bit(a) ^ lmpz_sign_bit(b));
        return;
    }

    size_t qn = sa - sb + 1;
    lmpz_reserve(q, qn, pctx);
    lmpn_divexact(lmpz_getptr(q), lmpz_get_mpn(a), sa, lmpz_get_mpn(b), sb, pctx);
    q->size = lmpz_gen_size(lmpn_norm(lmpz_getptr(q), qn), lmpz_sign_bit(a) ^ lmpz_sign_bit(b));
}