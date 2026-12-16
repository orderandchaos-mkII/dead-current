// One 24 kHz mono master on stdin, delay + length-prefixed Opus packets on stdout.
// Each take gets its own encoder state so it can be replaced independently.
#include <opus.h>
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <memory>
#include <vector>
namespace {
bool number(unsigned n) {
    return std::putchar(n & 255) != EOF && std::putchar((n >> 8) & 255) != EOF;
}
}
int main() {
    constexpr int hz=24000, frame=hz/50;
    std::vector<opus_int16> pcm(hz*8+1);
    const int n=int(std::fread(pcm.data(),sizeof(pcm[0]),pcm.size(),stdin));
    if(!std::feof(stdin) || n<hz/10 || n>8*hz) return 1;
    int error=0, lookahead=0;
    auto enc=std::unique_ptr<OpusEncoder, decltype(&opus_encoder_destroy)>(
        opus_encoder_create(hz,1,OPUS_APPLICATION_AUDIO,&error),opus_encoder_destroy);
    if(!enc || error!=OPUS_OK ||
       opus_encoder_ctl(enc.get(), OPUS_SET_BITRATE(48000))!=OPUS_OK ||
       opus_encoder_ctl(enc.get(), OPUS_SET_COMPLEXITY(8))!=OPUS_OK ||
       opus_encoder_ctl(enc.get(), OPUS_GET_LOOKAHEAD(&lookahead))!=OPUS_OK ||
       lookahead<0 || lookahead>frame || !number(lookahead)) return 2;
    pcm.resize(n+lookahead+frame);
    std::array<unsigned char,1275> bytes{};
    for(int start=0; start<n+lookahead; start+=frame) {
        int size=opus_encode(enc.get(),pcm.data()+start,frame,bytes.data(),int(bytes.size()));
        if(size<=0 || !number(size) || std::fwrite(bytes.data(),1,size,stdout)!=size_t(size)) return 3;
    }
    return std::fflush(stdout)==0 ? 0:4;
}
