#ifndef COA_PET_BATTLE_FOLLOW_ALLY_ROTATION_H
#define COA_PET_BATTLE_FOLLOW_ALLY_ROTATION_H

#include "Engine/Rng.h"
#include "Follow/AllyKit.h"
#include <cstdint>
#include <map>
#include <optional>
#include <vector>

namespace CoAPetBattles::Ally
{
    struct RotationState
    {
        struct Channel
        {
            int32_t slot = 0;
            size_t next = 0;
        };

        struct ActiveAura
        {
            int32_t slot = 0;
            size_t next = 0;
        };

        struct ActiveMods
        {
            int32_t slot = 0;
            uint32_t left = 0;
        };

        uint32_t round = 0;
        std::map<int32_t, uint32_t> readyAt;
        std::map<int32_t, uint32_t> rampUses;
        std::optional<Channel> channel;
        std::vector<ActiveAura> auras;
        std::vector<ActiveMods> mods;
    };

    struct RoundAction
    {
        int32_t slot = 0;
        double damagePoints = 0;
        double healPoints = 0;
        bool newCast = false;
        uint32_t visualSpell = 0;
        uint32_t damageSpell = 0;
        uint32_t identitySpell = 0;
        bool ranged = false;
        uint32_t accuracy = 100;
        DamageMods selfMods;
        DamageMods targetMods;
    };

    RoundAction Step(AllyKit const& kit, RotationState& state, bool ownerHurt, Engine::Rng& rng);
    double ExpectedHitPoints(double points, DamageMods const& self, DamageMods const& target, uint32_t accuracy);
    double DamagePointsPerRound(AllyKit const& kit);
}

#endif
