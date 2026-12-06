#include "AllyFixture.h"
#include "Follow/Allies.h"
#include "Follow/Followers.h"
#include <gtest/gtest.h>
#include <cmath>
#include <map>

using namespace CoAPetBattles;
using namespace CoAPetBattles::Ally;

namespace
{
    constexpr uint64_t Owner = 7;
    constexpr uint64_t Mob = 900;

    class FollowWorld : public Follow::FollowerWorld
    {
    public:
        uint64_t spawned = 0;

        bool Online(uint64_t) const override { return true; }
        bool Wanted(uint64_t) const override { return true; }
        bool Owns(uint64_t, uint32_t) const override { return true; }
        std::optional<uint64_t> SpawnFollower(uint64_t, uint32_t) override { return ++spawned; }
        void DespawnFollower(uint64_t) override { }
        bool Near(uint64_t, uint64_t) const override { return true; }
        void Pace(uint64_t, uint64_t) override { }
        void SendFollow(uint64_t, uint32_t) override { }
        void Save(uint64_t, uint32_t) override { }
        std::optional<uint32_t> Saved(uint64_t) override { return std::nullopt; }
    };

    class FakeAllyWorld : public AllyWorld
    {
    public:
        struct Call
        {
            char kind = 0;
            uint64_t target = 0;
            uint32_t amount = 0;
            bool crit = false;
            uint32_t visualSpell = 0;
            bool closeIn = false;
            uint32_t damageSpell = 0;
            uint32_t identitySpell = 0;
        };

        bool eligible = true;
        std::optional<uint64_t> target = Mob;
        double health = 100;
        uint32_t itemLevel = 65;
        std::optional<AllyKit> kit = AllyFixture::KelpfinKit();
        double petLevel = 25;
        mutable int32_t kitsBuilt = 0;
        std::vector<Call> calls;

        bool Eligible(uint64_t) const override { return eligible; }
        std::optional<uint64_t> Target(uint64_t) const override { return target; }
        double HealthPercent(uint64_t) const override { return health; }
        std::vector<std::optional<EquippedItem>> Equipment(uint64_t) const override
        {
            return std::vector<std::optional<EquippedItem>>(15, EquippedItem { itemLevel, false });
        }
        std::optional<AllyKit> Kit(uint64_t) const override
        {
            ++kitsBuilt;
            return kit;
        }
        std::pair<double, double> PetLevelQuality(uint64_t) const override { return { petLevel, 4 }; }
        void Strike(uint64_t, uint64_t, uint64_t victim, uint32_t amount, bool crit, uint32_t visualSpell,
            uint32_t damageSpell, uint32_t identitySpell, bool, bool closeIn) override
        {
            calls.push_back({ 'S', victim, amount, crit, visualSpell, closeIn, damageSpell, identitySpell });
        }
        void Heal(uint64_t, uint64_t, uint32_t amount, uint32_t visualSpell, uint32_t identitySpell) override
        {
            calls.push_back({ 'H', 0, amount, false, visualSpell, false, 0, identitySpell });
        }
        void Follow(uint64_t, uint64_t) override { calls.push_back({ 'F' }); }
        AllyRuneMods Runes(uint64_t) const override { return runes; }

        AllyRuneMods runes;

        std::vector<uint32_t> Amounts(char kind) const
        {
            std::vector<uint32_t> amounts;
            for (Call const& call : calls)
                if (call.kind == kind)
                    amounts.push_back(call.amount);
            return amounts;
        }

        size_t Count(char kind) const { return Amounts(kind).size(); }
    };

    class LowRng : public Engine::Rng
    {
    public:
        int32_t Roll(int32_t lo, int32_t) override { return lo; }
        double Fraction() override { return 0; }
    };

    uint32_t Hit(double points, double dps)
    {
        return uint32_t(std::lround(points * dps * 2 / DamagePointsPerRound(AllyFixture::KelpfinKit())));
    }

    struct Arena
    {
        FollowWorld followWorld;
        FakeAllyWorld world;
        Battle::Scheduler scheduler;
        Follow::Registry followers { followWorld, scheduler };
        AllySettings settings;
        LowRng rng;
        Registry allies { world, followers, scheduler, settings, rng };

