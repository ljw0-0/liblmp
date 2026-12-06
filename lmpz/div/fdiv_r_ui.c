#include "lmp.h"
#include "impl.h"

limb_t lmpz_fdiv_r_ui(const lmpz_t a, limb_t b) {
    if (unlikely(b==0)) return (limb_t)(-1);
    limb_t r = lmpz_size(a) <= 1 ? lmpz_get_ui(a) % b : lmpn_div_r_1(lmpz_getptr(a), lmpz_size(a), b);
    return (r && lmpz_is_negative(a)) ? b-r : r;
}