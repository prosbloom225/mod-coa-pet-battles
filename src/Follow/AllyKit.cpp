#include "Follow/AllyKit.h"
#include "Engine/Round.h"
#include "Engine/Rules.h"
#include <algorithm>
#include <set>

namespace CoAPetBattles::Ally
{
    namespace
    {
        std::set<uint16_t> const DamageProps = { 24, 222, 96, 62 };
        std::set<uint16_t> const ApplyProps = { 26, 50, 52, 54, 63, 178, 172 };
        constexpr uint16_t RampProp = 27;
        constexpr uint16_t HealProp = 23;
        constexpr double PermanentRounds = 99;

        RoundYield TurnYield(Engine::Turn const& turn)
        {
            RoundYield yield;
            bool healed = false;
            for (Engine::Fx const& fx : turn.fx)
            {
                if (DamageProps.count(fx.prop))
                    yield.damagePoints += fx.p[0];
                else if (fx.prop == HealProp && !healed)
                {
                    yield.healPoints += fx.p[0];
                    healed = true;
                }
            }
            return yield;
        }

        bool Empty(RoundYield const& yield)
        {
            return yield.damagePoints == 0 && yield.healPoints == 0;
        }

        double Value(Engine::States const& states, char const* key)
        {
            auto const found = states.find(key);
            return found == states.end() ? 0 : found->second;
        }

        bool AddMods(Engine::States const& states, bool self, DamageMods& selfMods, DamageMods& targetMods)
        {
            if (self)
            {
                selfMods.dealtPercent += Value(states, "Mod_DamageDealtPercent");
                selfMods.critChance += Value(states, "Stat_CritChance");
                selfMods.accuracy += Value(states, "Stat_Accuracy");
                return Value(states, "Mod_DamageDealtPercent") != 0 || Value(states, "Stat_CritChance") != 0 ||
                    Value(states, "Stat_Accuracy") != 0;
            }
            targetMods.takenPercent += Value(states, "Mod_DamageTakenPercent");
            targetMods.flatTaken += Value(states, "Add_FlatDamageTaken");
            return Value(states, "Mod_DamageTakenPercent") != 0 || Value(states, "Add_FlatDamageTaken") != 0;
        }

        void AddAura(Engine::Catalog const& catalog, Engine::Fx const& fx, AllyAbility& out)
        {
            uint32_t const rounds = uint32_t(fx.p[2] < 0 ? PermanentRounds : std::max(1.0, fx.p[2]));
            bool const self = Engine::AuraIsSelf(catalog, fx.prop, fx.aura);
            if (Engine::States const* states = catalog.StatesOf(fx.aura))
                if (AddMods(*states, self, out.selfMods, out.targetMods))
                    out.modRounds = std::max(out.modRounds, rounds);

            Engine::AbilityDef const* aura = catalog.Ability(fx.aura);
            if (!aura || aura->main.empty())
                return;
            size_t const count = aura->main.size();
            size_t const ticks = count > 1 ? std::min<size_t>(rounds, count) : rounds;
            std::vector<RoundYield> yields;
            for (size_t r = 0; r < ticks; ++r)
                yields.push_back(TurnYield(aura->main[std::min(r + 1, count) - 1]));
            if (std::all_of(yields.begin(), yields.end(), Empty))
                return;
            if (out.aura.size() < yields.size())
                out.aura.resize(yields.size());
            for (size_t r = 0; r < yields.size(); ++r)
            {
                out.aura[r].damagePoints += yields[r].damagePoints;
                out.aura[r].healPoints += yields[r].healPoints;
            }
        }
    }

    uint32_t DamageSpellFor(int32_t family, bool ranged)
    {
        static constexpr std::array<uint32_t, Engine::Families.size()> MagicSchool = { 0, DamageSpell::Fire, 0,
            DamageSpell::Shadow, 0, DamageSpell::Arcane, DamageSpell::Nature, 0, DamageSpell::Frost, 0 };
        if (family < 0 || size_t(family) >= MagicSchool.size())
            return 0;
        if (MagicSchool[family])
            return MagicSchool[family];
        return ranged ? DamageSpell::PhysicalRanged : DamageSpell::PhysicalMelee;
    }

    std::optional<AllyAbility> ConvertAbility(Engine::Catalog const& catalog, Engine::PetAbility const& ability,
        int32_t slot)
    {
        AllyAbility out;
        out.ability = ability.id;
        out.slot = slot;
        out.visualSpell = ability.vis ? uint32_t(*ability.vis) : 0;
        out.ranged = ability.ranged;
        out.damageSpell = DamageSpellFor(int32_t(ability.family), ability.ranged);
        out.identitySpell = catalog.Identity(ability.name);
        out.cooldown = uint32_t(std::max(0.0, ability.cooldown));
        bool accuracySet = false;
        for (Engine::Turn const& turn : ability.turns)
        {
            out.cast.push_back(TurnYield(turn));
            for (Engine::Fx const& fx : turn.fx)
            {
                if ((DamageProps.count(fx.prop) || fx.prop == RampProp) && !accuracySet)
                {
                    out.accuracy = uint32_t(std::max(0.0, fx.p[1]));
                    accuracySet = true;
                }
                if (fx.prop == RampProp)
                {
                    out.rampStart = fx.p[0];
                    out.rampStep = fx.p[2];
                    out.rampMax = fx.p[3];
                }
                else if (ApplyProps.count(fx.prop))
                    AddAura(catalog, fx, out);
            }
        }

        bool const casts = std::any_of(out.cast.begin(), out.cast.end(), [](RoundYield const& y) { return !Empty(y); });
        if (!casts && out.rampMax <= 0 && out.aura.empty() && out.modRounds == 0)
            return std::nullopt;
        return out;
    }

    bool DealsDamage(AllyAbility const& ability)
    {
        auto const hits = [](RoundYield const& yield) { return yield.damagePoints > 0; };
        return ability.rampMax > 0 || std::any_of(ability.cast.begin(), ability.cast.end(), hits) ||
            std::any_of(ability.aura.begin(), ability.aura.end(), hits);
    }

    void FillMissingVisuals(AllyKit& kit, std::function<bool(uint32_t)> const& usable, uint32_t fallback)
    {
        auto const donor = [&kit, &usable](bool damaging) -> uint32_t
        {
            for (AllyAbility const& ability : kit.abilities)
                if (usable(ability.visualSpell) && (!damaging || DealsDamage(ability)))
                    return ability.visualSpell;
            return 0;
        };
        uint32_t const damageDonor = donor(true);
        uint32_t const anyDonor = donor(false);
        for (AllyAbility& ability : kit.abilities)
        {
            if (usable(ability.visualSpell))
                continue;
            uint32_t const borrowed = DealsDamage(ability) && damageDonor ? damageDonor : anyDonor;
            ability.visualSpell = borrowed ? borrowed : (usable(fallback) ? fallback : 0);
        }
        kit.abilities.erase(std::remove_if(kit.abilities.begin(), kit.abilities.end(),
            [&usable](AllyAbility const& ability) { return !usable(ability.visualSpell); }), kit.abilities.end());
    }

    AllyKit BuildKit(Engine::Catalog const& catalog, Engine::Pet const& pet)
    {
        AllyKit kit;
        for (int32_t slot = 1; slot <= int32_t(pet.abil.size()); ++slot)
            if (Engine::PetAbility const* ability = pet.Ability(slot))
                if (std::optional<AllyAbility> converted = ConvertAbility(catalog, *ability, slot))
                    kit.abilities.push_back(std::move(*converted));
        return kit;
    }
}
