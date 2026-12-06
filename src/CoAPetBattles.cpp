#include "AccountScript.h"
#include "AllCreatureScript.h"
#include "AllMapScript.h"
#include "Battle/PetBattles.h"
#include "Boss/BossPets.h"
#include "GlobalScript.h"
#include "InstanceScript.h"
#include "PetBattleDataStore.h"
#include "Player.h"
#include "PlayerScript.h"
#include "Protocol/AddonChannel.h"
#include "SharedDefines.h"
#include "Store/PetJournalStore.h"
#include "Store/PetRuneStore.h"
#include "UnitScript.h"
#include "Wild/WildPets.h"
#include "WorldScript.h"

namespace
{
    void Forward(std::string const& module, std::string const& action)
    {
        sAddonChannel->On(module, action, [module, action](Player* player, std::string const& payload)
        {
            sPetBattles->Message(player, module, action, payload);
        });
    }

    class PetBattlesWorld : public WorldScript
    {
    public:
        PetBattlesWorld() : WorldScript("coa_pet_battles_world",
            { WORLDHOOK_ON_AFTER_CONFIG_LOAD, WORLDHOOK_ON_STARTUP, WORLDHOOK_ON_UPDATE, WORLDHOOK_ON_SHUTDOWN }) { }

        void OnAfterConfigLoad(bool) override
        {
            sPetBattleData->LoadSettings();
        }

        void OnStartup() override
        {
            sPetBattleData->Load();
            sBossPets->Load();
            for (char const* action : { "start", "cmd", "quit", "clean" })
                Forward("pbt", action);
            for (char const* action : { "list", "abil", "setabil", "setteam", "active", "feed", "summon", "dismiss",
                "prime", "hello2", "list2", "abil2", "setabil2", "setteam2", "active2", "feed2", "summon2",
                "release2", "spells2", "runes2", "requip2", "runequip2", "rup2", "rsell2", "rlock2" })
                Forward("pbj", action);
        }

        void OnUpdate(uint32 diff) override
        {
            sAddonChannel->Update(diff);
            sPetBattles->Update(diff);
            sWildPets->Update(diff);
            sPetJournals->Update();
            sPetRunes->Update();
        }

        void OnShutdown() override
        {
            sWildPets->Shutdown();
            sPetBattles->Shutdown();
        }
    };

    class PetBattlesPlayer : public PlayerScript
    {
    public:
        PetBattlesPlayer() : PlayerScript("coa_pet_battles_player",
            { PLAYERHOOK_ON_LOGIN, PLAYERHOOK_ON_LOGOUT, PLAYERHOOK_ON_LEARN_SPELL,
              PLAYERHOOK_CAN_PLAYER_USE_PRIVATE_CHAT }) { }

        bool OnPlayerCanUseChat(Player* player, uint32 type, uint32 language, std::string& message,
            Player* receiver) override
        {
            if (type != CHAT_MSG_WHISPER || language != LANG_ADDON || receiver != player)
                return true;
            return !sAddonChannel->Receive(player, message);
        }

        void OnPlayerLogin(Player* player) override
        {
            sPetJournals->Login(player);
            sPetRunes->Login(player);
            sPetBattles->Login(player);
        }

        void OnPlayerLogout(Player* player) override
        {
            sPetBattles->Logout(player);
            sAddonChannel->Forget(player);
            sPetJournals->Logout(player);
            sPetRunes->Logout(player);
        }

        void OnPlayerLearnSpell(Player* player, uint32 spellId) override
        {
            sPetJournals->LearnSpell(player, spellId);
        }
    };

    class PetBattlesWildCreatures : public AllCreatureScript
    {
    public:
        PetBattlesWildCreatures() : AllCreatureScript("coa_pet_battles_wild_creatures") { }

        bool CanCreatureGossipHello(Player* player, Creature* creature) override
        {
            return sBossPets->Hello(player, creature) || sWildPets->Hello(player, creature);
        }

        bool CanCreatureGossipSelect(Player* player, Creature* creature, uint32 /*sender*/, uint32 action) override
        {
            return sBossPets->Select(player, creature, action) || sWildPets->Select(player, creature, action);
        }
    };

    class PetBattlesBossEncounters : public GlobalScript
    {
    public:
        PetBattlesBossEncounters() : GlobalScript("coa_pet_battles_boss_encounters",
            { GLOBALHOOK_ON_BEFORE_SET_BOSS_STATE, GLOBALHOOK_ON_INSTANCEID_REMOVED }) { }

        void OnBeforeSetBossState(uint32 id, EncounterState newState, EncounterState oldState, Map* instance) override
        {
            sBossPets->OnBossState(id, uint8_t(newState), uint8_t(oldState), instance);
        }

        void OnInstanceIdRemoved(uint32 instanceId) override
        {
            sBossPets->OnInstanceRemoved(instanceId);
        }
    };

    class PetBattlesBossDeaths : public UnitScript
    {
    public:
        PetBattlesBossDeaths() : UnitScript("coa_pet_battles_boss_deaths", true, { UNITHOOK_ON_UNIT_DEATH }) { }

        void OnUnitDeath(Unit* unit, Unit* /*killer*/) override
        {
            sBossPets->OnDeath(unit);
        }
    };

    class PetBattlesBossMaps : public AllMapScript
    {
    public:
        PetBattlesBossMaps() : AllMapScript("coa_pet_battles_boss_maps", { ALLMAPHOOK_ON_PLAYER_ENTER_ALL }) { }

        void OnPlayerEnterAll(Map* map, Player* player) override
        {
            sBossPets->OnPlayerEnter(map, player);
        }
    };

    class PetBattlesAccount : public AccountScript
    {
    public:
        PetBattlesAccount() : AccountScript("coa_pet_battles_account", { ACCOUNTHOOK_ON_BEFORE_ACCOUNT_DELETE }) { }

        void OnBeforeAccountDelete(uint32 accountId) override
        {
            sPetJournals->DeleteAccount(accountId);
            sPetRunes->DeleteAccount(accountId);
        }
    };
}

void AddSC_coa_pet_battles_commands();

void AddSC_coa_pet_battles()
{
    new PetBattlesWorld();
    new PetBattlesPlayer();
    new PetBattlesAccount();
    new PetBattlesWildCreatures();
    new PetBattlesBossEncounters();
    new PetBattlesBossDeaths();
    new PetBattlesBossMaps();
    AddSC_coa_pet_battles_commands();
}
