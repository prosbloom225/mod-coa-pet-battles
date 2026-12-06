#include "Battle/Battles.h"
#include "Engine/PetFactory.h"
#include "Engine/RuneBattle.h"
#include "RuneFixture.h"
#include "FixtureReader.h"
#include "Store/Journal.h"
#include <gtest/gtest.h>
#include <tuple>
#include <algorithm>
#include <cmath>
#include <map>
#include <set>

using namespace CoAPetBattles;
using namespace CoAPetBattles::Battle;

namespace
{
    constexpr uint32_t BossEntry = 12118;

    DataSet const& BossData()
    {
        static DataSet const data = Fixtures::LoadData();
        return data;
    }

    std::shared_ptr<Engine::Catalog const> BossCatalog()
    {
        static std::shared_ptr<Engine::Catalog const> const catalog =
            std::make_shared<Engine::Catalog const>(BossData(), Settings());
        return catalog;
    }

    class BossWorld : public CoAPetBattles::Battle::World
    {
    public:
        BossWorld(Scheduler& scheduler, Engine::Catalog const& catalog) : _scheduler(scheduler)
        {
            std::vector<uint32_t> const species = catalog.SpeciesIds();
            std::vector<Store::OwnedPet> pets;
            for (size_t i = 0; i < 3; ++i)
            {
                Store::OwnedPet pet;
                pet.species = species[i];
                pet.id = species[i];
                pet.level = 10;
                pets.push_back(pet);
            }
            enemy = species[3];
            journal = std::make_unique<Store::Journal>(1, catalog, pets,
                std::array<Store::Team, Store::TeamCount> {}, 1, 0);
        }

        uint32_t enemy = 0;
        std::unique_ptr<Store::Journal> journal;
        std::map<uint32_t, uint8_t> foodLevels;
        std::vector<uint32_t> taken;
        std::vector<std::string> sent;
        std::vector<std::pair<uint64_t, uint32_t>> victories;
        std::vector<uint64_t> wildVictories;
        uint64_t spawned = 0;

        void Send(uint64_t, std::string_view module, std::string_view action, std::string const& payload) override
        {
            sent.push_back(std::string(module) + "|" + std::string(action) + "|" + payload);
        }
        bool Online(uint64_t) const override { return true; }
        bool Alive(uint64_t) const override { return true; }
        bool InCombat(uint64_t) const override { return false; }
        bool Gm(uint64_t) const override { return true; }
        uint32_t Account(uint64_t) const override { return 1; }
        void MarkOrigin(uint64_t) override { }
        bool Away(uint64_t) const override { return false; }
        std::optional<Spawned> Spawn(uint64_t, Side, uint32_t, uint32_t display) override
        {
            return Spawned { ++spawned, display };
        }
        void Scale(uint64_t, double) override { }
        void Despawn(uint64_t) override { }
        std::vector<uint32_t> Displays(uint32_t) const override { return {}; }
        uint32_t UnixNow() const override { return 1700000000 + static_cast<uint32_t>(_scheduler.Now() / 1000); }
        Store::Journal* JournalOf(uint64_t) override { return journal.get(); }
        void Flush(Store::Journal& target) override { target.TakeWrites(); }
        void SyncCompanions(uint64_t) override { }
        void Show(uint64_t, uint64_t, Cue const&) override { }
        void Prime(uint64_t, uint32_t, uint32_t, uint32_t) override { }
        std::optional<uint32_t> PrimeAll(uint64_t) override { return std::nullopt; }
        std::optional<uint8_t> FoodLevel(uint32_t item) override
        {
            auto const found = foodLevels.find(item);
            return found == foodLevels.end() ? std::nullopt : std::optional<uint8_t>(found->second);
        }
        bool HasItem(uint64_t, uint32_t item) override { return foodLevels.contains(item); }
        void TakeItem(uint64_t, uint32_t item) override { taken.push_back(item); }
        void Summon(uint64_t, uint32_t) override { }
        void Dismiss(uint64_t) override { }
        uint32_t Follower(uint64_t) override { return 0; }
        void Suppress(uint64_t, bool) override { }
        uint32_t SweepStandIns(uint64_t, float) override { return 0; }
        void BossVictory(uint64_t character, uint32_t bossEntry) override
        {
            victories.emplace_back(character, bossEntry);
        }
        void WildVictory(uint64_t character) override { wildVictories.push_back(character); }
        void RuneVictory(uint64_t character, std::vector<uint8_t> const& enemyLevels, bool boss) override
        {
            runeVictories.emplace_back(character, enemyLevels, boss);
        }

