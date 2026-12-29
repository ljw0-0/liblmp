#include "lmp.h"
#include "impl.h"

void _lmpq_mul(lmpz_t rp, lmpz_t rq, const lmpz_t ap, const lmpz_t aq, const lmpz_t bp, const lmpz_t bq) {
    lmpz_t d, apd, aqd, bpd, bqd;
    lmpz_init(d);
    lmpz_init(apd);
    lmpz_init(aqd);
    lmpz_init(bpd);
    lmpz_init(bqd);

    lmpz_gcd(d, ap, bq);
    lmpz_divexact(apd, ap, d);
    lmpz_divexact(bqd, bq, d);
    lmpz_gcd(d, bp, aq);
    lmpz_divexact(bpd, bp, d);
    lmpz_divexact(aqd, aq, d);
    lmpz_mul(rp, apd, bpd);
    lmpz_mul(rq, aqd, bqd);

    lmpz_clear(d);
    lmpz_clear(apd);
    lmpz_clear(aqd);
    lmpz_clear(bpd);
    lmpz_clear(bqd);

}