#include "Battle/Battles.h"
#include "Engine/PetFactory.h"
#include "Engine/Round.h"
#include "FixtureReader.h"
#include <gtest/gtest.h>
#include <algorithm>
#include <iostream>

using namespace CoAPetBattles;

namespace
{
    struct BalanceBoss
    {
        uint32_t entry;
        char const* name;
        char const* fixture;
    };

    std::vector<BalanceBoss> const RaidBosses = {
        { 12118, "Lucifron", "boss_lucifron.txt" },
        { 11982, "Magmadar", "boss_magmadar.txt" },
        { 12259, "Gehennas", "boss_gehennas.txt" },
        { 12057, "Garr", "boss_garr.txt" },
        { 12264, "Shazzrah", "boss_shazzrah.txt" },
        { 12056, "BaronGeddon", "boss_baron_geddon.txt" },
        { 12098, "SulfuronHarbinger", "boss_sulfuron_harbinger.txt" },
        { 11988, "Golemagg", "boss_golemagg.txt" },
        { 12018, "MajordomoExecutus", "boss_majordomo_executus.txt" },
        { 11502, "Ragnaros", "boss_ragnaros.txt" },
        { 12435, "RazorgoreTheUntamed", "boss_razorgore_the_untamed.txt" },
        { 13020, "VaelastraszTheCorrupt", "boss_vaelastrasz_the_corrupt.txt" },
        { 12017, "BroodlordLashlayer", "boss_broodlord_lashlayer.txt" },
        { 11983, "Firemaw", "boss_firemaw.txt" },
        { 14601, "Ebonroc", "boss_ebonroc.txt" },
        { 11981, "Flamegor", "boss_flamegor.txt" },
        { 14020, "Chromaggus", "boss_chromaggus.txt" },
        { 11583, "Nefarian", "boss_nefarian.txt" },
    };

    constexpr uint32_t Trials = 200;
    constexpr int32_t RoundLimit = 100;

    struct Tally
    {
        uint32_t playerWins = 0;
        uint32_t bossWins = 0;
        uint32_t unfinished = 0;
        uint64_t rounds = 0;
    };

    DataSet const& BalanceData()
    {
        static DataSet const data = []
        {
            DataSet loaded = Fixtures::LoadData();
            for (BalanceBoss const& boss : RaidBosses)
                Fixtures::AddFixture(loaded, boss.fixture);
            return loaded;
        }();
        return data;
    }

    Engine::Catalog const& BalanceCatalog()
    {
        static Engine::Catalog const catalog(BalanceData(), Settings());
        return catalog;
    }

    std::vector<uint32_t> PlayerPool()
    {
        std::vector<uint32_t> pool;
        for (uint32_t species : BalanceCatalog().SpeciesIds())
        {
            auto const found = BalanceData().species.find(species);
            if (found != BalanceData().species.end() && found->second.wild)
                pool.push_back(species);
        }
        return pool;
    }

    std::string ForcedSwap(Engine::Battle& battle)
    {
        std::vector<Engine::Pet> const& team = battle.Team(Engine::Side::P);
        for (size_t i = 0; i < team.size(); ++i)
            if (team[i].hp > 0)
                return "S" + std::to_string(i + 1);
        return "S1";
    }

    Tally Play(uint32_t bossEntry, size_t teamSize)
    {
        Engine::Catalog const& catalog = BalanceCatalog();
        std::vector<uint32_t> const pool = PlayerPool();
        Tally tally;
        for (uint32_t seed = 1; seed <= Trials; ++seed)
        {
            Engine::SeededRng rng(seed);
            std::vector<Engine::Pet> team;
            std::vector<uint32_t> picked;
            while (team.size() < teamSize)
            {
                uint32_t const species = pool[static_cast<size_t>(rng.Roll(1, static_cast<int32_t>(pool.size()))) - 1];
                if (std::find(picked.begin(), picked.end(), species) != picked.end())
                    continue;
                picked.push_back(species);
                team.push_back(Engine::NewPet(catalog, species, 25, std::nullopt, rng, 4, std::nullopt));
            }
            Battle::EnemySpec boss;
            boss.species = bossEntry;
            boss.level = 25;
            boss.quality = 4;
            boss.breed = Engine::RollBreed(catalog, bossEntry, rng);
            boss.boss = bossEntry;
            Engine::Battle battle(catalog, std::move(team), { Battle::BuildEnemy(catalog, boss, rng) }, rng);
            std::string status;
            int32_t round = 0;
            while (round < RoundLimit && status != "win" && status != "loss")
            {
                ++round;
                std::string const commandP = status == "force" ? ForcedSwap(battle)
                    : Engine::AI(battle, Engine::Side::P);
                std::string const commandE = Engine::AI(battle, Engine::Side::E);
                status = Engine::Round(battle, commandP, commandE).status;
            }
            tally.rounds += static_cast<uint64_t>(round);
            if (status == "win")
                ++tally.playerWins;
            else if (status == "loss")
                ++tally.bossWins;
            else
                ++tally.unfinished;
        }
        return tally;
    }

    void PrintTally(BalanceBoss const& boss, char const* label, Tally const& tally)
    {
        std::cout << "[Boss balance] " << boss.name << " (level 25 rare, multipliers 1) vs " << label << ": player wins "
                  << tally.playerWins << ", boss wins " << tally.bossWins << ", unfinished " << tally.unfinished
                  << " of " << Trials << ", average rounds " << double(tally.rounds) / Trials << std::endl;
        testing::Test::RecordProperty("player_wins", static_cast<int>(tally.playerWins));
        testing::Test::RecordProperty("boss_wins", static_cast<int>(tally.bossWins));
        testing::Test::RecordProperty("unfinished", static_cast<int>(tally.unfinished));
        testing::Test::RecordProperty("average_rounds", std::to_string(double(tally.rounds) / Trials));
    }
}

class CoAPetBattlesBossBalance : public testing::TestWithParam<BalanceBoss>
{
};

TEST_P(CoAPetBattlesBossBalance, AgainstRareTeamsOfThree)
{
    BalanceBoss const& boss = GetParam();
    ASSERT_NE(BalanceCatalog().Species(boss.entry), nullptr);
    Tally const tally = Play(boss.entry, 3);
    PrintTally(boss, "random level-25 rare teams of three", tally);
    EXPECT_EQ(tally.playerWins + tally.bossWins + tally.unfinished, Trials);
}

TEST_P(CoAPetBattlesBossBalance, AgainstSingleRarePets)
{
    BalanceBoss const& boss = GetParam();
    ASSERT_NE(BalanceCatalog().Species(boss.entry), nullptr);
    Tally const tally = Play(boss.entry, 1);
    PrintTally(boss, "single random level-25 rare pets", tally);
    EXPECT_EQ(tally.playerWins + tally.bossWins + tally.unfinished, Trials);
}

INSTANTIATE_TEST_SUITE_P(Raids, CoAPetBattlesBossBalance, testing::ValuesIn(RaidBosses),
    [](testing::TestParamInfo<BalanceBoss> const& info) { return std::string(info.param.name); });
