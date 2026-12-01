#include "RuneMessages.h"
#include "Engine/PetFactory.h"
#include "Engine/RuneBonus.h"
#include "Engine/RuneFactory.h"
#include <algorithm>
#include <array>
#include <charconv>
#include <cmath>
#include <optional>
#include <set>
#include <vector>

namespace CoAPetBattles::Protocol
{
    namespace
    {
        std::optional<uint32_t> Number(std::string_view text)
        {
            uint32_t value = 0;
            auto const [end, error] = std::from_chars(text.data(), text.data() + text.size(), value);
            if (text.empty() || error != std::errc() || end != text.data() + text.size())
                return std::nullopt;
            return value;
        }

        std::optional<std::vector<uint32_t>> Numbers(std::string_view text, char separator, size_t exact = 0)
        {
            std::vector<uint32_t> values;
            while (true)
            {
                size_t const cut = text.find(separator);
                std::optional<uint32_t> const value = Number(text.substr(0, cut));
                if (!value)
                    return std::nullopt;
                values.push_back(*value);
                if (cut == std::string_view::npos)
                    break;
                text.remove_prefix(cut + 1);
            }
            if (exact && values.size() != exact)
                return std::nullopt;
            return values;
        }

        std::string Whole(double value)
        {
            return std::to_string(static_cast<int64_t>(std::floor(value + 0.5)));
        }

        std::string Tenths(double value)
        {
            int64_t const tenths = static_cast<int64_t>(std::floor(value * 10 + 0.5));
            return std::to_string(tenths / 10) + "." + std::to_string(tenths % 10);
        }

        struct Desk
        {
            Engine::Catalog const& catalog;
            Engine::RuneData const& data;
            Engine::RuneSettings const& settings;
            Store::RuneCollection& runes;
            Store::Journal const& journal;
            RuneReply const& reply;

            void Rune(uint32_t id) const
            {
                if (Engine::Rune const* rune = runes.Find(id))
                    reply.send("rune2", RuneMessage(data, *rune));
            }

            void Stats(uint32_t petId) const
            {
                if (Store::OwnedPet const* pet = journal.Pet(petId))
                    reply.send("rstat2", RuneStatsMessage(catalog, data, settings, runes, *pet));
            }

            void Rod() const
            {
                reply.send("rod2", std::to_string(reply.rodCount()));
            }

            bool Result(Store::RuneResult result) const
            {
                if (result == Store::RuneResult::Ok)
                    return true;
                reply.send("rerr2", Store::RuneResultName(result));
                return false;
            }
        };
    }

    bool IsRuneAction(std::string_view action)
    {
        static std::set<std::string_view> const actions = { "runes2", "requip2", "runequip2", "rup2", "rsell2",
            "rlock2" };
        return actions.contains(action);
    }

    std::string RuneMessage(Engine::RuneData const& data, Engine::Rune const& rune)
    {
        std::array<Engine::RuneSub, Engine::RuneMaxSubs> subs {};
        for (size_t i = 0; i < subs.size() && i < rune.subs.size(); ++i)
            subs[i] = rune.subs[i];
        auto const sub = [](Engine::RuneSub const& s)
        {
            return s.rolls ? std::to_string(uint32_t(s.stat)) + "," + std::to_string(s.value) + "," +
                std::to_string(s.rolls) : std::string("0,0,0");
        };
        std::string const innate = rune.innate ? std::to_string(uint32_t(rune.innate->stat)) + "," +
            std::to_string(rune.innate->value) : std::string("0,0");
        return std::to_string(rune.id) + "," + std::to_string(rune.set) + "," + std::to_string(rune.slot) + "," +
            std::to_string(rune.grade) + "," + std::to_string(rune.level) + "," + std::to_string(uint32_t(rune.main)) +
            "," + std::to_string(Engine::MainValue(data, rune.main, rune.grade, rune.level)) + "," + innate + "," +
            sub(subs[0]) + "," + sub(subs[1]) + "," + sub(subs[2]) + "," + sub(subs[3]) + "," +
            (rune.locked ? "1" : "0") + "," + std::to_string(rune.petId) + "," +
            std::to_string(RuneEfficiency(data, rune));
    }

    uint32_t RuneEfficiency(Engine::RuneData const& data, Engine::Rune const& rune)
    {
        double rolled = 0;
        double best = 0;
        auto const add = [&](Engine::RuneSub const& sub)
        {
            auto const range = data.sub.find({ sub.stat, rune.grade });
            if (range == data.sub.end() || sub.rolls == 0)
                return;
            rolled += sub.value;
            best += double(range->second.max) * sub.rolls;
        };
        if (rune.innate)
            add(*rune.innate);
        for (Engine::RuneSub const& sub : rune.subs)
            add(sub);
        return best > 0 ? uint32_t(std::floor(rolled / best * 100 + 0.5)) : 0;
    }

