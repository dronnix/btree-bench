#include <stdio.h>
#include "testutils.h"


int N = 1000000;
int R = 50;

#define BGEN_NAME      kv_int32
#define BGEN_TYPE      int32_t
#define BGEN_MALLOC    return malloc(size);
#define BGEN_FREE      free(ptr);
#define BGEN_NOATOMIC
#define BGEN_NOPATHHINT
#define BGEN_FANOUT 32
#define BGEN_COMPARE      { return a < b ? -1 : a > b; }
// #define BGEN_BSEARCH
// #define BGEN_LESS      { return a < b; }
#include "bgen.h"

#define BGEN_NAME      kv_uint64
#define BGEN_TYPE      uint64_t
#define BGEN_MALLOC    return malloc(size);
#define BGEN_FREE      free(ptr);
#define BGEN_NOATOMIC
#define BGEN_NOPATHHINT
#define BGEN_FANOUT 32
#define BGEN_COMPARE      { return a < b ? -1 : a > b; }
// #define BGEN_BSEARCH
// #define BGEN_LESS      { return a < b; }
#include "bgen.h"


#define BGEN_NAME      kv_string
#define BGEN_TYPE      char*
#define BGEN_MALLOC    return malloc(size);
#define BGEN_FREE      free(ptr);
#define BGEN_ITEMFREE  free(item);
#define BGEN_NOATOMIC
#define BGEN_NOPATHHINT
#define BGEN_FANOUT 32
#define BGEN_COMPARE      { return strcmp(a, b); }
// #define BGEN_LESS      { return a < b; }
#define BGEN_BSEARCH
#include "bgen.h"

// Person is a large plain struct (216 bytes, no pointers) that is stored by
// value. Items are ordered by the id field only.
// The same layout is used by the Go, Rust and C++ benchmarks.
struct person {
    uint64_t id;
    uint32_t age;
    uint32_t zip;
    double balance;
    char first_name[32];
    char last_name[32];
    char email[64];
    char address[64];
};

_Static_assert(sizeof(struct person) == 216, "unexpected size of person");

#define BGEN_NAME      kv_Person
#define BGEN_TYPE      struct person
#define BGEN_MALLOC    return malloc(size);
#define BGEN_FREE      free(ptr);
#define BGEN_NOATOMIC
#define BGEN_NOPATHHINT
#define BGEN_FANOUT 32
#define BGEN_COMPARE      { return a.id < b.id ? -1 : a.id > b.id; }
#define BGEN_BSEARCH
#include "bgen.h"

// Writes the decimal digits of x into dst and returns the number of digits.
static size_t put_num(char *dst, int x) {
    char buf[20];
    size_t n = 0;
    do {
        buf[n++] = '0' + x % 10;
        x /= 10;
    } while (x > 0);
    for (size_t i = 0; i < n; i++) {
        dst[i] = buf[n-i-1];
    }
    return n;
}

// Copies the string into dst and returns the number of copied bytes.
static size_t put_str(char *dst, const char *str) {
    size_t n = strlen(str);
    memcpy(dst, str, n);
    return n;
}

static int32_t make_int32(int j) {
    return j;
}
static uint64_t make_uint64(int j) {
    return j;
}
static char *make_string(int j) {
    char buf[20];
    snprintf(buf, 20, "%d", j);
    char *key = malloc(strlen(buf)+1);
    assert(key);
    strcpy(key, buf);
    return key;
}
static struct person make_Person(int j) {
    struct person p = { 0 };
    p.id = j;
    p.age = j % 100;
    p.zip = 10000 + j % 90000;
    p.balance = (double)j * 1.5;
    put_num(p.first_name + put_str(p.first_name, "First"), j);
    put_num(p.last_name + put_str(p.last_name, "Last"), j);
    size_t n = put_str(p.email, "person");
    n += put_num(p.email + n, j);
    put_str(p.email + n, "@example.com");
    n = put_num(p.address, j);
    put_str(p.address + n, " Main Street");
    return p;
}

