#include "RuneSql.h"
#include "JournalSql.h"
#include <array>

namespace CoAPetBattles::Store
{
    std::string RuneUpsert(uint32_t account, Engine::Rune const& rune)
    {
        std::array<Engine::RuneSub, Engine::RuneMaxSubs> subs {};
        for (size_t i = 0; i < subs.size() && i < rune.subs.size(); ++i)
            subs[i] = rune.subs[i];
        Engine::RuneSub const innate = rune.innate.value_or(Engine::RuneSub {});
        auto const stat = [](Engine::RuneSub const& sub) { return sub.rolls ? uint64_t(sub.stat) : 0; };
        return Upsert("coa_pet_rune", { "account", "rune_id" },
            { "set_id", "slot", "grade", "level", "main_stat", "innate_stat", "innate_value", "s1_stat", "s1_value",
              "s1_rolls", "s2_stat", "s2_value", "s2_rolls", "s3_stat", "s3_value", "s3_rolls", "s4_stat", "s4_value",
              "s4_rolls", "locked", "pet_id", "sold" },
            { account, rune.id, rune.set, rune.slot, rune.grade, rune.level, uint64_t(rune.main), stat(innate),
              uint64_t(innate.value), stat(subs[0]), uint64_t(subs[0].value), subs[0].rolls, stat(subs[1]),
              uint64_t(subs[1].value), subs[1].rolls, stat(subs[2]), uint64_t(subs[2].value), subs[2].rolls,
              stat(subs[3]), uint64_t(subs[3].value), subs[3].rolls, rune.locked ? 1u : 0u, rune.petId, 0,
              rune.revision });
    }

    std::string RuneSold(uint32_t account, uint32_t runeId, uint32_t revision)
    {
        return Upsert("coa_pet_rune", { "account", "rune_id" }, { "sold" }, { account, runeId, 1, revision });
    }
}
