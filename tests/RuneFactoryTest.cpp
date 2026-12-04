#include "Engine/RuneFactory.h"
#include "Engine/RuneBonus.h"
#include "RuneFixture.h"
#include <gtest/gtest.h>
#include <algorithm>
#include <set>

using namespace CoAPetBattles;
using namespace CoAPetBattles::Engine;

namespace
{
    RuneData const& Data()
    {
        static RuneData const data = Testing::LoadRuneData();
        return data;
    }

    RuneSettings const Settings;

    bool Restricted(uint8_t slot, RuneStat stat)
    {
        if (slot == 1)
            return stat == RuneStat::DefPct;
        if (slot == 3)
            return stat == RuneStat::PowFlat || stat == RuneStat::PowPct;
        return false;
    }

    Rune Fresh(uint8_t grade, uint8_t rarity)
    {
        SeededRng rng(7);
        for (int tries = 0; tries < 100000; ++tries)
        {
            Rune rune = RollRune(Data(), Settings, grade >= 5 ? 22 : 1, false, rng);
            if (rune.grade == grade && Rarity(rune) == rarity)
                return rune;
        }
        ADD_FAILURE() << "no " << int(grade) << "-star rune of rarity " << int(rarity) << " rolled";
        return Rune();
    }
}

TEST(CoAPetBattlesRunes, RuneDataFixtureLoads)
{
    EXPECT_EQ(Data().main.size(), 60u);
    EXPECT_EQ(Data().sets.size(), 23u);
}

TEST(CoAPetBattlesRunes, MainValueIsInTenthsOfPetUnits)
{
    EXPECT_EQ(MainValue(Data(), RuneStat::PowPct, 6, 0), 40);
    EXPECT_EQ(MainValue(Data(), RuneStat::PowPct, 6, 14), 191);
    EXPECT_EQ(MainValue(Data(), RuneStat::PowPct, 6, 15), 227);
    EXPECT_EQ(MainValue(Data(), RuneStat::HpFlat, 6, 9), 786);
    EXPECT_EQ(MainValue(Data(), RuneStat::Spd, 3, 3), 63);
}

TEST(CoAPetBattlesRunes, CostsAreLevelTimesBase)
{
    EXPECT_EQ(StepCost(Settings, 6, 9), 36u);
    EXPECT_EQ(SpentTo(Settings, 6, 9), 180u);
    EXPECT_EQ(SpentTo(Settings, 6, 15), 480u);
    EXPECT_EQ(SpentTo(Settings, 1, 15), 120u);
    EXPECT_EQ(SpentTo(Settings, 5, 9), 135u);
    EXPECT_EQ(SpentTo(Settings, 6, 0), 0u);
}

TEST(CoAPetBattlesRunes, SellRefundsTenPercentPlusToken)
{
    Rune rune;
    rune.grade = 6;
    EXPECT_EQ(SellValue(Settings, rune), 5u);
    rune.level = 9;
    EXPECT_EQ(SellValue(Settings, rune), 23u);
    rune.level = 15;
    EXPECT_EQ(SellValue(Settings, rune), 53u);
    rune.grade = 1;
    rune.level = 0;
    EXPECT_EQ(SellValue(Settings, rune), 1u);
}

TEST(CoAPetBattlesRunes, RolledRunesObeySlotAndSubRules)
{
    SeededRng rng(20261201);
    std::set<uint8_t> grades;
    for (int i = 0; i < 20000; ++i)
    {
        Rune const rune = RollRune(Data(), Settings, 22, false, rng);
        grades.insert(rune.grade);
        ASSERT_TRUE(rune.grade == 5 || rune.grade == 6);
        ASSERT_TRUE(rune.slot >= 1 && rune.slot <= 6);
        auto const& mains = Data().slotMains.at(rune.slot);
        ASSERT_NE(std::find(mains.begin(), mains.end(), rune.main), mains.end());
        if (rune.slot == 1)
            ASSERT_EQ(rune.main, RuneStat::PowFlat);
        RuneSetDef const& set = Data().sets.at(rune.set);
        ASSERT_EQ(set.pool, "wild");
        ASSERT_LE(rune.subs.size(), 4u);
        std::set<RuneStat> seen { rune.main };
        if (rune.innate)
        {
            ASSERT_TRUE(seen.insert(rune.innate->stat).second);
            ASSERT_FALSE(Restricted(rune.slot, rune.innate->stat));
            RuneSubRange const& range = Data().sub.at({ rune.innate->stat, rune.grade });
            ASSERT_TRUE(rune.innate->value >= range.min && rune.innate->value <= range.max);
        }
        for (RuneSub const& sub : rune.subs)
        {
            ASSERT_NE(uint8_t(sub.stat), 5);
            ASSERT_TRUE(seen.insert(sub.stat).second);
            ASSERT_FALSE(Restricted(rune.slot, sub.stat));
            ASSERT_EQ(sub.rolls, 1);
            RuneSubRange const& range = Data().sub.at({ sub.stat, rune.grade });
            ASSERT_TRUE(sub.value >= range.min && sub.value <= range.max);
        }
    }
    EXPECT_EQ(grades.size(), 2u);
}