        std::vector<std::tuple<uint64_t, std::vector<uint8_t>, bool>> runeVictories;
        void Log(uint64_t, CombatLogEntry const& entry) override { logged.push_back(entry); }

        std::vector<CombatLogEntry> logged;

        bool SentStartingWith(std::string const& prefix) const
        {
            return std::any_of(sent.begin(), sent.end(),
                [&prefix](std::string const& line) { return line.rfind(prefix, 0) == 0; });
        }

        uint32_t TeamXp() const
        {
            uint32_t total = 0;
            for (Store::OwnedPet const* pet : journal->Pets())
                total += pet->xp + pet->level * 100000u;
            return total;
        }

    private:
        Scheduler& _scheduler;
    };

    struct BossArena
    {
        BossArena() : rng(7), world(scheduler, *BossCatalog()),
            battles(BossCatalog(), BossData(), nullptr, world, scheduler, rng)
        {
        }

        EnemySpec Boss(double health = 1.0, double damage = 1.0) const
        {
            EnemySpec spec;
            spec.species = world.enemy;
            spec.level = 25;
            spec.quality = 4;
            spec.boss = BossEntry;
            spec.healthMultiplier = health;
            spec.damageMultiplier = damage;
            return spec;
        }

        void RunFor(uint64_t ms) { scheduler.RunUntil(scheduler.Now() + ms); }

        std::vector<uint32_t> XpShown() const
        {
            std::vector<uint32_t> shown;
            for (std::string const& line : world.sent)
                if (line.rfind("pbt|xp|", 0) == 0)
                {
                    size_t const name = line.find(',');
                    shown.push_back(static_cast<uint32_t>(std::stoul(line.substr(name + 1))));
                }
            return shown;
        }

        void WinAgainst(std::vector<EnemySpec> enemies, int rounds = 20)
        {
            ASSERT_TRUE(battles.Start(7, std::move(enemies)));
            for (int round = 0; round < rounds && !world.SentStartingWith("pbt|end|"); ++round)
            {
                RunFor(4000);
                battles.Message(7, "pbt", "cmd", "A1");
            }
            RunFor(10000);
        }

        size_t Turns() const
        {
            return static_cast<size_t>(std::count_if(world.sent.begin(), world.sent.end(),
                [](std::string const& line) { return line.rfind("pbt|turn|", 0) == 0; }));
        }

        void Play(std::vector<EnemySpec> enemies, std::vector<std::string> const& commands)
        {
            ASSERT_TRUE(battles.Start(7, std::move(enemies)));
            size_t seen = 0;
            for (size_t step = 0; step < 200 && !world.SentStartingWith("pbt|end|"); ++step)
            {
                RunFor(500);
                if (Turns() == seen)
                    continue;
                seen = Turns();
                battles.Message(7, "pbt", "cmd", seen <= commands.size() ? commands[seen - 1] : "A1");
            }
            RunFor(10000);
        }

        EnemySpec Feeble(uint8_t level) const
        {
            EnemySpec spec = Boss(0.0001);
            spec.level = level;
            return spec;
        }

        EnemySpec Wild(uint8_t level) const
        {
            EnemySpec spec = Boss();
            spec.boss = 0;
            spec.level = level;
            spec.wild = true;
            return spec;
        }

