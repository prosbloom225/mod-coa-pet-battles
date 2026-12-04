#include "Engine/RuneBattle.h"
#include "Engine/RuneFactory.h"
#include <algorithm>
#include <cmath>

namespace CoAPetBattles::Engine
{
    namespace
    {
        void SetState(States& states, std::string const& name, double value)
        {
            if (value != 0)
                states[name] = value;
        }

        double RuneState(Pet const& pet, std::string const& name)
        {
            double total = 0;
            for (Aura const& aura : pet.auras)
                if (IsRuneAura(aura.id))
                    total += Get(aura.states, name);
            return total;
        }

        Aura Timed(uint32_t id, std::string const& state, double value, double rounds)
        {
            Aura aura;
            aura.id = id;
            aura.left = rounds;
            aura.states[state] = value;
            return aura;
        }

        void Blocked(std::vector<Event>& events, Side side, int32_t index, Pet const& pet, char const* text)
        {
            Event event { "dodge", {} };
            event.fields["side"] = SideName(side);
            event.fields["idx"] = static_cast<double>(index);
            event.fields["from"] = SideName(side == Side::P ? Side::E : Side::P);
            event.fields["text"] = std::string(text);
            event.fields["hp"] = pet.hp;
            event.fields["max"] = pet.max;
            events.push_back(event);
        }
    }

    bool IsRuneAura(uint32_t id)
    {
        return id >= RuneAuraId && id <= RuneAuraLast;
    }

    std::string RuneAuraName(uint32_t id)
    {
        switch (id)
        {
            case RuneShieldAuraId: return "Shield";
            case RuneWillAuraId: return "Will";
            case RuneStunAuraId: return "Despair";
            case RuneStunImmuneAuraId: return "Despair Immunity";
            case RuneSealAuraId: return "Seal";
            default: return "Runes";
        }
    }

    std::string RuneSetState(uint8_t set)
    {
        return "Rune_Set_" + std::to_string(set);
    }

    bool HasRuneSet(Pet const& pet, uint8_t set)
    {
        return RuneState(pet, RuneSetState(set)) > 0;
    }

    double RuneSetValue(Pet const& pet, uint8_t set)
    {
        return RuneState(pet, RuneSetState(set) + "_Value");
    }

    double RuneSetChance(Pet const& pet, uint8_t set)
    {
        return RuneState(pet, RuneSetState(set) + "_Chance");
    }

    double RuneSetRounds(Pet const& pet, uint8_t set)
    {
        return RuneState(pet, RuneSetState(set) + "_Rounds");
    }

    bool PassiveActive(Pet const& pet)
    {
        return RuneState(pet, RuneSealedState) <= 0;
    }

    TeamRuneAura SumTeam(std::vector<PetRuneBonus> const& bonuses)
    {
        TeamRuneAura team;
        for (PetRuneBonus const& bonus : bonuses)
        {
            team.powerPct += bonus.team.powerPct;
            team.defensePct += bonus.team.defensePct;
            team.healthPct += bonus.team.healthPct;
            team.accuracy += bonus.team.accuracy;
            team.resist += bonus.team.resist;
        }
        return team;
    }

    void ApplyRunes(Pet& pet, PetRuneBonus const& bonus, TeamRuneAura const& team)
    {
        if (bonus.Empty() && team.Empty())
            return;
        Stats const base { pet.baseMax, pet.power, pet.speed };
        Stats const runed = ApplyStats(base, bonus, team);
        pet.runeHealth = base.health > 0 ? runed.health / base.health : 1;
        bool const alive = pet.hp > 0;
        pet.baseMax = runed.health;
        pet.max = runed.health;
        pet.hp = std::min(pet.max, std::floor(pet.hp * pet.runeHealth + 0.5));
        if (alive)
            pet.hp = std::max(1.0, pet.hp);
        pet.power = runed.power;
        pet.speed = runed.speed;

        Aura aura;
        aura.id = RuneAuraId;
        aura.left = 99;
        aura.perm = true;
        SetState(aura.states, "Stat_CritChance", bonus.critChance);
        SetState(aura.states, RuneCritDamageState, bonus.critDamage);
        SetState(aura.states, "Stat_Accuracy", bonus.accuracy + team.accuracy);
        SetState(aura.states, "Mod_DamageTakenPercent", DamageTakenState(bonus.defensePct + team.defensePct));
        SetState(aura.states, RuneResistState, bonus.resist + team.resist);
        for (uint8_t set : bonus.specialSets)
            aura.states[RuneSetState(set)] = 1;
        for (RuneSetDef const& def : bonus.specialDefs)
        {
            SetState(aura.states, RuneSetState(def.id) + "_Value", def.value);
            SetState(aura.states, RuneSetState(def.id) + "_Chance", def.chance);
            SetState(aura.states, RuneSetState(def.id) + "_Rounds", def.rounds);
        }
        pet.auras.push_back(aura);
    }

