#ifndef COA_PET_BATTLE_FOLLOW_ALLY_KIT_H
#define COA_PET_BATTLE_FOLLOW_ALLY_KIT_H

#include "Engine/BattleTypes.h"
#include <array>
#include <cstdint>
#include <functional>
#include <optional>
#include <vector>

namespace CoAPetBattles::Ally
{
    namespace DamageSpell
    {
        inline constexpr uint32_t PhysicalMelee = 15099990;
        inline constexpr uint32_t PhysicalRanged = 15099991;
        inline constexpr uint32_t Arcane = 15099992;
        inline constexpr uint32_t Nature = 15099993;
        inline constexpr uint32_t Frost = 15099994;
        inline constexpr uint32_t Fire = 15099995;
        inline constexpr uint32_t Shadow = 15099996;
        inline constexpr std::array<uint32_t, 7> All = { PhysicalMelee, PhysicalRanged, Arcane, Nature, Frost, Fire,
            Shadow };
    }

    struct DamageMods
    {
        double dealtPercent = 0;
        double critChance = 0;
        double accuracy = 0;
        double takenPercent = 0;
        double flatTaken = 0;
    };

    struct RoundYield
    {
        double damagePoints = 0;
        double healPoints = 0;
    };

    struct AllyAbility
    {
        uint32_t ability = 0;
        int32_t slot = 0;
        uint32_t visualSpell = 0;
        uint32_t damageSpell = 0;
        uint32_t identitySpell = 0;
        bool ranged = false;
        uint32_t cooldown = 0;
        uint32_t accuracy = 100;
        std::vector<RoundYield> cast;
        std::vector<RoundYield> aura;
        double rampStart = 0;
        double rampStep = 0;
        double rampMax = 0;
        DamageMods selfMods;
        DamageMods targetMods;
        uint32_t modRounds = 0;
    };

    struct AllyKit
    {
        std::vector<AllyAbility> abilities;
    };

    uint32_t DamageSpellFor(int32_t family, bool ranged);
    std::optional<AllyAbility> ConvertAbility(Engine::Catalog const& catalog, Engine::PetAbility const& ability,
        int32_t slot);
    AllyKit BuildKit(Engine::Catalog const& catalog, Engine::Pet const& pet);
    bool DealsDamage(AllyAbility const& ability);
    void FillMissingVisuals(AllyKit& kit, std::function<bool(uint32_t)> const& usable, uint32_t fallback);
}

#endif