        void WinAgainstAFeebleBoss()
        {
            ASSERT_TRUE(battles.Start(7, std::vector<EnemySpec> { Boss(0.0001) }));
            for (int round = 0; round < 20 && !world.SentStartingWith("pbt|end|"); ++round)
            {
                RunFor(4000);
                battles.Message(7, "pbt", "cmd", "A1");
            }
            RunFor(10000);
        }

        Scheduler scheduler;
        Engine::SeededRng rng;
        BossWorld world;
        Battles battles;
    };
}

TEST(CoAPetBattlesBoss, BossCannotBeTrapped)
{
    Engine::SeededRng rng(7);
    BossArena arena;
    Engine::Pet const boss = BuildEnemy(*BossCatalog(), arena.Boss(), rng);
    EXPECT_TRUE(boss.noTrap);
}

TEST(CoAPetBattlesBoss, NonBossUnchanged)
{
    BossArena arena;
    EnemySpec plain = arena.Boss();
    plain.boss = 0;
    Engine::SeededRng first(7);
    Engine::SeededRng second(7);
    Engine::Pet const built = BuildEnemy(*BossCatalog(), plain, first);
    Engine::Pet const direct = Engine::NewPet(*BossCatalog(), plain.species, plain.level, std::nullopt, second,
        plain.quality, std::nullopt, plain.breed);
    EXPECT_FALSE(built.noTrap);
    EXPECT_DOUBLE_EQ(built.damageScale, 1.0);
    EXPECT_DOUBLE_EQ(built.max, direct.max);
    EXPECT_DOUBLE_EQ(built.hp, direct.hp);
}

TEST(CoAPetBattlesBoss, BossHealthScaled)
{
    BossArena arena;
    Engine::SeededRng first(7);
    Engine::SeededRng second(7);
    Engine::Pet const normal = BuildEnemy(*BossCatalog(), arena.Boss(1.0), first);
    Engine::Pet const doubled = BuildEnemy(*BossCatalog(), arena.Boss(2.0), second);
    EXPECT_DOUBLE_EQ(doubled.max, std::floor(normal.max * 2 + 0.5));
    EXPECT_DOUBLE_EQ(doubled.baseMax, std::floor(normal.baseMax * 2 + 0.5));
    EXPECT_DOUBLE_EQ(doubled.hp, doubled.max);
}

TEST(CoAPetBattlesBoss, CuratedBossRunesApplySetEffects)
{
    BossArena arena;
    Engine::Pet boss = BuildEnemy(*BossCatalog(), arena.Boss(), arena.rng);
    Engine::ApplyBossRunes(boss, CoAPetBattles::Testing::LoadRuneData(), Engine::RuneSettings(), BossEntry);
    EXPECT_TRUE(std::any_of(boss.auras.begin(), boss.auras.end(), [](Engine::Aura const& aura)
    {
        return aura.id == Engine::RuneAuraId || aura.id == Engine::RuneWillAuraId;
    }));
    EXPECT_TRUE(Engine::WearsRunes(boss));
    EXPECT_GT(boss.max, 0);
}

TEST(CoAPetBattlesBoss, BossRunesOffLeavesBossAlone)
{
    BossArena arena;
    Engine::Pet const plain = BuildEnemy(*BossCatalog(), arena.Boss(), arena.rng);
    Engine::Pet boss = plain;
    Engine::RuneSettings settings;
    settings.bossRunes = false;
    Engine::ApplyBossRunes(boss, CoAPetBattles::Testing::LoadRuneData(), settings, BossEntry);
    EXPECT_EQ(boss.auras.size(), plain.auras.size());
    EXPECT_FALSE(Engine::WearsRunes(boss));
    EXPECT_DOUBLE_EQ(boss.max, plain.max);
    EXPECT_DOUBLE_EQ(boss.power, plain.power);
}

