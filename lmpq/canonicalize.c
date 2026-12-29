#include "lmp.h"
#include "impl.h"

void lmpq_canonicalize(lmpq_t q) {
    lmpz_t g;
    if (unlikely(!(q->den.size))) {
        light_throw(LMP_EDIVZERO, "rational denominator is zero");
        return;
    }
    lmpz_init(g);
    lmpz_gcd(g, lmpq_numref(q), lmpq_denref(q));
    lmpz_divexact(lmpq_numref(q), lmpq_numref(q), g);
    lmpz_divexact(lmpq_denref(q), lmpq_denref(q), g);
    lmpz_clear(g);
}