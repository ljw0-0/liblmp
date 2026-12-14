#include "lmp.h"
#include "impl.h"

void _lmpq_mul(lmpz_t rp, lmpz_t rq, const lmpz_t ap, const lmpz_t aq, const lmpz_t bp, const lmpz_t bq, const pctx_t *pctx) {
    lmpz_t d, apd, aqd, bpd, bqd;
    lmpz_init(d);
    lmpz_init(apd);
    lmpz_init(aqd);
    lmpz_init(bpd);
    lmpz_init(bqd);

    lmpz_gcd(d, ap, bq, pctx);
    lmpz_divexact(apd, ap, d, pctx);
    lmpz_divexact(bqd, bq, d, pctx);
    lmpz_gcd(d, bp, aq, pctx);
    lmpz_divexact(bpd, bp, d, pctx);
    lmpz_divexact(aqd, aq, d, pctx);
    lmpz_mul(rp, apd, bpd, pctx);
    lmpz_mul(rq, aqd, bqd, pctx);

    lmpz_clear(d, pctx);
    lmpz_clear(apd, pctx);
    lmpz_clear(aqd, pctx);
    lmpz_clear(bpd, pctx);
    lmpz_clear(bqd, pctx);

}