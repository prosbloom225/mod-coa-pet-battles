#include "BossPets.h"
#include "Battle/PetBattles.h"
#include "Creature.h"
#include "DatabaseEnv.h"
#include "GameTime.h"
#include "Log.h"
#include "Map.h"
#include "ObjectMgr.h"
#include "PetBattleDataStore.h"
#include "Player.h"
#include "ScriptedGossip.h"
#include "TemporarySummon.h"

namespace CoAPetBattles::Boss
{
    namespace
    {
        constexpr uint32_t PeacefulFaction = 35;
        constexpr uint32_t NormalPhase = 1;
        constexpr uint32_t ChallengeAction = 1;
        constexpr uint32_t LeaveAction = 2;
        constexpr float SearchRange = 500.0f;

        std::optional<SpawnPoint> DatabaseSpawn(uint32_t entry, uint32_t map)
        {
            for (auto const& [spawnId, data] : sObjectMgr->GetAllCreatureData())
                if (data.id == entry && data.mapid == map)
                    return SpawnPoint { data.posX, data.posY, data.posZ, data.orientation };
            return std::nullopt;
        }

        std::optional<SpawnPoint> HomeOf(uint32_t entry, Map* map)
        {
            for (bool const alive : { false, true })
                for (auto const& reference : map->GetPlayers())
                    if (Player* player = reference.GetSource())
                        if (Creature* boss = player->FindNearestCreature(entry, SearchRange, alive))
                        {
                            Position const& home = boss->GetHomePosition();
                            return SpawnPoint { home.GetPositionX(), home.GetPositionY(), home.GetPositionZ(),
                                home.GetOrientation() };
                        }
            return std::nullopt;
        }

        std::optional<SpawnPoint> SpawnPointOf(uint32_t entry, Map* map)
        {
            if (std::optional<SpawnPoint> point = DatabaseSpawn(entry, map->GetId()))
                return point;
            return HomeOf(entry, map);
        }
    }

    BossPets* BossPets::instance()
    {
        static BossPets pets;
        return &pets;
    }

    bool BossPets::Enabled() const
    {
        return sPetBattleData->IsLoaded() && sPetBattleData->Boss().enabled;
    }

    void BossPets::Load()
    {
        std::lock_guard<std::mutex> guard(_lock);
        CharacterDatabase.DirectExecute("DELETE FROM `coa_pet_boss_spawn` WHERE `instance_id` NOT IN "
            "(SELECT `id` FROM `instance`)");
        std::vector<SpawnRow> rows;
        if (QueryResult result = CharacterDatabase.Query("SELECT `instance_id`, `boss_entry`, `map`, `x`, `y`, `z`, "
            "`o`, `state` FROM `coa_pet_boss_spawn`"))
        {
            do
            {
                Field* f = result->Fetch();
                rows.push_back({ f[0].Get<uint32>(), f[1].Get<uint32>(), f[2].Get<uint32>(),
                    { f[3].Get<float>(), f[4].Get<float>(), f[5].Get<float>(), f[6].Get<float>() },
                    f[7].Get<uint8>() == uint8_t(SpawnState::Used) ? SpawnState::Used : SpawnState::Waiting });
            } while (result->NextRow());
        }
        LOG_INFO("server.loading", "Loaded {} boss pet spawns", rows.size());
        _spawns.Load(std::move(rows));
    }

    void BossPets::OnBossState(uint32_t encounter, uint8_t newState, uint8_t oldState, Map* map)
    {
        std::lock_guard<std::mutex> guard(_lock);
        if (!Enabled() || !map || !map->IsDungeon() || newState != EncounterDone)
            return;
        for (auto const& [entry, boss] : sPetBattleData->Data().bosses)
        {
            if (boss.map != map->GetId() || !boss.encounter || *boss.encounter != encounter ||
                !_spawns.WouldRecord(map->GetInstanceId(), boss, newState, oldState))
                continue;
            std::optional<SpawnPoint> const point = SpawnPointOf(entry, map);
            if (!point)
            {
                LOG_ERROR("module", "Boss pet {}: no spawn point on map {}", entry, map->GetId());
                continue;
            }
            if (std::optional<SpawnRow> row = _spawns.OnEncounterState(map->GetInstanceId(), boss, newState,
                oldState, *point))
                Created(map, *row);
        }
    }

