#include "PetBattleData.h"
#include <gtest/gtest.h>
#include <algorithm>

using namespace CoAPetBattles;
using Engine::RuneStat;

namespace
{
    constexpr std::array<RuneStat, 11> AllStats = { RuneStat::HpFlat, RuneStat::HpPct, RuneStat::AtkFlat,
        RuneStat::AtkPct, RuneStat::DefFlat, RuneStat::DefPct, RuneStat::Spd, RuneStat::CritRate, RuneStat::CritDmg,
        RuneStat::Res, RuneStat::Acc };

    DataSet CompleteRuneData()
    {
        DataSet data;
        for (RuneStat stat : AllStats)
            for (uint8_t grade = 1; grade <= 6; ++grade)
            {
                data.runes.main[{ stat, grade }] = { 1.0, 1.0, 18 };
                data.runes.sub[{ stat, grade }] = { 1, 2 };
            }
        data.runes.slotMains[1] = { RuneStat::AtkFlat };
        data.runes.slotMains[2] = { RuneStat::AtkPct, RuneStat::Spd };
        data.runes.slotMains[3] = { RuneStat::DefFlat };
        data.runes.slotMains[4] = { RuneStat::CritRate };
        data.runes.slotMains[5] = { RuneStat::HpFlat };
        data.runes.slotMains[6] = { RuneStat::Acc };
        data.runes.sets[1] = { 1, "Energy", 2, "stat", 15, 0, 0, "wild" };
        data.runes.sets[2] = { 2, "Fatal", 4, "stat", 35, 0, 0, "wild" };
        data.runes.sets[23] = { 23, "Intangible", 1, "wildcard", 0, 0, 0, "boss" };
        data.runes.bands = { { 1, 25, false, 1, 6, { 35, 30, 20, 11, 4 } }, { 25, 25, true, 6, 6, { 0, 0, 40, 40, 20 } } };
        return data;
    }

    size_t RuneErrors(DataSet const& data)
    {
        Report const report = Validate(data, [](uint32_t) { return true; });
        return size_t(std::count_if(report.errors.begin(), report.errors.end(),
            [](std::string const& error) { return error.find("rune") != std::string::npos; }));
    }
}

TEST(CoAPetBattlesRunes, ValidateAcceptsCompleteRuneData)
{
    EXPECT_EQ(RuneErrors(CompleteRuneData()), 0u);
}

TEST(CoAPetBattlesRunes, ValidateAllowsMissingRuneData)
{
    EXPECT_EQ(RuneErrors(DataSet()), 0u);
}

TEST(CoAPetBattlesRunes, ValidateRejectsSetWithoutPieces)
{
    DataSet data = CompleteRuneData();
    data.runes.sets[2].pieces = 3;
    EXPECT_EQ(RuneErrors(data), 1u);
}

TEST(CoAPetBattlesRunes, ValidateRejectsSlotWithoutMains)
{
    DataSet data = CompleteRuneData();
    data.runes.slotMains.erase(4);
    EXPECT_EQ(RuneErrors(data), 1u);
}

TEST(CoAPetBattlesRunes, ValidateRejectsMissingCurve)
{
    DataSet data = CompleteRuneData();
    data.runes.main.erase({ RuneStat::Spd, 6 });
    data.runes.sub.erase({ RuneStat::Res, 3 });
    EXPECT_EQ(RuneErrors(data), 2u);
}

TEST(CoAPetBattlesRunes, ParseGradeListReadsSixWholeNumbers)
{
    std::optional<std::array<uint32_t, 6>> const parsed = ParseGradeList("1 1 1 2 3 4");
    ASSERT_TRUE(parsed.has_value());
    EXPECT_EQ(*parsed, (std::array<uint32_t, 6> { 1, 1, 1, 2, 3, 4 }));
    EXPECT_FALSE(ParseGradeList("1 2 3").has_value());
    EXPECT_FALSE(ParseGradeList("1 2 3 4 5 x").has_value());
    EXPECT_FALSE(ParseGradeList("1 2 3 4 5 6 7").has_value());
}

TEST(CoAPetBattlesRunes, ValidateRejectsBandOutsideGrades)
{
    DataSet data = CompleteRuneData();
    data.runes.bands[0].maxGrade = 7;
    EXPECT_EQ(RuneErrors(data), 1u);
}
