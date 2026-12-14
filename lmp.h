#ifndef LMP_H
#define LMP_H
#include <stddef.h>
#include <stdint.h>
#include <limits.h>
#include <stdlib.h>
#if defined(__STDC_VERSION__) && __STDC_VERSION__ >= 202311L
# include <stdbit.h>
#endif

#include "pctx.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ------ ERRNO ------ */

#define LMP_ENOMEM     -1
#define LMP_EOVERFLOW  -2
#define LMP_EDIVZERO   -3
#define LMP_EBASE      -4
#define LMP_EPARSE     -5

/* ------ LIMB ------ */

#if (UINTPTR_MAX >> 1) != INTPTR_MAX
# error "Unsupported limb."
#endif

typedef uintptr_t limb_t;
typedef intptr_t slimb_t;
#define LIMB_MAX   UINTPTR_MAX

#ifdef UINTPTR_WIDTH
# define LIMB_WIDTH UINTPTR_WIDTH
#elif LIMB_MAX == 0xFFFFFFFFFFFFFFFF
# define LIMB_WIDTH 64
#elif LIMB_MAX == 0xFFFFFFFF
# define LIMB_WIDTH 32
#elif LIMB_MAX == 0xFFFF
# define LIMB_WIDTH 16
#else
# error "Unsupported limb."
#endif

// constants

#if LIMB_WIDTH == 16
#  define limb_inv3 ((limb_t)0xAAABu)
#elif LIMB_WIDTH == 32
#  define limb_inv3 ((limb_t)0xAAAAAAABu)
#elif LIMB_WIDTH == 64
#  define limb_inv3 ((limb_t)0xAAAAAAAAAAAAAAABull)
#else
#  error "unsupported LIMB_BITS"
#endif

// clz and ctz

#if defined(__STDC_VERSION__) && __STDC_VERSION__ >= 202311L
# define limb_clz stdc_leading_zeros
# define limb_ctz stdc_trailing_zeros
#elif defined(__GNUC__)
# if LIMB_MAX == ULLONG_MAX
#  define limb_clz __builtin_clzll
#  define limb_ctz __builtin_ctzll
# elif LIMB_MAX == ULONG_MAX
#  define limb_clz __builtin_clzl
#  define limb_ctz __builtin_ctzl
# else
#  define limb_clz __builtin_clz
#  define limb_ctz __builtin_ctz
# endif
#else
int limb_clz(limb_t x);
int limb_ctz(limb_t x);
#endif

limb_t limb_abs(slimb_t a);
int limb_cmp(limb_t a, limb_t b);
int limb_sgn(limb_t a);

// operation

void limb_mul(limb_t *restrict hi, limb_t *restrict lo, limb_t a, limb_t b);

limb_t limb_mul_hi(limb_t a, limb_t b);

limb_t limb_divmod(limb_t *q, limb_t hi, limb_t lo, limb_t d);
limb_t limb_div(limb_t hi, limb_t lo, limb_t d);
limb_t limb_mod(limb_t hi, limb_t lo, limb_t d);

// mod

limb_t limb_inv(limb_t a);

limb_t limb_mulm(limb_t a, limb_t b, limb_t m);
limb_t limb_powm(limb_t a, limb_t e, limb_t m);
limb_t limb_invm(limb_t a, limb_t m);
limb_t limb_invm_p(limb_t a, limb_t p);

limb_t limb_mul_mod(limb_t *restrict hi, limb_t *restrict lo, limb_t a, limb_t b, limb_t m);

// gcd

limb_t limb_gcd(limb_t a, limb_t b);
limb_t limb_exgcd(limb_t a, limb_t b, slimb_t *x, slimb_t *y);

/* ------ LMPN ------ */

#define LMPN_NTT_START 10

typedef struct {limb_t p, *wk, *wki;} lmpn_ntt_prime_t;

extern const lmpn_ntt_prime_t lmpn_ntt_primes[][3];
extern const size_t lmpn_ntt_prime_count;

// memory

#define LMPN_MAX_LEN (SIZE_MAX / sizeof(limb_t))

// normalize

size_t lmpn_norm(const limb_t *a, size_t n);

// bit

size_t lmpn_clz(const limb_t *a, size_t n);
size_t lmpn_ctz(const limb_t *a, size_t n);

limb_t lmpn_lshift(limb_t *b, const limb_t *a, size_t n, int cnt);
limb_t lmpn_rshift(limb_t *b, const limb_t *a, size_t n, int cnt);