TEST(CoAPetBattlesBoss, BossUsesFirstOptions)
{
    BossArena arena;
    for (uint32_t seed = 1; seed <= 20; ++seed)
    {
        Engine::SeededRng first(seed);
        Engine::SeededRng second(seed);
        Engine::Pet const boss = BuildEnemy(*BossCatalog(), arena.Boss(), first);
        Engine::Pet const expected = Engine::NewPet(*BossCatalog(), arena.world.enemy, 25,
            std::array<int32_t, 3> { 1, 1, 1 }, second, 4, std::nullopt, 0);
        for (int32_t slot = 1; slot <= 3; ++slot)
        {
            ASSERT_EQ(boss.Ability(slot) != nullptr, expected.Ability(slot) != nullptr);
            if (boss.Ability(slot))
                EXPECT_EQ(boss.Ability(slot)->id, expected.Ability(slot)->id) << "seed " << seed << " slot " << slot;
        }
    }
}

TEST(CoAPetBattlesBoss, BossDamageScaleCarried)
{
    BossArena arena;
    Engine::SeededRng rng(7);
    EXPECT_DOUBLE_EQ(BuildEnemy(*BossCatalog(), arena.Boss(1.0, 2.5), rng).damageScale, 2.5);
}

TEST(CoAPetBattlesBoss, BossWinRecordsVictory)
{
    BossArena arena;
    arena.WinAgainstAFeebleBoss();
    ASSERT_TRUE(arena.world.SentStartingWith("pbt|end|win"));
    ASSERT_EQ(arena.world.victories.size(), 1u);
    EXPECT_EQ(arena.world.victories.front(), std::make_pair(uint64_t(7), BossEntry));
}

TEST(CoAPetBattlesBoss, BossWinGrantsNormalXp)
{
    BossArena arena;
    uint32_t const before = arena.world.TeamXp();
    arena.WinAgainstAFeebleBoss();
    ASSERT_TRUE(arena.world.SentStartingWith("pbt|end|win"));
    EXPECT_GT(arena.world.TeamXp(), before);
}

TEST(CoAPetBattlesBoss, EncounterXpAddsEveryDefeatedEnemy)
{
    BossArena arena;
    EnemySpec feeble = arena.Boss(0.0001);
    feeble.level = 10;
    arena.WinAgainst({ feeble, feeble });
    ASSERT_TRUE(arena.world.SentStartingWith("pbt|end|win"));
    uint32_t const perEnemy = Store::XpReward(*BossCatalog(), 10, 10);
    ASSERT_GT(perEnemy, 0u);
    EXPECT_EQ(arena.XpShown(), std::vector<uint32_t> { 2 * perEnemy });
}

TEST(CoAPetBattlesBoss, EncounterXpPaysTheBonusForTougherEnemies)
{
    BossArena arena;
    arena.WinAgainst({ arena.Feeble(12) });
    ASSERT_TRUE(arena.world.SentStartingWith("pbt|end|win"));
    uint32_t const even = Store::XpReward(*BossCatalog(), 10, 10);
    ASSERT_GT(even, 0u);
    EXPECT_EQ(arena.XpShown(), std::vector<uint32_t> { static_cast<uint32_t>(std::floor(even * 1.4 + 0.5)) });
}

TEST(CoAPetBattlesBoss, EvenLevelWildWinPaysDoubleXp)
{
    BossArena arena;
    arena.WinAgainst({ arena.Wild(8) });
    ASSERT_TRUE(arena.world.SentStartingWith("pbt|end|win"));
    EXPECT_EQ(arena.XpShown(), std::vector<uint32_t> { 2 * Store::EncounterXpReward(*BossCatalog(), 10, 8) });
}

TEST(CoAPetBattlesBoss, WildWinAgainstALowerTeamPaysSingleXp)
{
    BossArena arena;
    arena.WinAgainst({ arena.Wild(7) });
    ASSERT_TRUE(arena.world.SentStartingWith("pbt|end|win"));
    uint32_t const single = Store::EncounterXpReward(*BossCatalog(), 10, 7);
    ASSERT_GT(single, 0u);
    EXPECT_EQ(arena.XpShown(), std::vector<uint32_t> { single });
}

