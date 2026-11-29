#include "Follow/Allies.h"
#include <algorithm>
#include <cmath>
#include <set>

namespace CoAPetBattles::Ally
{
    namespace
    {
        constexpr double BaseCritChance = 5;
        constexpr int32_t RollMax = 100;

        bool DealsDamage(AllyAbility const& ability)
        {
            auto const hits = [](RoundYield const& yield) { return yield.damagePoints > 0; };
            return ability.rampMax > 0 || std::any_of(ability.cast.begin(), ability.cast.end(), hits) ||
                std::any_of(ability.aura.begin(), ability.aura.end(), hits);
        }
    }

    Registry::Registry(AllyWorld& world, Follow::Registry& followers, Battle::Scheduler& scheduler,
        AllySettings const& settings, Engine::Rng& rng)
        : _world(world), _followers(followers), _settings(settings), _rng(rng)
    {
        uint64_t const roundMs = uint64_t(std::max(1.0, std::round(settings.roundSeconds * 1000)));
        scheduler.Every(roundMs, [this] { Tick(); });
    }

    bool Registry::Engaged(uint64_t character) const
    {
        auto const found = _entries.find(character);
        return found != _entries.end() && found->second.engaged;
    }

    AllyStatus Registry::Status(uint64_t character) const
    {
        AllyStatus status;
        double const factor = Scale(character, status.itemLevel);
        status.dps = PetDps(_settings, status.itemLevel) * factor;
        status.healPerPoint = HealPerPoint(_settings, status.itemLevel) * factor;
        status.target = _world.Target(character);
        return status;
    }

    double Registry::Scale(uint64_t character, double& itemLevel) const
    {
        itemLevel = AverageItemLevel(_world.Equipment(character));
        auto const [level, quality] = _world.PetLevelQuality(character);
        return PetFactor(level, quality);
    }

    void Registry::Idle(uint64_t character, uint64_t handle, Entry& entry)
    {
        entry.state = RotationState();
        entry.engaged = false;
        _world.Follow(character, handle);
    }

    void Registry::Act(uint64_t character, uint64_t handle, Entry& entry)
    {
        uint32_t const petId = _followers.Follower(character);
        double const petLevel = _world.PetLevelQuality(character).first;
        if (entry.petId != petId || entry.petLevel != petLevel || !entry.kit)
        {
            entry = Entry();
            entry.petId = petId;
            entry.petLevel = petLevel;
            entry.kit = _world.Kit(character);
            if (entry.kit)
            {
                entry.pointsPerRound = DamagePointsPerRound(*entry.kit);
                entry.closeIn = std::any_of(entry.kit->abilities.begin(), entry.kit->abilities.end(),
                    [](AllyAbility const& ability) { return !ability.ranged && DealsDamage(ability); });
            }
        }
        if (!_settings.enabled || !entry.kit || !_world.Eligible(character))
            return Idle(character, handle, entry);
        std::optional<uint64_t> const target = _world.Target(character);
        if (!target)
            return Idle(character, handle, entry);

        entry.engaged = true;
        bool const hurt = _world.HealthPercent(character) < _settings.healBelowPercent;
        RoundAction const action = Step(*entry.kit, entry.state, hurt, _rng);
        double itemLevel = 0;
        double const factor = Scale(character, itemLevel);

        if (action.healPoints > 0 && hurt)
        {
            uint32_t const amount = uint32_t(std::lround(action.healPoints * HealPerPoint(_settings, itemLevel) *
                factor));
            if (amount)
                _world.Heal(character, handle, amount, action.visualSpell);
        }

        if (action.damagePoints <= 0 || entry.pointsPerRound <= 0)
            return;
        double const accuracy = action.accuracy + action.selfMods.accuracy;
        if (accuracy < RollMax && _rng.Roll(1, RollMax) > accuracy)
            return;
        double const points = std::max(0.0, action.damagePoints * (1 + action.selfMods.dealtPercent / 100) *
            (1 + action.targetMods.takenPercent / 100) + action.targetMods.flatTaken);
        double const perPoint = PetDps(_settings, itemLevel) * _settings.roundSeconds / entry.pointsPerRound;
        double const critChance = std::clamp(BaseCritChance + action.selfMods.critChance, 0.0, double(RollMax));
        bool const crit = critChance > 0 && _rng.Roll(1, RollMax) > RollMax - critChance;
        uint32_t const amount = uint32_t(std::lround(points * perPoint * factor * (crit ? 2 : 1)));
        if (amount)
            _world.Strike(character, handle, *target, amount, crit, action.visualSpell, action.ranged, entry.closeIn);
    }

    void Registry::Tick()
    {
        std::set<uint64_t> seen;
        for (uint64_t character : _followers.Owners())
        {
            std::optional<uint64_t> const handle = _followers.Handle(character);
            if (!handle)
                continue;
            seen.insert(character);
            Act(character, *handle, _entries[character]);
        }
        for (auto it = _entries.begin(); it != _entries.end();)
            it = seen.count(it->first) ? std::next(it) : _entries.erase(it);
    }
}
