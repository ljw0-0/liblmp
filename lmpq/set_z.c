#include "lmp.h"

int lmpq_set_z(lmpq_t q, const lmpz_t a) {
    return lmpq_set_num(q, a) || (lmpz_one(lmpq_denref(q)), 0);
}