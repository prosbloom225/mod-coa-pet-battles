#include "AllyFixture.h"
#include "Follow/AllyRotation.h"
#include <gtest/gtest.h>

using namespace CoAPetBattles;
using namespace CoAPetBattles::Ally;
using namespace CoAPetBattles::AllyFixture;

namespace
{
    AllyKit KitOf(std::vector<std::pair<uint32_t, int32_t>> const& abilities)
    {
        AllyKit kit;
        for (auto const& [id, slot] : abilities)
            if (std::optional<AllyAbility> ability = Convert(id, slot))
                kit.abilities.push_back(*ability);
        return kit;
    }
}

TEST(CoAPetBattlesAllyRotation, HealthyKelpfinAlternatesFrogKissAndWaterJet)
{
    AllyKit const kit = KelpfinKit();
    RotationState state;
    std::vector<int32_t> slots;
    std::vector<double> damage;
    for (int32_t round = 0; round < 4; ++round)
    {
        RoundAction const action = Step(kit, state, false);
        slots.push_back(action.slot);
        damage.push_back(action.damagePoints);
    }
    EXPECT_EQ(slots, (std::vector<int32_t> { 3, 1, 3, 1 }));
    EXPECT_EQ(damage, (std::vector<double> { 10, 20, 20, 20 }));
}

TEST(CoAPetBattlesAllyRotation, HurtOwnerGetsHealingWaveEveryFourthRound)
{
    AllyKit const kit = KelpfinKit();
    RotationState state;
    std::vector<int32_t> slots;
    for (int32_t round = 0; round < 5; ++round)
    {
        RoundAction const action = Step(kit, state, true);
        slots.push_back(action.slot);
        if (action.slot == 2)
        {
            EXPECT_DOUBLE_EQ(action.damagePoints, 0);
            EXPECT_DOUBLE_EQ(action.healPoints, 30);
            EXPECT_TRUE(action.newCast);
            EXPECT_EQ(action.visualSpell, 53426u);
        }
    }
    EXPECT_EQ(slots, (std::vector<int32_t> { 2, 3, 1, 3, 2 }));
}

TEST(CoAPetBattlesAllyRotation, KelpfinCalibrationIsTwentyFivePointsWithBaseCrit)
{
    EXPECT_NEAR(DamagePointsPerRound(KelpfinKit()), 25 * 1.05, 1e-6);
}

TEST(CoAPetBattlesAllyRotation, MarkRaisesOnlyThePetsExpectedHits)
{
    AllyKit const kit = KitOf({ { 118, 1 }, { 990001, 2 } });
    ASSERT_EQ(kit.abilities.size(), 2u);
    RotationState state;
    RoundAction const mark = Step(kit, state, false);
    EXPECT_EQ(mark.slot, 2);
    EXPECT_DOUBLE_EQ(mark.damagePoints, 0);

    double const plain = ExpectedHitPoints(20, {}, {}, 100);
    for (int32_t round = 0; round < 3; ++round)
    {
        RoundAction const jet = Step(kit, state, false);
        EXPECT_EQ(jet.slot, 1);
        EXPECT_NEAR(ExpectedHitPoints(jet.damagePoints, jet.selfMods, jet.targetMods, jet.accuracy), 1.5 * plain,
            1e-9);
    }
    RoundAction const after = Step(kit, state, false);
    EXPECT_EQ(after.slot, 1);
    EXPECT_NEAR(ExpectedHitPoints(after.damagePoints, after.selfMods, after.targetMods, after.accuracy), plain, 1e-9);
}

TEST(CoAPetBattlesAllyRotation, HealOnlyKitNeverStrikes)
{
    AllyKit const kit = KitOf({ { 123, 1 } });
    ASSERT_EQ(kit.abilities.size(), 1u);
    EXPECT_DOUBLE_EQ(DamagePointsPerRound(kit), 0);
    RotationState state;
    for (int32_t round = 0; round < 8; ++round)
    {
        RoundAction const action = Step(kit, state, false);
        EXPECT_EQ(action.slot, 0);
        EXPECT_DOUBLE_EQ(action.damagePoints, 0);
        EXPECT_DOUBLE_EQ(action.healPoints, 0);
    }
}

TEST(CoAPetBattlesAllyRotation, DotIsNotRecastBeforeExpiry)
{
    AllyKit const kit = KitOf({ { 212, 1 } });
    ASSERT_EQ(kit.abilities.size(), 1u);
    RotationState state;
    std::vector<bool> casts;
    std::vector<double> damage;
    for (int32_t round = 0; round < 6; ++round)
    {
        RoundAction const action = Step(kit, state, false);
        casts.push_back(action.newCast);
        damage.push_back(action.damagePoints);
    }
    EXPECT_EQ(casts, (std::vector<bool> { true, false, false, true, false, false }));
    EXPECT_EQ(damage, (std::vector<double> { 4, 4, 4, 4, 4, 4 }));
}
