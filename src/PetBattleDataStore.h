#ifndef COA_PET_BATTLE_DATA_STORE_H
#define COA_PET_BATTLE_DATA_STORE_H

#include "Engine/Catalog.h"
#include "PetBattleData.h"
#include <memory>

namespace CoAPetBattles
{
    class PetBattleDataStore
    {
    public:
        static PetBattleDataStore* instance();

        void LoadSettings();
        void Load();

        bool IsLoaded() const { return _loaded; }
        DataSet const& Data() const { return _data; }
        Settings const& Config() const { return _settings; }
        WildSettings const& Wild() const { return _wild; }
        BossSettings const& Boss() const { return _boss; }
        AllySettings const& Ally() const { return _ally; }
        Engine::RuneSettings const& Runes() const { return _runes; }
        bool CombatLog() const { return _combatLog; }
        std::shared_ptr<Engine::Catalog const> Catalog() const { return _catalog; }

        Species const* FindSpecies(uint32_t entry) const;
        Ability const* FindAbility(uint32_t id) const;
        Zone const* FindZone(uint32_t zone) const;
        std::vector<Presentation const*> PresentationsOf(uint32_t species) const;
        uint32_t StandInEntry(uint32_t species) const;
        BossDef const* FindBoss(uint32_t bossEntry) const;

    private:
        bool _enabled = true;
        bool _loaded = false;
        DataSet _data;
        Settings _settings;
        WildSettings _wild;
        BossSettings _boss;
        AllySettings _ally;
        Engine::RuneSettings _runes;
        bool _combatLog = true;
        std::shared_ptr<Engine::Catalog const> _catalog;
    };
}

#define sPetBattleData CoAPetBattles::PetBattleDataStore::instance()

#endif
