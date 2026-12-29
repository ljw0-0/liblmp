#include "lmp.h"
#include "impl.h"

void lmpz_tdiv_r(lmpz_t r, const lmpz_t a, const lmpz_t b) {
    if (unlikely(lmpz_is_zero(b))) {
        light_throw(LMP_EDIVZERO, "division by zero");
        return;
    }
    if (lmpz_is_zero(a)) lmpz_zero(r);
    else if (lmpz_size(a) < lmpz_size(b)) return lmpz_set(r, a);
    else if (lmpz_size(a) == 1) lmpz_set_signed_ui(r, lmpz_get_ui(a) % lmpz_get_ui(b), a->size ^ 1);
    else if (lmpz_size(b) == 1) lmpz_set_signed_ui(r, lmpn_div_r_1(lmpz_getptr(a), lmpz_size(a), lmpz_get_ui(b)), lmpz_sign_bit(a));
    else {
        size_t sb = lmpz_size(b);
        lmpz_reserve(r, sb);
        lmpn_div_r(lmpz_getptr(r), lmpz_getptr(a), lmpz_size(a), lmpz_getptr(b), sb);
        r->size = lmpz_gen_size(lmpn_norm(lmpz_getptr(r), sb), lmpz_sign_bit(a));
    }
}