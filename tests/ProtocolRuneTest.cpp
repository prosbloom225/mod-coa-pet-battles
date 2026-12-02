#include "Engine/RuneFactory.h"
#include "Protocol/RuneMessages.h"
#include "RuneFixture.h"
#include <gtest/gtest.h>
#include <algorithm>

using namespace CoAPetBattles;
using namespace CoAPetBattles::Protocol;
using Engine::Rune;
using Engine::RuneStat;

namespace
{
    Engine::RuneData const& Data()
    {
        static Engine::RuneData const data = Testing::LoadRuneData();
        return data;
    }

    Engine::Catalog const& Catalog()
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
        static Engine::Catalog const catalog(data, Settings());
        return catalog;
    }

    Store::Journal Pets()
    {
        Store::OwnedPet pet;
        pet.species = 10;
        pet.id = 101;
        pet.level = 25;
        return Store::Journal(7, Catalog(), { pet }, {}, 1, 0);
    }

    Rune Stored(uint32_t id, uint8_t slot, uint32_t petId = 0)
    {
        Rune rune;
        rune.id = id;
        rune.set = Engine::RuneSet::Swift;
        rune.slot = slot;
        rune.grade = 6;
        rune.main = slot == 1 ? RuneStat::PowFlat : RuneStat::HpFlat;
        rune.petId = petId;
        return rune;
    }

    struct Client
    {
        std::vector<std::pair<std::string, std::string>> sent;
        uint32_t rod = 500;
        std::vector<uint32_t> spent;
        uint32_t given = 0;
        bool fighting = false;

        RuneReply Reply()
        {
            RuneReply reply;
            reply.send = [this](std::string_view action, std::string const& payload)
            {
                sent.emplace_back(std::string(action), payload);
            };
            reply.rodCount = [this] { return rod; };
            reply.spendRod = [this](uint32_t count)
            {
                if (count > rod)
                    return false;
                rod -= count;
                spent.push_back(count);
                return true;
            };
            reply.giveRod = [this](uint32_t count) { rod += count; given += count; };
            reply.inBattle = [this] { return fighting; };
            return reply;
        }

        std::vector<std::string> Of(std::string const& action) const
        {
            std::vector<std::string> payloads;
            for (auto const& [name, payload] : sent)
                if (name == action)
                    payloads.push_back(payload);
            return payloads;
        }
    };

    struct Desk
    {
        Store::Journal journal = Pets();
        Store::RuneCollection runes { 7, { Stored(1, 2), Stored(2, 4), Stored(3, 5, 101) } };
        Engine::SeededRng rng { 3 };
        Engine::RuneSettings settings;
        Client client;

        bool Send(std::string_view action, std::string_view payload)
        {
            return HandleRuneMessage(Catalog(), Data(), settings, runes, journal, rng, action, payload,
                client.Reply());
        }
    };
}

TEST(CoAPetBattlesProtocol, RuneMessageFormat)
{
    Rune rune = Stored(3, 2, 101);
    rune.level = 9;
    rune.main = RuneStat::Spd;
    rune.innate = Engine::RuneSub { RuneStat::CritRate, 20, 1 };
    rune.subs = { { RuneStat::Acc, 50, 2 } };
    EXPECT_EQ(RuneMessage(Data(), rune), "3,4,2,6,9,7,228,8,20,11,50,2,0,0,0,0,0,0,0,0,0,0,101,88");
    rune.locked = true;
    rune.innate.reset();
    rune.subs.clear();
    rune.petId = 0;
    EXPECT_EQ(RuneMessage(Data(), rune), "3,4,2,6,9,7,228,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0");
}

TEST(CoAPetBattlesProtocol, MalformedPayloadsAreIgnored)
{
    Desk desk;
    for (auto const& [action, payload] : std::vector<std::pair<std::string, std::string>> {
        { "requip2", "x" }, { "requip2", "1" }, { "rup2", "1" }, { "rsell2", "" }, { "rsell2", "1;x" },
        { "rlock2", "1,2" }, { "runequip2", "" }, { "unknown2", "1" } })
        EXPECT_FALSE(desk.Send(action, payload)) << action << " " << payload;
    EXPECT_TRUE(desk.client.sent.empty());
}