        Arena()
        {
            followers.Summon(Owner, 69);
            scheduler.RunUntil(300);
        }

        void Rounds(int32_t count)
        {
            for (int32_t round = 0; round < count; ++round)
                allies.Tick();
        }
    };
}

TEST(CoAPetBattlesAllyDirector, StrikesTheEngagedTargetWithCalibratedDamage)
{
    Arena arena;
    arena.Rounds(2);
    ASSERT_EQ(arena.world.Amounts('S'), (std::vector<uint32_t> { Hit(20, 2500), Hit(20, 2500) }));
    EXPECT_EQ(arena.world.calls.front().target, Mob);
    EXPECT_EQ(arena.world.calls.front().visualSpell, 61685u);
    EXPECT_EQ(arena.world.calls.front().damageSpell, DamageSpell::Frost);
    EXPECT_FALSE(arena.world.calls.front().crit);
    EXPECT_TRUE(arena.allies.Engaged(Owner));
}

TEST(CoAPetBattlesAllyDirector, HealsTheOwnerInsteadOfAttackingBelowEightyPercent)
{
    Arena hurt;
    hurt.world.health = 79;
    hurt.Rounds(1);
    ASSERT_EQ(hurt.world.calls.size(), 1u);
    EXPECT_EQ(hurt.world.calls.front().kind, 'H');
    EXPECT_EQ(hurt.world.calls.front().amount, 1000u);
    EXPECT_EQ(hurt.world.calls.front().visualSpell, 53426u);

    Arena healthy;
    healthy.world.health = 80;
    healthy.Rounds(1);
    ASSERT_EQ(healthy.world.calls.size(), 1u);
    EXPECT_EQ(healthy.world.calls.front().kind, 'S');
}

TEST(CoAPetBattlesAllyDirector, IgnoresOwnersBelowLevel60)
{
    Arena arena;
    arena.world.eligible = false;
    arena.Rounds(3);
    EXPECT_EQ(arena.world.Count('S'), 0u);
    EXPECT_EQ(arena.world.Count('H'), 0u);
    EXPECT_EQ(arena.world.Count('F'), 3u);
    EXPECT_FALSE(arena.allies.Engaged(Owner));
}

TEST(CoAPetBattlesAllyDirector, StopsWhenTheOwnerLeavesCombat)
{
    Arena arena;
    arena.Rounds(1);
    ASSERT_EQ(arena.world.Count('S'), 1u);
    arena.world.target.reset();
    arena.Rounds(3);
    EXPECT_EQ(arena.world.Count('S'), 1u);
    EXPECT_EQ(arena.world.Count('F'), 3u);
    EXPECT_FALSE(arena.allies.Engaged(Owner));

    arena.world.target = Mob;
    arena.Rounds(1);
    EXPECT_EQ(arena.world.Amounts('S').back(), Hit(20, 2500));
}

TEST(CoAPetBattlesAllyDirector, StopsWhileSuppressed)
{
    Arena arena;
    arena.followers.Suppress(Owner, true);
    arena.Rounds(3);
    EXPECT_EQ(arena.world.Count('S'), 0u);
    EXPECT_EQ(arena.world.Count('H'), 0u);
}

TEST(CoAPetBattlesAllyDirector, ReadsItemLevelEachRound)
{
    Arena arena;
    arena.Rounds(1);
    arena.world.itemLevel = 72;
    arena.Rounds(1);
    EXPECT_EQ(arena.world.Amounts('S'), (std::vector<uint32_t> { Hit(20, 2500), Hit(20, 3000) }));
}

TEST(CoAPetBattlesAllyDirector, DisabledAlliesOnlyFollow)
{
    Arena arena;
    arena.settings.enabled = false;
    arena.Rounds(2);
    EXPECT_EQ(arena.world.Count('S'), 0u);
    EXPECT_EQ(arena.world.Count('F'), 2u);
}

TEST(CoAPetBattlesAllyDirector, RunsOncePerRoundFromTheScheduler)
{
    Arena arena;
    arena.scheduler.RunUntil(300 + 4000);
    EXPECT_EQ(arena.world.Count('S'), 2u);
}

