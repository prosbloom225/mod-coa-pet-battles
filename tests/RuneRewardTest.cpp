#include "Battle/RuneRewards.h"
#include <gtest/gtest.h>

using namespace CoAPetBattles;
using namespace CoAPetBattles::Battle;

TEST(CoAPetBattlesRunes, RodOnlyFromLevelTwentyOrBoss)
{
    Engine::RuneSettings const settings;
    EXPECT_EQ(RodForWin(settings, 19, false), 0u);
    EXPECT_EQ(RodForWin(settings, 20, false), 100u);
    EXPECT_EQ(RodForWin(settings, 25, false), 100u);
    EXPECT_EQ(RodForWin(settings, 3, true), 100u);
}

TEST(CoAPetBattlesRunes, RodMailedWhenBagsFull)
{
    uint32_t mailed = 0;
    DeliverRod(100, [](uint32_t count) { return std::min<uint32_t>(count, 40); },
        [&mailed](uint32_t count) { mailed += count; });
    EXPECT_EQ(mailed, 60u);
    mailed = 0;
    DeliverRod(100, [](uint32_t count) { return count; }, [&mailed](uint32_t count) { mailed += count; });
    EXPECT_EQ(mailed, 0u);
    bool asked = false;
    DeliverRod(0, [&asked](uint32_t count) { asked = true; return count; }, [](uint32_t) { });
    EXPECT_FALSE(asked);
}
