#include "Runes.h"
#include "Engine/RuneFactory.h"
#include <algorithm>

namespace CoAPetBattles::Store
{
    char const* RuneResultName(RuneResult result)
    {
        switch (result)
        {
            case RuneResult::Ok: return "Ok";
            case RuneResult::NoRune: return "NoRune";
            case RuneResult::NoPet: return "NoPet";
            case RuneResult::Locked: return "Locked";
            case RuneResult::Equipped: return "Equipped";
            case RuneResult::InBattle: return "InBattle";
            case RuneResult::MaxLevel: return "MaxLevel";
            case RuneResult::CannotPay: return "CannotPay";
            case RuneResult::Full: return "Full";
        }
        return "Unknown";
    }

    RuneCollection::RuneCollection(uint32_t account, std::vector<Engine::Rune> runes, uint32_t lastId,
        uint32_t revision) : _account(account), _lastId(lastId), _revision(revision)
    {
        for (Engine::Rune& rune : runes)
        {
            _lastId = std::max(_lastId, rune.id);
            _revision = std::max(_revision, rune.revision);
            uint32_t const id = rune.id;
            _runes[id] = std::move(rune);
        }
    }

    Engine::Rune const* RuneCollection::Find(uint32_t id) const
    {
        auto const found = _runes.find(id);
        return found == _runes.end() ? nullptr : &found->second;
    }

    std::vector<Engine::Rune const*> RuneCollection::EquippedOn(uint32_t petId) const
    {
        std::vector<Engine::Rune const*> equipped;
        if (petId == 0)
            return equipped;
        for (auto const& [id, rune] : _runes)
            if (rune.petId == petId)
                equipped.push_back(&rune);
        std::sort(equipped.begin(), equipped.end(),
            [](Engine::Rune const* a, Engine::Rune const* b) { return a->slot < b->slot; });
        return equipped;
    }

    std::vector<Engine::Rune const*> RuneCollection::All() const
    {
        std::vector<Engine::Rune const*> all;
        for (auto const& [id, rune] : _runes)
            all.push_back(&rune);
        return all;
    }

    size_t RuneCollection::Unequipped() const
    {
        return size_t(std::count_if(_runes.begin(), _runes.end(), [](auto const& entry) { return !entry.second.petId; }));
    }

    void RuneCollection::Write(Engine::Rune& rune)
    {
        rune.revision = ++_revision;
        _writes.push_back({ rune.id, rune.revision, false });
    }

    RuneAdd RuneCollection::Add(Engine::Rune rune, Engine::RuneSettings const& settings)
    {
        if (Unequipped() >= settings.storageCap)
            return { 0, Engine::SellValue(settings, rune) };
        rune.id = ++_lastId;
        rune.petId = 0;
        rune.locked = false;
        Engine::Rune& stored = _runes[rune.id] = std::move(rune);
        Write(stored);
        return { stored.id, 0 };
    }

    RuneResult RuneCollection::Equip(uint32_t runeId, uint32_t petId, Journal const& journal)
    {
        auto const found = _runes.find(runeId);
        if (found == _runes.end())
            return RuneResult::NoRune;
        if (!journal.Pet(petId))
            return RuneResult::NoPet;
        if (_inBattle)
            return RuneResult::InBattle;
        Engine::Rune& rune = found->second;
        if (rune.petId == petId)
            return RuneResult::Ok;
        for (auto& [id, other] : _runes)
            if (other.petId == petId && other.slot == rune.slot)
            {
                other.petId = 0;
                Write(other);
            }
        rune.petId = petId;
        Write(rune);
        return RuneResult::Ok;
    }

    RuneResult RuneCollection::Unequip(uint32_t runeId)
    {
        auto const found = _runes.find(runeId);
        if (found == _runes.end())
            return RuneResult::NoRune;
        if (_inBattle)
            return RuneResult::InBattle;
        if (found->second.petId == 0)
            return RuneResult::Ok;
        found->second.petId = 0;
        Write(found->second);
        return RuneResult::Ok;
    }

