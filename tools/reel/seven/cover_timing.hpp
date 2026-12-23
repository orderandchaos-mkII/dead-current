#pragma once

namespace covers {
constexpr int frames=48, hero=26;
constexpr bool proof(int f) {
    return f==0 || f==12 || f==18 || f==hero || f==30 || f==39 || f==46;
}
}
