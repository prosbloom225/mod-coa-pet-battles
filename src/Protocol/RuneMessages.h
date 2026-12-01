#ifndef COA_PET_BATTLE_PROTOCOL_RUNE_MESSAGES_H
#define COA_PET_BATTLE_PROTOCOL_RUNE_MESSAGES_H

#include "Engine/Catalog.h"
#include "Engine/Rng.h"
#include "Engine/Rune.h"
#include "Store/Journal.h"
#include "Store/Runes.h"
#include <functional>
#include <string>
#include <string_view>

namespace CoAPetBattles::Protocol
{
    struct RuneReply
    {
        std::function<void(std::string_view action, std::string const& payload)> send;
        std::function<uint32_t()> rodCount;
        std::function<bool(uint32_t count)> spendRod;
        std::function<void(uint32_t count)> giveRod;
        std::function<bool()> inBattle;
    };

    bool IsRuneAction(std::string_view action);
    std::string RuneMessage(Engine::RuneData const& data, Engine::Rune const& rune);
    uint32_t RuneEfficiency(Engine::RuneData const& data, Engine::Rune const& rune);
    std::string RuneStatsMessage(Engine::Catalog const& catalog, Engine::RuneData const& data,
        Engine::RuneSettings const& settings, Store::RuneCollection const& runes, Store::OwnedPet const& pet);
    bool HandleRuneMessage(Engine::Catalog const& catalog, Engine::RuneData const& data,
        Engine::RuneSettings const& settings, Store::RuneCollection& runes, Store::Journal const& journal,
        Engine::Rng& rng, std::string_view action, std::string_view payload, RuneReply const& reply);
}

#endif
