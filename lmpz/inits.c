#include "lmp.h"
#include <stdarg.h>

void lmpz_inits(lmpz_ptr z, ...) {
    va_list ap;
    va_start(ap, z);
    do {
        lmpz_init(z);
        z = va_arg(ap, lmpz_ptr);
    } while(z);
}