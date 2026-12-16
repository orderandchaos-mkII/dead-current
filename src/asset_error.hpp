#pragma once
#include <stdexcept>
#include <string>

namespace dc {
#ifdef DC_WEB
extern "C" [[noreturn]] void webFatal(const char *message);
#endif
[[noreturn]] inline void assetError(const std::string &message) {
#ifdef DC_WEB
    webFatal(message.c_str());
#else
    throw std::runtime_error(message);
#endif
}
} // namespace dc