// compare

int lmpn_cmp(const limb_t *a, const limb_t *b, size_t n);
int lmpn_is_zero(const limb_t *a, size_t n);

// operation

void lmpn_neg(limb_t *b, const limb_t *a, size_t n);

int lmpn_add_1(limb_t *c, const limb_t *a, size_t n, limb_t b);
int lmpn_add_n(limb_t *c, const limb_t *a, const limb_t *b, size_t n);
int lmpn_add(limb_t *c, const limb_t *a, size_t n, const limb_t *b, size_t m);

int lmpn_sub_1(limb_t *c, const limb_t *a, size_t n, limb_t b);
int lmpn_sub_n(limb_t *c, const limb_t *a, const limb_t *b, size_t n);
int lmpn_sub(limb_t *c, const limb_t *a, size_t n, const limb_t *b, size_t m);

limb_t lmpn_addlsh1_n(limb_t *c, const limb_t *a, const limb_t *b, size_t n);
limb_t lmpn_addlsh2_n(limb_t *c, const limb_t *a, const limb_t *b, size_t n);
limb_t lmpn_addlsh_n(limb_t *c, const limb_t *a, const limb_t *b, size_t n, int cnt);

limb_t lmpn_addlsh1(limb_t *c, const limb_t *a, size_t n, const limb_t *b, size_t m);
limb_t lmpn_addlsh2(limb_t *c, const limb_t *a, size_t n, const limb_t *b, size_t m);
limb_t lmpn_addlsh(limb_t *c, const limb_t *a, size_t n, const limb_t *b, size_t m, int cnt);

limb_t lmpn_sublsh1_n(limb_t *c, const limb_t *a, const limb_t *b, size_t n);
limb_t lmpn_sublsh2_n(limb_t *c, const limb_t *a, const limb_t *b, size_t n);
limb_t lmpn_sublsh_n(limb_t *c, const limb_t *a, const limb_t *b, size_t n, int cnt);

int lmpn_subrsh1_n(limb_t *c, const limb_t *a, const limb_t *b, size_t n);
int lmpn_subrsh2_n(limb_t *c, const limb_t *a, const limb_t *b, size_t n);
int lmpn_subrsh_n(limb_t *c, const limb_t *a, const limb_t *b, size_t n, int cnt);


limb_t lmpn_mul_1(limb_t *c, const limb_t *a, size_t n, limb_t b);
limb_t lmpn_addmul_1(limb_t *c, const limb_t *a, size_t n, limb_t b);
limb_t lmpn_submul_1(limb_t *c, const limb_t *a, size_t n, limb_t b);

/* Workspace sizes cover scratch only; _ws variants require disjoint outputs, inputs, and ws. */
size_t lmpn_mul_n_ws_size(size_t n);
size_t lmpn_mul_ws_size(size_t n, size_t m);
size_t lmpn_sqr_ws_size(size_t n);

void lmpn_mul_n_ws(limb_t *c, const limb_t *a, const limb_t *b, size_t n, limb_t *ws);
void lmpn_mul_ws(limb_t *c, const limb_t *a, size_t n, const limb_t *b, size_t m, limb_t *ws);
void lmpn_sqr_ws(limb_t *b, const limb_t *a, size_t n, limb_t *ws);

void lmpn_mul_n(limb_t *c, const limb_t *a, const limb_t *b, size_t n, const pctx_t *pctx);
void lmpn_mul(limb_t *c, const limb_t *a, size_t n, const limb_t *b, size_t m, const pctx_t *pctx);
void lmpn_sqr(limb_t *c, const limb_t *a, size_t n, const pctx_t *pctx);

// NTT
void lmpn_ntt_dit(limb_t *restrict a, size_t n, limb_t p, const limb_t *restrict wki);
void lmpn_ntt_dif(limb_t *restrict a, size_t n, limb_t p, const limb_t *restrict wk);

// division

limb_t lmpn_div_r_1(const limb_t *a, size_t n, limb_t b);
limb_t lmpn_div_qr_1(limb_t *q, const limb_t *a, size_t n, limb_t b);

#define lmpn_tdiv_r_1 lmpn_div_r_1
#define lmpn_tdiv_qr_1 lmpn_div_qr_1

/* _ws division variants require disjoint outputs, inputs, and ws. */
void _lmpn_div_r_ws(limb_t *a, size_t n, const limb_t *b, size_t m, limb_t *ws);
void _lmpn_div_qr_ws(limb_t *q, limb_t *a, size_t n, const limb_t *b, size_t m, limb_t *ws);

