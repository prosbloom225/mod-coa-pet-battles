#ifndef COA_PET_BATTLES_ENGINE_RUNE_H
#define COA_PET_BATTLES_ENGINE_RUNE_H

#include "Engine/RuneTypes.h"
#include <cstdint>
#include <optional>
#include <vector>

namespace CoAPetBattles::Engine
{
    inline constexpr uint8_t RuneMaxLevel = 15;
    inline constexpr uint8_t RuneMaxSubs = 4;

    struct RuneSub
    {
        RuneStat stat{};
        int32_t value = 0;
        uint8_t rolls = 0;
    };

    struct Rune
    {
        uint32_t id = 0;
        uint8_t set = 0;
        uint8_t slot = 0;
        uint8_t grade = 0;
        uint8_t level = 0;
        RuneStat main{};
        std::optional<RuneSub> innate;
        std::vector<RuneSub> subs;
        bool locked = false;
        uint32_t petId = 0;
        uint32_t revision = 0;
    };
}

#endif
