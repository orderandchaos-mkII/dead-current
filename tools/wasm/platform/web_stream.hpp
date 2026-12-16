#pragma once
// Small binary stream backend for clang/libc++ without a WASI filesystem.
// Reads call into the preloaded file table, so opening one folio page doesn't
// copy the whole archive. Writes commit when the desktop save code closes them.
#include <iosfwd>
#include <cerrno>
#include <string>
#include <iterator>
#include <cctype>
extern "C" {
int webSize(const char *name);
int webRead(const char *name, void *out, unsigned offset, unsigned count);
int webWrite(const char *name, const void *bytes, unsigned count);
}

_LIBCPP_BEGIN_NAMESPACE_STD
template<> class basic_ios<char> {
public:
    enum { binary=1, ate=2 };
};
template<> class basic_streambuf<char> {
public:
    string path;
    int size=-1,pos=0;
    bool failed=false;
    int sgetc() {
        if (pos>=size) return -1;
        unsigned char c=0;
        if (webRead(path.c_str(),&c,pos,1)!=1) { failed=true; return -1; }
        return c;
    }
    int sbumpc() { int c=sgetc(); if (c!=-1) ++pos; return c; }
    int snextc() { sbumpc(); return sgetc(); }
};
template<> class basic_istream<char> {
protected:
    streambuf buf;
public:
    streambuf *rdbuf() { return &buf; }
    explicit operator bool() const { return buf.size>=0 && !buf.failed; }
    bool bad() const { return buf.failed; }
    bool eof() const { return buf.pos==buf.size; }
    int peek() { return buf.sgetc(); }
    int tellg() const { return *this ? buf.pos : -1; }
    istream &seekg(int offset) {
        if (offset<0 || offset>buf.size) buf.failed=true;
        else buf.pos=offset;
        return *this;
    }
    istream &read(char *dst,unsigned n) {
        if (!*this || n>unsigned(buf.size-buf.pos) ||
            (n && webRead(buf.path.c_str(),dst,buf.pos,n)!=int(n))) buf.failed=true;
        else buf.pos+=n;
        return *this;
    }
};
template<> class basic_ifstream<char> : public istream {
public:
    explicit basic_ifstream(const string &file, int mode=0) {
        buf.path=file;
        buf.size=webSize(file.c_str());
        if (buf.size<0) errno=ENOENT;
        if ((mode&ios::ate) && buf.size>=0) buf.pos=buf.size;
    }
    void close() { buf.size=-1; }
};

template<> class basic_ostream<char> {
protected:
    string bytes;
    bool ok=true;
public:
    explicit operator bool() const { return ok; }
    ostream &write(const char *src,unsigned n) { bytes.append(src,n); return *this; }
    ostream &operator<<(const char *s) { bytes+=s; return *this; }
    ostream &operator<<(char c) { bytes+=c; return *this; }
    ostream &operator<<(int i) { bytes+=to_string(i); return *this; }
};
template<> class basic_ofstream<char> : public ostream {
    string path;
public:
    basic_ofstream(const string &name,int) : path(name) {}
    void close() {
        if (path.empty()) return;
        ok=webWrite(path.c_str(),bytes.data(),bytes.size())==int(bytes.size());
        path.clear();
    }
    ~basic_ofstream() { close(); }
};
inline bool getline(ifstream &in, string &line) {
    line.clear();
    while (in && !in.eof()) {
        int c=in.rdbuf()->sbumpc();
        if (c<0) return false;
        if (c=='\n') return true;
        line+=char(c);
    }
    return !line.empty();
}
template<> class basic_istringstream<char> {
    string text;
    size_t pos=0;
public:
    explicit basic_istringstream(const string &s) : text(s) {}
    bool operator>>(string &word) {
        while (pos<text.size() && isspace((unsigned char)text[pos])) ++pos;
        size_t first=pos;
        while (pos<text.size() && !isspace((unsigned char)text[pos])) ++pos;
        word=text.substr(first,pos-first);
        return first!=pos;
    }
};
_LIBCPP_END_NAMESPACE_STD
