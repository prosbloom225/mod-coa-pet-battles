#ifndef COA_PET_BATTLES_ENGINE_RUNE_BATTLE_H
#define COA_PET_BATTLES_ENGINE_RUNE_BATTLE_H

#include "Engine/BattleTypes.h"
#include "Engine/RuneBonus.h"
#include <cstdint>
#include <string>
#include <vector>

namespace CoAPetBattles::Engine
{
    inline constexpr uint32_t RuneAuraId = 0xC0A9F000;
    inline constexpr char const* RuneCritDamageState = "Rune_CritDamage";
    inline constexpr char const* RuneResistState = "Rune_Resist";

    std::string RuneSetState(uint8_t set);
    TeamRuneAura SumTeam(std::vector<PetRuneBonus> const& bonuses);
    void ApplyRunes(Pet& pet, PetRuneBonus const& bonus, TeamRuneAura const& team);
    uint32_t SavedHealth(Pet const& pet);
}

#endif
