#ifndef COA_PET_BATTLE_FOLLOW_ALLIES_H
#define COA_PET_BATTLE_FOLLOW_ALLIES_H

#include "Battle/Scheduler.h"
#include "Engine/Rng.h"
#include "Follow/AllyRotation.h"
#include "Follow/AllyScale.h"
#include "Follow/Followers.h"
#include <cstdint>
#include <map>
#include <optional>
#include <utility>
#include <vector>

namespace CoAPetBattles::Ally
{
    struct AllyRuneMods
    {
        double powerRatio = 1;
        double speedRatio = 1;
        double healthRatio = 1;
        double critChance = 0;
        double critDamage = 0;
        double accuracy = 0;
    };

    class AllyWorld
    {
    public:
        virtual ~AllyWorld() = default;
        virtual bool Eligible(uint64_t character) const = 0;
        virtual std::optional<uint64_t> Target(uint64_t character) const = 0;
        virtual double HealthPercent(uint64_t character) const = 0;
        virtual std::vector<std::optional<EquippedItem>> Equipment(uint64_t character) const = 0;
        virtual std::optional<AllyKit> Kit(uint64_t character) const = 0;
        virtual std::pair<double, double> PetLevelQuality(uint64_t character) const = 0;
        virtual void Strike(uint64_t character, uint64_t handle, uint64_t target, uint32_t amount, bool crit,
            uint32_t visualSpell, uint32_t damageSpell, uint32_t identitySpell, bool ranged, bool closeIn) = 0;
        virtual void Heal(uint64_t character, uint64_t handle, uint32_t amount, uint32_t visualSpell,
            uint32_t identitySpell) = 0;
        virtual void Follow(uint64_t character, uint64_t handle) = 0;
        virtual AllyRuneMods Runes(uint64_t) const { return {}; }
    };

    struct AllyStatus
    {
        double itemLevel = 0;
        double dps = 0;
        double healPerPoint = 0;
        std::optional<uint64_t> target;
        AllyRuneMods runes;
    };

    class Registry
    {
    public:
        Registry(AllyWorld& world, Follow::Registry& followers, Battle::Scheduler& scheduler,
            AllySettings const& settings, Engine::Rng& rng);

        void Tick();
        bool Engaged(uint64_t character) const;
        AllyStatus Status(uint64_t character) const;

    private:
        struct Entry
        {
            uint32_t petId = 0;
            double petLevel = 0;
            std::optional<AllyKit> kit;
            double pointsPerRound = 0;
            bool closeIn = false;
            RotationState state;
            bool engaged = false;
            std::optional<AllyRuneMods> runes;
        };

        void Act(uint64_t character, uint64_t handle, Entry& entry);
        void Idle(uint64_t character, uint64_t handle, Entry& entry);
        double Scale(uint64_t character, double& itemLevel) const;

        AllyWorld& _world;
        Follow::Registry& _followers;
        AllySettings const& _settings;
        Engine::Rng& _rng;
        std::map<uint64_t, Entry> _entries;
    };
}

#endif
