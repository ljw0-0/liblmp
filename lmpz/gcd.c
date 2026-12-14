#include "lmp.h"
#include "impl.h"
#include <string.h>

void lmpz_gcd(lmpz_t g, const lmpz_t a, const lmpz_t b, const pctx_t *pctx) {
    if (lmpz_is_zero(b)) return lmpz_abs(g, a, pctx);
    if (lmpz_is_zero(a)) return lmpz_abs(g, b, pctx);
    if (lmpz_size(a) == 1) lmpz_set_ui(g, lmpz_gcd_ui(b, lmpz_get_ui(a)));
    else if (lmpz_size(b) == 1) lmpz_set_ui(g, lmpz_gcd_ui(a, lmpz_get_ui(b)));
    else {
        size_t an = lmpz_size(a), bn = lmpz_size(b), gn;
        limb_t *ap, *bp;
        ap = lmpn_alloc(an);
        bp = lmpn_alloc(bn);
        memcpy(ap, lmpz_getptr(a), an * sizeof(limb_t));
        memcpy(bp, lmpz_getptr(b), bn * sizeof(limb_t));
        if (an >= bn) {
            lmpz_reserve(g, an, pctx);
            gn = lmpn_gcd(lmpz_getptr(g), ap, an, bp, bn, pctx);
        } else {
            lmpz_reserve(g, bn, pctx);
            gn = lmpn_gcd(lmpz_getptr(g), bp, bn, ap, an, pctx);
        }
        g->size = gn;
        pctx->free(ap);
        pctx->free(bp);
    }
}