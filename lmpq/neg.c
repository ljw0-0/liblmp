#include "lmp.h"

int lmpq_neg(lmpq_t q, const lmpq_t a) {
    int err;
    if ((err = lmpz_set(lmpq_denref(q), lmpq_denref(a)))) return err;
    return lmpz_neg(lmpq_numref(q), lmpq_numref(a));
}