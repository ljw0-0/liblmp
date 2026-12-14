#include "lmp.h"
#include "impl.h"

void _lmpq_mul_lmpz(lmpz_t rp, lmpz_t rq, const lmpz_t ap, const lmpz_t aq, const lmpz_t b, const pctx_t *pctx) {
    lmpz_t d, bd;

    lmpz_init(d);
    lmpz_init(bd);

    lmpz_gcd(d, aq, b, pctx);
    lmpz_divexact(rq, aq, d, pctx);
    lmpz_divexact(bd, b, d, pctx);
    lmpz_mul(rp, ap, bd, pctx);

    lmpz_clear(d, pctx);
    lmpz_clear(bd, pctx);

}