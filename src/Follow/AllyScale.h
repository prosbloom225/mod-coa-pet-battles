#ifndef COA_PET_BATTLE_FOLLOW_ALLY_SCALE_H
#define COA_PET_BATTLE_FOLLOW_ALLY_SCALE_H

#include "PetBattleData.h"
#include <cstdint>
#include <optional>
#include <vector>

namespace CoAPetBattles::Ally
{
    struct EquippedItem
    {
        uint32_t itemLevel = 0;
        bool heirloom = false;
    };

    double Curve(AllySettings const& s, double itemLevel);
    double PetDps(AllySettings const& s, double itemLevel);
    double HealPerPoint(AllySettings const& s, double itemLevel);
    double PetFactor(double level, double quality);
    double AverageItemLevel(std::vector<std::optional<EquippedItem>> const& slots);
}

#endif
