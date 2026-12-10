#include "lmp.h"
#include "impl.h"

int _lmpq_mul(lmpz_t rp, lmpz_t rq, const lmpz_t ap, const lmpz_t aq, const lmpz_t bp, const lmpz_t bq) {
    int err;
    lmpz_t d, apd, aqd, bpd, bqd;
    lmpz_init(d);
    lmpz_init(apd);
    lmpz_init(aqd);
    lmpz_init(bpd);
    lmpz_init(bqd);

    unlikely(err = lmpz_gcd(d, ap, bq)) ||
    unlikely(err = lmpz_divexact(apd, ap, d)) ||
    unlikely(err = lmpz_divexact(bqd, bq, d)) ||
    unlikely(err = lmpz_gcd(d, bp, aq)) ||
    unlikely(err = lmpz_divexact(bpd, bp, d)) ||
    unlikely(err = lmpz_divexact(aqd, aq, d)) ||
    unlikely(err = lmpz_mul(rp, apd, bpd)) ||
    unlikely(err = lmpz_mul(rq, aqd, bqd));

    lmpz_clear(d);
    lmpz_clear(apd);
    lmpz_clear(aqd);
    lmpz_clear(bpd);
    lmpz_clear(bqd);

    return err;
}