    void BossPets::OnDeath(Unit* unit)
    {
        Creature* creature = unit ? unit->ToCreature() : nullptr;
        if (!Enabled() || !creature || !creature->GetMap()->IsDungeon())
            return;
        BossDef const* boss = sPetBattleData->FindBoss(creature->GetEntry());
        if (!boss || boss->encounter || boss->map != creature->GetMapId())
            return;
        std::lock_guard<std::mutex> guard(_lock);
        if (_spawns.Find(creature->GetInstanceId(), boss->bossEntry))
            return;
        std::optional<SpawnPoint> const point = SpawnPointOf(boss->bossEntry, creature->GetMap());
        if (!point)
            return;
        if (std::optional<SpawnRow> row = _spawns.OnDeath(creature->GetInstanceId(), *boss, *point))
            Created(creature->GetMap(), *row);
    }

    void BossPets::Created(Map* map, SpawnRow const& row)
    {
        Save(row);
        Spawn(map, row);
    }

    void BossPets::OnPlayerEnter(Map* map, Player* /*player*/)
    {
        std::lock_guard<std::mutex> guard(_lock);
        if (!Enabled() || !map || !map->IsDungeon())
            return;
        for (SpawnRow const& row : _spawns.Waiting(map->GetInstanceId()))
        {
            auto const live = _live.find({ row.instanceId, row.bossEntry });
            if (live != _live.end() && map->GetCreature(live->second))
                continue;
            Spawn(map, row);
        }
    }

    void BossPets::Spawn(Map* map, SpawnRow const& row)
    {
        BossDef const* boss = sPetBattleData->FindBoss(row.bossEntry);
        uint32_t const standIn = boss ? sPetBattleData->StandInEntry(boss->species) : 0;
        if (!standIn)
        {
            LOG_ERROR("module", "Boss pet {}: species has no stand-in creature", row.bossEntry);
            return;
        }
        TempSummon* summon = map->SummonCreature(standIn, Position(row.at.x, row.at.y, row.at.z, row.at.o));
        if (!summon)
        {
            LOG_ERROR("module", "Boss pet {}: creature {} could not be summoned on map {}", row.bossEntry, standIn,
                row.map);
            return;
        }
        summon->SetReactState(REACT_PASSIVE);
        summon->SetFaction(PeacefulFaction);
        summon->SetNpcFlag(UNIT_NPC_FLAG_GOSSIP);
        summon->SetPhaseMask(NormalPhase, true);
        Key const key { row.instanceId, row.bossEntry };
        auto const old = _live.find(key);
        if (old != _live.end())
            _keys.erase(old->second);
        _live[key] = summon->GetGUID();
        _keys[summon->GetGUID()] = key;
    }

    void BossPets::Save(SpawnRow const& row)
    {
        CharacterDatabase.Execute("REPLACE INTO `coa_pet_boss_spawn` (`instance_id`, `boss_entry`, `map`, `x`, `y`, "
            "`z`, `o`, `state`) VALUES ({}, {}, {}, {}, {}, {}, {}, {})", row.instanceId, row.bossEntry, row.map,
            row.at.x, row.at.y, row.at.z, row.at.o, uint32_t(row.state));
    }

    void BossPets::OnInstanceRemoved(uint32_t instanceId)
    {
        std::lock_guard<std::mutex> guard(_lock);
        _spawns.Remove(instanceId);
        for (auto live = _live.begin(); live != _live.end();)
        {
            if (live->first.first == instanceId)
            {
                _keys.erase(live->second);
                live = _live.erase(live);
            }
            else
                ++live;
        }
        CharacterDatabase.Execute("DELETE FROM `coa_pet_boss_spawn` WHERE `instance_id` = {}", instanceId);
    }

