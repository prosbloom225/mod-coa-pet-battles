#ifndef COA_PET_BATTLES_ENGINE_RUNE_BONUS_H
#define COA_PET_BATTLES_ENGINE_RUNE_BONUS_H

#include "Engine/Rules.h"
#include "Engine/Rune.h"
#include "Engine/RuneTypes.h"
#include <cstdint>
#include <vector>

namespace CoAPetBattles::Engine
{
    inline constexpr double RuneReferenceLevel = 25;

    struct TeamRuneAura
    {
        double powerPct = 0;
        double defensePct = 0;
        double healthPct = 0;
        double accuracy = 0;
        double resist = 0;

        bool Empty() const;
    };

    struct PetRuneBonus
    {
        double healthFlat = 0;
        double healthPct = 0;
        double powerFlat = 0;
        double powerPct = 0;
        double speedFlat = 0;
        double speedPct = 0;
        double defensePct = 0;
        double critChance = 0;
        double critDamage = 0;
        double accuracy = 0;
        double resist = 0;
        std::vector<uint8_t> specialSets;
        std::vector<RuneSetDef> specialDefs;
        TeamRuneAura team;

        bool Empty() const;
    };

    std::vector<uint8_t> ActiveSets(RuneData const& data, std::vector<Rune const*> const& equipped);
    PetRuneBonus ComputeBonus(RuneData const& data, RuneSettings const& settings,
        std::vector<Rune const*> const& equipped, double petLevel);
    Stats ApplyStats(Stats base, PetRuneBonus const& bonus, TeamRuneAura const& team);
    double DamageTakenState(double defensePct);
}

#endif
