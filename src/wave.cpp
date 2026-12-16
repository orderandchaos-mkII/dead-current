#include "foley.hpp"
#include <SDL3/SDL.h>
#include <filesystem>
#include <fstream>

namespace dc::foley {
namespace {
// SDL normally decodes a truncated file up to the last complete frame. A
// half-written DAW export must not silently shorten an in-game cue. Walk
// the RIFF envelope on the same stream, leaving codec handling to SDL.
bool intactWave(SDL_IOStream *io,Sint64 bytes) {
    Uint32 id,n;
    if (!SDL_ReadU32LE(io,&id) || id!=SDL_FOURCC('R','I','F','F') ||
        !SDL_ReadU32LE(io,&n) || n!=bytes-8 ||
        !SDL_ReadU32LE(io,&id) || id!=SDL_FOURCC('W','A','V','E')) return false;
    Uint16 frame=0;
    bool data=false;
    Sint64 pos=12;
    for (int chunks=0;pos<bytes;chunks++) {
        if (chunks>=10000 || !SDL_ReadU32LE(io,&id) || !SDL_ReadU32LE(io,&n)) return false;
        pos+=8+Sint64(n);
        if (pos>bytes) return false;
        if (id==SDL_FOURCC('f','m','t',' ')) {
            Uint16 format,channels,bits;
            Uint32 hz,speed;
            if (frame || n<16 || !SDL_ReadU16LE(io,&format) || !SDL_ReadU16LE(io,&channels) ||
                !SDL_ReadU32LE(io,&hz) || !SDL_ReadU32LE(io,&speed) ||
                !SDL_ReadU16LE(io,&frame) || !frame || !SDL_ReadU16LE(io,&bits)) return false;
            if ((format==1 || format==3 || format==0xfffe) &&
                (frame!=channels*((bits+7)/8) || speed!=Uint64(hz)*frame)) return false;
        } else if (id==SDL_FOURCC('d','a','t','a')) {
            if (!frame || data || !n || n%frame) return false;
            data=true;
        }
        // Some writers omit the final pad byte, but pad between chunks.
        if (pos<bytes) pos+=n&1;
        if (SDL_SeekIO(io,pos,SDL_IO_SEEK_SET)!=pos) return false;
    }
    return data && SDL_SeekIO(io,0,SDL_IO_SEEK_SET)==0;
}
} // namespace
// Stems and reference mixes have the same origin and scale. Rounding noise
// between three 24-bit exports and the bounce is at most two quantisation steps.
bool writeWave(const string &path,const vector<float> &data) {
    if (data.empty() || data.size()>(0xffffffffu-37)/3) return false;
    // Reject a bad source before opening and truncating an existing export.
    for(float x:data) if(!std::isfinite(x) || std::abs(x)>1.f) return false;
    std::ofstream out(path,std::ios::binary);
    auto write=[&](uint32_t n,int bytes=4){ for(int b=0;b<bytes;b++) out.put(char(n>>(8*b))); };
    auto bytes=uint32_t(data.size()*3);
    out<<"RIFF";write(36+bytes+(bytes&1));out<<"WAVEfmt ";write(16);
    write(1,2);write(1,2);write(rate);write(rate*3);write(3,2);write(24,2);
    out<<"data";write(bytes);
    for(float x:data) write(uint32_t(std::lround(x*8388607.f)),3);
    if(bytes&1) out.put(0);
    return bool(out.flush());
}

bool readWave(const string &path,vector<float> &dst,string &problem) {
    auto fail=[&](string reason) {problem=std::move(reason);return false;};
    std::error_code ec;
    auto bytes=std::filesystem::file_size(path,ec);
    if(ec || bytes<44 || bytes>6*1024*1024) return fail("missing file or invalid file size");
    std::unique_ptr<SDL_IOStream,decltype(&SDL_CloseIO)> file(SDL_IOFromFile(path.c_str(),"rb"),SDL_CloseIO);
    if (!file) return fail(SDL_GetError());
    if (!intactWave(file.get(),Sint64(bytes))) return fail("malformed or incomplete WAV");
    SDL_AudioSpec input{},target{SDL_AUDIO_F32,1,rate};
    Uint32 length=0;
    Uint8 *source=nullptr,*converted=nullptr;
    if(!SDL_LoadWAV_IO(file.get(),false,&input,&source,&length)) return fail(SDL_GetError());
    using Bytes=std::unique_ptr<Uint8,decltype(&SDL_free)>;
    Bytes wav(source,SDL_free);
    if(input.channels<1 || input.channels>2 || input.freq<32000 || input.freq>96000)
        return fail("use a mono or stereo WAV between 32 and 96 kHz");
    const int frame=SDL_AUDIO_FRAMESIZE(input);
    if(frame<=0 || length%frame || length/frame>uint32_t(input.freq)*6)
        return fail("invalid or excessively long WAV");
    int size=0;
    if(!SDL_ConvertAudioSamples(&input,source,int(length),&target,&converted,&size))
        return fail(SDL_GetError());
    Bytes memory(converted,SDL_free);
    if(size<4 || size%4) return fail("empty WAV");
    vector<float> result(size/4);
    std::memcpy(result.data(),converted,size);
    float peak=0;
    double sum=0;
    for(float &x:result) {
        if(!std::isfinite(x) || std::abs(x)>1.0001f) return fail("invalid sample or peak above full scale");
        x=clamp(x,-1.f,1.f);
        peak=std::max(peak,std::abs(x));
        sum+=x;
    }
    if(peak<.001f) return fail("silent after folding to mono");
    if(std::abs(sum/result.size())>.07f) return fail("excessive DC offset");
    dst=std::move(result);
    problem.clear();
    return true;
}
} // namespace dc::foley