static int compare_int32(const void *a, const void *b) {
    return *(int32_t*)a < *(int32_t*)b ? -1 : *(int32_t*)a > *(int32_t*)b;
}
static int compare_uint64(const void *a, const void *b) {
    return *(uint64_t*)a < *(uint64_t*)b ? -1 : *(uint64_t*)a > *(uint64_t*)b;
}
static int compare_string(const void *a, const void *b) {
    return strcmp(a, b);
}
static int compare_Person(const void *a, const void *b) {
    return ((struct person*)a)->id < ((struct person*)b)->id ? -1 :
           ((struct person*)a)->id > ((struct person*)b)->id;
}
static int compare_double(const void *a, const void *b) {
    return *(double*)a < *(double*)b ? -1 : *(double*)a > *(double*)b;
}


#define run_op(label, nruns, preop, op) {\
    double *telapsed = malloc(sizeof(double)*nruns); \
    for (int r = 0; r < (nruns); r++) { \
        printf("\r%-20s", label); \
        printf("%d/%d ", r+1, (nruns)); \
        fflush(stdout); \
        preop \
        double start = now(); \
        op \
        telapsed[r] = now()-start; \
    } \
    printf("\r"); \
    printf("%-19s", label); \
    qsort(telapsed, nruns, sizeof(double), compare_double); \
    bench_print(N, 0, telapsed[nruns/2]); \
    free(telapsed); \
}(void)0


#define free_keys(name, type, kfree) { \
    if (keys) { \
        for (int i = 0; i < N; i++) { \
            kfree \
        } \
        free(keys); keys = 0; \
    } \
}

#define fill_keys(name, type) { \
    int *perm = (int*)malloc(N * sizeof(int)); \
    for (int i = 0; i < N; i++) { \
        perm[i] = i; \
    } \
    shuffle0(perm, N, sizeof(int)); \
    free(keys); keys = 0; \
    keys = malloc(N * sizeof(type)); \
    assert(keys); \
    for (int i = 0; i < N; i++) { \
        keys[i] = make_##name(perm[i]); \
    } \
    free(perm); \
}

#define bench(name, type, kfree) { \
    printf("Benchmarking %d items, %s keys, %d times, using %s\n", \
        N, #name, R, "median"); \
    type *keys = 0; \
    struct kv_##name *tree = 0; \
    type val; \
    /* keys get allocated for each run and ownership is transfered to btree */ \
    run_op("insert(seq)", R, { \
        kv_##name##_clear(&tree, 0); \
        fill_keys(name, type); \
        qsort(keys, N, sizeof(type), compare_##name); \
    },{ \
        for (int i = 0; i < N; i++) { \
            kv_##name##_insert(&tree, keys[i], &val, 0); \
        } \
    }); \
    free(keys); keys = 0; \
    /* keys get allocated for each run and ownership is transfered to btree */ \
    run_op("insert(rand)", R, { \
        kv_##name##_clear(&tree, 0); \
        fill_keys(name, type); \
        shuffle0(keys, N, sizeof(type)); \
    },{ \
        for (int i = 0; i < N; i++) { \
            kv_##name##_insert(&tree, keys[i], &val, 0); \
        } \
    }); \
    free(keys); keys = 0; \
    /* keys get allocated for each run */ \
    run_op("get(seq)", R, { \
        free_keys(name, type, kfree); \
        fill_keys(name, type); \
        qsort(keys, N, sizeof(type), compare_##name); \
    }, { \
        for (int i = 0; i < N; i++) { \
            kv_##name##_get(&tree, keys[i], &val, 0); \
        } \
    }); \
    /* keys get allocated for each run */ \
    run_op("get(rand)", R, { \
        free_keys(name, type, kfree); \
        fill_keys(name, type); \
        shuffle0(keys, N, sizeof(type)); \
    }, { \
        for (int i = 0; i < N; i++) { \
            kv_##name##_get(&tree, keys[i], &val, 0); \
        } \
    }); \
    kv_##name##_clear(&tree, 0); \
    free_keys(name, type, kfree); \
}


int main(void) {
    if (getenv("N")) {
        N = atoi(getenv("N"));
    }
    if (getenv("R")) {
        R = atoi(getenv("R"));
    }
    seedrand();

    bench(int32, int32_t, {})
    bench(uint64, uint64_t, {})
    bench(string, char*, {free(keys[i]);} )
    bench(Person, struct person, {})

    return 0;
}
