#include "lmp.h"
#include "impl.h"

int _lmpq_aors(lmpz_t rp, lmpz_t rq, const lmpz_t ap, const lmpz_t aq, const lmpz_t bp, const lmpz_t bq, size_t sign_bit) {
    /*
    int err;
    lmpz_t x, y, num, den;
    if (unlikely(lmpz_is_zero(aq)) || unlikely(lmpz_is_zero(bq))) return LMP_EDIVZERO;

    lmpz_init(x);
    lmpz_init(y);
    lmpz_init(num);
    lmpz_init(den);
    err = lmpz_mul(x, ap, bq) || lmpz_mul(y, aq, bp) || _lmpz_aors(num, x, y, sign_bit) || lmpz_mul(den, aq, bq);
    if (likely(!err)) {
        lmpz_swap(rp, num);
        lmpz_swap(rq, den);
    }
    lmpz_clear(x);
    lmpz_clear(y);
    lmpz_clear(num);
    lmpz_clear(den);
    return err;
    */
    int err;
    lmpz_t d, aqd, bqd, num;

    lmpz_init(d);
    lmpz_init(aqd);
    lmpz_init(bqd);
    lmpz_init(num);

    err = lmpz_gcd(d, aq, bq) ||
          lmpz_divexact(aqd, aq, d) || 
          lmpz_divexact(bqd, bq, d) || 
          lmpz_mul(num, ap, bqd) || 
          _lmpz_aorsmul(num, bp, aqd, sign_bit) || 
          lmpz_mul(rq, aq, bqd) || 
          lmpz_gcd(d, num, rq) ||
          lmpz_divexact(rq, rq, d) ||
          lmpz_divexact(rp, num, d);

    lmpz_clear(d);
    lmpz_clear(aqd);
    lmpz_clear(bqd);
    lmpz_clear(num);

    return err;
}