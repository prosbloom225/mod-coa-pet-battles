#include "Engine/RuneFactory.h"
#include "RuneFixture.h"
#include "Store/RuneSql.h"
#include "Store/Runes.h"
#include <gtest/gtest.h>

using namespace CoAPetBattles;
using namespace CoAPetBattles::Store;
using Engine::Rune;
using Engine::RuneStat;

namespace
{
    Engine::RuneData const& Data()
    {
        static Engine::RuneData const data = Testing::LoadRuneData();
        return data;
    }

    Engine::RuneSettings const Runic;

    Engine::Catalog const& RuneCatalog()
    {
        static DataSet const data = []
        {
            DataSet set;
            set.species[10] = { 10, "Young Wolf", 100, true, false, false, false, true, "Ability_Hunter_Pet_Wolf",
                0.0f };
            set.kits[100] = { 100, "Frostwolf Pup", 7, 100, 0, -100 };
            for (uint8_t level = 1; level <= 25; ++level)
                set.xp[level] = { level, 1, 50 };
            return set;
        }();
        static Engine::Catalog const catalog(data, CoAPetBattles::Settings());
        return catalog;
    }

    Journal Pets()
    {
        OwnedPet first;
        first.species = 10;
        first.id = 101;
        first.level = 25;
        OwnedPet second = first;
        second.id = 102;
        return Journal(7, RuneCatalog(), { first, second }, {}, 1, 0);
    }

    Rune Stored(uint32_t id, uint8_t slot, uint32_t petId = 0, uint8_t level = 0)
    {
        Rune rune;
        rune.id = id;
        rune.set = Engine::RuneSet::Swift;
        rune.slot = slot;
        rune.grade = 6;
        rune.level = level;
        rune.main = slot == 1 ? RuneStat::PowFlat : RuneStat::HpFlat;
        rune.petId = petId;
        rune.revision = id;
        return rune;
    }

    RuneCollection Collection(std::vector<Rune> runes)
    {
        return RuneCollection(7, std::move(runes));
    }
}

TEST(CoAPetBattlesStore, EquipReplacesSameSlotAndMovesBetweenPets)
{
    Journal const journal = Pets();
    RuneCollection runes = Collection({ Stored(1, 2, 101), Stored(2, 2), Stored(3, 4, 102) });
    EXPECT_EQ(runes.Equip(2, 101, journal), RuneResult::Ok);
    EXPECT_EQ(runes.Find(2)->petId, 101u);
    EXPECT_EQ(runes.Find(1)->petId, 0u);
    EXPECT_EQ(runes.Equip(3, 101, journal), RuneResult::Ok);
    EXPECT_EQ(runes.Find(3)->petId, 101u);
    EXPECT_TRUE(runes.EquippedOn(102).empty());
    ASSERT_EQ(runes.EquippedOn(101).size(), 2u);
    EXPECT_EQ(runes.EquippedOn(101)[0]->slot, 2);
    EXPECT_EQ(runes.Equip(9, 101, journal), RuneResult::NoRune);
    EXPECT_EQ(runes.Equip(2, 999, journal), RuneResult::NoPet);
    EXPECT_EQ(runes.Unequip(2), RuneResult::Ok);
    EXPECT_EQ(runes.Find(2)->petId, 0u);
}

TEST(CoAPetBattlesStore, SellRefusesLockedAndEquipped)
{
    RuneCollection runes = Collection({ Stored(1, 2, 101), Stored(2, 3), Stored(3, 4) });
    ASSERT_EQ(runes.Lock(2, true), RuneResult::Ok);
    EXPECT_EQ(runes.Sell({ 1 }, Runic).first, RuneResult::Equipped);
    EXPECT_EQ(runes.Sell({ 3, 2 }, Runic).first, RuneResult::Locked);
    EXPECT_NE(runes.Find(3), nullptr);
    EXPECT_EQ(runes.Sell({ 9 }, Runic).first, RuneResult::NoRune);
}

TEST(CoAPetBattlesStore, SellReturnsSumOfRefunds)
{
    RuneCollection runes = Collection({ Stored(1, 2, 0, 9), Stored(2, 3, 0, 15), Stored(3, 4) });
    runes.TakeWrites();
    auto const [result, refund] = runes.Sell({ 1, 2 }, Runic);
    EXPECT_EQ(result, RuneResult::Ok);
    EXPECT_EQ(refund, 23u + 53u);
    EXPECT_EQ(runes.Find(1), nullptr);
    EXPECT_EQ(runes.All().size(), 1u);
    std::vector<RuneWrite> const writes = runes.TakeWrites();
    ASSERT_EQ(writes.size(), 2u);
    EXPECT_TRUE(writes[0].sold);
}

TEST(CoAPetBattlesStore, AddOverCapSellsTheNewRune)
{
    Engine::RuneSettings capped;
    capped.storageCap = 2;
    RuneCollection runes = Collection({ Stored(4, 2), Stored(5, 3, 101) });
    RuneAdd const first = runes.Add(Stored(0, 4), capped);
    EXPECT_EQ(first.id, 6u);
    EXPECT_EQ(first.refund, 0u);
    RuneAdd const second = runes.Add(Stored(0, 5, 0, 9), capped);
    EXPECT_EQ(second.id, 0u);
    EXPECT_EQ(second.refund, 23u);
    EXPECT_EQ(runes.All().size(), 3u);
}

