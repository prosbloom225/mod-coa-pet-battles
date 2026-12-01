#ifndef COA_PET_BATTLE_STORE_RUNE_SQL_H
#define COA_PET_BATTLE_STORE_RUNE_SQL_H

#include "Engine/Rune.h"
#include <cstdint>
#include <string>

namespace CoAPetBattles::Store
{
    std::string RuneUpsert(uint32_t account, Engine::Rune const& rune);
    std::string RuneSold(uint32_t account, uint32_t runeId, uint32_t revision);
}

#endif
