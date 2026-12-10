#include "lmp.h"

int lmpq_sqr(lmpq_t r, const lmpq_t a) {
    int err;
    if ((err = lmpz_sqr(lmpq_numref(r), lmpq_numref(a)))) return err;
    return lmpz_sqr(lmpq_denref(r), lmpq_denref(a));
}