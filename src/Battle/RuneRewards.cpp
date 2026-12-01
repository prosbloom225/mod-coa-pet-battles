#include "RuneRewards.h"
#include <algorithm>

namespace CoAPetBattles::Battle
{
    uint32_t RodForWin(Engine::RuneSettings const& settings, uint8_t highestEnemyLevel, bool boss)
    {
        return boss || highestEnemyLevel >= settings.rodMinEnemyLevel ? settings.rodPerWin : 0;
    }

    void DeliverRod(uint32_t count, std::function<uint32_t(uint32_t)> const& addToBags,
        std::function<void(uint32_t)> const& mail)
    {
        if (count == 0)
            return;
        uint32_t const stored = std::min(count, addToBags(count));
        if (stored < count)
            mail(count - stored);
    }
}
