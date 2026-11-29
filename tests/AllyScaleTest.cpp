#include "Follow/AllyScale.h"
#include <gtest/gtest.h>

using namespace CoAPetBattles;
using namespace CoAPetBattles::Ally;

namespace
{
    std::vector<std::optional<EquippedItem>> Slots(uint32_t itemLevel, size_t count = 15)
    {
        return std::vector<std::optional<EquippedItem>>(count, EquippedItem { itemLevel, false });
    }
}

TEST(CoAPetBattlesAllyScale, CurveHitsTheTwoAnchors)
{
    AllySettings const s;
    EXPECT_DOUBLE_EQ(PetDps(s, 65), 2500);
    EXPECT_NEAR(PetDps(s, 72), 3000, 1e-9);
    EXPECT_NEAR(HealPerPoint(s, 65), 1000.0 / 30, 1e-9);
    EXPECT_NEAR(HealPerPoint(s, 72), 40, 1e-9);
}

TEST(CoAPetBattlesAllyScale, PetFactorSpansHalfToFull)
{
    EXPECT_DOUBLE_EQ(PetFactor(25, 4), 1.0);
    EXPECT_NEAR(PetFactor(1, 1), 0.5 + 0.5 * 0.55 / 17.5, 1e-9);
    EXPECT_NEAR(PetFactor(10, 4), 0.7, 1e-9);
    EXPECT_DOUBLE_EQ(PetFactor(40, 9), 1.0);
}

TEST(CoAPetBattlesAllyScale, HeirloomsCountAsOneAndEmptySlotsAsZero)
{
    EXPECT_DOUBLE_EQ(AverageItemLevel(Slots(65)), 65);

    std::vector<std::optional<EquippedItem>> heirloom = Slots(65, 14);
    heirloom.push_back(EquippedItem { 1, true });
    EXPECT_DOUBLE_EQ(AverageItemLevel(heirloom), 911.0 / 15);

    std::vector<std::optional<EquippedItem>> empty = Slots(65, 14);
    empty.push_back(std::nullopt);
    EXPECT_DOUBLE_EQ(AverageItemLevel(empty), 910.0 / 15);

    std::vector<std::optional<EquippedItem>> templated = Slots(65, 14);
    templated.push_back(EquippedItem { 80, true });
    EXPECT_DOUBLE_EQ(AverageItemLevel(templated), 911.0 / 15);
}
