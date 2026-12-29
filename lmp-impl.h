#ifndef LMP_IMPL_H
#define LMP_IMPL_H
#include "lmp.h"
#include <stdint.h>

extern void *(*light_malloc)(size_t);
extern void *(*light_realloc)(void *, size_t);
extern void (*light_free)(void *);
extern void (*light_throw)(int, const char *, ...);

#if __STDC_VERSION__ < 202311L
# if SIZE_MAX == 0xFFFFFFFFFFFFFFFF
#  define SIZE_WIDTH 64
# elif SIZE_MAX == 0xFFFFFFFF
#  define SIZE_WIDTH 32
# elif SIZE_MAX == 0xFFFF
#  define SIZE_WIDTH 16
# else
#  error "Unsupported type size_t."
# endif
#else
# include <limits.h>
#endif

#define log2n(n) ((n) >= 2) + ((n) >= 4) + ((n) >= 8) + ((n) >= 16) + ((n) >= 32) + ((n) >= 64) + ((n) >= 128) + ((n) >= 256)

#define lmpn_alloc(len)       ((limb_t *)(light_malloc((len)*sizeof(limb_t))))
#define lmpn_realloc(p, len)  ((limb_t *)(light_realloc(p, (len)*sizeof(limb_t))))

#if defined(__GNUC__) || defined(__clang__)
# define likely(x)   __builtin_expect(!!(x), 1)
# define unlikely(x) __builtin_expect(!!(x), 0)
#else
# define likely(x)   (x)
# define unlikely(x) (x)
#endif

#endif /*LMP_IMPL_H*/