void lmpn_div_q_ws(limb_t *q, const limb_t *a, size_t n, const limb_t *b, size_t m, limb_t *ws);
void lmpn_div_r_ws(limb_t *r, const limb_t *a, size_t n, const limb_t *b, size_t m, limb_t *ws);
void lmpn_div_qr_ws(limb_t *q, limb_t *r, const limb_t *a, size_t n, const limb_t *b, size_t m, limb_t *ws);

void lmpn_cdiv_q_ws(limb_t *q, const limb_t *a, size_t n, const limb_t *b, size_t m, limb_t *ws);
void lmpn_cdiv_r_ws(limb_t *r, const limb_t *a, size_t n, const limb_t *b, size_t m, limb_t *ws);
void lmpn_cdiv_qr_ws(limb_t *q, limb_t *r, const limb_t *a, size_t n, const limb_t *b, size_t m, limb_t *ws);

size_t _lmpn_div_r_ws_size(size_t n, size_t m);
size_t _lmpn_div_qr_ws_size(size_t n, size_t m);

size_t lmpn_div_q_ws_size(size_t n, size_t m);
size_t lmpn_div_r_ws_size(size_t n, size_t m);
size_t lmpn_div_qr_ws_size(size_t n, size_t m);

size_t lmpn_cdiv_q_ws_size(size_t n, size_t m);
size_t lmpn_cdiv_r_ws_size(size_t n, size_t m);
size_t lmpn_cdiv_qr_ws_size(size_t n, size_t m);

void _lmpn_div_r(limb_t *a, size_t n, const limb_t *b, size_t m, const pctx_t *pctx);
void _lmpn_div_qr(limb_t *q, limb_t *a, size_t n, const limb_t *b, size_t m, const pctx_t *pctx);

void lmpn_div_q(limb_t *q, const limb_t *a, size_t n, const limb_t *b, size_t m, const pctx_t *pctx);
void lmpn_div_r(limb_t *r, const limb_t *a, size_t n, const limb_t *b, size_t m, const pctx_t *pctx);
void lmpn_div_qr(limb_t *q, limb_t *r, const limb_t *a, size_t n, const limb_t *b, size_t m, const pctx_t *pctx);

void lmpn_cdiv_q(limb_t *q, const limb_t *a, size_t n, const limb_t *b, size_t m, const pctx_t *pctx);
void lmpn_cdiv_r(limb_t *r, const limb_t *a, size_t n, const limb_t *b, size_t m, const pctx_t *pctx);
void lmpn_cdiv_qr(limb_t *q, limb_t *r, const limb_t *a, size_t n, const limb_t *b, size_t m, const pctx_t *pctx);

#define lmpn_tdiv_q lmpn_div_q
#define lmpn_tdiv_r lmpn_div_r
#define lmpn_tdiv_qr lmpn_div_qr

void _lmpn_bdiv_q(limb_t *q, limb_t *a, size_t n, const limb_t *b, size_t m, const pctx_t *pctx);
/* _ws variant requires outputs, inputs, and ws to be disjoint. */
size_t _lmpn_bdiv_q_ws_size(size_t n, size_t m);
void _lmpn_bdiv_q_ws(limb_t *q, limb_t *a, size_t n, const limb_t *b, size_t m, limb_t *ws);

void lmpn_bdiv_q(limb_t *q, const limb_t *a, size_t n, const limb_t *b, size_t m, const pctx_t *pctx);

void lmpn_divexact_1(limb_t *q, const limb_t *a, size_t n, limb_t b);
void lmpn_divexact_by3(limb_t *q, const limb_t *a, size_t n);
void lmpn_divexact(limb_t *q, const limb_t *a, size_t n, const limb_t *b, size_t m, const pctx_t *pctx);

//#define lmpn_divexact_by3(q, a, n) lmpn_divexact_1(q, a, n, 3)

// numtheory

size_t lmpn_gcd_ws(limb_t *g, limb_t *a, size_t n, limb_t *b, size_t m, limb_t *ws);
size_t lmpn_gcd_ws_size(size_t n, size_t m);
size_t lmpn_gcd(limb_t *g, limb_t *a, size_t n, limb_t *b, size_t m, const pctx_t *pctx);
limb_t lmpn_gcd_1(const limb_t *a, size_t n, limb_t b);

// str

