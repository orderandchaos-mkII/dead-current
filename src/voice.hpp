#pragma once
#include "game.hpp"
#include <opus.h>

namespace dc {
// Native host only. Validate the same mono, 20 ms Opus frames the clients
// play. Each connected speaker gets independent codec state. Only the level
// of a short run of sound is used by the simulation.
struct VoiceLevel {
    OpusDecoder *decoder=nullptr;
    int round=-1, lastFrame=-100, lastCue=-100, active=0, burst=0;
    float priorRange=0;
    VoiceLevel()=default;
    VoiceLevel(const VoiceLevel &)=delete;
    VoiceLevel &operator=(const VoiceLevel &)=delete;
    ~VoiceLevel() { reset(); }
    void reset();
    bool accept(Game &g,int id,const uint8_t *data,size_t size);
};
} // namespace dc
