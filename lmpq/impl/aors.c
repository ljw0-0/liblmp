#include "lmp.h"
#include "impl.h"

int _lmpq_aors(lmpz_t rp, lmpz_t rq, const lmpz_t ap, const lmpz_t aq, const lmpz_t bp, const lmpz_t bq, size_t sign_bit) {
    int err;
    lmpz_t d, aqd, bqd, num;

    lmpz_init(d);
    lmpz_init(aqd);
    lmpz_init(bqd);
    lmpz_init(num);

    unlikely(err = lmpz_gcd(d, aq, bq)) ||
    unlikely(err = lmpz_divexact(aqd, aq, d)) ||
    unlikely(err = lmpz_divexact(bqd, bq, d)) ||
    unlikely(err = lmpz_mul(num, ap, bqd)) ||
    unlikely(err = _lmpz_aorsmul(num, bp, aqd, sign_bit)) ||
    unlikely(err = lmpz_mul(rq, aq, bqd)) ||
    unlikely(err = lmpz_gcd(d, num, rq)) ||
    unlikely(err = lmpz_divexact(rq, rq, d)) ||
    unlikely(err = lmpz_divexact(rp, num, d));

    lmpz_clear(d);
    lmpz_clear(aqd);
    lmpz_clear(bqd);
    lmpz_clear(num);

    return err;
}