size_t lmpn_sizeinbase(const limb_t *a, size_t n, int base);
size_t lmpn_limbs_for_digits(size_t len, int base);

size_t lmpn_get_str_ws_size(size_t n, int base);
size_t lmpn_set_str_ws_size(size_t str_len, int base);
size_t lmpn_get_str_ws(unsigned char *str, const limb_t *a, size_t n, int base, limb_t *ws);
size_t lmpn_set_str_ws(limb_t *a, const unsigned char *str, size_t str_len, int base, limb_t *ws);

size_t lmpn_get_str(unsigned char *str, const limb_t *a, size_t n, int base, const pctx_t *pctx);
size_t lmpn_set_str(limb_t *a, const unsigned char *str, size_t str_len, int base, const pctx_t *pctx);

/* ------ LMPZ ------ */

// constant

#define LMPZ_SIGN_BIT  (~((size_t)(-1) >> 1))

// helper

size_t lmpz_neg_size(size_t size);
size_t lmpz_gen_size(size_t size, size_t sign_bit);

// type

typedef struct {
    size_t size;
    size_t alloc;
    uintptr_t limb;
} lmpz;

typedef lmpz lmpz_t[1];
typedef lmpz *lmpz_ptr;
typedef const lmpz *lmpz_srcptr;

#define lmpz_cap(z)    ((z)->alloc)
#define lmpz_limb(z)   ((z)->limb)
#define lmpz_getptr(z) ((void*)((z)->limb))
#define lmpz_limbs(z)  ((limb_t*)(void*)((z)->limb))
#define lmpz_at(z, i)  (lmpz_limbs(z)[i])

#define lmpz_size(z)     ((z)->size & ((size_t)(-1) >> 1))
#define lmpz_sign_bit(z) ((z)->size & LMPZ_SIGN_BIT)

// memory

void lmpz_init(lmpz_t z);
void lmpz_clear(lmpz_t z, const pctx_t *pctx);

void lmpz_inits(lmpz_t z, ...);
void lmpz_clears(const pctx_t *pctx, lmpz_t z, ...);

void lmpz_reserve(lmpz_t z, size_t n, const pctx_t *pctx);
void lmpz_init_reserve(lmpz_t z, size_t n, const pctx_t *pctx);

void lmpz_shrink(lmpz_t z, const pctx_t *pctx);

// query

int lmpz_sign(lmpz_t z);

int lmpz_sizeinbase(const lmpz_t z, int base);

// assignment

void _lmpz_init_set(lmpz_t z, size_t sz, size_t alloc, uintptr_t limb);

void lmpz_swap(lmpz_t a, lmpz_t b);

void lmpz_set(lmpz_t z, const lmpz_t a, const pctx_t *pctx);
void lmpz_init_set(lmpz_t z, const lmpz_t a, const pctx_t *pctx);

void lmpz_neg(lmpz_t z, const lmpz_t a, const pctx_t *pctx);
void lmpz_init_neg(lmpz_t z, const lmpz_t a, const pctx_t *pctx);

void lmpz_set_mpn(lmpz_t z, const limb_t *ap, size_t an, const pctx_t *pctx);
void lmpz_init_set_mpn(lmpz_t z, const limb_t *ap, size_t an, const pctx_t *pctx);

void lmpz_neg_mpn(lmpz_t z, const limb_t *ap, size_t an, const pctx_t *pctx);
void lmpz_init_neg_mpn(lmpz_t z, const limb_t *ap, size_t an, const pctx_t *pctx);

void lmpz_signed_mpn(lmpz_t z, const limb_t *ap, size_t an, size_t sign_bit, const pctx_t *pctx);
void lmpz_init_signed_mpn(lmpz_t z, const limb_t *ap, size_t an, size_t sign_bit, const pctx_t *pctx);

void lmpz_set_ui(lmpz_t z, limb_t a);
void lmpz_init_set_ui(lmpz_t z, limb_t a);

void lmpz_neg_ui(lmpz_t z, limb_t a);
void lmpz_init_neg_ui(lmpz_t z, limb_t a);

void lmpz_set_signed_ui(lmpz_t z, limb_t a, size_t sign_bit);
void lmpz_init_set_signed_ui(lmpz_t z, limb_t a, size_t sign_bit);

void lmpz_set_si(lmpz_t z, slimb_t a);
void lmpz_init_set_si(lmpz_t z, slimb_t a);

