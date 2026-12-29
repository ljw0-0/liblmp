#include "lmp-impl.h"

void lmpq_set_z(lmpq_t q, const lmpz_t a) {
    lmpq_set_num(q, a);
    lmpz_one(lmpq_denref(q));
}