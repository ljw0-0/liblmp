#include "lmp.h"
#include "impl.h"

void _lmpq_aors(lmpz_t rp, lmpz_t rq, const lmpz_t ap, const lmpz_t aq, const lmpz_t bp, const lmpz_t bq, size_t sign_bit, const pctx_t *pctx) {
    lmpz_t d, aqd, bqd, num;

    lmpz_init(d);
    lmpz_init(aqd);
    lmpz_init(bqd);
    lmpz_init(num);

    lmpz_gcd(d, aq, bq, pctx);
    lmpz_divexact(aqd, aq, d, pctx);
    lmpz_divexact(bqd, bq, d, pctx);
    lmpz_mul(num, ap, bqd, pctx);
    _lmpz_aorsmul(num, bp, aqd, sign_bit, pctx);
    lmpz_mul(rq, aq, bqd, pctx);
    lmpz_gcd(d, num, rq, pctx);
    lmpz_divexact(rq, rq, d, pctx);
    lmpz_divexact(rp, num, d, pctx);

    lmpz_clear(d, pctx);
    lmpz_clear(aqd, pctx);
    lmpz_clear(bqd, pctx);
    lmpz_clear(num, pctx);

}