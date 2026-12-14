#include "lmp.h"

void lmpq_neg(lmpq_t q, const lmpq_t a, const pctx_t *pctx) {
    lmpz_set(lmpq_denref(q), lmpq_denref(a), pctx);
    lmpz_neg(lmpq_numref(q), lmpq_numref(a), pctx);
}