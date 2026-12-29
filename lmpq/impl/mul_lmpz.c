#include "lmp.h"
#include "impl.h"

void _lmpq_mul_lmpz(lmpz_t rp, lmpz_t rq, const lmpz_t ap, const lmpz_t aq, const lmpz_t b) {
    lmpz_t d, bd;

    lmpz_init(d);
    lmpz_init(bd);

    lmpz_gcd(d, aq, b);
    lmpz_divexact(rq, aq, d);
    lmpz_divexact(bd, b, d);
    lmpz_mul(rp, ap, bd);

    lmpz_clear(d);
    lmpz_clear(bd);

}