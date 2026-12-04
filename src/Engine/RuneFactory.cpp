#include "Engine/RuneFactory.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <string>

namespace CoAPetBattles::Engine
{
    namespace
    {
        size_t GradeIndex(uint8_t grade)
        {
            return size_t(std::clamp<uint8_t>(grade, 1, RuneGradeCount)) - 1;
        }

        bool SlotForbids(uint8_t slot, RuneStat stat)
        {
            if (slot == 1)
                return stat == RuneStat::DefPct;
            if (slot == 3)
                return stat == RuneStat::PowFlat || stat == RuneStat::PowPct;
            return false;
        }

        std::vector<RuneStat> FreeSubStats(Rune const& rune)
        {
            std::vector<RuneStat> stats;
            for (RuneStat const stat : RuneStats)
            {
                if (stat == rune.main || SlotForbids(rune.slot, stat) || (rune.innate && rune.innate->stat == stat))
                    continue;
                if (std::any_of(rune.subs.begin(), rune.subs.end(),
                    [stat](RuneSub const& s) { return s.stat == stat; }))
                    continue;
                stats.push_back(stat);
            }
            return stats;
        }

        int32_t RollValue(RuneData const& data, RuneStat stat, uint8_t grade, Rng& rng)
        {
            auto const range = data.sub.find({ stat, grade });
            if (range == data.sub.end())
                return 0;
            return rng.Roll(range->second.min, range->second.max);
        }

        template<typename T>
        T const& Pick(std::vector<T> const& items, Rng& rng)
        {
            return items[size_t(rng.Roll(0, int32_t(items.size()) - 1))];
        }

        RuneDropBand const* FindBand(RuneData const& data, uint8_t level, bool boss)
        {
            RuneDropBand const* nearest = nullptr;
            for (RuneDropBand const& band : data.bands)
            {
                if (band.boss != boss)
                    continue;
                if (boss || (level >= band.minLevel && level <= band.maxLevel))
                    return &band;
                if (!nearest || (level > band.maxLevel && band.maxLevel > nearest->maxLevel) ||
                    (level < band.minLevel && band.minLevel < nearest->minLevel))
                    nearest = &band;
            }
            return nearest;
        }

        uint8_t RollRarity(RuneDropBand const& band, Rng& rng)
        {
            uint32_t total = 0;
            for (uint32_t weight : band.rarityWeights)
                total += weight;
            if (total == 0)
                return 0;
            int32_t roll = rng.Roll(1, int32_t(total));
            for (size_t rarity = 0; rarity < band.rarityWeights.size(); ++rarity)
            {
                if (roll <= int32_t(band.rarityWeights[rarity]))
                    return uint8_t(rarity);
                roll -= int32_t(band.rarityWeights[rarity]);
            }
            return 0;
        }

        uint8_t RollSet(RuneData const& data, RuneSettings const& settings, bool boss, Rng& rng)
        {
            std::string const pool = boss ? "boss" : "wild";
            std::vector<uint8_t> sets;
            for (auto const& [id, set] : data.sets)
                if (set.pool == pool && set.effect != "wildcard")
                    sets.push_back(id);
            if (boss && data.sets.contains(RuneSet::Intangible) &&
                rng.Roll(1, 100) <= int32_t(settings.intangibleChance))
                return RuneSet::Intangible;
            return sets.empty() ? 0 : Pick(sets, rng);
        }

        void AddSub(RuneData const& data, Rune& rune, Rng& rng)
        {
            std::vector<RuneStat> const free = FreeSubStats(rune);
            if (free.empty())
                return;
            RuneStat const stat = Pick(free, rng);
            rune.subs.push_back({ stat, RollValue(data, stat, rune.grade, rng), 1 });
        }

        bool AddBossSub(RuneData const& data, Rune& rune, RuneStat stat)
        {
            auto const range = data.sub.find({ stat, rune.grade });
            if (range == data.sub.end() || SlotForbids(rune.slot, stat) || stat == rune.main ||
                std::any_of(rune.subs.begin(), rune.subs.end(),
                    [stat](RuneSub const& sub) { return sub.stat == stat; }))
                return false;
            rune.subs.push_back({ stat, (range->second.min + range->second.max) / 2, 1 });
            return true;
        }

