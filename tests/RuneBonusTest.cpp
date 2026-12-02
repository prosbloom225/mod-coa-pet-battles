#include "Engine/RuneBonus.h"
#include "RuneFixture.h"
#include <gtest/gtest.h>

using namespace CoAPetBattles::Engine;

namespace
{
    RuneData const& Data()
    {
        static RuneData const data = CoAPetBattles::Testing::LoadRuneData();
        return data;
    }

    RuneSettings const Settings;

    Rune Main(RuneStat stat, uint8_t slot, uint8_t set = RuneSet::Violent)
    {
        Rune rune;
        rune.set = set;
        rune.slot = slot;
        rune.grade = 6;
        rune.level = 15;
        rune.main = stat;
        return rune;
    }

    std::vector<Rune const*> Pointers(std::vector<Rune> const& runes)
    {
        std::vector<Rune const*> pointers;
        for (Rune const& rune : runes)
            pointers.push_back(&rune);
        return pointers;
    }

    std::vector<Rune> SetPieces(std::vector<uint8_t> const& sets)
    {
        std::vector<Rune> runes;
        uint8_t slot = 0;
        for (uint8_t set : sets)
        {
            Rune rune = Main(RuneStat::HpFlat, ++slot, set);
            rune.level = 0;
            rune.grade = 1;
            runes.push_back(rune);
        }
        return runes;
    }
}

TEST(CoAPetBattlesRunes, PercentMainConvertsWithK)
{
    std::vector<Rune> const runes { Main(RuneStat::PowPct, 2) };
    PetRuneBonus const bonus = ComputeBonus(Data(), Settings, Pointers(runes));
    EXPECT_NEAR(bonus.powerPct, 22.7, 1e-9);
    EXPECT_DOUBLE_EQ(bonus.powerFlat, 0);
}

TEST(CoAPetBattlesRunes, FlatMainIsTheSameAtEveryLevel)
{
    std::vector<Rune> const atk { Main(RuneStat::PowFlat, 1) };
    EXPECT_NEAR(ComputeBonus(Data(), Settings, Pointers(atk)).powerFlat, 19.6, 1e-9);
    std::vector<Rune> const hp { Main(RuneStat::HpFlat, 5) };
    EXPECT_NEAR(ComputeBonus(Data(), Settings, Pointers(hp)).healthFlat, 133.7, 1e-9);
    std::vector<Rune> const spd { Main(RuneStat::Spd, 2) };
    EXPECT_NEAR(ComputeBonus(Data(), Settings, Pointers(spd)).speedFlat, 38.5, 1e-9);
    std::vector<Rune> const def { Main(RuneStat::DefPct, 3) };
    EXPECT_NEAR(ComputeBonus(Data(), Settings, Pointers(def)).defensePct, 22.7, 1e-9);
}

TEST(CoAPetBattlesRunes, FlatMainIsWorthAboutAThirdOfPercent)
{
    Stats const pet { 1500, 280, 280 };
    std::vector<Rune> const flat { Main(RuneStat::PowFlat, 1) };
    std::vector<Rune> const percent { Main(RuneStat::PowPct, 2) };
    double const flatGain = ApplyStats(pet, ComputeBonus(Data(), Settings, Pointers(flat)), {}).power - 280;
    double const percentGain = ApplyStats(pet, ComputeBonus(Data(), Settings, Pointers(percent)), {}).power - 280;
    EXPECT_GT(flatGain, 0);
    EXPECT_LT(flatGain, 0.35 * percentGain);
}

TEST(CoAPetBattlesRunes, SubstatsAndInnateCount)
{
    Rune rune = Main(RuneStat::HpFlat, 5);
    rune.innate = RuneSub { RuneStat::CritRate, 22, 1 };
    rune.subs = { { RuneStat::CritDmg, 25, 1 }, { RuneStat::Acc, 58, 2 }, { RuneStat::Res, 18, 1 } };
    std::vector<Rune> const runes { rune };
    PetRuneBonus const bonus = ComputeBonus(Data(), Settings, Pointers(runes));
    EXPECT_NEAR(bonus.critChance, 2.2, 1e-9);
    EXPECT_NEAR(bonus.critDamage, 2.5, 1e-9);
    EXPECT_NEAR(bonus.accuracy, 5.8, 1e-9);
    EXPECT_NEAR(bonus.resist, 1.8, 1e-9);
}

