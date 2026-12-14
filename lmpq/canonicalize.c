#include "lmp.h"
#include "impl.h"

void lmpq_canonicalize(lmpq_t q, const pctx_t *pctx) {
    lmpz_t g;
    if (unlikely(!(q->den.size))) {
        pctx->throw(LMP_EDIVZERO, "rational denominator is zero");
        return;
    }
    lmpz_init(g);
    lmpz_gcd(g, lmpq_numref(q), lmpq_denref(q), pctx);
    lmpz_divexact(lmpq_numref(q), lmpq_numref(q), g, pctx);
    lmpz_divexact(lmpq_denref(q), lmpq_denref(q), g, pctx);
    lmpz_clear(g, pctx);
}