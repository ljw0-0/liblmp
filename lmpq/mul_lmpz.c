#include "lmp.h"

int lmpq_mul_lmpz(lmpq_t r, const lmpq_t a, const lmpz_t b) {
    return _lmpq_mul_lmpz(lmpq_numref(r), lmpq_denref(r), lmpq_numref(a), lmpq_denref(a), b);
}