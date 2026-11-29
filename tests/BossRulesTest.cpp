#include "Boss/BossRules.h"
#include <gtest/gtest.h>

using namespace CoAPetBattles;
using namespace CoAPetBattles::Boss;

namespace
{
    constexpr uint32_t Instance = 41;
    constexpr uint8_t NotStarted = 0;
    constexpr uint8_t InProgress = 1;
    constexpr uint8_t Fail = 2;

    BossDef Lucifron()
    {
        return { 12118, 12118, 409, 0, 25, std::nullopt, std::nullopt };
    }

    BossDef Wanderer()
    {
        return { 5000, 5000, 33, std::nullopt, 25, std::nullopt, std::nullopt };
    }

    SpawnPoint Spot()
    {
        return { 1.5f, 2.5f, 3.5f, 0.5f };
    }
}

TEST(CoAPetBattlesBossRules, DoneSpawnsOnce)
{
    BossSpawns spawns;
    std::optional<SpawnRow> const row = spawns.OnEncounterState(Instance, Lucifron(), EncounterDone, InProgress, Spot());
    ASSERT_TRUE(row);
    EXPECT_EQ(row->instanceId, Instance);
    EXPECT_EQ(row->bossEntry, 12118u);
    EXPECT_EQ(row->map, 409u);
    EXPECT_FLOAT_EQ(row->at.x, 1.5f);
    EXPECT_FLOAT_EQ(row->at.o, 0.5f);
    EXPECT_EQ(row->state, SpawnState::Waiting);
    EXPECT_FALSE(spawns.OnEncounterState(Instance, Lucifron(), EncounterDone, InProgress, Spot()));
    EXPECT_EQ(spawns.Waiting(Instance).size(), 1u);
}

TEST(CoAPetBattlesBossRules, LoadingStateDoesNotSpawn)
{
    BossSpawns spawns;
    EXPECT_FALSE(spawns.OnEncounterState(Instance, Lucifron(), EncounterDone, EncounterLoading, Spot()));
    EXPECT_TRUE(spawns.Waiting(Instance).empty());
}

TEST(CoAPetBattlesBossRules, OnlyDoneSpawnsOnce)
{
    BossSpawns spawns;
    EXPECT_FALSE(spawns.OnEncounterState(Instance, Lucifron(), InProgress, NotStarted, Spot()));
    EXPECT_FALSE(spawns.OnEncounterState(Instance, Lucifron(), Fail, InProgress, Spot()));
    EXPECT_FALSE(spawns.OnEncounterState(Instance, Lucifron(), NotStarted, Fail, Spot()));
    EXPECT_FALSE(spawns.OnEncounterState(Instance, Lucifron(), InProgress, NotStarted, Spot()));
    EXPECT_TRUE(spawns.OnEncounterState(Instance, Lucifron(), EncounterDone, InProgress, Spot()));
    EXPECT_FALSE(spawns.OnEncounterState(Instance, Lucifron(), EncounterDone, EncounterDone, Spot()));
    EXPECT_EQ(spawns.Waiting(Instance).size(), 1u);
}

TEST(CoAPetBattlesBossRules, AlreadyRecordedDoesNotSpawn)
{
    BossSpawns spawns;
    spawns.Load({ { Instance, 12118, 409, Spot(), SpawnState::Used } });
    EXPECT_FALSE(spawns.OnEncounterState(Instance, Lucifron(), EncounterDone, InProgress, Spot()));
    EXPECT_TRUE(spawns.Waiting(Instance).empty());
}

TEST(CoAPetBattlesBossRules, SecondClaimRefused)
{
    BossSpawns spawns;
    spawns.OnEncounterState(Instance, Lucifron(), EncounterDone, InProgress, Spot());
    EXPECT_TRUE(spawns.Claim(Instance, 12118));
    EXPECT_FALSE(spawns.Claim(Instance, 12118));
    EXPECT_TRUE(spawns.Waiting(Instance).empty());
    EXPECT_FALSE(spawns.Claim(Instance, 999));
}

TEST(CoAPetBattlesBossRules, RefusedStartKeepsWaiting)
{
    BossSpawns spawns;
    spawns.OnEncounterState(Instance, Lucifron(), EncounterDone, InProgress, Spot());
    ASSERT_TRUE(spawns.Claim(Instance, 12118));
    spawns.Release(Instance, 12118);
    ASSERT_EQ(spawns.Waiting(Instance).size(), 1u);
    EXPECT_TRUE(spawns.Claim(Instance, 12118));
}

TEST(CoAPetBattlesBossRules, RemoveClearsInstance)
{
    BossSpawns spawns;
    spawns.OnEncounterState(Instance, Lucifron(), EncounterDone, InProgress, Spot());
    spawns.Claim(Instance, 12118);
    spawns.OnEncounterState(Instance + 1, Lucifron(), EncounterDone, InProgress, Spot());
    spawns.Remove(Instance);
    EXPECT_EQ(spawns.Find(Instance, 12118), nullptr);
    EXPECT_NE(spawns.Find(Instance + 1, 12118), nullptr);
    EXPECT_TRUE(spawns.OnEncounterState(Instance, Lucifron(), EncounterDone, InProgress, Spot()));
}

TEST(CoAPetBattlesBossRules, DeathOnlyWithoutEncounter)
{
    BossSpawns spawns;
    EXPECT_FALSE(spawns.OnDeath(Instance, Lucifron(), Spot()));
    EXPECT_FALSE(spawns.OnEncounterState(Instance, Wanderer(), EncounterDone, InProgress, Spot()));
    std::optional<SpawnRow> const row = spawns.OnDeath(Instance, Wanderer(), Spot());
    ASSERT_TRUE(row);
    EXPECT_EQ(row->bossEntry, 5000u);
    EXPECT_FALSE(spawns.OnDeath(Instance, Wanderer(), Spot()));
}

TEST(CoAPetBattlesBossRules, WaitingListsOnlyThatInstance)
{
    BossSpawns spawns;
    spawns.OnEncounterState(Instance, Lucifron(), EncounterDone, InProgress, Spot());
    spawns.OnDeath(Instance, Wanderer(), Spot());
    spawns.OnEncounterState(Instance + 1, Lucifron(), EncounterDone, InProgress, Spot());
    EXPECT_EQ(spawns.Waiting(Instance).size(), 2u);
    EXPECT_EQ(spawns.Waiting(Instance + 1).size(), 1u);
    EXPECT_TRUE(spawns.Waiting(Instance + 2).empty());
}

TEST(CoAPetBattlesBossRules, WouldRecordMatchesOnEncounterState)
{
    BossSpawns spawns;
    EXPECT_FALSE(spawns.WouldRecord(Instance, Lucifron(), EncounterDone, EncounterLoading));
    EXPECT_FALSE(spawns.WouldRecord(Instance, Lucifron(), EncounterDone, EncounterDone));
    EXPECT_FALSE(spawns.WouldRecord(Instance, Lucifron(), InProgress, NotStarted));
    EXPECT_FALSE(spawns.WouldRecord(Instance, Wanderer(), EncounterDone, InProgress));
    EXPECT_TRUE(spawns.WouldRecord(Instance, Lucifron(), EncounterDone, InProgress));
    spawns.OnEncounterState(Instance, Lucifron(), EncounterDone, InProgress, Spot());
    EXPECT_FALSE(spawns.WouldRecord(Instance, Lucifron(), EncounterDone, InProgress));
    EXPECT_TRUE(spawns.WouldRecord(Instance + 1, Lucifron(), EncounterDone, InProgress));
}
