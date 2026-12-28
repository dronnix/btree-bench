// c++ -Iinclude -std=c++20 bench.cpp

#include <fc/btree.h>
#include "bench.h"

int N = 1000000;
int R = 50;
const int M = 64;

// Person is a large plain struct (216 bytes, no pointers) that is stored by
// value. Items are ordered by the id field only.
// The same layout is used by the Go, Rust and C benchmarks.
struct Person {
    uint64_t id;
    uint32_t age;
    uint32_t zip;
    double balance;
    char first_name[32];
    char last_name[32];
    char email[64];
    char address[64];

    // frozenca::BTreeSet uses operator== to check if a key is found.
    bool operator==(const Person& other) const noexcept {
        return id == other.id;
    }
};

static_assert(sizeof(Person) == 216, "unexpected size of Person");

struct person_less {
  bool operator()(const Person& a, const Person& b) const noexcept {
    return a.id < b.id;
  }
};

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

static int32_t make_int32(int i) {
    return i;
}
static uint64_t make_uint64(int i) {
    return i;
}
static char *make_string(int i) {
    char buf[20];
    snprintf(buf, 20, "%d", i);
    char *key = (char*)malloc(strlen(buf)+1);
    strcpy(key, buf);
    return key;
}
static Person make_Person(int i) {
    Person p = {};
    p.id = i;
    p.age = i % 100;
    p.zip = 10000 + i % 90000;
    p.balance = (double)i * 1.5;
    put_num(p.first_name + put_str(p.first_name, "First"), i);
    put_num(p.last_name + put_str(p.last_name, "Last"), i);
    size_t n = put_str(p.email, "person");
    n += put_num(p.email + n, i);
    put_str(p.email + n, "@example.com");
    n = put_num(p.address, i);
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
    return *(double*)a < *(double*)b ? -1 : *(double*)a > *(double*)b;
    // const std::string* sa = static_cast<const std::string*>(a);
    // const std::string* sb = static_cast<const std::string*>(b);
    // return sa->compare(*sb); 
}
static int compare_Person(const void *a, const void *b) {
    return ((Person*)a)->id < ((Person*)b)->id ? -1 :
           ((Person*)a)->id > ((Person*)b)->id;
}
static int compare_double(const void *a, const void *b) {
    return *(double*)a < *(double*)b ? -1 : *(double*)a > *(double*)b;
}

#define run_op(label, nruns, preop, op) {\
    double *telapsed = (double*)malloc(sizeof(double)*nruns); \
    for (int r = 0; r < (nruns); r++) { \
        printf("\r%-19s", label); \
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


#define bench(name, keytype, type, less) { \
    printf("Benchmarking %d items, %s keys, %d times, using %s\n", \
        N, #name, R, "median"); \
    type *keys = new type[N]; \
    assert(keys); \
    for (int i = 0; i < N; i++) { \
        keys[i] = make_##name(i); \
    } \
    frozenca::BTreeSet<keytype, M less> tree;\
    run_op("insert(seq)", R, { \
        tree.clear(); \
        qsort(keys, N, sizeof(type), compare_##name); \
    },{ \
        for (int i = 0; i < N; i++) { \
            tree.insert(keys[i]); \
        } \
    }); \
    run_op("insert(rand)", R, { \
        tree.clear(); \
        shuffle0(keys, N, sizeof(type)); \
    },{ \
        for (int i = 0; i < N; i++) { \
            tree.insert(keys[i]); \
        } \
    }); \
    run_op("get(seq)", R, { \
        qsort(keys, N, sizeof(type), compare_##name); \
    },{ \
        for (int i = 0; i < N; i++) { \
            assert(tree.contains(keys[i])); \
        } \
    }); \
    run_op("get(rand)", R, { \
        shuffle0(keys, N, sizeof(type)); \
    },{ \
        for (int i = 0; i < N; i++) { \
            assert(tree.contains(keys[i])); \
        } \
    }); \
    delete[] keys; \
}

struct cstr_less {
  bool operator()(const char* a, const char* b) const noexcept {
    return std::strcmp(a, b) < 0;
  }
};

#define COMMA ,
#define NOTHING

int main(void) {
    if (getenv("N")) {
        N = atoi(getenv("N"));
    }
    if (getenv("R")) {
        R = atoi(getenv("R"));
    }
    seedrand();

    bench(int32, int32_t, int32_t, NOTHING)
    bench(uint64, uint64_t, uint64_t, NOTHING)
    bench(string, char*, char*, COMMA cstr_less)
    bench(Person, Person, Person, COMMA person_less)

    return 0;
}
