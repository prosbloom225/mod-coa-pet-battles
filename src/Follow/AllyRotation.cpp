#include "Follow/AllyRotation.h"
#include <algorithm>
#include <set>

namespace CoAPetBattles::Ally
{
    namespace
    {
        constexpr double BaseCritChance = 5;
        constexpr uint32_t CalibrationRounds = 240;
        constexpr uint32_t CalibrationFights = 100;

        AllyAbility const* BySlot(AllyKit const& kit, int32_t slot)
        {
            for (AllyAbility const& ability : kit.abilities)
                if (ability.slot == slot)
                    return &ability;
            return nullptr;
        }

        double Sum(std::vector<RoundYield> const& yields, double RoundYield::* field)
        {
            double total = 0;
            for (RoundYield const& yield : yields)
                total += yield.*field;
            return total;
        }

        double HealValue(AllyAbility const& ability)
        {
            return Sum(ability.cast, &RoundYield::healPoints) + Sum(ability.aura, &RoundYield::healPoints);
        }

        double DamageValue(AllyAbility const& ability)
        {
            return Sum(ability.cast, &RoundYield::damagePoints) + ability.rampMax +
                Sum(ability.aura, &RoundYield::damagePoints);
        }

        bool SelfBuff(AllyAbility const& ability)
        {
            DamageMods const& mods = ability.selfMods;
            return ability.modRounds > 0 && (mods.dealtPercent != 0 || mods.critChance != 0 || mods.accuracy != 0);
        }

        bool Ready(RotationState const& state, AllyAbility const& ability)
        {
            auto const ready = state.readyAt.find(ability.slot);
            return ready == state.readyAt.end() || ready->second <= state.round;
        }

        void Add(DamageMods& into, DamageMods const& from)
        {
            into.dealtPercent += from.dealtPercent;
            into.critChance += from.critChance;
            into.accuracy += from.accuracy;
            into.takenPercent += from.takenPercent;
            into.flatTaken += from.flatTaken;
        }

        std::set<int32_t> ApplyMods(AllyKit const& kit, RotationState& state, RoundAction& action)
        {
            std::set<int32_t> active;
            for (RotationState::ActiveMods& mods : state.mods)
            {
                if (AllyAbility const* ability = BySlot(kit, mods.slot))
                {
                    Add(action.selfMods, ability->selfMods);
                    Add(action.targetMods, ability->targetMods);
                }
                active.insert(mods.slot);
                --mods.left;
            }
            state.mods.erase(std::remove_if(state.mods.begin(), state.mods.end(),
                [](RotationState::ActiveMods const& mods) { return mods.left == 0; }), state.mods.end());
            return active;
        }

        AllyAbility const* Choose(AllyKit const& kit, RotationState const& state, bool ownerHurt,
            std::set<int32_t> const& activeMods, Engine::Rng& rng)
        {
            if (ownerHurt)
            {
                AllyAbility const* best = nullptr;
                for (AllyAbility const& ability : kit.abilities)
                    if (HealValue(ability) > 0 && Ready(state, ability) &&
                        (!best || HealValue(ability) > HealValue(*best)))
                        best = &ability;
                if (best)
                    return best;
            }
            std::vector<AllyAbility const*> pool;
            for (AllyAbility const& ability : kit.abilities)
            {
                bool const useful = DamageValue(ability) > 0 || ability.modRounds > 0;
                bool const buffRunning = SelfBuff(ability) &&
                    (activeMods.count(ability.slot) || std::any_of(state.mods.begin(), state.mods.end(),
                        [&ability](RotationState::ActiveMods const& mods) { return mods.slot == ability.slot; }));
                if (useful && !buffRunning && Ready(state, ability))
                    pool.push_back(&ability);
            }
            if (pool.empty())
                return nullptr;
            return pool[size_t(rng.Roll(1, int32_t(pool.size()))) - 1];
        }

        double Ramp(AllyAbility const& ability, RotationState& state, bool rampAtMax)
        {
            if (ability.rampMax <= 0)
                return 0;
            uint32_t& uses = state.rampUses[ability.slot];
            double const points = rampAtMax ? ability.rampMax :
                std::min(ability.rampMax, ability.rampStart + uses * ability.rampStep);
            ++uses;
            return points;
        }