TEST(CoAPetBattlesRunes, BandsFollowEnemyLevel)
{
    SeededRng rng(3);
    for (int i = 0; i < 500; ++i)
    {
        uint8_t const low = RollRune(Data(), Settings, 3, false, rng).grade;
        EXPECT_TRUE(low == 1 || low == 2);
        uint8_t const mid = RollRune(Data(), Settings, 12, false, rng).grade;
        EXPECT_TRUE(mid == 3 || mid == 4);
        Rune const boss = RollRune(Data(), Settings, 25, true, rng);
        EXPECT_EQ(boss.grade, 6);
        EXPECT_GE(Rarity(boss), 2);
        EXPECT_EQ(Data().sets.at(boss.set).pool, "boss");
    }
}

TEST(CoAPetBattlesRunes, OnlyBossesDropIntangible)
{
    SeededRng rng(11);
    int intangible = 0;
    for (int i = 0; i < 5000; ++i)
        if (RollRune(Data(), Settings, 25, true, rng).set == RuneSet::Intangible)
            ++intangible;
    EXPECT_GT(intangible, 0);
    for (int i = 0; i < 5000; ++i)
        EXPECT_NE(RollRune(Data(), Settings, 25, false, rng).set, RuneSet::Intangible);
}

TEST(CoAPetBattlesRunes, PowerUpAddsThenBoostsSubs)
{
    SeededRng rng(5);
    Rune normal = Fresh(6, 0);
    for (uint8_t level = 1; level <= 12; ++level)
    {
        ASSERT_TRUE(PowerUpOnce(Data(), normal, rng));
        EXPECT_EQ(normal.level, level);
        EXPECT_EQ(Rarity(normal), level / 3);
    }
    Rune legend = Fresh(6, 4);
    for (int i = 0; i < 3; ++i)
        ASSERT_TRUE(PowerUpOnce(Data(), legend, rng));
    EXPECT_EQ(legend.subs.size(), 4u);
    EXPECT_EQ(std::count_if(legend.subs.begin(), legend.subs.end(), [](RuneSub const& s) { return s.rolls == 2; }), 1);
    while (legend.level < 15)
        ASSERT_TRUE(PowerUpOnce(Data(), legend, rng));
    EXPECT_FALSE(PowerUpOnce(Data(), legend, rng));
    EXPECT_EQ(legend.level, 15);
}

TEST(CoAPetBattlesRunes, BossBuildsUseSixStarLegendaryRunesAndCuratedSets)
{
    for (uint32_t bossEntry : { 12118u, 11502u, 12056u })
    {
        std::vector<Rune> const build = BuildBossRunes(Data(), Settings, bossEntry);
        ASSERT_EQ(build.size(), RuneSlotCount);
        for (size_t i = 0; i < build.size(); ++i)
        {
            EXPECT_EQ(build[i].slot, i + 1);
            EXPECT_EQ(build[i].grade, 6);
            EXPECT_EQ(build[i].level, RuneMaxLevel);
            EXPECT_EQ(Rarity(build[i]), 4);
        }
        std::vector<Rune const*> equipped;
        for (Rune const& rune : build)
            equipped.push_back(&rune);
        EXPECT_FALSE(ActiveSets(Data(), equipped).empty());
    }
    EXPECT_NE(BuildBossRunes(Data(), Settings, 12118)[0].set,
        BuildBossRunes(Data(), Settings, 11502)[0].set);
}

TEST(CoAPetBattlesRunes, RuneTitleUsesSwNames)
{
    Rune rune;
    rune.set = RuneSet::Swift;
    rune.slot = 2;
    rune.grade = 6;
    rune.level = 9;
    rune.main = RuneStat::Spd;
    rune.innate = RuneSub { RuneStat::Spd, 5, 1 };
    EXPECT_EQ(RuneTitle(Data(), rune), "+9 Quick Swift Rune (2)");
    rune.innate.reset();
    rune.level = 0;
    rune.set = RuneSet::Intangible;
    EXPECT_EQ(RuneTitle(Data(), rune), "Intangible Rune (2)");
    rune.innate = RuneSub { RuneStat::CritDmg, 4, 1 };
    EXPECT_EQ(RuneTitle(Data(), rune), "Cruel Intangible Rune (2)");
}

TEST(CoAPetBattlesRunes, WildBuildFillsEverySlotWithinLevels)
{
    SeededRng rng(42);
    for (int i = 0; i < 200; ++i)
    {
        std::vector<Rune> const build = RollWildBuild(Data(), Settings, 22, rng);
        ASSERT_EQ(build.size(), 6u);
        for (uint8_t slot = 1; slot <= 6; ++slot)
        {
            Rune const& rune = build[slot - 1];
            EXPECT_EQ(rune.slot, slot);
            EXPECT_TRUE(rune.grade == 5 || rune.grade == 6);
            EXPECT_GE(rune.level, Settings.wildRuneLevelMin);
            EXPECT_LE(rune.level, Settings.wildRuneLevelMax);
            auto const& mains = Data().slotMains.at(slot);
            EXPECT_NE(std::find(mains.begin(), mains.end(), rune.main), mains.end());
            EXPECT_EQ(Data().sets.at(rune.set).pool, "wild");
        }
    }
}