    std::vector<uint32_t> RuneCollection::UnequipPet(uint32_t petId)
    {
        std::vector<uint32_t> released;
        if (petId == 0)
            return released;
        for (auto& [id, rune] : _runes)
            if (rune.petId == petId)
            {
                rune.petId = 0;
                Write(rune);
                released.push_back(id);
            }
        return released;
    }

    RuneResult RuneCollection::Lock(uint32_t runeId, bool locked)
    {
        auto const found = _runes.find(runeId);
        if (found == _runes.end())
            return RuneResult::NoRune;
        if (found->second.locked == locked)
            return RuneResult::Ok;
        found->second.locked = locked;
        Write(found->second);
        return RuneResult::Ok;
    }

    RuneResult RuneCollection::PowerUp(uint32_t runeId, uint8_t toLevel, Engine::RuneData const& data,
        Engine::RuneSettings const& settings, Engine::Rng& rng, std::function<bool(uint32_t)> const& spend)
    {
        auto const found = _runes.find(runeId);
        if (found == _runes.end())
            return RuneResult::NoRune;
        if (_inBattle)
            return RuneResult::InBattle;
        Engine::Rune& rune = found->second;
        if (toLevel <= rune.level || toLevel > Engine::RuneMaxLevel)
            return RuneResult::MaxLevel;
        uint32_t const cost = Engine::SpentTo(settings, rune.grade, toLevel) -
            Engine::SpentTo(settings, rune.grade, rune.level);
        if (!spend(cost))
            return RuneResult::CannotPay;
        while (rune.level < toLevel && Engine::PowerUpOnce(data, rune, rng))
        {
        }
        Write(rune);
        return RuneResult::Ok;
    }

    std::pair<RuneResult, uint32_t> RuneCollection::Sell(std::vector<uint32_t> const& ids,
        Engine::RuneSettings const& settings)
    {
        if (_inBattle)
            return { RuneResult::InBattle, 0 };
        for (uint32_t id : ids)
        {
            Engine::Rune const* rune = Find(id);
            if (!rune)
                return { RuneResult::NoRune, 0 };
            if (rune->petId)
                return { RuneResult::Equipped, 0 };
            if (rune->locked)
                return { RuneResult::Locked, 0 };
        }
        uint32_t refund = 0;
        for (uint32_t id : ids)
        {
            auto const found = _runes.find(id);
            if (found == _runes.end())
                continue;
            refund += Engine::SellValue(settings, found->second);
            _writes.push_back({ id, ++_revision, true });
            _runes.erase(found);
        }
        return { RuneResult::Ok, refund };
    }

    std::vector<RuneWrite> RuneCollection::TakeWrites()
    {
        std::vector<RuneWrite> writes;
        writes.swap(_writes);
        return writes;
    }

    RuneCollection* RuneCollections::Login(uint32_t account, uint64_t character,
        std::function<RuneRows()> const& load)
    {
        _refs.Acquire(account, character);
        auto found = _collections.find(account);
        if (found == _collections.end())
        {
            RuneRows rows = load();
            found = _collections.emplace(account, std::make_unique<RuneCollection>(account, std::move(rows.runes),
                rows.lastId, rows.revision)).first;
        }
        return found->second.get();
    }

    bool RuneCollections::Logout(uint32_t account, uint64_t character)
    {
        if (!_refs.Release(account, character))
            return false;
        _collections.erase(account);
        return true;
    }

    RuneCollection* RuneCollections::Get(uint32_t account)
    {
        auto const found = _collections.find(account);
        return found == _collections.end() ? nullptr : found->second.get();
    }

    void RuneCollections::WriteStarted(uint32_t account)
    {
        _refs.WriteStarted(account);
    }

    void RuneCollections::WriteFinished(uint32_t account)
    {
        if (_refs.WriteFinished(account))
            _collections.erase(account);
    }

    void RuneCollections::Erase(uint32_t account)
    {
        _collections.erase(account);
    }
}
