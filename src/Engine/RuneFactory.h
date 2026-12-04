#ifndef COA_PET_BATTLES_ENGINE_RUNE_FACTORY_H
#define COA_PET_BATTLES_ENGINE_RUNE_FACTORY_H

#include "Engine/Rng.h"
#include "Engine/Rune.h"
#include "Engine/RuneTypes.h"
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace CoAPetBattles::Engine
{
    int32_t MainValue(RuneData const& data, RuneStat stat, uint8_t grade, uint8_t level);
    uint8_t Rarity(Rune const& rune);
    Rune RollRune(RuneData const& data, RuneSettings const& settings, uint8_t highestEnemyLevel, bool boss, Rng& rng);
    Rune RollRuneIn(RuneData const& data, RuneSettings const& settings, uint8_t highestEnemyLevel, bool boss,
        std::optional<uint8_t> slot, Rng& rng);
    std::vector<Rune> RollWildBuild(RuneData const& data, RuneSettings const& settings, uint8_t level, Rng& rng);
    std::vector<Rune> BuildBossRunes(RuneData const& data, RuneSettings const& settings, uint32_t bossEntry);
    bool PowerUpOnce(RuneData const& data, Rune& rune, Rng& rng);
    uint32_t StepCost(RuneSettings const& settings, uint8_t grade, uint8_t toLevel);
    uint32_t SpentTo(RuneSettings const& settings, uint8_t grade, uint8_t level);
    uint32_t SellValue(RuneSettings const& settings, Rune const& rune);
    std::string RuneTitle(RuneData const& data, Rune const& rune);
}

#endif
