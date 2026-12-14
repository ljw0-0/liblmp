#include "lmp.h"

void lmpq_add_lmpz(lmpq_t r, const lmpq_t a, const lmpz_t b, const pctx_t *pctx) {
    lmpz_t product;
    if (lmpz_is_zero(lmpq_denref(a))) {
        pctx->throw(LMP_EDIVZERO, "rational denominator is zero");
        return;
    }
    if (r == a) return lmpz_addmul(lmpq_numref(r), lmpq_denref(a), b, pctx);
    lmpz_init(product);
    lmpz_mul(product, lmpq_denref(a), b, pctx);
    lmpz_add(lmpq_numref(r), lmpq_numref(a), product, pctx);
    lmpz_set(lmpq_denref(r), lmpq_denref(a), pctx);
    lmpz_clear(product, pctx);
}
