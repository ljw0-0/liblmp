#include "lmp-impl.h"

void lmpq_set_str(lmpq_t q, const char *str, int base) {
    _lmpq_set_str(lmpq_numref(q), lmpq_denref(q), str, base);
}