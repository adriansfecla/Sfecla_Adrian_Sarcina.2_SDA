#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#define LIMB_BASE 1000000000u
#define LIMB_DIGS 9u

typedef struct {
    uint32_t *limbs;
    size_t len;
    size_t cap;
} BigInt;

static void bn_init(BigInt *x) {
    x->limbs = NULL;
    x->len = 0;
    x->cap = 0;
}

static void bn_free(BigInt *x) {
    free(x->limbs);
    bn_init(x);
}

static void bn_reserve(BigInt *x, size_t need) {
    if (need <= x->cap) return;
    size_t ncap = x->cap ? x->cap : 8;
    while (ncap < need) ncap *= 2;
    uint32_t *p = (uint32_t *)realloc(x->limbs, ncap * sizeof *x->limbs);
    if (!p) {
        fprintf(stderr, "Memorie insuficienta.\n");
        exit(1);
    }
    x->limbs = p;
    x->cap = ncap;
}

static void bn_trim(BigInt *x) {
    while (x->len > 0 && x->limbs[x->len - 1] == 0) x->len--;
}

static void bn_set_zero(BigInt *x) {
    x->len = 0;
}

static void bn_set_u32(BigInt *x, uint32_t v) {
    if (v == 0) {
        bn_set_zero(x);
        return;
    }
    bn_reserve(x, 1);
    x->limbs[0] = v;
    x->len = 1;
}

static int bn_is_zero(const BigInt *x) {
    return x->len == 0;
}

/** Comparație: returnează <0 dacă a<b, 0 dacă a==b, >0 dacă a>b */
static int bn_cmp(const BigInt *a, const BigInt *b) {
    if (a->len != b->len) return (a->len > b->len) ? 1 : -1;
    for (size_t i = a->len; i-- > 0;) {
        if (a->limbs[i] != b->limbs[i])
            return (a->limbs[i] > b->limbs[i]) ? 1 : -1;
    }
    return 0;
}

static void bn_copy(BigInt *dst, const BigInt *src) {
    bn_reserve(dst, src->len);
    if (src->len) memcpy(dst->limbs, src->limbs, src->len * sizeof *src->limbs);
    dst->len = src->len;
}

/** dst = a + b */
static void bn_add(BigInt *dst, const BigInt *a, const BigInt *b) {
    size_t n = a->len > b->len ? a->len : b->len;
    bn_reserve(dst, n + 1);
    uint64_t carry = 0;
    size_t i;
    for (i = 0; i < n; i++) {
        uint64_t s = carry;
        if (i < a->len) s += a->limbs[i];
        if (i < b->len) s += b->limbs[i];
        dst->limbs[i] = (uint32_t)(s % LIMB_BASE);
        carry = s / LIMB_BASE;
    }
    if (carry) {
        dst->limbs[i] = (uint32_t)carry;
        dst->len = i + 1;
    } else {
        dst->len = i;
    }
    bn_trim(dst);
}

/** dst = a - b; necesita a >= b */
static void bn_sub(BigInt *dst, const BigInt *a, const BigInt *b) {
    bn_reserve(dst, a->len);
    int64_t borrow = 0;
    size_t i;
    for (i = 0; i < a->len; i++) {
        int64_t av = (int64_t)a->limbs[i] + borrow;
        int64_t bv = (i < b->len) ? (int64_t)b->limbs[i] : 0;
        int64_t d = av - bv;
        if (d < 0) {
            d += (int64_t)LIMB_BASE;
            borrow = -1;
        } else {
            borrow = 0;
        }
        dst->limbs[i] = (uint32_t)d;
    }
    dst->len = a->len;
    bn_trim(dst);
}

/** dst = a * k, k < LIMB_BASE */
static void bn_mul_u32(BigInt *dst, const BigInt *a, uint32_t k) {
    if (k == 0 || bn_is_zero(a)) {
        bn_set_zero(dst);
        return;
    }
    if (k == 1) {
        bn_copy(dst, a);
        return;
    }
    bn_reserve(dst, a->len + 1);
    uint64_t carry = 0;
    size_t i;
    for (i = 0; i < a->len; i++) {
        uint64_t p = (uint64_t)a->limbs[i] * k + carry;
        dst->limbs[i] = (uint32_t)(p % LIMB_BASE);
        carry = p / LIMB_BASE;
    }
    if (carry) {
        dst->limbs[i] = (uint32_t)carry;
        dst->len = i + 1;
    } else {
        dst->len = i;
    }
    bn_trim(dst);
}