TEST(CoAPetBattlesProtocol, ListSendsEveryRuneAndRod)
{
    Desk desk;
    EXPECT_FALSE(desk.Send("runes2", ""));
    ASSERT_GE(desk.client.sent.size(), 5u);
    EXPECT_EQ(desk.client.sent.front().first, "rbegin2");
    EXPECT_EQ(desk.client.Of("rune2").size(), 3u);
    EXPECT_EQ(desk.client.Of("rdone2").size(), 1u);
    EXPECT_EQ(desk.client.Of("rod2"), std::vector<std::string> { "500" });
    EXPECT_EQ(desk.client.Of("rstat2").size(), 1u);
}

TEST(CoAPetBattlesProtocol, EquipSendsRuneAndPetStats)
{
    Desk desk;
    EXPECT_TRUE(desk.Send("requip2", "1,101"));
    EXPECT_EQ(desk.runes.Find(1)->petId, 101u);
    std::vector<std::string> const runes = desk.client.Of("rune2");
    ASSERT_EQ(runes.size(), 1u);
    EXPECT_EQ(runes[0].substr(0, 2), "1,");
    std::vector<std::string> const stats = desk.client.Of("rstat2");
    ASSERT_EQ(stats.size(), 1u);
    EXPECT_EQ(stats[0].substr(0, 4), "101,");
    EXPECT_TRUE(desk.Send("runequip2", "1"));
    EXPECT_EQ(desk.runes.Find(1)->petId, 0u);
}

TEST(CoAPetBattlesProtocol, PowerUpSpendsActingCharacterRod)
{
    Desk desk;
    EXPECT_TRUE(desk.Send("rup2", "1,9"));
    EXPECT_EQ(desk.client.spent, std::vector<uint32_t> { 180 });
    EXPECT_EQ(desk.runes.Find(1)->level, 9);
    EXPECT_EQ(desk.client.Of("rod2"), std::vector<std::string> { "320" });
    EXPECT_EQ(desk.client.Of("rune2").size(), 1u);
    desk.client.rod = 10;
    EXPECT_FALSE(desk.Send("rup2", "1,12"));
    EXPECT_EQ(desk.client.Of("rerr2").back(), "CannotPay");
}

TEST(CoAPetBattlesProtocol, SellSendsGoneAndRod)
{
    Desk desk;
    EXPECT_TRUE(desk.Send("rsell2", "1;2"));
    EXPECT_EQ(desk.client.given, 10u);
    EXPECT_EQ(desk.client.Of("rgone2"), (std::vector<std::string> { "1", "2" }));
    EXPECT_EQ(desk.client.Of("rod2"), std::vector<std::string> { "510" });
}

TEST(CoAPetBattlesProtocol, RuneErrorsAreReported)
{
    Desk desk;
    EXPECT_TRUE(desk.Send("rlock2", "1,1"));
    EXPECT_TRUE(desk.runes.Find(1)->locked);
    EXPECT_FALSE(desk.Send("rsell2", "1"));
    EXPECT_EQ(desk.client.Of("rerr2"), std::vector<std::string> { "Locked" });
    desk.client.fighting = true;
    EXPECT_FALSE(desk.Send("requip2", "2,101"));
    EXPECT_EQ(desk.client.Of("rerr2").back(), "InBattle");
}

TEST(CoAPetBattlesProtocol, RuneStatsMessageCarriesEveryRuneStat)
{
    Rune crit = Stored(9, 4, 101);
    crit.main = RuneStat::CritRate;
    crit.level = 15;
    crit.subs = { { RuneStat::DefPct, 29, 1 }, { RuneStat::Res, 18, 1 } };
    Store::RuneCollection runes(7, { crit });
    Store::Journal const journal = Pets();
    std::string const message = RuneStatsMessage(Catalog(), Data(), Engine::RuneSettings(), runes, *journal.Pet(101));
    std::vector<std::string> fields;
    for (size_t at = 0; at <= message.size();)
    {
        size_t const comma = std::min(message.find(',', at), message.size());
        fields.push_back(message.substr(at, comma - at));
        at = comma + 1;
    }
    ASSERT_EQ(fields.size(), 9u);
    EXPECT_EQ(fields[0], "101");
    EXPECT_EQ(fields[4], "2.9");
    EXPECT_EQ(fields[5], "20.9");
    EXPECT_EQ(fields[6], "0.0");
    EXPECT_EQ(fields[7], "0.0");
    EXPECT_EQ(fields[8], "1.8");
}
