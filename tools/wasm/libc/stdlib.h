#pragma once
#include <stddef.h>
#define RAND_MAX 2147483647
extern "C" {
struct div_t { int quot,rem; };
struct ldiv_t { long quot,rem; };
struct lldiv_t { long long quot,rem; };
div_t div(int,int);
ldiv_t ldiv(long,long);
lldiv_t lldiv(long long,long long);
int abs(int);
long labs(long);
long long llabs(long long);
void *malloc(size_t);
void *calloc(size_t,size_t);
void *realloc(void *,size_t);
void *aligned_alloc(size_t,size_t);
void free(void *);
[[noreturn]] void abort();
char *getenv(const char *);
}
