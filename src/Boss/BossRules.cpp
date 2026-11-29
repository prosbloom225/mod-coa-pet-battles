#include "BossRules.h"

namespace CoAPetBattles::Boss
{
    std::optional<SpawnRow> BossSpawns::OnEncounterState(uint32_t instanceId, BossDef const& boss, uint8_t newState,
        uint8_t oldState, SpawnPoint at)
    {
        if (!WouldRecord(instanceId, boss, newState, oldState))
            return std::nullopt;
        return Record(instanceId, boss, at);
    }

    bool BossSpawns::WouldRecord(uint32_t instanceId, BossDef const& boss, uint8_t newState, uint8_t oldState) const
    {
        return boss.encounter && newState == EncounterDone && oldState != EncounterDone &&
            oldState != EncounterLoading && !Find(instanceId, boss.bossEntry);
    }

    std::optional<SpawnRow> BossSpawns::OnDeath(uint32_t instanceId, BossDef const& boss, SpawnPoint at)
    {
        if (boss.encounter)
            return std::nullopt;
        return Record(instanceId, boss, at);
    }

    std::optional<SpawnRow> BossSpawns::Record(uint32_t instanceId, BossDef const& boss, SpawnPoint at)
    {
        auto const [row, added] = _rows.emplace(std::make_pair(instanceId, boss.bossEntry),
            SpawnRow { instanceId, boss.bossEntry, boss.map, at, SpawnState::Waiting });
        if (!added)
            return std::nullopt;
        return row->second;
    }

    std::vector<SpawnRow> BossSpawns::Waiting(uint32_t instanceId) const
    {
        std::vector<SpawnRow> waiting;
        for (auto row = _rows.lower_bound({ instanceId, 0 }); row != _rows.end() && row->first.first == instanceId;
            ++row)
            if (row->second.state == SpawnState::Waiting)
                waiting.push_back(row->second);
        return waiting;
    }

    SpawnRow const* BossSpawns::Find(uint32_t instanceId, uint32_t bossEntry) const
    {
        auto const row = _rows.find({ instanceId, bossEntry });
        return row == _rows.end() ? nullptr : &row->second;
    }

    bool BossSpawns::Claim(uint32_t instanceId, uint32_t bossEntry)
    {
        auto const row = _rows.find({ instanceId, bossEntry });
        if (row == _rows.end() || row->second.state != SpawnState::Waiting)
            return false;
        row->second.state = SpawnState::Used;
        return true;
    }

    void BossSpawns::Release(uint32_t instanceId, uint32_t bossEntry)
    {
        auto const row = _rows.find({ instanceId, bossEntry });
        if (row != _rows.end())
            row->second.state = SpawnState::Waiting;
    }

    void BossSpawns::Remove(uint32_t instanceId)
    {
        auto row = _rows.lower_bound({ instanceId, 0 });
        while (row != _rows.end() && row->first.first == instanceId)
            row = _rows.erase(row);
    }

    void BossSpawns::Load(std::vector<SpawnRow> rows)
    {
        _rows.clear();
        for (SpawnRow const& row : rows)
            _rows[{ row.instanceId, row.bossEntry }] = row;
    }
}