/** dst = a * b (inmultire „scolara”) */
static void bn_mul(BigInt *dst, const BigInt *a, const BigInt *b) {
    if (bn_is_zero(a) || bn_is_zero(b)) {
        bn_set_zero(dst);
        return;
    }
    size_t an = a->len;
    size_t bn_ = b->len;
    BigInt tmp;
    bn_init(&tmp);
    bn_reserve(&tmp, an + bn_);
    memset(tmp.limbs, 0, (an + bn_) * sizeof *tmp.limbs);

    for (size_t i = 0; i < an; i++) {
        uint64_t carry = 0;
        for (size_t j = 0; j < bn_; j++) {
            uint64_t p = (uint64_t)a->limbs[i] * b->limbs[j] + tmp.limbs[i + j] + carry;
            tmp.limbs[i + j] = (uint32_t)(p % LIMB_BASE);
            carry = p / LIMB_BASE;
        }
        size_t k = i + bn_;
        while (carry) {
            uint64_t s = (uint64_t)tmp.limbs[k] + carry;
            tmp.limbs[k] = (uint32_t)(s % LIMB_BASE);
            carry = s / LIMB_BASE;
            k++;
        }
        if (k > tmp.len) tmp.len = k;
    }
    if (tmp.len < an + bn_) tmp.len = an + bn_;
    while (tmp.len > 0 && tmp.limbs[tmp.len - 1] == 0) tmp.len--;

    if (dst == a) {
        BigInt t2;
        bn_init(&t2);
        bn_copy(&t2, &tmp);
        bn_copy(dst, &t2);
        bn_free(&t2);
    } else if (dst == b) {
        BigInt t2;
        bn_init(&t2);
        bn_copy(&t2, &tmp);
        bn_copy(dst, &t2);
        bn_free(&t2);
    } else {
        bn_copy(dst, &tmp);
    }
    bn_free(&tmp);
}

static void bn_print(const BigInt *x) {
    if (bn_is_zero(x)) {
        printf("0");
        return;
    }
    size_t top = x->len - 1;
    printf("%u", x->limbs[top]);
    for (size_t i = top; i-- > 0;)
        printf("%09u", x->limbs[i]);
}

/**
 * Calculeaza F(N), N >= 0, prin fast doubling (MSB -> LSB).
 */
static void fibonacci(uint32_t n, BigInt *out) {
    if (n == 0) {
        bn_set_zero(out);
        return;
    }

    BigInt a, b, d, e, t1, t2, t3, c;
    bn_init(&a);
    bn_init(&b);
    bn_init(&d);
    bn_init(&e);
    bn_init(&t1);
    bn_init(&t2);
    bn_init(&t3);
    bn_init(&c);

    bn_set_zero(&a);
    bn_set_u32(&b, 1);

    uint32_t bit = 1u;
    while (bit <= n / 2u) bit <<= 1;

    for (; bit != 0u; bit >>= 1) {
        /* d = a * (2*b - a); e = a*a + b*b */
        bn_add(&t1, &b, &b);
        bn_sub(&t2, &t1, &a);
        bn_mul(&d, &a, &t2);
        bn_mul(&t1, &a, &a);
        bn_mul(&t2, &b, &b);
        bn_add(&e, &t1, &t2);

        bn_copy(&a, &d);
        bn_copy(&b, &e);

        if (n & bit) {
            bn_add(&c, &a, &b);
            bn_copy(&a, &b);
            bn_copy(&b, &c);
        }
    }

    bn_copy(out, &a);

    bn_free(&a);
    bn_free(&b);
    bn_free(&d);
    bn_free(&e);
    bn_free(&t1);
    bn_free(&t2);
    bn_free(&t3);
    bn_free(&c);
}

int main(void) {
    const uint32_t tests[] = { 0, 1, 4, 5, 100, 500 };
    BigInt f;
    bn_init(&f);

    printf("Verificari (definitie standard F(0)=0, F(1)=1):\n");
    for (size_t i = 0; i < sizeof tests / sizeof tests[0]; i++) {
        uint32_t n = tests[i];
        fibonacci(n, &f);
        printf("F(%u) = ", n);
        bn_print(&f);
        printf("\n");
    }

    printf("\nIntroduceti N (50 .. 1000000), sau 0 pentru iesire: ");
    uint32_t n;
    while (scanf("%u", &n) == 1) {
        if (n == 0) break;
        if (n < 50u || n > 1000000u) {
            printf("N trebuie sa fie intre 50 si 1000000.\n");
            continue;
        }
        fibonacci(n, &f);
        printf("F(%u) = ", n);
        bn_print(&f);
        printf("\nIntroduceti N (50 .. 1000000), sau 0 pentru iesire: ");
    }

    bn_free(&f);
    return 0;
}