    bool BossPets::Hello(Player* player, Creature* creature)
    {
        std::lock_guard<std::mutex> guard(_lock);
        auto const key = _keys.find(creature->GetGUID());
        if (key == _keys.end())
            return false;
        ClearGossipMenuFor(player);
        AddGossipItemFor(player, GOSSIP_ICON_CHAT, "Challenge " + creature->GetName() + " to a pet battle",
            GOSSIP_SENDER_MAIN, ChallengeAction);
        AddGossipItemFor(player, GOSSIP_ICON_CHAT, "Never mind", GOSSIP_SENDER_MAIN, LeaveAction);
        SendGossipMenuFor(player, DEFAULT_GOSSIP_MESSAGE, creature->GetGUID());
        return true;
    }

    bool BossPets::Select(Player* player, Creature* creature, uint32_t action)
    {
        std::lock_guard<std::mutex> guard(_lock);
        auto const found = _keys.find(creature->GetGUID());
        if (found == _keys.end())
            return false;
        CloseGossipMenuFor(player);
        Key const key = found->second;
        BossDef const* boss = sPetBattleData->FindBoss(key.second);
        if (action != ChallengeAction || !boss || !Enabled() || sPetBattles->InBattle(player))
            return true;
        if (!_spawns.Claim(key.first, key.second))
            return true;
        if (!sPetBattles->StartBoss(player, *boss))
        {
            _spawns.Release(key.first, key.second);
            return true;
        }
        if (SpawnRow const* row = _spawns.Find(key.first, key.second))
            Save(*row);
        _keys.erase(found);
        _live.erase(key);
        creature->DespawnOrUnsummon();
        return true;
    }

    void BossPets::RecordVictory(uint32_t account, uint32_t bossEntry)
    {
        uint32_t const now = static_cast<uint32_t>(GameTime::GetGameTime().count());
        CharacterDatabase.Execute("INSERT INTO `coa_pet_boss_victory` (`account`, `boss_entry`, `wins`, `first_win`, "
            "`last_win`) VALUES ({}, {}, 1, {}, {}) ON DUPLICATE KEY UPDATE `wins` = `wins` + 1, `last_win` = {}",
            account, bossEntry, now, now, now);
    }

    std::vector<std::string> BossPets::Describe(Player* player)
    {
        std::lock_guard<std::mutex> guard(_lock);
        std::vector<std::string> lines;
        Map* map = player->GetMap();
        for (auto const& [entry, boss] : sPetBattleData->Data().bosses)
        {
            SpawnRow const* row = _spawns.Find(map->GetInstanceId(), entry);
            if (!row)
                continue;
            auto const live = _live.find({ row->instanceId, entry });
            bool const present = live != _live.end() && map->GetCreature(live->second);
            lines.push_back(std::to_string(entry) + " " + (row->state == SpawnState::Used ? "used" : "waiting") +
                (present ? " present" : "") + " at " + std::to_string(int32_t(row->at.x)) + " " +
                std::to_string(int32_t(row->at.y)) + " " + std::to_string(int32_t(row->at.z)));
        }
        return lines;
    }

    bool BossPets::ChallengeNearest(Player* player)
    {
        Creature* nearest = nullptr;
        {
            std::lock_guard<std::mutex> guard(_lock);
            Map* map = player->GetMap();
            for (auto const& [key, creatureGuid] : _live)
                if (key.first == map->GetInstanceId())
                    if (Creature* creature = map->GetCreature(creatureGuid))
                        if (!nearest || player->GetDistance(creature) < player->GetDistance(nearest))
                            nearest = creature;
        }
        if (!nearest)
            return false;
        player->NearTeleportTo(nearest->GetPositionX() + 2.0f, nearest->GetPositionY(), nearest->GetPositionZ(),
            player->GetOrientation());
        return Select(player, nearest, ChallengeAction);
    }
}
