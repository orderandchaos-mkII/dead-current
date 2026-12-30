#pragma once
#include "game.hpp"

namespace dc::garrison {
void issue(Actor &actor,Bot &bot,unsigned seed,bool overwatch);
void remains(Loot &body,const Actor &actor,const Bot &bot,int credits);
}
