#pragma once
// Read-only subset of the zlib ABI for the original packed assets.
using gzFile = void *;
using Bytef = unsigned char;
using uInt = unsigned;
using uLong = unsigned long;
using uLongf = uLong;
constexpr int Z_OK = 0;
extern "C" {
gzFile gzopen(const char*,const char*);
int gzread(gzFile, void*,unsigned);
int gzeof(gzFile);
int gzgetc(gzFile);
int gzclose(gzFile);
int dc_read_page(const char *,unsigned,unsigned,void *,unsigned);
int uncompress(Bytef *, uLongf *, const Bytef *, uLong);
uLong crc32(uLong, const Bytef *, uInt);
}
inline uLong compressBound(uLong n) { return n+(n>>12)+(n>>14)+(n>>25)+13; }
