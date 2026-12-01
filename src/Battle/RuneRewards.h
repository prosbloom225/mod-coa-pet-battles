#ifndef COA_PET_BATTLES_BATTLE_RUNE_REWARDS_H
#define COA_PET_BATTLES_BATTLE_RUNE_REWARDS_H

#include "Engine/RuneTypes.h"
#include <cstdint>
#include <functional>

namespace CoAPetBattles::Battle
{
    uint32_t RodForWin(Engine::RuneSettings const& settings, uint8_t highestEnemyLevel, bool boss);
    void DeliverRod(uint32_t count, std::function<uint32_t(uint32_t)> const& addToBags,
        std::function<void(uint32_t)> const& mail);
}

#endif