void lmpz_set_uiui(lmpz_t z, limb_t hi, limb_t lo, const pctx_t *pctx);
void lmpz_init_set_uiui(lmpz_t z, limb_t hi, limb_t lo, const pctx_t *pctx);

void lmpz_neg_uiui(lmpz_t z, limb_t hi, limb_t lo, const pctx_t *pctx);
void lmpz_init_neg_uiui(lmpz_t z, limb_t hi, limb_t lo, const pctx_t *pctx);

void lmpz_set_signed_uiui(lmpz_t z, limb_t hi, limb_t lo, size_t sign_bit, const pctx_t *pctx);
void lmpz_init_set_signed_uiui(lmpz_t z, limb_t hi, limb_t lo, size_t sign_bit, const pctx_t *pctx);

void lmpz_abs(lmpz_t z, const lmpz_t a, const pctx_t *pctx);
#define lmpz_abs_si(z, a, pctx) lmpz_set_ui((lmpz_t)(z), limb_abs((slimb_t)(a)), pctx)

void lmpz_zero(lmpz_t z);
void lmpz_one(lmpz_t z);
void lmpz_negative_one(lmpz_t z);

void lmpz_set_str(lmpz_t z, const char *str, int base, const pctx_t *pctx);

// get

limb_t lmpz_get_ui(const lmpz_t z);
slimb_t lmpz_get_si(const lmpz_t z);

const limb_t *lmpz_get_mpn(const lmpz_t z);

char *lmpz_get_str(char *str, int base, const lmpz_t z, const pctx_t *pctx);

// compare

int lmpz_cmp(const lmpz_t a, const lmpz_t b);
int lmpz_cmp_ui(const lmpz_t a, limb_t b);
int lmpz_cmp_si(const lmpz_t a, slimb_t b);

int lmpz_equal(const lmpz_t a, const lmpz_t b);
int lmpz_equal_ui(const lmpz_t a, limb_t b);
int lmpz_equal_si(const lmpz_t a, slimb_t b);

#define lmpz_is_zero(z)        (!((z)->size))
#define lmpz_is_negative(z)    (((z)->size) > (SIZE_MAX >> 1))
#define lmpz_is_positive(z)    ((z)->size-1 < (SIZE_MAX >> 1))
#define lmpz_is_nonnegative(z) (((z)->size) <= (SIZE_MAX >> 1))
#define lmpz_is_nonpositive(z) ((z)->size-1 >= (SIZE_MAX >> 1))

int lmpz_is_one(const lmpz_t z);
int lmpz_is_pm1(const lmpz_t z);

// operation

void _lmpz_add_mpn_ui(lmpz_t z, size_t sign_bit, const limb_t *ap, size_t an, limb_t b, const pctx_t *pctx);
void _lmpz_add_mpn_mpn(lmpz_t z, size_t sign_bit, const limb_t *ap, size_t an, const limb_t *bp, size_t bn, const pctx_t *pctx);

void _lmpz_sub_mpn_ui(lmpz_t z, size_t sign_bit, const limb_t *ap, size_t an, limb_t b, const pctx_t *pctx);
void _lmpz_sub_mpn_mpn(lmpz_t z, size_t sign_bit, const limb_t *ap, size_t an, const limb_t *bp, size_t bn, const pctx_t *pctx);

void _lmpz_aors_ui(lmpz_t z, const lmpz_t a, limb_t b, size_t sign_bit, const pctx_t *pctx);
void _lmpz_aors_mpn(lmpz_t z, const lmpz_t a, const limb_t *bp, size_t bn, size_t sign_bit, const pctx_t *pctx);
void _lmpz_aors(lmpz_t z, const lmpz_t a, const lmpz_t b, size_t sign_bit, const pctx_t *pctx);

#define lmpz_add(z, a, b, pctx)            _lmpz_aors(z, a, b, 0, pctx)
#define lmpz_add_ui(z, a, b, pctx)         _lmpz_aors_ui(z, a, b, 0, pctx)
#define lmpz_add_mpn(z, a, bp, bn, pctx)   _lmpz_aors_mpn(z, a, bp, bn, 0, pctx)

#define lmpz_sub(z, a, b, pctx)            _lmpz_aors(z, a, b, LMPZ_SIGN_BIT, pctx)
#define lmpz_sub_ui(z, a, b, pctx)         _lmpz_aors_ui(z, a, b, LMPZ_SIGN_BIT, pctx)
#define lmpz_sub_mpn(z, a, bp, bn, pctx)   _lmpz_aors_mpn(z, a, bp, bn, LMPZ_SIGN_BIT, pctx)

