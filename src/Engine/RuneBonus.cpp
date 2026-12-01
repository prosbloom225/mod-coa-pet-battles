#include "Engine/RuneBonus.h"
#include "Engine/RuneFactory.h"
#include <algorithm>
#include <cmath>
#include <map>

namespace CoAPetBattles::Engine
{
    namespace
    {
        double Whole(double value)
        {
            return std::floor(value + 1e-9);
        }

        void AddStat(PetRuneBonus& bonus, RuneSettings const& s, RuneStat stat, double value, double levelShare)
        {
            switch (stat)
            {
                case RuneStat::HpFlat: bonus.healthFlat += value / s.swHp * s.k * s.petHealth * levelShare; break;
                case RuneStat::HpPct: bonus.healthPct += value * s.k; break;
                case RuneStat::AtkFlat: bonus.powerFlat += value / s.swAtk * s.k * s.petPower * levelShare; break;
                case RuneStat::AtkPct: bonus.powerPct += value * s.k; break;
                case RuneStat::DefFlat: bonus.defensePct += value / s.swDef * s.k * 100; break;
                case RuneStat::DefPct: bonus.defensePct += value * s.k; break;
                case RuneStat::Spd: bonus.speedFlat += value / s.swSpd * s.k * s.petSpeed * levelShare; break;
                case RuneStat::CritRate: bonus.critChance += value * s.k; break;
                case RuneStat::CritDmg: bonus.critDamage += value * s.k; break;
                case RuneStat::Res: bonus.resist += value * s.k; break;
                case RuneStat::Acc: bonus.accuracy += value * s.k; break;
            }
        }

        void AddStatSet(PetRuneBonus& bonus, uint8_t set, double value)
        {
            switch (set)
            {
                case RuneSet::Energy: bonus.healthPct += value; break;
                case RuneSet::Fatal: bonus.powerPct += value; break;
                case RuneSet::Blade: bonus.critChance += value; break;
                case RuneSet::Swift: bonus.speedPct += value; break;
                case RuneSet::Focus: bonus.accuracy += value; break;
                case RuneSet::Guard: bonus.defensePct += value; break;
                case RuneSet::Endure: bonus.resist += value; break;
                case RuneSet::Rage: bonus.critDamage += value; break;
                default: break;
            }
        }

        void AddTeamSet(TeamRuneAura& team, uint8_t set, double value)
        {
            switch (set)
            {
                case RuneSet::Fight: team.powerPct += value; break;
                case RuneSet::Determination: team.defensePct += value; break;
                case RuneSet::Enhance: team.healthPct += value; break;
                case RuneSet::Accuracy: team.accuracy += value; break;
                case RuneSet::Tolerance: team.resist += value; break;
                default: break;
            }
        }
    }

    bool TeamRuneAura::Empty() const
    {
        return powerPct == 0 && defensePct == 0 && healthPct == 0 && accuracy == 0 && resist == 0;
    }

    bool PetRuneBonus::Empty() const
    {
        return healthFlat == 0 && healthPct == 0 && powerFlat == 0 && powerPct == 0 && speedFlat == 0 &&
            speedPct == 0 && defensePct == 0 && critChance == 0 && critDamage == 0 && accuracy == 0 && resist == 0 &&
            specialSets.empty() && team.Empty();
    }

    std::vector<uint8_t> ActiveSets(RuneData const& data, std::vector<Rune const*> const& equipped)
    {
        std::map<uint8_t, uint32_t> counts;
        uint32_t wildcards = 0;
        for (Rune const* rune : equipped)
        {
            auto const set = data.sets.find(rune->set);
            if (set == data.sets.end() || set->second.pieces == 0)
                continue;
            if (set->second.effect == "wildcard")
                ++wildcards;
            else
                ++counts[rune->set];
        }
        std::vector<uint8_t> active;
        std::vector<std::pair<uint8_t, uint8_t>> almost;
        for (auto const& [id, count] : counts)
        {
            uint8_t const pieces = data.sets.at(id).pieces;
            for (uint32_t i = 0; i < count / pieces; ++i)
                active.push_back(id);
            if (count % pieces == uint32_t(pieces - 1))
                almost.emplace_back(pieces, id);
        }
        std::stable_sort(almost.begin(), almost.end(), [](auto const& a, auto const& b) { return a.first > b.first; });
        for (auto const& [pieces, id] : almost)
        {
            if (wildcards == 0)
                break;
            --wildcards;
            active.push_back(id);
        }
        std::sort(active.begin(), active.end());
        return active;
    }

    PetRuneBonus ComputeBonus(RuneData const& data, RuneSettings const& settings,
        std::vector<Rune const*> const& equipped, double petLevel)
    {
        PetRuneBonus bonus;
        double const levelShare = std::clamp(petLevel, 1.0, RuneReferenceLevel) / RuneReferenceLevel;
        for (Rune const* rune : equipped)
        {
            AddStat(bonus, settings, rune->main, MainValue(data, rune->main, rune->grade, rune->level), levelShare);
            if (rune->innate)
                AddStat(bonus, settings, rune->innate->stat, rune->innate->value, levelShare);
            for (RuneSub const& sub : rune->subs)
                AddStat(bonus, settings, sub.stat, sub.value, levelShare);
        }
        for (uint8_t id : ActiveSets(data, equipped))
        {
            RuneSetDef const& set = data.sets.at(id);
            if (set.effect == "stat")
                AddStatSet(bonus, id, set.value * settings.k);
            else if (set.effect == "team")
                AddTeamSet(bonus.team, id, set.value * settings.k);
            else if (set.effect != "none" && set.effect != "wildcard" &&
                std::find(bonus.specialSets.begin(), bonus.specialSets.end(), id) == bonus.specialSets.end())
            {
                bonus.specialSets.push_back(id);
                bonus.specialDefs.push_back(set);
            }
        }
        return bonus;
    }

    Stats ApplyStats(Stats base, PetRuneBonus const& bonus, TeamRuneAura const& team)
    {
        Stats result;
        result.health = Whole(base.health * (1 + (bonus.healthPct + team.healthPct) / 100) + bonus.healthFlat);
        result.power = Whole(base.power * (1 + (bonus.powerPct + team.powerPct) / 100) + bonus.powerFlat);
        result.speed = Whole(base.speed * (1 + bonus.speedPct / 100) + bonus.speedFlat);
        return result;
    }

    double DamageTakenState(double defensePct)
    {
        if (defensePct <= 0)
            return 0;
        return -(1 - 1 / (1 + defensePct / 100)) * 100;
    }
}
