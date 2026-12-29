#include "lmp-impl.h"
#include <stdarg.h>

void lmpq_clears(lmpq_t q, ...) {
    va_list ap;
    va_start(ap, q);
    do {
        lmpq_clear(q);
        q = va_arg(ap, lmpq *);
    } while(q);
}