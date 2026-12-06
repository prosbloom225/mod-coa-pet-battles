#include "AllyFixture.h"
#include "Follow/AllyRotation.h"
#include <gtest/gtest.h>
#include <set>

using namespace CoAPetBattles;
using namespace CoAPetBattles::Ally;
using namespace CoAPetBattles::AllyFixture;

namespace
{
    class EdgeRng : public Engine::Rng
    {
    public:
        explicit EdgeRng(bool high) : _high(high) { }
        int32_t Roll(int32_t lo, int32_t hi) override { return _high ? hi : lo; }
        double Fraction() override { return 0; }

    private:
        bool _high;
    };

    AllyKit KitOf(std::vector<std::pair<uint32_t, int32_t>> const& abilities)
    {
        AllyKit kit;
        for (auto const& [id, slot] : abilities)
            if (std::optional<AllyAbility> ability = Convert(id, slot))
                kit.abilities.push_back(*ability);
        return kit;
    }

    std::vector<int32_t> Slots(AllyKit const& kit, Engine::Rng& rng, bool ownerHurt, int32_t rounds)
    {
        RotationState state;
        std::vector<int32_t> slots;
        for (int32_t round = 0; round < rounds; ++round)
            slots.push_back(Step(kit, state, ownerHurt, rng).slot);
        return slots;
    }
}

TEST(CoAPetBattlesAllyRotation, PicksAtRandomAmongReadyAbilities)
{
    AllyKit const kit = KelpfinKit();
    EdgeRng last(true);
    RotationState state;
    std::vector<int32_t> slots;
    std::vector<double> damage;
    for (int32_t round = 0; round < 4; ++round)
    {
        RoundAction const action = Step(kit, state, false, last);
        slots.push_back(action.slot);
        damage.push_back(action.damagePoints);
    }
    EXPECT_EQ(slots, (std::vector<int32_t> { 3, 1, 3, 1 }));
    EXPECT_EQ(damage, (std::vector<double> { 10, 20, 20, 20 }));

    EdgeRng first(false);
    EXPECT_EQ(Slots(kit, first, false, 4), (std::vector<int32_t> { 1, 1, 1, 1 }));
}

TEST(CoAPetBattlesAllyRotation, UsesEveryDamageAbilityOverAFight)
{
    Engine::SeededRng rng(7);
    std::vector<int32_t> const slots = Slots(KelpfinKit(), rng, false, 60);
    std::set<int32_t> const used(slots.begin(), slots.end());
    EXPECT_EQ(used, (std::set<int32_t> { 1, 3 }));
}

TEST(CoAPetBattlesAllyRotation, HurtOwnerGetsHealingWaveEveryFourthRound)
{
    AllyKit const kit = KelpfinKit();
    EdgeRng last(true);
    RotationState state;
    std::vector<int32_t> slots;
    for (int32_t round = 0; round < 5; ++round)
    {
        RoundAction const action = Step(kit, state, true, last);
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

TEST(CoAPetBattlesAllyRotation, KelpfinCalibrationAveragesTheRandomPicks)
{
    EXPECT_NEAR(DamagePointsPerRound(KelpfinKit()), 35.0 / 1.5 * 1.05, 0.25);
}

TEST(CoAPetBattlesAllyRotation, MarkRaisesOnlyThePetsExpectedHits)
{
    AllyKit const kit = KitOf({ { 118, 1 }, { 990001, 2 } });
    ASSERT_EQ(kit.abilities.size(), 2u);
    EdgeRng last(true);
    RotationState state;
    RoundAction const mark = Step(kit, state, false, last);
    EXPECT_EQ(mark.slot, 2);
    EXPECT_DOUBLE_EQ(mark.damagePoints, 0);

    double const plain = ExpectedHitPoints(20, {}, {}, 100);
    for (int32_t round = 0; round < 3; ++round)
    {
        RoundAction const jet = Step(kit, state, false, last);
        EXPECT_EQ(jet.slot, 1);
        EXPECT_NEAR(ExpectedHitPoints(jet.damagePoints, jet.selfMods, jet.targetMods, jet.accuracy), 1.5 * plain,
            1e-9);
    }
    RoundAction const after = Step(kit, state, false, last);
    EXPECT_EQ(after.slot, 1);
    EXPECT_NEAR(ExpectedHitPoints(after.damagePoints, after.selfMods, after.targetMods, after.accuracy), plain, 1e-9);
}

TEST(CoAPetBattlesAllyRotation, ActiveSelfBuffIsNotRecast)
{
    AllyKit const kit = KitOf({ { 118, 1 }, { 990004, 2 } });
    ASSERT_EQ(kit.abilities.size(), 2u);
    EdgeRng last(true);
    EXPECT_EQ(Slots(kit, last, false, 6), (std::vector<int32_t> { 2, 1, 1, 1, 2, 1 }));
}

TEST(CoAPetBattlesAllyRotation, HealOnlyKitNeverStrikes)
{
    AllyKit const kit = KitOf({ { 123, 1 } });
    ASSERT_EQ(kit.abilities.size(), 1u);
    EXPECT_DOUBLE_EQ(DamagePointsPerRound(kit), 0);
    Engine::SeededRng rng(3);
    RotationState state;
    for (int32_t round = 0; round < 8; ++round)
    {
        RoundAction const action = Step(kit, state, false, rng);
        EXPECT_EQ(action.slot, 0);
        EXPECT_DOUBLE_EQ(action.damagePoints, 0);
        EXPECT_DOUBLE_EQ(action.healPoints, 0);
    }
}

TEST(CoAPetBattlesAllyRotation, RecastDotRefreshesInsteadOfStacking)
{
    AllyKit const kit = KitOf({ { 212, 1 } });
    ASSERT_EQ(kit.abilities.size(), 1u);
    Engine::SeededRng rng(5);
    RotationState state;
    std::vector<bool> casts;
    std::vector<double> damage;
    for (int32_t round = 0; round < 6; ++round)
    {
        RoundAction const action = Step(kit, state, false, rng);
        casts.push_back(action.newCast);
        damage.push_back(action.damagePoints);
    }
    EXPECT_EQ(casts, (std::vector<bool> { true, true, true, true, true, true }));
    EXPECT_EQ(damage, (std::vector<double> { 4, 4, 4, 4, 4, 4 }));
}

TEST(CoAPetBattlesAllyRotation, AuraTicksStrikeWithTheirAbilitysDamageSpell)
{
    std::optional<AllyAbility> siphon = Convert(212, 1);
    ASSERT_TRUE(siphon);
    siphon->cooldown = 5;
    AllyKit kit;
    kit.abilities.push_back(*siphon);
    EdgeRng last(true);
    RotationState state;
    Step(kit, state, false, last);
    RoundAction const tick = Step(kit, state, false, last);
    EXPECT_FALSE(tick.newCast);
    EXPECT_GT(tick.damagePoints, 0);
    EXPECT_EQ(tick.damageSpell, DamageSpell::Shadow);
}
