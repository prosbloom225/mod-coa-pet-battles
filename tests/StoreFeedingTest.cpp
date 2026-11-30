#include "FixtureReader.h"
#include "Store/Journal.h"
#include <gtest/gtest.h>

using namespace CoAPetBattles;

namespace
{
    std::shared_ptr<Engine::Catalog const> const& FeedingCatalog()
    {
        static DataSet const data = Fixtures::LoadData();
        static std::shared_ptr<Engine::Catalog const> const catalog =
            std::make_shared<Engine::Catalog const>(data, Settings());
        return catalog;
    }

    struct Fed
    {
        Fed()
        {
            species = FeedingCatalog()->SpeciesIds().front();
            Store::OwnedPet pet;
            pet.species = species;
            pet.id = species;
            pet.level = 5;
            journal = std::make_unique<Store::Journal>(1, *FeedingCatalog(), std::vector<Store::OwnedPet> { pet },
                std::array<Store::Team, Store::TeamCount> {}, 1, 0);
            max = journal->MaxHealth(*journal->Pet(species));
            journal->SetHealth(species, max / 10, Start);
        }

        uint32_t Health(uint32_t at) const { return journal->CurrentHealth(*journal->Pet(species), at); }

        static constexpr uint32_t Start = 1700000000;
        uint32_t species = 0;
        uint32_t max = 0;
        std::unique_ptr<Store::Journal> journal;
    };
}

TEST(CoAPetBattlesFeeding, FedHealGrowsInSteps)
{
    Fed fed;
    uint32_t const step = fed.max * 10 / 100;
    ASSERT_EQ(fed.journal->Feed(fed.species, 5, Fed::Start), Store::FeedResult::Fed);
    EXPECT_EQ(fed.Health(Fed::Start + 1), fed.max / 10);
    EXPECT_EQ(fed.Health(Fed::Start + 2), fed.max / 10 + step);
    EXPECT_EQ(fed.Health(Fed::Start + 4), fed.max / 10 + 2 * step);
    EXPECT_EQ(fed.Health(Fed::Start + 18), std::min(fed.max, fed.max / 10 + 9 * step + fed.max / 100));
    EXPECT_EQ(fed.Health(Fed::Start + 600), fed.max);
}

TEST(CoAPetBattlesFeeding, FedHealEndsOnHealthChange)
{
    Fed fed;
    ASSERT_EQ(fed.journal->Feed(fed.species, 5, Fed::Start), Store::FeedResult::Fed);
    fed.journal->SetHealth(fed.species, fed.max / 10, Fed::Start + 4);
    EXPECT_EQ(fed.Health(Fed::Start + 8), fed.max / 10);
}

TEST(CoAPetBattlesFeeding, TooWeakFoodIsRefused)
{
    Fed fed;
    EXPECT_EQ(fed.journal->Feed(fed.species, 4, Fed::Start), Store::FeedResult::TooWeak);
    EXPECT_EQ(fed.Health(Fed::Start + 8), fed.max / 10);
}

TEST(CoAPetBattlesFeeding, FullHealthIsRefused)
{
    Fed fed;
    fed.journal->SetHealth(fed.species, fed.max, Fed::Start);
    EXPECT_EQ(fed.journal->Feed(fed.species, 25, Fed::Start), Store::FeedResult::FullHealth);
    uint32_t const other = FeedingCatalog()->SpeciesIds()[1];
    EXPECT_EQ(fed.journal->Feed(other, 25, Fed::Start), Store::FeedResult::NotOwned);
}

namespace
{
    struct Kennel
    {
        Kennel(std::vector<std::pair<uint8_t, bool>> const& pets)
        {
            std::vector<uint32_t> const species = FeedingCatalog()->SpeciesIds();
            std::vector<Store::OwnedPet> owned;
            for (size_t i = 0; i < pets.size(); ++i)
            {
                Store::OwnedPet pet;
                pet.species = species[i];
                pet.id = species[i];
                pet.level = pets[i].first;
                owned.push_back(pet);
                ids.push_back(pet.id);
            }
            journal = std::make_unique<Store::Journal>(1, *FeedingCatalog(), owned,
                std::array<Store::Team, Store::TeamCount> {}, 1, 0);
            for (size_t i = 0; i < pets.size(); ++i)
                if (pets[i].second)
                    journal->SetHealth(ids[i], 1, Fed::Start);
        }

        std::vector<uint32_t> ids;
        std::unique_ptr<Store::Journal> journal;
    };
}

TEST(CoAPetBattlesFeeding, PlanFeedsEveryHurtPetWithTheWeakestFoodThatWorks)
{
    Kennel kennel({ { 5, true }, { 15, true }, { 20, false } });
    Store::FeedPlan const plan = Store::PlanFeeding(*kennel.journal,
        { { 300, 25, 5 }, { 100, 5, 5 }, { 200, 15, 5 } }, Fed::Start);
    EXPECT_EQ(plan.picks, (std::vector<Store::FeedPick> { { kennel.ids[1], 200 }, { kennel.ids[0], 100 } }));
    EXPECT_TRUE(plan.unfed.empty());
}

TEST(CoAPetBattlesFeeding, PlanGivesScarceStrongFoodToTheHighestLevelPet)
{
    Kennel kennel({ { 5, true }, { 15, true } });
    Store::FeedPlan const plan = Store::PlanFeeding(*kennel.journal, { { 200, 15, 1 } }, Fed::Start);
    EXPECT_EQ(plan.picks, (std::vector<Store::FeedPick> { { kennel.ids[1], 200 } }));
    EXPECT_EQ(plan.unfed, (std::vector<uint32_t> { kennel.ids[0] }));
}

TEST(CoAPetBattlesFeeding, PlanListsPetsNoFoodFits)
{
    Kennel kennel({ { 20, true } });
    Store::FeedPlan const plan = Store::PlanFeeding(*kennel.journal, { { 100, 5, 9 } }, Fed::Start);
    EXPECT_TRUE(plan.picks.empty());
    EXPECT_EQ(plan.unfed, (std::vector<uint32_t> { kennel.ids[0] }));
}

TEST(CoAPetBattlesFeeding, PlanSkipsPetsAlreadyBeingFed)
{
    Kennel kennel({ { 5, true }, { 5, true } });
    ASSERT_EQ(kennel.journal->Feed(kennel.ids[0], 5, Fed::Start), Store::FeedResult::Fed);
    Store::FeedPlan const plan = Store::PlanFeeding(*kennel.journal, { { 100, 5, 5 } }, Fed::Start + 1);
    EXPECT_EQ(plan.picks, (std::vector<Store::FeedPick> { { kennel.ids[1], 100 } }));
}
