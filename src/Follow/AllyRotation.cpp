#include "Follow/AllyRotation.h"
#include <algorithm>

namespace CoAPetBattles::Ally
{
    namespace
    {
        constexpr double BaseCritChance = 5;
        constexpr uint32_t CalibrationRounds = 240;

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
            double const total = Sum(ability.cast, &RoundYield::damagePoints) + ability.rampMax +
                Sum(ability.aura, &RoundYield::damagePoints);
            return total / double(std::max<size_t>(1, ability.cast.size()));
        }

        bool ModActive(RotationState const& state, int32_t slot)
        {
            return std::any_of(state.mods.begin(), state.mods.end(),
                [slot](RotationState::ActiveMods const& mods) { return mods.slot == slot; });
        }

        bool Ready(RotationState const& state, AllyAbility const& ability)
        {
            auto const ready = state.readyAt.find(ability.slot);
            if (ready != state.readyAt.end() && ready->second > state.round)
                return false;
            return std::none_of(state.auras.begin(), state.auras.end(),
                [&ability](RotationState::ActiveAura const& aura) { return aura.slot == ability.slot; });
        }

        template<typename Value>
        AllyAbility const* Best(AllyKit const& kit, RotationState const& state, Value value)
        {
            AllyAbility const* best = nullptr;
            double bestValue = 0;
            for (AllyAbility const& ability : kit.abilities)
            {
                double const candidate = value(ability);
                if (candidate > bestValue && Ready(state, ability))
                {
                    best = &ability;
                    bestValue = candidate;
                }
            }
            return best;
        }

        void Add(DamageMods& into, DamageMods const& from)
        {
            into.dealtPercent += from.dealtPercent;
            into.critChance += from.critChance;
            into.accuracy += from.accuracy;
            into.takenPercent += from.takenPercent;
            into.flatTaken += from.flatTaken;
        }

        void ApplyMods(AllyKit const& kit, RotationState& state, RoundAction& action)
        {
            for (RotationState::ActiveMods& mods : state.mods)
            {
                if (AllyAbility const* ability = BySlot(kit, mods.slot))
                {
                    Add(action.selfMods, ability->selfMods);
                    Add(action.targetMods, ability->targetMods);
                }
                --mods.left;
            }
            state.mods.erase(std::remove_if(state.mods.begin(), state.mods.end(),
                [](RotationState::ActiveMods const& mods) { return mods.left == 0; }), state.mods.end());
        }

        AllyAbility const* Choose(AllyKit const& kit, RotationState const& state, bool ownerHurt)
        {
            if (ownerHurt)
                if (AllyAbility const* heal = Best(kit, state, HealValue))
                    return heal;
            for (AllyAbility const& ability : kit.abilities)
                if (ability.modRounds > 0 && !ModActive(state, ability.slot) && Ready(state, ability))
                    return &ability;
            return Best(kit, state, DamageValue);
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

        RoundAction Advance(AllyKit const& kit, RotationState& state, bool ownerHurt, bool rampAtMax)
        {
            ++state.round;
            RoundAction action;
            ApplyMods(kit, state, action);

            AllyAbility const* cast = nullptr;
            size_t turn = 0;
            if (state.channel)
            {
                cast = BySlot(kit, state.channel->slot);
                turn = state.channel->next++;
                if (!cast || state.channel->next >= cast->cast.size())
                    state.channel.reset();
            }
            else if ((cast = Choose(kit, state, ownerHurt)))
            {
                action.newCast = true;
                state.readyAt[cast->slot] = state.round + cast->cooldown + 1;
                if (cast->cast.size() > 1)
                    state.channel = RotationState::Channel { cast->slot, 1 };
                if (!cast->aura.empty())
                    state.auras.push_back({ cast->slot, 0 });
                if (cast->modRounds > 0)
                    state.mods.push_back({ cast->slot, cast->modRounds });
                action.damagePoints += Ramp(*cast, state, rampAtMax);
            }

            if (cast)
            {
                action.slot = cast->slot;
                action.visualSpell = cast->visualSpell;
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

    RoundAction Step(AllyKit const& kit, RotationState& state, bool ownerHurt)
    {
        return Advance(kit, state, ownerHurt, false);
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
        RotationState state;
        double total = 0;
        for (uint32_t round = 0; round < CalibrationRounds; ++round)
        {
            RoundAction const action = Advance(kit, state, false, true);
            total += ExpectedHitPoints(action.damagePoints, action.selfMods, action.targetMods, action.accuracy);
        }
        return total / CalibrationRounds;
    }
}
