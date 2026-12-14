#include "lmp.h"
#include <stdarg.h>

void lmpz_clears(const pctx_t *pctx, lmpz_t z, ...) {
    va_list ap;
    va_start(ap, z);
    do {
        lmpz_clear(z, pctx);
        z = va_arg(ap, lmpz *);
    } while(z);
}