    std::string RuneStatsMessage(Engine::Catalog const& catalog, Engine::RuneData const& data,
        Engine::RuneSettings const& settings, Store::RuneCollection const& runes, Store::OwnedPet const& pet)
    {
        Engine::SpeciesDef const* def = catalog.Species(pet.species);
        uint8_t const level = std::min<uint8_t>(pet.level, catalog.Config().maxLevel);
        Engine::Stats const base = def ? Engine::StatsForPet(*def, level, pet.quality, catalog.Config().maxLevel,
            pet.breed) : Engine::Stats {};
        Engine::PetRuneBonus const bonus = Engine::ComputeBonus(data, settings, runes.EquippedOn(pet.id), level);
        Engine::Stats const runed = Engine::ApplyStats(base, bonus, {});
        return std::to_string(pet.id) + "," + Whole(runed.health) + "," + Whole(runed.power) + "," +
            Whole(runed.speed) + "," + Tenths(bonus.defensePct) + "," + Tenths(bonus.critChance) + "," +
            Tenths(bonus.critDamage) + "," + Tenths(bonus.accuracy) + "," + Tenths(bonus.resist);
    }

    bool HandleRuneMessage(Engine::Catalog const& catalog, Engine::RuneData const& data,
        Engine::RuneSettings const& settings, Store::RuneCollection& runes, Store::Journal const& journal,
        Engine::Rng& rng, std::string_view action, std::string_view payload, RuneReply const& reply)
    {
        Desk const desk { catalog, data, settings, runes, journal, reply };
        if (action == "runes2")
        {
            reply.send("rbegin2", "");
            std::set<uint32_t> pets;
            for (Engine::Rune const* rune : runes.All())
            {
                reply.send("rune2", RuneMessage(data, *rune));
                if (rune->petId)
                    pets.insert(rune->petId);
            }
            reply.send("rdone2", "");
            desk.Rod();
            for (uint32_t petId : pets)
                desk.Stats(petId);
            return false;
        }
        if (!IsRuneAction(action))
            return false;
        bool const sell = action == "rsell2";
        std::optional<std::vector<uint32_t>> args = sell ? Numbers(payload, ';') :
            Numbers(payload, ',', action == "runequip2" ? 1 : 2);
        if (args && sell)
        {
            std::sort(args->begin(), args->end());
            args->erase(std::unique(args->begin(), args->end()), args->end());
        }
        if (!args || (action == "rlock2" && (*args)[1] > 1))
            return false;
        if (reply.inBattle && reply.inBattle())
            return desk.Result(Store::RuneResult::InBattle);
        uint32_t const id = args->front();
        Engine::Rune const* before = runes.Find(id);
        uint32_t const oldPet = before ? before->petId : 0;
        if (action == "requip2")
        {
            std::vector<uint32_t> displaced;
            for (Engine::Rune const* other : runes.EquippedOn((*args)[1]))
                if (before && other->slot == before->slot && other->id != id)
                    displaced.push_back(other->id);
            if (!desk.Result(runes.Equip(id, (*args)[1], journal)))
                return false;
            desk.Rune(id);
            for (uint32_t other : displaced)
                desk.Rune(other);
            desk.Stats((*args)[1]);
            if (oldPet && oldPet != (*args)[1])
                desk.Stats(oldPet);
            return true;
        }
        if (action == "runequip2")
        {
            if (!desk.Result(runes.Unequip(id)))
                return false;
            desk.Rune(id);
            if (oldPet)
                desk.Stats(oldPet);
            return true;
        }
        if (action == "rlock2")
        {
            if (!desk.Result(runes.Lock(id, (*args)[1] == 1)))
                return false;
            desk.Rune(id);
            return true;
        }
        if (action == "rup2")
        {
            if ((*args)[1] > Engine::RuneMaxLevel)
                return desk.Result(Store::RuneResult::MaxLevel);
            if (!desk.Result(runes.PowerUp(id, uint8_t((*args)[1]), data, settings, rng, reply.spendRod)))
                return false;
            desk.Rune(id);
            desk.Rod();
            if (oldPet)
                desk.Stats(oldPet);
            return true;
        }
        auto const [result, refund] = runes.Sell(*args, settings);
        if (!desk.Result(result))
            return false;
        reply.giveRod(refund);
        for (uint32_t sold : *args)
            reply.send("rgone2", std::to_string(sold));
        desk.Rod();
        return true;
    }
}
