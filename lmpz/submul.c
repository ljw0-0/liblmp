#include "lmp.h"

int lmpz_submul(lmpz_t z, const lmpz_t a, const lmpz_t b) {
    int err;
    lmpz_t tmp;

    lmpz_init(tmp);
    err = lmpz_mul(tmp, a, b) || lmpz_sub(z, z, tmp);
    lmpz_clear(tmp);

    return err;
}