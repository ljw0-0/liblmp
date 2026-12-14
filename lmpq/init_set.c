#include "lmp.h"

void lmpq_init_set(lmpq_t q, const lmpq_t a, const pctx_t *pctx) {
    lmpz_init_set(lmpq_numref(q), lmpq_numref(a), pctx);
    lmpz_init_set(lmpq_denref(q), lmpq_denref(a), pctx);
}