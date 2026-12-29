#include "lmp-impl.h"
#include <stdarg.h>

void lmpz_inits(lmpz_t z, ...) {
    va_list ap;
    va_start(ap, z);
    do {
        lmpz_init(z);
        z = va_arg(ap, lmpz *);
    } while(z);
}