void lmpz_add_si(lmpz_t z, const lmpz_t a, slimb_t b, const pctx_t *pctx);
void lmpz_sub_si(lmpz_t z, const lmpz_t a, slimb_t b, const pctx_t *pctx);

void lmpz_ui_sub(lmpz_t z, limb_t a, const lmpz_t b, const pctx_t *pctx);
void lmpz_mpn_sub(lmpz_t z, const limb_t *ap, size_t an, const lmpz_t b, const pctx_t *pctx);

void _lmpz_aorsmul_ui(lmpz_t z, const limb_t *ap, size_t an, limb_t b, size_t sign_bit, const pctx_t *pctx);

void lmpz_addmul_ui(lmpz_t z, const lmpz_t a, limb_t b, const pctx_t *pctx);
void lmpz_submul_ui(lmpz_t z, const lmpz_t a, limb_t b, const pctx_t *pctx);
void lmpz_addmul_si(lmpz_t z, const lmpz_t a, slimb_t b, const pctx_t *pctx);
void lmpz_submul_si(lmpz_t z, const lmpz_t a, slimb_t b, const pctx_t *pctx);

void _lmpz_aorsmul(lmpz_t z, const lmpz_t a, const lmpz_t b, size_t sign_bit, const pctx_t *pctx);

#define lmpz_addmul(z, a, b, pctx)   _lmpz_aorsmul(z, a, b, 0, pctx)
#define lmpz_submul(z, a, b, pctx)   _lmpz_aorsmul(z, a, b, LMPZ_SIGN_BIT, pctx)

void _lmpz_mul_mpn_ui(lmpz_t z, size_t sign_bit, limb_t *ap, size_t an, limb_t b, const pctx_t *pctx);
void _lmpz_mul_mpn_mpn(lmpz_t z, size_t sign_bit, limb_t *ap, size_t an, limb_t *bp, size_t bn, const pctx_t *pctx);

void _lmpz_mul_ui(lmpz_t z, const lmpz_t a, limb_t b, size_t sign_bit, const pctx_t *pctx);
void _lmpz_mul_mpn(lmpz_t z, const lmpz_t a, limb_t *bp, size_t bn, size_t sign_bit, const pctx_t *pctx);

#define lmpz_mul_ui(z, a, b, pctx)        _lmpz_mul_ui(z, a, b, 0, pctx)
#define lmpz_mul_mpn(z, a, bp, bn, pctx)  _lmpz_mul_mpn(z, a, bp, bn, 0, pctx)

void lmpz_mul(lmpz_t z, const lmpz_t a, const lmpz_t b, const pctx_t *pctx);
void lmpz_mul_si(lmpz_t z, const lmpz_t a, slimb_t b, const pctx_t *pctx);

void lmpz_sqr(lmpz_t z, const lmpz_t a, const pctx_t *pctx);

limb_t lmpz_tdiv_r_ui(const lmpz_t a, limb_t b);
limb_t lmpz_fdiv_r_ui(const lmpz_t a, limb_t b);
limb_t lmpz_cdiv_r_ui(const lmpz_t a, limb_t b);

limb_t lmpz_tdiv_qr_ui(lmpz_t q, const lmpz_t a, limb_t b, const pctx_t *pctx);
limb_t lmpz_fdiv_qr_ui(lmpz_t q, const lmpz_t a, limb_t b, const pctx_t *pctx);
limb_t lmpz_cdiv_qr_ui(lmpz_t q, const lmpz_t a, limb_t b, const pctx_t *pctx);

void lmpz_tdiv_q_ui(lmpz_t q, const lmpz_t a, limb_t b, const pctx_t *pctx);
void lmpz_fdiv_q_ui(lmpz_t q, const lmpz_t a, limb_t b, const pctx_t *pctx);
void lmpz_cdiv_q_ui(lmpz_t q, const lmpz_t a, limb_t b, const pctx_t *pctx);

void lmpz_tdiv_qr(lmpz_t q, lmpz_t r, const lmpz_t a, const lmpz_t b, const pctx_t *pctx);
void lmpz_fdiv_qr(lmpz_t q, lmpz_t r, const lmpz_t a, const lmpz_t b, const pctx_t *pctx);
void lmpz_cdiv_qr(lmpz_t q, lmpz_t r, const lmpz_t a, const lmpz_t b, const pctx_t *pctx);

