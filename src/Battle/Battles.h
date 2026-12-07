#ifndef COA_PET_BATTLE_BATTLE_BATTLES_H
#define COA_PET_BATTLE_BATTLE_BATTLES_H

#include "Engine/RuneBonus.h"
#include "Store/Runes.h"
#include "Engine/Battle.h"
#include "Engine/Catalog.h"
#include "PetScale.h"
#include "Protocol/AddonMessage.h"
#include "Protocol/JournalMessages.h"
#include "Scheduler.h"
#include "Store/Journal.h"
#include <random>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace CoAPetBattles::Battle
{
    using Side = Engine::Side;

    struct Spawned
    {
        uint64_t handle = 0;
        uint32_t display = 0;
    };

    enum class CueKind { Cast, Effect, Aura, Unaura, Emote, Face, Lunge, Back, Jump, Health, Crate, Uncrate };

    struct Cue
    {
        CueKind kind = CueKind::Effect;
        Side side = Side::P;
        Side target = Side::P;
        uint32_t value = 0;
        uint32_t art = 0;
        bool ranged = false;
        bool heal = false;
        uint64_t character = 0;
    };

    enum class LogKind { Damage, Periodic, Heal, Miss, Kill };

    struct CombatLogEntry
    {
        LogKind kind = LogKind::Damage;
        uint64_t source = 0;
        uint64_t target = 0;
        uint32_t spell = 0;
        uint32_t amount = 0;
        uint32_t overkill = 0;
        uint32_t absorbed = 0;
        bool crit = false;
        bool dodge = false;
        uint32_t school = 0;
        uint32_t identity = 0;
    };

    class World
    {
    public:
        virtual ~World() = default;
        virtual void Send(uint64_t character, std::string_view module, std::string_view action,
            std::string const& payload) = 0;
        virtual bool Online(uint64_t character) const = 0;
        virtual bool Alive(uint64_t character) const = 0;
        virtual bool InCombat(uint64_t character) const = 0;
        virtual bool Gm(uint64_t character) const = 0;
        virtual uint32_t Account(uint64_t character) const = 0;
        virtual void MarkOrigin(uint64_t character) = 0;
        virtual bool Away(uint64_t character) const = 0;
        virtual std::optional<Spawned> Spawn(uint64_t character, Side side, uint32_t species, uint32_t display) = 0;
        virtual void Scale(uint64_t handle, double scale) = 0;
        virtual void Despawn(uint64_t handle) = 0;
        virtual std::vector<uint32_t> Displays(uint32_t species) const = 0;
        virtual uint32_t UnixNow() const = 0;
        virtual Store::Journal* JournalOf(uint64_t character) = 0;
        virtual void Flush(Store::Journal& journal) = 0;
        virtual void FlushRelease(Store::Journal& journal, std::function<void(bool)> complete)
        {
            Flush(journal);
            complete(true);
        }
        virtual void SyncCompanions(uint64_t character) = 0;
        virtual void Show(uint64_t handle, uint64_t other, Cue const& cue) = 0;
        virtual void Prime(uint64_t character, uint32_t entry, uint32_t species, uint32_t display) = 0;
        virtual std::optional<uint32_t> PrimeAll(uint64_t character) = 0;
        virtual std::optional<uint8_t> FoodLevel(uint32_t item) = 0;
        virtual bool HasItem(uint64_t character, uint32_t item) = 0;
        virtual void TakeItem(uint64_t character, uint32_t item) = 0;
        virtual void Summon(uint64_t character, uint32_t petId) = 0;
        virtual void Dismiss(uint64_t character) = 0;
        virtual uint32_t Follower(uint64_t character) = 0;
        virtual uint32_t FollowerId(uint64_t) { return 0; }
        virtual void DismissReleasedFollowers(uint32_t, uint32_t) { }
        virtual void Suppress(uint64_t character, bool on) = 0;
        virtual uint32_t SweepStandIns(uint64_t character, float yards) = 0;
        virtual void Refused(uint64_t, std::string const&) { }
        virtual void BossVictory(uint64_t, uint32_t) { }
        virtual void WildVictory(uint64_t) { }
        virtual std::vector<Engine::PetRuneBonus> RuneBonuses(uint64_t, std::vector<uint32_t> const&)
        {
            return {};
        }
        virtual void RunesInBattle(uint64_t, bool) { }
        virtual void RuneVictory(uint64_t, std::vector<uint8_t> const&, bool) { }
        virtual Store::RuneCollection* RunesOf(uint64_t) { return nullptr; }
        virtual void FlushRunes(Store::RuneCollection&) { }
        virtual Engine::RuneData const* RuneDataOf() const { return nullptr; }
        virtual Engine::RuneSettings const* RuneSettingsOf() const { return nullptr; }
        virtual uint32_t ItemCount(uint64_t, uint32_t) { return 0; }
        virtual bool TakeItems(uint64_t, uint32_t, uint32_t) { return false; }
        virtual void GiveItems(uint64_t, uint32_t, uint32_t) { }
        virtual void Log(uint64_t, CombatLogEntry const&) { }
        virtual void PetSpellPatch(uint64_t, Protocol::PatchState) { }
    };

    struct EnemySpec
    {
        uint32_t species = 0;
        double level = 1;
        double quality = 1;
        uint32_t display = 0;
        uint8_t breed = 0;
        uint32_t boss = 0;
        bool wild = false;
        double healthMultiplier = 1;
        double damageMultiplier = 1;
    };

    Engine::Pet BuildEnemy(Engine::Catalog const& catalog, EnemySpec const& enemy, Engine::Rng& rng);
    bool CanCapture(Engine::Battle const& battle, bool onePerBattle);

    class Session;

    struct FeedOutcome
    {
        bool inBattle = false;
        bool noFood = false;
        std::vector<std::string> fed;
        std::vector<std::string> unfed;
    };

    enum class XpRule
    {
        Encounter,
        Upstream,
    };

    class Battles
    {
    public:
        Battles(std::shared_ptr<Engine::Catalog const> catalog, DataSet const& data, ModelInfoLookup modelInfo,
            World& world, Scheduler& scheduler, Engine::Rng& rng);
        ~Battles();

        void Message(uint64_t character, std::string const& module, std::string const& action,
            std::string const& payload);
        bool Start(uint64_t character, std::optional<std::vector<EnemySpec>> enemies);
        bool Challenge(uint64_t character, std::string const& payload);
        FeedOutcome FeedHurtPets(uint64_t character, std::vector<Store::Food> const& foods);
        void Logout(uint64_t character);
        void Abandon(uint64_t character);
        uint32_t Clean(uint64_t character);
        void Watchdog();
        bool InBattle(uint64_t character) const;
        bool ToggleAutoplay(uint64_t character);
        bool Autoplays(uint64_t character) const { return _autoplay.contains(character); }
        std::vector<Engine::Pet> EnemiesOf(uint64_t character) const;
        void EndAll();
        void UseCatalog(std::shared_ptr<Engine::Catalog const> catalog);

        World& GetWorld() { return _world; }
        Scheduler& GetScheduler() { return _scheduler; }
        Engine::Rng& GetRng() { return _rng; }
        std::shared_ptr<Engine::Catalog const> GetCatalog() const { return _catalog; }
        PetScale const& GetScale() const { return _scale; }
        XpRule GetXpRule() const { return _xpRule; }
        void SetXpRule(XpRule rule) { _xpRule = rule; }
        bool OneCapturePerBattle() const { return _oneCapturePerBattle; }
        void SetOneCapturePerBattle(bool one) { _oneCapturePerBattle = one; }
        bool UsesOwnedIds(uint64_t character) const { return _ownedIdClients.contains(character); }
        void SendJournalPet(uint64_t character, Store::Journal const& journal, Store::OwnedPet const& pet,
            uint32_t now);
        void Unregister(uint64_t character, Session const* session);

    private:
        void Command(uint64_t character, std::string const& payload);
        void Quit(uint64_t character);
        bool OtherCharacterFighting(uint64_t character) const;
        void ClearLingering(uint64_t character);
        void NotifyRelease(uint32_t account, uint32_t petId);
        void FedRefresh(uint64_t character, uint32_t petId, uint32_t remaining, uint64_t stepMs);
        Protocol::JournalReply JournalReplyFor(uint64_t character, Store::Journal* journal, bool ownedIds);
        void RuneMessage(uint64_t character, Store::Journal const& journal, std::string const& action,
            std::string const& payload);

        std::shared_ptr<Engine::Catalog const> _catalog;
        PetScale _scale;
        World& _world;
        Scheduler& _scheduler;
        Engine::Rng& _rng;
        Engine::SeededRng _wildRuneRng { std::random_device {}() };
        XpRule _xpRule = XpRule::Encounter;
        bool _oneCapturePerBattle = true;
        std::set<uint64_t> _ownedIdClients;
        std::set<uint64_t> _autoplay;
        std::map<uint64_t, std::shared_ptr<Session>> _sessions;
        std::multimap<uint64_t, std::weak_ptr<Session>> _lingering;
    };
}

#endif
