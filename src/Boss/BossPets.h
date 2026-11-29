#ifndef COA_PET_BATTLE_BOSS_BOSS_PETS_H
#define COA_PET_BATTLE_BOSS_BOSS_PETS_H

#include "BossRules.h"
#include "ObjectGuid.h"
#include <map>
#include <mutex>
#include <string>
#include <vector>
#include <utility>

class Creature;
class Map;
class Player;
class Unit;

namespace CoAPetBattles::Boss
{
    class BossPets
    {
    public:
        static BossPets* instance();

        void Load();
        void OnBossState(uint32_t encounter, uint8_t newState, uint8_t oldState, Map* map);
        void OnDeath(Unit* unit);
        void OnPlayerEnter(Map* map, Player* player);
        void OnInstanceRemoved(uint32_t instanceId);
        bool Hello(Player* player, Creature* creature);
        bool Select(Player* player, Creature* creature, uint32_t action);
        void RecordVictory(uint32_t account, uint32_t bossEntry);
        std::vector<std::string> Describe(Player* player);
        bool ChallengeNearest(Player* player);

    private:
        using Key = std::pair<uint32_t, uint32_t>;

        void Created(Map* map, SpawnRow const& row);
        void Spawn(Map* map, SpawnRow const& row);
        void Save(SpawnRow const& row);
        bool Enabled() const;

        std::mutex _lock;
        BossSpawns _spawns;
        std::map<Key, ObjectGuid> _live;
        std::map<ObjectGuid, Key> _keys;
    };
}

#define sBossPets CoAPetBattles::Boss::BossPets::instance()

#endif
