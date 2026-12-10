#include "lmp.h"
#include "impl.h"

int _lmpq_mul_lmpz(lmpz_t rp, lmpz_t rq, const lmpz_t ap, const lmpz_t aq, const lmpz_t b) {
    int err;
    lmpz_t d, bd;

    lmpz_init(d);
    lmpz_init(bd);

    unlikely(err = lmpz_gcd(d, aq, b)) ||
    unlikely(err = lmpz_divexact(rq, aq, d)) ||
    unlikely(err = lmpz_divexact(bd, b, d)) ||
    unlikely(err = lmpz_mul(rp, ap, bd));

    lmpz_clear(d);
    lmpz_clear(bd);

    return err;
}