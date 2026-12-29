#include "lmp-impl.h"
#include <stdarg.h>

void lmpq_inits(lmpq_t q, ...) {
    va_list ap;
    va_start(ap, q);
    do {
        lmpq_init(q);
        q = va_arg(ap, lmpq *);
    } while(q);
}