TEST(CoAPetBattlesStore, PowerUpRefusedWhenCannotPay)
{
    RuneCollection runes = Collection({ Stored(1, 2) });
    runes.TakeWrites();
    Engine::SeededRng rng(1);
    EXPECT_EQ(runes.PowerUp(1, 9, Data(), Runic, rng, [](uint32_t) { return false; }), RuneResult::CannotPay);
    EXPECT_EQ(runes.Find(1)->level, 0);
    EXPECT_TRUE(runes.TakeWrites().empty());
}

TEST(CoAPetBattlesStore, PowerUpChargesSummedStepsOnce)
{
    RuneCollection runes = Collection({ Stored(1, 2, 0, 3) });
    Engine::SeededRng rng(1);
    std::vector<uint32_t> charges;
    auto const pay = [&charges](uint32_t cost) { charges.push_back(cost); return true; };
    EXPECT_EQ(runes.PowerUp(1, 9, Data(), Runic, rng, pay), RuneResult::Ok);
    EXPECT_EQ(charges, (std::vector<uint32_t> { 180 - 24 }));
    EXPECT_EQ(runes.Find(1)->level, 9);
    EXPECT_EQ(runes.PowerUp(1, 9, Data(), Runic, rng, pay), RuneResult::MaxLevel);
    EXPECT_EQ(runes.PowerUp(1, 16, Data(), Runic, rng, pay), RuneResult::MaxLevel);
    EXPECT_EQ(charges.size(), 1u);
}

TEST(CoAPetBattlesStore, ChangesRefusedInBattle)
{
    Journal const journal = Pets();
    RuneCollection runes = Collection({ Stored(1, 2), Stored(2, 3, 101) });
    Engine::SeededRng rng(1);
    runes.SetInBattle(true);
    EXPECT_EQ(runes.Equip(1, 101, journal), RuneResult::InBattle);
    EXPECT_EQ(runes.Unequip(2), RuneResult::InBattle);
    EXPECT_EQ(runes.PowerUp(1, 3, Data(), Runic, rng, [](uint32_t) { return true; }), RuneResult::InBattle);
    runes.SetInBattle(false);
    EXPECT_EQ(runes.Equip(1, 101, journal), RuneResult::Ok);
}

TEST(CoAPetBattlesStore, RuneUpsertGuardsEveryColumnByRevision)
{
    Rune rune = Stored(3, 2, 101, 9);
    rune.innate = Engine::RuneSub { RuneStat::Spd, 5, 1 };
    rune.subs = { { RuneStat::CritRate, 6, 2 } };
    std::string const sql = RuneUpsert(7, rune);
    EXPECT_NE(sql.find("INSERT INTO `coa_pet_rune` (`account`, `rune_id`, `set_id`"), std::string::npos);
    EXPECT_NE(sql.find("`pet_id` = IF(VALUES(`revision`) > `revision`, VALUES(`pet_id`), `pet_id`)"),
        std::string::npos);
    EXPECT_NE(sql.find("`s1_rolls` = IF(VALUES(`revision`) > `revision`"), std::string::npos);
    EXPECT_NE(sql.find("VALUES (7, 3, 4, 2, 6, 9, 1, 7, 5, 8, 6, 2, 0, 0, 0"), std::string::npos);
    std::string const sold = RuneSold(7, 3, 12);
    EXPECT_NE(sold.find("`sold` = IF(VALUES(`revision`) > `revision`"), std::string::npos);
    EXPECT_NE(sold.find("VALUES (7, 3, 1, 12)"), std::string::npos);
}

TEST(CoAPetBattlesStore, AccountCollectionIsShared)
{
    RuneCollections collections;
    int loads = 0;
    auto const load = [&loads] { ++loads; return RuneRows { { Stored(1, 2) }, 1, 1 }; };
    RuneCollection* first = collections.Login(7, 1001, load);
    RuneCollection* second = collections.Login(7, 1002, load);
    EXPECT_EQ(first, second);
    EXPECT_EQ(loads, 1);
    EXPECT_FALSE(collections.Logout(7, 1001));
    EXPECT_EQ(collections.Get(7), first);
    EXPECT_TRUE(collections.Logout(7, 1002));
    EXPECT_EQ(collections.Get(7), nullptr);
}

TEST(CoAPetBattlesStore, ReloadAfterSaleKeepsIdsAndRevisionsAhead)
{
    RuneCollection runes(7, { Stored(1, 2) }, 5, 40);
    RuneAdd const added = runes.Add(Stored(0, 3), Runic);
    EXPECT_EQ(added.id, 6u);
    std::vector<RuneWrite> const writes = runes.TakeWrites();
    ASSERT_EQ(writes.size(), 1u);
    EXPECT_EQ(writes[0].revision, 41u);
}

TEST(CoAPetBattlesStore, UnequipPetReleasesItsRunes)
{
    RuneCollection runes = Collection({ Stored(1, 2, 101), Stored(2, 4, 101), Stored(3, 5, 102) });
    runes.TakeWrites();
    EXPECT_EQ(runes.UnequipPet(101), (std::vector<uint32_t> { 1, 2 }));
    EXPECT_EQ(runes.Find(1)->petId, 0u);
    EXPECT_EQ(runes.Find(2)->petId, 0u);
    EXPECT_EQ(runes.Find(3)->petId, 102u);
    EXPECT_EQ(runes.TakeWrites().size(), 2u);
}
