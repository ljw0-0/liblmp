#include "lmp.h"

void lmpq_sqr(lmpq_t r, const lmpq_t a, const pctx_t *pctx) {
    lmpz_sqr(lmpq_numref(r), lmpq_numref(a), pctx);
    lmpz_sqr(lmpq_denref(r), lmpq_denref(a), pctx);
}