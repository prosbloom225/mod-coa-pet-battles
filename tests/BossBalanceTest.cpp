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
    constexpr uint32_t Lucifron = 12118;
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
            Fixtures::AddFixture(loaded, "boss_lucifron.txt");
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
            if (species != Lucifron && found != BalanceData().species.end() && found->second.wild)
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

    Tally Play(size_t teamSize)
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
            boss.species = Lucifron;
            boss.level = 25;
            boss.quality = 4;
            boss.breed = Engine::RollBreed(catalog, Lucifron, rng);
            boss.boss = Lucifron;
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

    void PrintTally(char const* label, Tally const& tally)
    {
        std::cout << "[Boss balance] Lucifron (level 25 rare, multipliers 1) vs " << label << ": player wins "
                  << tally.playerWins << ", boss wins " << tally.bossWins << ", unfinished " << tally.unfinished
                  << " of " << Trials << ", average rounds " << double(tally.rounds) / Trials << std::endl;
    }
}

TEST(CoAPetBattlesBossBalance, LucifronAgainstRareTeamsOfThree)
{
    Tally const tally = Play(3);
    PrintTally("random level-25 rare teams of three", tally);
    EXPECT_EQ(tally.playerWins + tally.bossWins + tally.unfinished, Trials);
}

TEST(CoAPetBattlesBossBalance, LucifronAgainstSingleRarePets)
{
    Tally const tally = Play(1);
    PrintTally("single random level-25 rare pets", tally);
    EXPECT_EQ(tally.playerWins + tally.bossWins + tally.unfinished, Trials);
}
