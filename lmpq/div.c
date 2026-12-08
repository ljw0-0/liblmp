#include "lmp.h"

int lmpq_div(lmpq_t r, const lmpq_t a, const lmpq_t b) {
    return _lmpq_div(lmpq_numref(r), lmpq_denref(r), lmpq_numref(a), lmpq_denref(a), lmpq_numref(b), lmpq_denref(b));
}