TEST(CoAPetBattlesBoss, EvenLevelBossWinPaysSingleXp)
{
    BossArena arena;
    arena.WinAgainst({ arena.Feeble(10) });
    ASSERT_TRUE(arena.world.SentStartingWith("pbt|end|win"));
    EXPECT_EQ(arena.XpShown(), std::vector<uint32_t> { Store::EncounterXpReward(*BossCatalog(), 10, 10) });
}

TEST(CoAPetBattlesBoss, MaxLevelParticipantTakesNoShare)
{
    BossArena arena;
    std::vector<Store::OwnedPet const*> const pets = arena.world.journal->Pets();
    ASSERT_GE(pets.size(), 2u);
    ASSERT_TRUE(arena.world.journal->SetLevel(pets.front()->id, 25));
    arena.Play({ arena.Feeble(10), arena.Feeble(10) }, { "A1", "S2", "A1" });
    ASSERT_TRUE(arena.world.SentStartingWith("pbt|end|win"));
    EXPECT_EQ(arena.XpShown(), std::vector<uint32_t> { 2 * Store::EncounterXpReward(*BossCatalog(), 10, 10) });
}

TEST(CoAPetBattlesBoss, UpstreamXpPaysTheFirstEnemyLevelOnce)
{
    BossArena arena;
    arena.battles.SetXpRule(XpRule::Upstream);
    EnemySpec feeble = arena.Boss(0.0001);
    feeble.level = 10;
    arena.WinAgainst({ feeble, feeble });
    ASSERT_TRUE(arena.world.SentStartingWith("pbt|end|win"));
    EXPECT_EQ(arena.XpShown(), std::vector<uint32_t> { Store::XpReward(*BossCatalog(), 10, 10) });
}

TEST(CoAPetBattlesBoss, BossLossRecordsNothing)
{
    BossArena arena;
    ASSERT_TRUE(arena.battles.Start(7, std::vector<EnemySpec> { arena.Boss() }));
    arena.RunFor(3000);
    arena.battles.Message(7, "pbt", "quit", "");
    arena.RunFor(5000);
    EXPECT_TRUE(arena.world.victories.empty());
}

TEST(CoAPetBattlesBoss, PlainWinRecordsNoVictory)
{
    BossArena arena;
    EnemySpec plain = arena.Boss();
    plain.boss = 0;
    plain.level = 1;
    ASSERT_TRUE(arena.battles.Start(7, std::vector<EnemySpec> { plain }));
    for (int round = 0; round < 20 && !arena.world.SentStartingWith("pbt|end|"); ++round)
    {
        arena.RunFor(4000);
        arena.battles.Message(7, "pbt", "cmd", "A1");
    }
    arena.RunFor(10000);
    ASSERT_TRUE(arena.world.SentStartingWith("pbt|end|win"));
    EXPECT_TRUE(arena.world.victories.empty());
}

namespace
{
    std::set<uint32_t> FighterVisuals(BossArena const& arena)
    {
        std::set<uint32_t> visuals;
        std::vector<std::pair<uint32_t, double>> fighters { { arena.world.enemy, 25 } };
        for (Store::OwnedPet const* owned : arena.world.journal->Pets())
            fighters.emplace_back(owned->species, owned->level);
        for (auto const& [species, level] : fighters)
            for (int32_t pick = 1; pick <= 2; ++pick)
            {
                Engine::SeededRng rng(1);
                Engine::Pet const pet = Engine::NewPet(*BossCatalog(), species, level,
                    std::array<int32_t, 3> { pick, pick, pick }, rng, 1, std::nullopt);
                for (int32_t slot = 1; slot <= 3; ++slot)
                    if (Engine::PetAbility const* ability = pet.Ability(slot); ability && ability->vis)
                        visuals.insert(static_cast<uint32_t>(*ability->vis));
            }
        return visuals;
    }
}