    void ApplyTeamRunes(std::vector<Pet>& team)
    {
        std::vector<Aura> shields;
        for (Pet const& wearer : team)
            if (HasRuneSet(wearer, RuneSet::Shield))
                shields.push_back(Timed(RuneShieldAuraId, RuneAbsorbState,
                    std::floor(wearer.max * RuneSetValue(wearer, RuneSet::Shield) / 100),
                    std::max(1.0, RuneSetRounds(wearer, RuneSet::Shield))));
        for (Pet& pet : team)
        {
            for (Aura const& shield : shields)
                pet.auras.push_back(shield);
            if (HasRuneSet(pet, RuneSet::Will))
                pet.auras.push_back(Timed(RuneWillAuraId, RuneImmuneState, 1,
                    std::max(1.0, RuneSetRounds(pet, RuneSet::Will))));
        }
    }

    uint32_t SavedHealth(Pet const& pet)
    {
        if (pet.runeHealth == 1 || pet.hp <= 0)
            return static_cast<uint32_t>(pet.hp);
        return static_cast<uint32_t>(std::max(1.0, std::floor(pet.hp / pet.runeHealth + 0.5)));
    }

    void ApplyWildRunes(std::vector<Pet>& team, RuneData const& data, RuneSettings const& settings, Rng& rng)
    {
        if (data.Empty() || !settings.wildRunes)
            return;
        std::vector<PetRuneBonus> bonuses;
        for (Pet const& pet : team)
        {
            std::vector<Rune> const build = RollWildBuild(data, settings, uint8_t(pet.level), rng);
            std::vector<Rune const*> worn;
            for (Rune const& rune : build)
                worn.push_back(&rune);
            bonuses.push_back(ComputeBonus(data, settings, worn));
        }
        TeamRuneAura const shared = SumTeam(bonuses);
        for (size_t i = 0; i < team.size(); ++i)
            ApplyRunes(team[i], bonuses[i], shared);
        ApplyTeamRunes(team);
    }

    void ApplyBossRunes(Pet& boss, RuneData const& data, RuneSettings const& settings, uint32_t bossEntry)
    {
        if (!settings.bossRunes)
            return;
        std::vector<Rune> const build = BuildBossRunes(data, settings, bossEntry);
        if (build.empty())
            return;
        std::vector<Rune const*> worn;
        for (Rune const& rune : build)
            worn.push_back(&rune);
        ApplyRunes(boss, ComputeBonus(data, settings, worn), {});
        std::vector<Pet> team { boss };
        ApplyTeamRunes(team);
        boss.auras = std::move(team.front().auras);
    }

    bool WearsRunes(Pet const& pet)
    {
        return std::any_of(pet.auras.begin(), pet.auras.end(),
            [](Aura const& aura) { return aura.id == RuneAuraId; });
    }

    double AbsorbDamage(Pet& target, double damage)
    {
        for (Aura& aura : target.auras)
        {
            if (damage <= 0)
                break;
            if (aura.id != RuneShieldAuraId)
                continue;
            double& left = aura.states[RuneAbsorbState];
            double const taken = std::min(left, damage);
            left -= taken;
            damage -= taken;
        }
        return damage;
    }

    bool RuneBlocksAura(Battle& battle, std::vector<Event>& events, Side side, int32_t index, Pet const& source)
    {
        Pet const& pet = battle.At(side, index);
        if (RuneState(pet, RuneImmuneState) > 0)
        {
            Blocked(events, side, index, pet, "Immune!");
            return true;
        }
        double const resistance = RuneState(pet, RuneResistState);
        if (resistance <= 0)
            return false;
        double const resist = resistance - Mod(&battle, source, "Stat_Accuracy");
        if (resist > 0 && battle.rng->Roll(1, 100) <= resist)
        {
            Blocked(events, side, index, pet, "Resisted!");
            return true;
        }
        return false;
    }

    void RuneAura(Battle& battle, Side side, Pet& pet, uint32_t id, std::string const& state, double rounds)
    {
        Aura aura = Timed(id, state, 1, std::max(1.0, rounds));
        if (battle.acted[static_cast<size_t>(side)])
            aura.skip = battle.round;
        pet.auras.push_back(aura);
    }
}
