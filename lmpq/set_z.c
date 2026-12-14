#include "lmp.h"

void lmpq_set_z(lmpq_t q, const lmpz_t a, const pctx_t *pctx) {
    lmpq_set_num(q, a, pctx);
    lmpz_one(lmpq_denref(q));
}