        template<typename Entry>
        void Restart(std::vector<Entry>& entries, Entry entry)
        {
            entries.erase(std::remove_if(entries.begin(), entries.end(),
                [&entry](Entry const& existing) { return existing.slot == entry.slot; }), entries.end());
            entries.push_back(entry);
        }

        RoundAction Advance(AllyKit const& kit, RotationState& state, bool ownerHurt, bool rampAtMax, Engine::Rng& rng)
        {
            ++state.round;
            RoundAction action;
            std::set<int32_t> const activeMods = ApplyMods(kit, state, action);

            AllyAbility const* cast = nullptr;
            size_t turn = 0;
            if (state.channel)
            {
                cast = BySlot(kit, state.channel->slot);
                turn = state.channel->next++;
                if (!cast || state.channel->next >= cast->cast.size())
                    state.channel.reset();
            }
            else if ((cast = Choose(kit, state, ownerHurt, activeMods, rng)))
            {
                action.newCast = true;
                state.readyAt[cast->slot] = state.round + cast->cooldown + 1;
                if (cast->cast.size() > 1)
                    state.channel = RotationState::Channel { cast->slot, 1 };
                if (!cast->aura.empty())
                    Restart(state.auras, RotationState::ActiveAura { cast->slot, 0 });
                if (cast->modRounds > 0)
                    Restart(state.mods, RotationState::ActiveMods { cast->slot, cast->modRounds });
                action.damagePoints += Ramp(*cast, state, rampAtMax);
            }

            if (cast)
            {
                action.slot = cast->slot;
                action.visualSpell = cast->visualSpell;
                action.damageSpell = cast->damageSpell;
                action.identitySpell = cast->identitySpell;
                action.ranged = cast->ranged;
                action.accuracy = cast->accuracy;
                if (turn < cast->cast.size())
                {
                    action.damagePoints += cast->cast[turn].damagePoints;
                    action.healPoints += cast->cast[turn].healPoints;
                }
            }

            for (RotationState::ActiveAura& aura : state.auras)
            {
                AllyAbility const* owner = BySlot(kit, aura.slot);
                if (!owner || aura.next >= owner->aura.size())
                    continue;
                action.damagePoints += owner->aura[aura.next].damagePoints;
                action.healPoints += owner->aura[aura.next].healPoints;
                ++aura.next;
                if (!action.visualSpell)
                {
                    action.visualSpell = owner->visualSpell;
                    action.damageSpell = owner->damageSpell;
                    action.identitySpell = owner->identitySpell;
                    action.ranged = owner->ranged;
                }
            }
            state.auras.erase(std::remove_if(state.auras.begin(), state.auras.end(),
                [&kit](RotationState::ActiveAura const& aura)
                {
                    AllyAbility const* owner = BySlot(kit, aura.slot);
                    return !owner || aura.next >= owner->aura.size();
                }), state.auras.end());
            return action;
        }
    }

    RoundAction Step(AllyKit const& kit, RotationState& state, bool ownerHurt, Engine::Rng& rng)
    {
        return Advance(kit, state, ownerHurt, false, rng);
    }

    double ExpectedHitPoints(double points, DamageMods const& self, DamageMods const& target, uint32_t accuracy)
    {
        if (points <= 0)
            return 0;
        double const hit = std::max(0.0, points * (1 + self.dealtPercent / 100) * (1 + target.takenPercent / 100) +
            target.flatTaken);
        double const landed = std::clamp((accuracy + self.accuracy) / 100, 0.0, 1.0);
        double const crit = std::clamp(BaseCritChance + self.critChance, 0.0, 100.0) / 100;
        return hit * landed * (1 + crit);
    }

    double DamagePointsPerRound(AllyKit const& kit)
    {
        double total = 0;
        for (uint32_t fight = 1; fight <= CalibrationFights; ++fight)
        {
            Engine::SeededRng rng(fight);
            RotationState state;
            for (uint32_t round = 0; round < CalibrationRounds; ++round)
            {
                RoundAction const action = Advance(kit, state, false, true, rng);
                total += ExpectedHitPoints(action.damagePoints, action.selfMods, action.targetMods, action.accuracy);
            }
        }
        return total / (CalibrationFights * CalibrationRounds);
    }
}