void lmpz_tdiv_q(lmpz_t q, const lmpz_t a, const lmpz_t b, const pctx_t *pctx);
void lmpz_fdiv_q(lmpz_t q, const lmpz_t a, const lmpz_t b, const pctx_t *pctx);
void lmpz_cdiv_q(lmpz_t q, const lmpz_t a, const lmpz_t b, const pctx_t *pctx);

void lmpz_tdiv_r(lmpz_t r, const lmpz_t a, const lmpz_t b, const pctx_t *pctx);
void lmpz_fdiv_r(lmpz_t r, const lmpz_t a, const lmpz_t b, const pctx_t *pctx);
void lmpz_cdiv_r(lmpz_t r, const lmpz_t a, const lmpz_t b, const pctx_t *pctx);

void lmpz_divexact(lmpz_t q, const lmpz_t a, const lmpz_t b, const pctx_t *pctx);
void lmpz_divexact_ui(lmpz_t q, const lmpz_t a, limb_t b, const pctx_t *pctx);
void lmpz_divexact_by3(lmpz_t q, const lmpz_t a, const pctx_t *pctx);

void lmpz_gcd(lmpz_t g, const lmpz_t a, const lmpz_t b, const pctx_t *pctx);
limb_t lmpz_gcd_ui(const lmpz_t a, limb_t b);

/* ------ LMPQ ------ */

// type

typedef struct {lmpz num, den;} lmpq;
typedef lmpq lmpq_t[1];

#define lmpq_numref(q) (&(q)->num)
#define lmpq_denref(q) (&(q)->den)

// memory

void lmpq_init(lmpq_t q);
void lmpq_clear(lmpq_t q, const pctx_t *pctx);

void lmpq_inits(lmpq_t q, ...);
void lmpq_clears(const pctx_t *pctx, lmpq_t q, ...);

void lmpq_swap(lmpq_t x, lmpq_t y);

// set

void lmpq_init_set(lmpq_t q, const lmpq_t a, const pctx_t *pctx);
void lmpq_init_set_si(lmpq_t q, slimb_t num, limb_t den);
void lmpq_init_set_ui(lmpq_t q, limb_t num, limb_t den);

void lmpq_set(lmpq_t q, const lmpq_t a, const pctx_t *pctx);
void lmpq_set_z(lmpq_t q, const lmpz_t a, const pctx_t *pctx);
void lmpq_set_si(lmpq_t q, slimb_t num, limb_t den);
void lmpq_set_ui(lmpq_t q, limb_t num, limb_t den);

#define lmpq_set_num(q, num, pctx) lmpz_set(lmpq_numref(q), num, pctx)
#define lmpq_set_den(q, den, pctx) lmpz_set(lmpq_denref(q), den, pctx)

void _lmpq_set_str(lmpz_t p, lmpz_t q, const char *str, int base, const pctx_t *pctx);
void lmpq_set_str(lmpq_t q, const char *str, int base, const pctx_t *pctx);

void lmpq_canonicalize(lmpq_t q, const pctx_t *pctx);

// get

#define lmpq_get_num(q) ((const lmpz*)lmpq_numref(q))
#define lmpq_get_den(q) ((const lmpz*)lmpq_denref(q))

char *_lmpq_get_str(char *str, int base, const lmpz_t p, const lmpz_t q, const pctx_t *pctx);
char *lmpq_get_str(char *str, int base, const lmpq_t q, const pctx_t *pctx);

// cmp

int _lmpq_cmp(const lmpz_t ap, const lmpz_t aq, const lmpz_t bp, const lmpz_t bq);
int _lmpq_cmp_z(const lmpz_t ap, const lmpz_t aq, const lmpz_t b);
int _lmpq_cmp_ui(const lmpz_t ap, const lmpz_t aq, limb_t b);
int _lmpq_cmp_si(const lmpz_t ap, const lmpz_t aq, slimb_t b);

int lmpq_cmp(const lmpq_t a, const lmpq_t b);
int lmpq_cmp_z(const lmpq_t a, const lmpz_t b);
int lmpq_cmp_si(const lmpq_t a, slimb_t b);
int lmpq_cmp_ui(const lmpq_t a, limb_t b);

int lmpq_is_zero(const lmpq_t q);
int lmpq_is_one(const lmpq_t q);
int lmpq_is_pm1(const lmpq_t q);

// aors