        Rune MakeBossRune(RuneData const& data, uint8_t slot, RuneStat main, uint8_t set,
            std::array<RuneStat, 4> const& subs)
        {
            Rune rune;
            rune.slot = slot;
            rune.grade = RuneGradeCount;
            rune.level = RuneMaxLevel;
            rune.main = main;
            rune.set = set;
            for (RuneStat stat : subs)
                AddBossSub(data, rune, stat);
            for (RuneStat stat : RuneStats)
            {
                if (rune.subs.size() == RuneMaxSubs)
                    break;
                AddBossSub(data, rune, stat);
            }
            return rune;
        }
    }

    int32_t MainValue(RuneData const& data, RuneStat stat, uint8_t grade, uint8_t level)
    {
        auto const curve = data.main.find({ stat, grade });
        if (curve == data.main.end())
            return 0;
        if (level >= RuneMaxLevel)
            return curve->second.max;
        return int32_t(std::floor(curve->second.base + level * curve->second.increment + 1e-4));
    }

    uint8_t Rarity(Rune const& rune)
    {
        return uint8_t(std::min<size_t>(rune.subs.size(), RuneMaxSubs));
    }

    Rune RollRune(RuneData const& data, RuneSettings const& settings, uint8_t highestEnemyLevel, bool boss, Rng& rng)
    {
        return RollRuneIn(data, settings, highestEnemyLevel, boss, std::nullopt, rng);
    }

    std::vector<Rune> RollWildBuild(RuneData const& data, RuneSettings const& settings, uint8_t level, Rng& rng)
    {
        std::vector<Rune> build;
        for (uint8_t slot = 1; slot <= RuneSlotCount; ++slot)
        {
            Rune rune = RollRuneIn(data, settings, level, false, slot, rng);
            if (!rune.grade)
                continue;
            uint8_t const low = std::min(settings.wildRuneLevelMin, settings.wildRuneLevelMax);
            uint8_t const high = std::max(settings.wildRuneLevelMin, settings.wildRuneLevelMax);
            uint8_t const ordinaryHigh = std::min<uint8_t>(RuneMaxLevel, high);
            uint8_t const start = std::clamp<uint8_t>(level, 20, 25);
            uint8_t const lowCap = std::min(settings.wildRuneLevelAt20, settings.wildRuneLevelAt25);
            uint8_t const highCap = std::max(settings.wildRuneLevelAt20, settings.wildRuneLevelAt25);
            uint8_t const cap = uint8_t(settings.wildRuneLevelAt20 +
                (int16_t(settings.wildRuneLevelAt25) - settings.wildRuneLevelAt20) * (start - 20) / 5);
            int32_t const rollLow = std::min(low, ordinaryHigh);
            uint8_t const rollHigh = std::clamp(std::clamp(cap, lowCap, highCap),
                uint8_t(rollLow), ordinaryHigh);
            uint8_t const target = std::min<uint8_t>(RuneMaxLevel, uint8_t(rng.Roll(rollLow, rollHigh)));
            while (rune.level < target && PowerUpOnce(data, rune, rng))
            {
            }
            build.push_back(std::move(rune));
        }
        return build;
    }

    std::vector<Rune> BuildBossRunes(RuneData const& data, RuneSettings const&, uint32_t bossEntry)
    {
        std::vector<Rune> build;
        if (data.Empty())
            return build;
        std::array<RuneStat, 4> const hpSubs = { RuneStat::HpPct, RuneStat::Res, RuneStat::Acc, RuneStat::HpFlat };
        std::array<RuneStat, 4> const damageSubs = { RuneStat::PowPct, RuneStat::CritRate, RuneStat::CritDmg,
            RuneStat::Spd };
        std::array<RuneStat, 4> const speedSubs = { RuneStat::Spd, RuneStat::PowPct, RuneStat::CritRate,
            RuneStat::Acc };
        uint8_t const archetype = uint8_t(bossEntry % 3);
        std::array<uint8_t, RuneSlotCount> const defensiveSets = { RuneSet::Energy, RuneSet::Energy,
            RuneSet::Will, RuneSet::Will, RuneSet::Guard, RuneSet::Guard };
        std::array<uint8_t, RuneSlotCount> const offensiveSets = { RuneSet::Rage, RuneSet::Rage,
            RuneSet::Vampire, RuneSet::Vampire, RuneSet::Destroy, RuneSet::Destroy };
        std::array<uint8_t, RuneSlotCount> const utilitySets = { RuneSet::Swift, RuneSet::Swift,
            RuneSet::Seal, RuneSet::Seal, RuneSet::Fight, RuneSet::Fight };
        for (uint8_t slot = 1; slot <= RuneSlotCount; ++slot)
        {
            RuneStat main = slot == 1 ? RuneStat::PowFlat : RuneStat::HpPct;
            std::array<RuneStat, 4> const* subs = &hpSubs;
            uint8_t set = defensiveSets[slot - 1];
            if (archetype == 1)
            {
                set = offensiveSets[slot - 1];
                subs = &damageSubs;
                if (slot == 2 || slot == 4 || slot == 6)
                    main = RuneStat::PowPct;
            }
            else if (archetype == 2)
            {
                set = utilitySets[slot - 1];
                subs = &speedSubs;
                if (slot == 2 || slot == 4 || slot == 6)
                    main = RuneStat::Spd;
            }
            build.push_back(MakeBossRune(data, slot, main, set, *subs));
        }
        return build;
    }