TEST(CoAPetBattlesAllyDirector, AnAllRangedKitStaysAtRange)
{
    Arena arena;
    arena.Rounds(2);
    ASSERT_EQ(arena.world.Count('S'), 2u);
    for (FakeAllyWorld::Call const& call : arena.world.calls)
        EXPECT_FALSE(call.closeIn);
}

TEST(CoAPetBattlesAllyDirector, AKitWithAMeleeAbilityClosesIn)
{
    Arena arena;
    AllyKit kit = AllyFixture::KelpfinKit();
    for (AllyAbility& ability : kit.abilities)
        if (ability.ability == 233)
            ability.ranged = false;
    arena.world.kit = kit;
    arena.Rounds(2);
    ASSERT_EQ(arena.world.Count('S'), 2u);
    for (FakeAllyWorld::Call const& call : arena.world.calls)
        EXPECT_TRUE(call.closeIn);
}

TEST(CoAPetBattlesAllyDirector, RebuildsTheKitWhenThePetLevels)
{
    Arena arena;
    arena.Rounds(2);
    EXPECT_EQ(arena.world.kitsBuilt, 1);
    arena.world.petLevel = 20;
    arena.Rounds(1);
    EXPECT_EQ(arena.world.kitsBuilt, 2);
    arena.Rounds(1);
    EXPECT_EQ(arena.world.kitsBuilt, 2);
}

TEST(CoAPetBattlesAllyDirector, AllyWithoutRunesUnchanged)
{
    Arena arena;
    arena.Rounds(2);
    EXPECT_EQ(arena.world.Amounts('S'), (std::vector<uint32_t> { Hit(20, 2500), Hit(20, 2500) }));
}

TEST(CoAPetBattlesAllyDirector, AllyRunesScaleStrikeAndHeal)
{
    Arena arena;
    arena.world.runes.powerRatio = 1.5;
    arena.world.runes.speedRatio = 1.2;
    arena.world.runes.healthRatio = 1.1;
    arena.Rounds(1);
    EXPECT_EQ(arena.world.Amounts('S'), std::vector<uint32_t> { Hit(20, 2500 * 1.5 * 1.2) });

    Arena hurt;
    hurt.world.health = 79;
    hurt.world.runes = arena.world.runes;
    hurt.Rounds(1);
    EXPECT_EQ(hurt.world.Amounts('H'), std::vector<uint32_t> { 1650 });
}

TEST(CoAPetBattlesAllyDirector, AllyRunesAddCritChanceAndDamage)
{
    Arena arena;
    arena.world.runes.critChance = 100;
    arena.world.runes.critDamage = 50;
    arena.Rounds(1);
    ASSERT_EQ(arena.world.Count('S'), 1u);
    EXPECT_TRUE(arena.world.calls.front().crit);
    EXPECT_EQ(arena.world.calls.front().amount, Hit(20, 2500 * 2.5));
}

TEST(CoAPetBattlesAllyDirector, AllyRuneModsRefreshOnlyWhenIdle)
{
    Arena arena;
    arena.world.runes.powerRatio = 2;
    arena.Rounds(1);
    arena.world.runes.powerRatio = 3;
    arena.Rounds(1);
    EXPECT_EQ(arena.world.Amounts('S'), (std::vector<uint32_t> { Hit(20, 5000), Hit(20, 5000) }));
    arena.world.target.reset();
    arena.Rounds(1);
    arena.world.target = Mob;
    arena.Rounds(1);
    EXPECT_EQ(arena.world.Amounts('S').back(), Hit(20, 7500));
}

TEST(CoAPetBattlesAllyDirector, AllyStatusReportsRuneMods)
{
    Arena arena;
    arena.world.runes.powerRatio = 1.75;
    arena.world.runes.critChance = 4.5;
    AllyStatus const status = arena.allies.Status(Owner);
    EXPECT_DOUBLE_EQ(status.runes.powerRatio, 1.75);
    EXPECT_DOUBLE_EQ(status.runes.critChance, 4.5);
    EXPECT_DOUBLE_EQ(status.runes.speedRatio, 1);
}
