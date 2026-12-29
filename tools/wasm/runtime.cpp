// Single-threaded freestanding runtime. The clang headers supply containers,
// Rust's wasm standard library supplies libm, block operations and the heap.
#include "asset_error.hpp"
#include <algorithm>
#include <cmath>
#include <cctype>
#include <cstring>
#include <cstdio>
#include <memory>
#include <new>

int errno=0;
extern "C" {
void *dc_alloc(size_t);
void dc_free(void *);
void *malloc(size_t n) { return dc_alloc(n); }
void free(void *p) { dc_free(p); }
[[noreturn]] void abort() { dc::webFatal("Game runtime stopped"); }
// Global lifetimes coincide with the instance. The browser releases the heap.
int __cxa_atexit(void (*)(void *), void *, void *) { return 0; }
// This instance has just one thread. Its navigation scratch storage lives
// until the instance is released, like the other static containers.
int __cxa_thread_atexit(void (*)(void *), void *, void *) { return 0; }
int abs(int n) { return n<0 ? -n : n; }
int isspace(int c) { return c==' ' || (c>=9 && c<=13); }
int isdigit(int c) { return c>='0' && c<='9'; }
int toupper(int c) { return c>='a' && c<='z' ? c-32 : c; }
int strcmp(const char *a, const char *b) {
    while (*a && *a==*b) { ++a; ++b; }
    return (unsigned char)*a-(unsigned char)*b;
}
void *memchr(const void *src,int c,size_t len) {
    auto p=static_cast<const unsigned char *>(src);
    while (len--) { if (*p==(unsigned char)c) return const_cast<unsigned char *>(p); ++p; }
    return nullptr;
}
char *strstr(const char *s,const char *sub) {
    if (!*sub) return const_cast<char *>(s);
    for (; *s; ++s) {
        size_t j=0;
        while (sub[j] && s[j]==sub[j]) ++j;
        if (!sub[j]) return const_cast<char *>(s);
    }
    return nullptr;
}
long lroundf(float v) { return long(__builtin_roundf(v)); }
float remainderf(float n,float d) { return n-d*__builtin_nearbyintf(n/d); }
}

void *operator new(size_t n) {
    if (auto p=dc_alloc(std::max(n,size_t(1)))) return p;
    dc::webFatal("Out of memory");
}
void *operator new[](size_t n) { return ::operator new(n); }
void *operator new(size_t n, const std::nothrow_t &) noexcept {
    return dc_alloc(std::max(n, size_t(1)));
}
void operator delete(void *p) noexcept { dc_free(p); }
void operator delete[](void *p) noexcept { dc_free(p); }
void operator delete(void *p,size_t) noexcept { dc_free(p); }
void operator delete[](void *p,size_t) noexcept { dc_free(p); }

namespace {
std::string decimal(unsigned long long value,bool minus=false) {
    char data[24];
    char *end=data+sizeof(data), *p=end;
    do { *--p=char('0'+value%10); value/=10; } while (value);
    if (minus) *--p='-';
    return std::string(p,end);
}
}

_LIBCPP_BEGIN_NAMESPACE_STD
template class basic_string<char>;
template string operator+<char,char_traits<char>,allocator<char>>(const char*,const string &);
string to_string(int n) { return decimal(n<0 ? 0u-unsigned(n) : unsigned(n),n<0); }
string to_string(unsigned n) { return decimal(n); }
string to_string(unsigned long n) { return decimal(n); }
string to_string(unsigned long long n) { return decimal(n); }
string to_string(long n) { return decimal(n<0 ? 0ul-static_cast<unsigned long>(n) : n,n<0); }
__shared_count::~__shared_count() = default;
__shared_weak_count::~__shared_weak_count() = default;
void __shared_weak_count::__release_weak() noexcept {
    if (--__shared_weak_owners_==-1) __on_zero_shared_weak();
}
const void *__shared_weak_count::__get_deleter(const type_info &) const noexcept { return nullptr; }
_LIBCPP_END_NAMESPACE_STD

// Freestanding subset for HUD text. Never stop the raid if a future
// label asks for a conversion this small runtime doesn't implement.
extern "C" int snprintf(char *out,size_t limit,const char *fmt,...) {
    va_list args;
    va_start(args,fmt);
    size_t count=0;
    bool invalid=false;
    auto put=[&](char c){ if (count+1<limit) out[count]=c; ++count; };
    while (*fmt) {
        if (*fmt!='%') { put(*fmt++); continue; }
        ++fmt;
        if (*fmt=='%') { put(*fmt++); continue; }
        // Raid duration uses two zero-padded signed integers (%02d:%02d).
        const bool zero=*fmt=='0';
        int width=0;
        while (*fmt>='0' && *fmt<='9' && width<=32)
            width=10*width+(*fmt++-'0');
        if ((*fmt=='d' || *fmt=='i') && width<=32) {
            ++fmt;
            const int n=va_arg(args,int);
            const auto magnitude=decimal(n<0 ? 0u-unsigned(n) : unsigned(n));
            const int pad=width-int(magnitude.size())-int(n<0);
            if (n<0 && zero) put('-');
            for (int i=0;i<pad;++i) put(zero?'0':' ');
            if (n<0 && !zero) put('-');
            for (char c:magnitude) put(c);
            continue;
        }
        int digits=6;
        if (*fmt=='.') {
            ++fmt;
            if (*fmt=='*') { digits=va_arg(args,int); ++fmt; }
            else if (*fmt>='0' && *fmt<='9') digits=*fmt++-'0';
            else digits=-1;
        }
        if (*fmt!='f' || width || digits<0 || digits>6) {
            // Stop here to avoid reading a mismatched variadic argument.
            put('?');
            invalid=true;
            break;
        }
        ++fmt;
        double value=va_arg(args,double);
        if (value<0) { put('-'); value=-value; }
        if (!(value<1e12)) { put('-'); continue; }
        unsigned scale=1;
        for (int i=0;i<digits;i++) scale*=10;
        auto scaled=static_cast<unsigned long long>(__builtin_nearbyint(value*scale));
        for (char c:decimal(scaled/scale)) put(c);
        if (digits) put('.');
        for (; scale>1; scale/=10) put(char('0'+(scaled/(scale/10))%10));
    }
    va_end(args);
    if (limit) out[std::min(count,limit-1)]=0;
    return invalid ? -1 : int(count);
}
