#include "lmp.h"

int lmpq_init_set(lmpq_t q, const lmpq_t a) {
    int err;
    if ((err = lmpz_init_set(lmpq_numref(q), lmpq_numref(a)))) return err;
    return lmpz_init_set(lmpq_denref(q), lmpq_denref(a));
}