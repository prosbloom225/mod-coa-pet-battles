#ifndef COA_PET_BATTLE_BOSS_BOSS_RULES_H
#define COA_PET_BATTLE_BOSS_BOSS_RULES_H

#include "PetBattleData.h"
#include <cstdint>
#include <map>
#include <optional>
#include <utility>
#include <vector>

namespace CoAPetBattles::Boss
{
    inline constexpr uint8_t EncounterDone = 3;
    inline constexpr uint8_t EncounterLoading = 5;

    enum class SpawnState : uint8_t
    {
        Waiting = 0,
        Used = 1
    };

    struct SpawnPoint
    {
        float x = 0;
        float y = 0;
        float z = 0;
        float o = 0;
    };

    struct SpawnRow
    {
        uint32_t instanceId = 0;
        uint32_t bossEntry = 0;
        uint32_t map = 0;
        SpawnPoint at;
        SpawnState state = SpawnState::Waiting;
    };

    class BossSpawns
    {
    public:
        std::optional<SpawnRow> OnEncounterState(uint32_t instanceId, BossDef const& boss, uint8_t newState,
            uint8_t oldState, SpawnPoint at);
        bool WouldRecord(uint32_t instanceId, BossDef const& boss, uint8_t newState, uint8_t oldState) const;
        std::optional<SpawnRow> OnDeath(uint32_t instanceId, BossDef const& boss, SpawnPoint at);
        std::vector<SpawnRow> Waiting(uint32_t instanceId) const;
        SpawnRow const* Find(uint32_t instanceId, uint32_t bossEntry) const;
        bool Claim(uint32_t instanceId, uint32_t bossEntry);
        void Release(uint32_t instanceId, uint32_t bossEntry);
        void Remove(uint32_t instanceId);
        void Load(std::vector<SpawnRow> rows);

    private:
        std::optional<SpawnRow> Record(uint32_t instanceId, BossDef const& boss, SpawnPoint at);

        std::map<std::pair<uint32_t, uint32_t>, SpawnRow> _rows;
    };
}

#endif