void lmpq_neg(lmpq_t q, const lmpq_t a, const pctx_t *pctx);

void _lmpq_aors(lmpz_t rp, lmpz_t rq, const lmpz_t ap, const lmpz_t aq, const lmpz_t bp, const lmpz_t bq, size_t sign_bit, const pctx_t *pctx);
#define _lmpq_add(rp, rq, ap, aq, bp, bq, pctx)  _lmpq_aors(rp, rq, ap, aq, bp, bq, 0, pctx)
#define _lmpq_sub(rp, rq, ap, aq, bp, bq, pctx)  _lmpq_aors(rp, rq, ap, aq, bp, bq, LMPZ_SIGN_BIT, pctx)

void _lmpq_mul(lmpz_t rp, lmpz_t rq, const lmpz_t ap, const lmpz_t aq, const lmpz_t bp, const lmpz_t bq, const pctx_t *pctx);
void _lmpq_div(lmpz_t rp, lmpz_t rq, const lmpz_t ap, const lmpz_t aq, const lmpz_t bp, const lmpz_t bq, const pctx_t *pctx);

void lmpq_add(lmpq_t r, const lmpq_t a, const lmpq_t b, const pctx_t *pctx);
void lmpq_sub(lmpq_t r, const lmpq_t a, const lmpq_t b, const pctx_t *pctx);
void lmpq_mul(lmpq_t r, const lmpq_t a, const lmpq_t b, const pctx_t *pctx);
void lmpq_div(lmpq_t r, const lmpq_t a, const lmpq_t b, const pctx_t *pctx);

void _lmpq_mul_ui(lmpz_t rp, lmpz_t rq, const lmpz_t ap, const lmpz_t aq, limb_t b, const pctx_t *pctx);
#define _lmpq_div_ui(rp, rq, ap, aq, b, pctx)  _lmpq_mul_ui(rq, rp, aq, ap, b, pctx)

void lmpq_add_ui(lmpq_t r, const lmpq_t a, limb_t b, const pctx_t *pctx);
void lmpq_sub_ui(lmpq_t r, const lmpq_t a, limb_t b, const pctx_t *pctx);
void lmpq_mul_ui(lmpq_t r, const lmpq_t a, limb_t b, const pctx_t *pctx);
void lmpq_div_ui(lmpq_t r, const lmpq_t a, limb_t b, const pctx_t *pctx);

void _lmpq_mul_si(lmpz_t rp, lmpz_t rq, const lmpz_t ap, const lmpz_t aq, slimb_t b, const pctx_t *pctx);
void _lmpq_div_si(lmpz_t rp, lmpz_t rq, const lmpz_t ap, const lmpz_t aq, slimb_t b, const pctx_t *pctx);

void lmpq_add_si(lmpq_t r, const lmpq_t a, slimb_t b, const pctx_t *pctx);
void lmpq_sub_si(lmpq_t r, const lmpq_t a, slimb_t b, const pctx_t *pctx);
void lmpq_mul_si(lmpq_t r, const lmpq_t a, slimb_t b, const pctx_t *pctx);
void lmpq_div_si(lmpq_t r, const lmpq_t a, slimb_t b, const pctx_t *pctx);

void _lmpq_mul_lmpz(lmpz_t rp, lmpz_t rq, const lmpz_t ap, const lmpz_t aq, const lmpz_t b, const pctx_t *pctx);
void _lmpq_div_lmpz(lmpz_t rp, lmpz_t rq, const lmpz_t ap, const lmpz_t aq, const lmpz_t b, const pctx_t *pctx);

void lmpq_add_lmpz(lmpq_t r, const lmpq_t a, const lmpz_t b, const pctx_t *pctx);
void lmpq_sub_lmpz(lmpq_t r, const lmpq_t a, const lmpz_t b, const pctx_t *pctx);
void lmpq_mul_lmpz(lmpq_t r, const lmpq_t a, const lmpz_t b, const pctx_t *pctx);
void lmpq_div_lmpz(lmpq_t r, const lmpq_t a, const lmpz_t b, const pctx_t *pctx);

void lmpq_sqr(lmpq_t r, const lmpq_t a, const pctx_t *pctx);

/* ------ LMPF ------ */

typedef long long lmpf_exp_t;

typedef struct {
    lmpz mantissa;  /* mantissa */
    lmpf_exp_t exp; /* man * 2^exp */
} lmpf;

typedef lmpf lmpf_t[1];

#ifdef __cplusplus
}
#endif

#endif