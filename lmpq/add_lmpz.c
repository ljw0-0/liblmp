#include "lmp.h"

int lmpq_add_lmpz(lmpq_t r, const lmpq_t a, const lmpz_t b) {
    return _lmpq_aors_lmpz(r, a, b, 0);
}
