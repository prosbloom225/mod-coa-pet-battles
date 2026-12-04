#ifndef COA_PET_BATTLES_ENGINE_RUNE_TYPES_H
#define COA_PET_BATTLES_ENGINE_RUNE_TYPES_H

#include <array>
#include <cstdint>
#include <map>
#include <string>
#include <utility>
#include <vector>

namespace CoAPetBattles::Engine
{
    enum class RuneStat : uint8_t
    {
        HpFlat = 1,
        HpPct = 2,
        PowFlat = 3,
        PowPct = 4,
        DefPct = 6,
        Spd,
        CritRate,
        CritDmg,
        Res,
        Acc
    };

    inline constexpr std::array<RuneStat, 10> RuneStats = { RuneStat::HpFlat, RuneStat::HpPct, RuneStat::PowFlat,
        RuneStat::PowPct, RuneStat::DefPct, RuneStat::Spd, RuneStat::CritRate, RuneStat::CritDmg, RuneStat::Res,
        RuneStat::Acc };
    inline constexpr double RuneTenth = 0.1;
    inline constexpr double RuneDefenseCap = 75;
    inline constexpr uint8_t RuneGradeCount = 6;
    inline constexpr uint8_t RuneSlotCount = 6;

    namespace RuneSet
    {
        inline constexpr uint8_t Energy = 1;
        inline constexpr uint8_t Fatal = 2;
        inline constexpr uint8_t Blade = 3;
        inline constexpr uint8_t Swift = 4;
        inline constexpr uint8_t Focus = 5;
        inline constexpr uint8_t Guard = 6;
        inline constexpr uint8_t Endure = 7;
        inline constexpr uint8_t Shield = 8;
        inline constexpr uint8_t Revenge = 9;
        inline constexpr uint8_t Will = 10;
        inline constexpr uint8_t Nemesis = 11;
        inline constexpr uint8_t Vampire = 12;
        inline constexpr uint8_t Destroy = 13;
        inline constexpr uint8_t Despair = 14;
        inline constexpr uint8_t Violent = 15;
        inline constexpr uint8_t Rage = 16;
        inline constexpr uint8_t Fight = 17;
        inline constexpr uint8_t Determination = 18;
        inline constexpr uint8_t Enhance = 19;
        inline constexpr uint8_t Accuracy = 20;
        inline constexpr uint8_t Tolerance = 21;
        inline constexpr uint8_t Seal = 22;
        inline constexpr uint8_t Intangible = 23;
    }

    struct RuneMainCurve
    {
        double base = 0;
        double increment = 0;
        int32_t max = 0;
    };

    struct RuneSubRange
    {
        int32_t min = 0;
        int32_t max = 0;
    };

    struct RuneSetDef
    {
        uint8_t id = 0;
        std::string name;
        uint8_t pieces = 0;
        std::string effect;
        double value = 0;
        double chance = 0;
        uint8_t rounds = 0;
        std::string pool;
    };

    struct RuneDropBand
    {
        uint8_t minLevel = 0;
        uint8_t maxLevel = 0;
        bool boss = false;
        uint8_t minGrade = 0;
        uint8_t maxGrade = 0;
        std::array<uint32_t, 5> rarityWeights{};
    };

    struct RuneData
    {
        std::map<std::pair<RuneStat, uint8_t>, RuneMainCurve> main;
        std::map<std::pair<RuneStat, uint8_t>, RuneSubRange> sub;
        std::map<uint8_t, std::vector<RuneStat>> slotMains;
        std::map<uint8_t, RuneSetDef> sets;
        std::vector<RuneDropBand> bands;

        bool Empty() const
        {
            return main.empty() && sub.empty() && slotMains.empty() && sets.empty() && bands.empty();
        }
    };

    struct RuneSettings
    {
        std::array<uint32_t, 6> costBase = { 1, 1, 1, 2, 3, 4 };
        std::array<uint32_t, 6> sellToken = { 1, 1, 2, 3, 4, 5 };
        uint32_t sellPercent = 10;
        uint32_t rodItem = 375250;
        uint32_t rodPerWin = 100;
        uint8_t rodMinEnemyLevel = 20;
        uint32_t storageCap = 500;
        uint32_t innateChance = 50;
        uint32_t intangibleChance = 3;
        bool wildRunes = true;
        uint8_t wildRuneLevelMin = 3;
        uint8_t wildRuneLevelMax = 12;
        uint8_t wildRuneLevelAt20 = 9;
        uint8_t wildRuneLevelAt25 = 12;
        bool bossRunes = true;
    };
}

#endif
