#ifndef COA_PET_BATTLE_STORE_RUNES_H
#define COA_PET_BATTLE_STORE_RUNES_H

#include "AccountRefs.h"
#include "Engine/Rng.h"
#include "Engine/Rune.h"
#include "Journal.h"
#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <utility>
#include <vector>

namespace CoAPetBattles::Store
{
    enum class RuneResult
    {
        Ok,
        NoRune,
        NoPet,
        Locked,
        Equipped,
        InBattle,
        MaxLevel,
        CannotPay,
        Full,
    };

    char const* RuneResultName(RuneResult result);

    struct RuneWrite
    {
        uint32_t runeId = 0;
        uint32_t revision = 0;
        bool sold = false;
    };

    struct RuneAdd
    {
        uint32_t id = 0;
        uint32_t refund = 0;
    };

    struct RuneRows
    {
        std::vector<Engine::Rune> runes;
        uint32_t lastId = 0;
        uint32_t revision = 0;
    };

    class RuneCollection
    {
    public:
        RuneCollection(uint32_t account, std::vector<Engine::Rune> runes, uint32_t lastId = 0, uint32_t revision = 0);

        uint32_t Account() const { return _account; }
        Engine::Rune const* Find(uint32_t id) const;
        std::vector<Engine::Rune const*> EquippedOn(uint32_t petId) const;
        std::vector<Engine::Rune const*> All() const;
        size_t Unequipped() const;

        RuneAdd Add(Engine::Rune rune, Engine::RuneSettings const& settings);
        RuneResult Equip(uint32_t runeId, uint32_t petId, Journal const& journal);
        RuneResult Unequip(uint32_t runeId);
        std::vector<uint32_t> UnequipPet(uint32_t petId);
        RuneResult Lock(uint32_t runeId, bool locked);
        RuneResult PowerUp(uint32_t runeId, uint8_t toLevel, Engine::RuneData const& data,
            Engine::RuneSettings const& settings, Engine::Rng& rng, std::function<bool(uint32_t)> const& spend);
        std::pair<RuneResult, uint32_t> Sell(std::vector<uint32_t> const& ids, Engine::RuneSettings const& settings);
        void SetInBattle(bool inBattle) { _inBattle = inBattle; }
        bool InBattle() const { return _inBattle; }

        std::vector<RuneWrite> TakeWrites();

    private:
        void Write(Engine::Rune& rune);

        uint32_t _account;
        std::map<uint32_t, Engine::Rune> _runes;
        uint32_t _lastId = 0;
        uint32_t _revision = 0;
        bool _inBattle = false;
        std::vector<RuneWrite> _writes;
    };

    class RuneCollections
    {
    public:
        RuneCollection* Login(uint32_t account, uint64_t character,
            std::function<RuneRows()> const& load);
        bool Logout(uint32_t account, uint64_t character);
        RuneCollection* Get(uint32_t account);
        void WriteStarted(uint32_t account);
        void WriteFinished(uint32_t account);
        void Erase(uint32_t account);

    private:
        AccountRefs _refs;
        std::map<uint32_t, std::unique_ptr<RuneCollection>> _collections;
    };
}

#endif