TEST(CoAPetBattlesBoss, CombatLogRecordsHitsWithTheAbilityVisual)
{
    BossArena arena;
    arena.WinAgainstAFeebleBoss();
    ASSERT_TRUE(arena.world.SentStartingWith("pbt|end|win"));
    std::set<uint32_t> const visuals = FighterVisuals(arena);
    size_t hits = 0;
    for (CombatLogEntry const& entry : arena.world.logged)
        if (entry.kind == LogKind::Damage)
        {
            ++hits;
            EXPECT_GT(entry.amount, 0u);
            EXPECT_NE(entry.source, 0u);
            EXPECT_NE(entry.target, 0u);
            EXPECT_NE(entry.source, entry.target);
            EXPECT_EQ(visuals.count(entry.spell), 1u) << entry.spell;
        }
    EXPECT_GT(hits, 0u);
}

TEST(CoAPetBattlesBoss, CombatLogRecordsTheKill)
{
    BossArena arena;
    arena.WinAgainstAFeebleBoss();
    ASSERT_TRUE(arena.world.SentStartingWith("pbt|end|win"));
    std::vector<CombatLogEntry> kills;
    for (CombatLogEntry const& entry : arena.world.logged)
        if (entry.kind == LogKind::Kill)
            kills.push_back(entry);
    ASSERT_EQ(kills.size(), 1u);
    EXPECT_NE(kills.front().source, 0u);
    EXPECT_NE(kills.front().source, kills.front().target);
}

TEST(CoAPetBattlesBoss, CombatLogOverkillIsNeverNegative)
{
    BossArena arena;
    arena.WinAgainstAFeebleBoss();
    size_t damage = 0;
    for (CombatLogEntry const& entry : arena.world.logged)
        if (entry.kind == LogKind::Damage || entry.kind == LogKind::Periodic)
        {
            ++damage;
            EXPECT_LE(entry.overkill, entry.amount);
        }
    EXPECT_GT(damage, 0u);
}

TEST(CoAPetBattlesBoss, WildWinGrantsPlayerExperience)
{
    BossArena arena;
    EnemySpec wild = arena.Boss();
    wild.boss = 0;
    wild.level = 1;
    wild.wild = true;
    arena.WinAgainst({ wild });
    ASSERT_TRUE(arena.world.SentStartingWith("pbt|end|win"));
    EXPECT_EQ(arena.world.wildVictories, (std::vector<uint64_t> { 7 }));
    EXPECT_TRUE(arena.world.victories.empty());
}

TEST(CoAPetBattlesBoss, BossWinIsNotAWildWin)
{
    BossArena arena;
    arena.WinAgainstAFeebleBoss();
    ASSERT_TRUE(arena.world.SentStartingWith("pbt|end|win"));
    EXPECT_TRUE(arena.world.wildVictories.empty());
}

TEST(CoAPetBattlesBoss, ChallengeWinIsNotAWildWin)
{
    BossArena arena;
    EnemySpec challenge = arena.Boss();
    challenge.boss = 0;
    challenge.level = 1;
    arena.WinAgainst({ challenge });
    ASSERT_TRUE(arena.world.SentStartingWith("pbt|end|win"));
    EXPECT_TRUE(arena.world.wildVictories.empty());
}

TEST(CoAPetBattlesBoss, FeedHurtPetsFeedsEveryHurtPetAndTakesTheFood)
{
    BossArena arena;
    std::vector<Store::OwnedPet const*> const pets = arena.world.journal->Pets();
    ASSERT_EQ(pets.size(), 3u);
    uint32_t const now = arena.world.UnixNow();
    ASSERT_TRUE(arena.world.journal->SetHealth(pets[0]->id, 1, now));
    ASSERT_TRUE(arena.world.journal->SetHealth(pets[1]->id, 1, now));
    arena.world.foodLevels = { { 1001, 10 } };
    FeedOutcome const outcome = arena.battles.FeedHurtPets(7, { { 1001, 10, 5 } });
    EXPECT_FALSE(outcome.inBattle);
    EXPECT_EQ(outcome.fed.size(), 2u);
    EXPECT_TRUE(outcome.unfed.empty());
    EXPECT_EQ(arena.world.taken, (std::vector<uint32_t> { 1001, 1001 }));
}