TEST(CoAPetBattlesRunes, SetsCountWithIntangible)
{
    using namespace RuneSet;
    EXPECT_EQ(ActiveSets(Data(), Pointers(SetPieces({ Swift, Swift, Swift, Intangible }))),
        (std::vector<uint8_t> { Swift }));
    EXPECT_EQ(ActiveSets(Data(), Pointers(SetPieces({ Energy, Energy, Intangible, Intangible }))),
        (std::vector<uint8_t> { Energy }));
    EXPECT_EQ(ActiveSets(Data(), Pointers(SetPieces({ Energy, Energy, Energy, Intangible }))),
        (std::vector<uint8_t> { Energy, Energy }));
    EXPECT_EQ(ActiveSets(Data(), Pointers(SetPieces({ Swift, Swift, Swift, Intangible, Energy, Intangible }))),
        (std::vector<uint8_t> { Energy, Swift }));
    EXPECT_TRUE(ActiveSets(Data(), Pointers(SetPieces({ Intangible, Intangible }))).empty());
    PetRuneBonus const swift = ComputeBonus(Data(), Settings,
        Pointers(SetPieces({ Swift, Swift, Swift, Intangible })));
    EXPECT_NEAR(swift.speedPct, 9.0, 1e-9);
    PetRuneBonus const energy = ComputeBonus(Data(), Settings,
        Pointers(SetPieces({ Energy, Energy, Energy, Energy, Energy, Energy })));
    EXPECT_NEAR(energy.healthPct, 16.2, 1e-9);
}

TEST(CoAPetBattlesRunes, FatalAndTeamSets)
{
    using namespace RuneSet;
    PetRuneBonus const fatal = ComputeBonus(Data(), Settings, Pointers(SetPieces({ Fatal, Fatal, Fatal, Fatal })));
    EXPECT_NEAR(fatal.powerPct, 12.6, 1e-9);
    PetRuneBonus const fight = ComputeBonus(Data(), Settings, Pointers(SetPieces({ Fight, Fight })));
    EXPECT_NEAR(fight.team.powerPct, 2.9, 1e-9);
    EXPECT_DOUBLE_EQ(fight.powerPct, 0);
    PetRuneBonus const despair = ComputeBonus(Data(), Settings,
        Pointers(SetPieces({ Despair, Despair, Despair, Despair })));
    EXPECT_EQ(despair.specialSets, (std::vector<uint8_t> { Despair }));
    EXPECT_FALSE(despair.Empty());
}

TEST(CoAPetBattlesRunes, DefenseBecomesDamageTaken)
{
    EXPECT_NEAR(DamageTakenState(22.7), -22.7, 1e-9);
    EXPECT_DOUBLE_EQ(DamageTakenState(90), -75);
    EXPECT_DOUBLE_EQ(DamageTakenState(0), 0);
}

TEST(CoAPetBattlesRunes, ApplyStatsLeavesBaseWithEmptyBonus)
{
    Stats const base { 1531, 289, 276 };
    PetRuneBonus const none;
    EXPECT_TRUE(none.Empty());
    Stats const same = ApplyStats(base, none, {});
    EXPECT_DOUBLE_EQ(same.health, base.health);
    EXPECT_DOUBLE_EQ(same.power, base.power);
    EXPECT_DOUBLE_EQ(same.speed, base.speed);
}

TEST(CoAPetBattlesRunes, ApplyStatsAddsTeamAndOwnBonuses)
{
    PetRuneBonus bonus;
    bonus.healthPct = 10;
    bonus.healthFlat = 20;
    bonus.powerPct = 50;
    bonus.speedFlat = 5.5;
    TeamRuneAura team;
    team.healthPct = 10;
    Stats const result = ApplyStats({ 1000, 200, 100 }, bonus, team);
    EXPECT_DOUBLE_EQ(result.health, 1220);
    EXPECT_DOUBLE_EQ(result.power, 300);
    EXPECT_DOUBLE_EQ(result.speed, 105);
}
