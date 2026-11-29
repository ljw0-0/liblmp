#include "lmp.h"
#include <stdarg.h>

void lmpz_clears(lmpz_ptr z, ...) {
    va_list ap;
    va_start(ap, z);
    do {
        lmpz_clear(z);
        z = va_arg(ap, lmpz_ptr);
    } while(z);
}