    Rune RollRuneIn(RuneData const& data, RuneSettings const& settings, uint8_t highestEnemyLevel, bool boss,
        std::optional<uint8_t> slot, Rng& rng)
    {
        Rune rune;
        RuneDropBand const* band = FindBand(data, highestEnemyLevel, boss);
        if (!band)
            return rune;
        rune.grade = uint8_t(rng.Roll(band->minGrade, band->maxGrade));
        uint8_t const rarity = RollRarity(*band, rng);
        rune.slot = slot ? *slot : uint8_t(rng.Roll(1, RuneSlotCount));
        auto const mains = data.slotMains.find(rune.slot);
        if (mains != data.slotMains.end() && !mains->second.empty())
            rune.main = Pick(mains->second, rng);
        rune.set = RollSet(data, settings, boss, rng);
        if (rng.Roll(1, 100) <= int32_t(settings.innateChance))
        {
            std::vector<RuneStat> const free = FreeSubStats(rune);
            if (!free.empty())
            {
                RuneStat const stat = Pick(free, rng);
                rune.innate = RuneSub { stat, RollValue(data, stat, rune.grade, rng), 1 };
            }
        }
        for (uint8_t i = 0; i < rarity; ++i)
            AddSub(data, rune, rng);
        return rune;
    }

    bool PowerUpOnce(RuneData const& data, Rune& rune, Rng& rng)
    {
        if (rune.level >= RuneMaxLevel)
            return false;
        ++rune.level;
        if (rune.level % 3 != 0 || rune.level > 12)
            return true;
        if (rune.subs.size() < RuneMaxSubs)
            AddSub(data, rune, rng);
        else
        {
            RuneSub& sub = rune.subs[size_t(rng.Roll(0, int32_t(rune.subs.size()) - 1))];
            sub.value += RollValue(data, sub.stat, rune.grade, rng);
            ++sub.rolls;
        }
        return true;
    }

    uint32_t StepCost(RuneSettings const& settings, uint8_t grade, uint8_t toLevel)
    {
        return uint32_t(toLevel) * settings.costBase[GradeIndex(grade)];
    }

    uint32_t SpentTo(RuneSettings const& settings, uint8_t grade, uint8_t level)
    {
        uint32_t spent = 0;
        for (uint8_t step = 1; step <= std::min(level, RuneMaxLevel); ++step)
            spent += StepCost(settings, grade, step);
        return spent;
    }

    uint32_t SellValue(RuneSettings const& settings, Rune const& rune)
    {
        return SpentTo(settings, rune.grade, rune.level) * settings.sellPercent / 100 +
            settings.sellToken[GradeIndex(rune.grade)];
    }

    std::string RuneTitle(RuneData const& data, Rune const& rune)
    {
        static std::array<char const*, 11> const prefixes = { "Strong", "Tenacious", "Ferocious",
            "Powerful", "Sturdy", "Durable", "Quick", "Fatal", "Cruel", "Resistant", "Intricate" };
        std::string title;
        if (rune.level > 0)
            title += "+" + std::to_string(rune.level) + " ";
        uint8_t const innate = rune.innate ? uint8_t(rune.innate->stat) : 0;
        if (innate >= 1 && innate <= prefixes.size())
            title += std::string(prefixes[innate - 1]) + " ";
        auto const set = data.sets.find(rune.set);
        title += (set == data.sets.end() ? std::string("Unknown") : set->second.name) + " Rune (" +
            std::to_string(rune.slot) + ")";
        return title;
    }
}
