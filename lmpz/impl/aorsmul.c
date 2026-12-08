#include "lmp.h"

int _lmpz_aorsmul(lmpz_t z, const lmpz_t a, const lmpz_t b, size_t sign_bit) {
    int err;
    lmpz_t tmp;

    lmpz_init(tmp);
    err = lmpz_mul(tmp, a, b) || _lmpz_aors(z, z, tmp, sign_bit);
    lmpz_clear(tmp);

    return err;
}