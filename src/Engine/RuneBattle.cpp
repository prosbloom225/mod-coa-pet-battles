#include "Engine/RuneBattle.h"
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
    }

    std::string RuneSetState(uint8_t set)
    {
        return "Rune_Set_" + std::to_string(set);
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
        pet.auras.push_back(aura);
    }

    uint32_t SavedHealth(Pet const& pet)
    {
        if (pet.runeHealth == 1 || pet.hp <= 0)
            return static_cast<uint32_t>(pet.hp);
        return static_cast<uint32_t>(std::max(1.0, std::floor(pet.hp / pet.runeHealth + 0.5)));
    }
}
