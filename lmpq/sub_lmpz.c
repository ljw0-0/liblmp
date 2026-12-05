#include "lmp.h"

int lmpq_sub_lmpz(lmpq_t r, const lmpq_t a, const lmpz_t b) {
    return _lmpq_aors_lmpz(r, a, b, LMPZ_SIGN_BIT);
}
