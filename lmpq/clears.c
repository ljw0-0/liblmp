#include "lmp.h"
#include <stdarg.h>

void lmpq_clears(const pctx_t *pctx, lmpq_t q, ...) {
    va_list ap;
    va_start(ap, q);
    do {
        lmpq_clear(q, pctx);
        q = va_arg(ap, lmpq *);
    } while(q);
}