TEST(CoAPetBattlesBoss, FeedHurtPetsReportsPetsNoFoodFits)
{
    BossArena arena;
    std::vector<Store::OwnedPet const*> const pets = arena.world.journal->Pets();
    ASSERT_TRUE(arena.world.journal->SetHealth(pets[0]->id, 1, arena.world.UnixNow()));
    arena.world.foodLevels = { { 1001, 5 } };
    FeedOutcome const outcome = arena.battles.FeedHurtPets(7, { { 1001, 5, 5 } });
    EXPECT_TRUE(outcome.fed.empty());
    EXPECT_EQ(outcome.unfed.size(), 1u);
    EXPECT_TRUE(arena.world.taken.empty());
}

TEST(CoAPetBattlesBoss, FeedHurtPetsIsRefusedDuringABattle)
{
    BossArena arena;
    std::vector<Store::OwnedPet const*> const pets = arena.world.journal->Pets();
    ASSERT_TRUE(arena.world.journal->SetHealth(pets[0]->id, 1, arena.world.UnixNow()));
    ASSERT_TRUE(arena.battles.Start(7, std::vector<EnemySpec> { arena.Boss() }));
    arena.world.foodLevels = { { 1001, 10 } };
    FeedOutcome const outcome = arena.battles.FeedHurtPets(7, { { 1001, 10, 5 } });
    EXPECT_TRUE(outcome.inBattle);
    EXPECT_TRUE(arena.world.taken.empty());
}

TEST(CoAPetBattlesBoss, OnlyOnePetCanBeCapturedPerBattle)
{
    Engine::SeededRng rng(7);
    std::vector<uint32_t> const species = BossCatalog()->SpeciesIds();
    auto const pet = [&rng](uint32_t id)
    {
        return Engine::NewPet(*BossCatalog(), id, 10, std::nullopt, rng, 1, std::nullopt);
    };
    Engine::Battle battle(*BossCatalog(), { pet(species[0]) }, { pet(species[1]), pet(species[2]) }, rng);
    battle.Current(Engine::Side::E).hp = 1;
    ASSERT_TRUE(CanCapture(battle, true));
    battle.captured.push_back(2);
    EXPECT_TRUE(CanCapture(battle, false));
    EXPECT_FALSE(CanCapture(battle, true));
}

TEST(CoAPetBattlesBoss, RuneVictoryReportsEachDefeatedWildPet)
{
    BossArena arena;
    arena.WinAgainst({ arena.Wild(2), arena.Wild(3), arena.Wild(4) }, 60);
    ASSERT_TRUE(arena.world.SentStartingWith("pbt|end|win"));
    ASSERT_EQ(arena.world.runeVictories.size(), 1u);
    EXPECT_EQ(arena.world.runeVictories.front(), std::make_tuple(uint64_t(7), std::vector<uint8_t> { 2, 3, 4 }, false));
}

TEST(CoAPetBattlesBoss, RuneVictoryReportsHighestBossLevel)
{
    BossArena arena;
    arena.WinAgainst({ arena.Feeble(10), arena.Feeble(12) });
    ASSERT_TRUE(arena.world.SentStartingWith("pbt|end|win"));
    ASSERT_EQ(arena.world.runeVictories.size(), 1u);
    EXPECT_EQ(arena.world.runeVictories.front(), std::make_tuple(uint64_t(7), std::vector<uint8_t> { 10, 12 }, true));
}

TEST(CoAPetBattlesBoss, NoRuneVictoryOnForfeit)
{
    BossArena arena;
    EnemySpec wild = arena.Feeble(22);
    wild.boss = 0;
    wild.wild = true;
    ASSERT_TRUE(arena.battles.Start(7, std::vector<EnemySpec> { wild }));
    arena.RunFor(1000);
    arena.battles.Message(7, "pbt", "quit", "");
    arena.RunFor(10000);
    EXPECT_TRUE(arena.world.runeVictories.empty());
}
