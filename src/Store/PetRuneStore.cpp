#include "PetRuneStore.h"
#include "DatabaseEnv.h"
#include "Field.h"
#include "Log.h"
#include "Player.h"
#include "QueryResult.h"
#include "RuneSql.h"
#include "WorldSession.h"

namespace CoAPetBattles::Store
{
    namespace
    {
        bool Eligible(Player* player)
        {
            return player && player->GetSession() && !player->GetSession()->IsBot();
        }

        void ReadSub(Field* fields, size_t index, std::vector<Engine::RuneSub>& subs)
        {
            uint8 const rolls = fields[index + 2].Get<uint8>();
            if (rolls)
                subs.push_back({ Engine::RuneStat(fields[index].Get<uint8>()), int32_t(fields[index + 1].Get<uint32>()),
                    rolls });
        }
    }

    PetRuneStore* PetRuneStore::instance()
    {
        static PetRuneStore store;
        return &store;
    }

    RuneCollection* PetRuneStore::Get(uint32_t account)
    {
        return _collections.Get(account);
    }

    RuneCollection* PetRuneStore::For(Player* player)
    {
        return Eligible(player) ? Get(player->GetSession()->GetAccountId()) : nullptr;
    }

    RuneRows PetRuneStore::Load(uint32_t account)
    {
        RuneRows rows;
        if (QueryResult counters = CharacterDatabase.Query("SELECT MAX(`rune_id`), MAX(`revision`) FROM `coa_pet_rune` "
            "WHERE `account` = {}", account))
        {
            Field* fields = counters->Fetch();
            if (!fields[0].IsNull())
                rows.lastId = fields[0].Get<uint32>();
            if (!fields[1].IsNull())
                rows.revision = fields[1].Get<uint32>();
        }
        std::vector<Engine::Rune>& runes = rows.runes;
        QueryResult result = CharacterDatabase.Query("SELECT `rune_id`, `set_id`, `slot`, `grade`, `level`, "
            "`main_stat`, `innate_stat`, `innate_value`, `s1_stat`, `s1_value`, `s1_rolls`, `s2_stat`, `s2_value`, "
            "`s2_rolls`, `s3_stat`, `s3_value`, `s3_rolls`, `s4_stat`, `s4_value`, `s4_rolls`, `locked`, `pet_id`, "
            "`revision` FROM `coa_pet_rune` WHERE `account` = {} AND `sold` = 0", account);
        if (!result)
            return rows;
        do
        {
            Field* fields = result->Fetch();
            Engine::Rune rune;
            rune.id = fields[0].Get<uint32>();
            rune.set = fields[1].Get<uint8>();
            rune.slot = fields[2].Get<uint8>();
            rune.grade = fields[3].Get<uint8>();
            rune.level = fields[4].Get<uint8>();
            rune.main = Engine::RuneStat(fields[5].Get<uint8>());
            if (uint8 const innate = fields[6].Get<uint8>())
                rune.innate = Engine::RuneSub { Engine::RuneStat(innate), int32_t(fields[7].Get<uint32>()), 1 };
            for (size_t index = 8; index <= 17; index += 3)
                ReadSub(fields, index, rune.subs);
            rune.locked = fields[20].Get<uint8>() != 0;
            rune.petId = fields[21].Get<uint32>();
            rune.revision = fields[22].Get<uint32>();
            runes.push_back(std::move(rune));
        } while (result->NextRow());
        return rows;
    }

    bool PetRuneStore::Available()
    {
        if (!_available)
        {
            _available = CharacterDatabase.Query("SHOW TABLES LIKE 'coa_pet_rune'") != nullptr;
            if (!*_available)
                LOG_WARN("module", "Pet rune table coa_pet_rune missing; runes stay disabled");
        }
        return *_available;
    }

    void PetRuneStore::Login(Player* player)
    {
        if (!Eligible(player) || !Available())
            return;
        uint32 const account = player->GetSession()->GetAccountId();
        _collections.Login(account, player->GetGUID().GetCounter(), [account] { return Load(account); });
    }

    void PetRuneStore::Logout(Player* player)
    {
        if (!Eligible(player))
            return;
        _collections.Logout(player->GetSession()->GetAccountId(), player->GetGUID().GetCounter());
    }

    void PetRuneStore::Flush(RuneCollection& runes)
    {
        std::vector<RuneWrite> const writes = runes.TakeWrites();
        if (writes.empty())
            return;
        uint32_t const account = runes.Account();
        CharacterDatabaseTransaction transaction = CharacterDatabase.BeginTransaction();
        for (RuneWrite const& write : writes)
        {
            if (write.sold)
                transaction->Append(std::string_view(RuneSold(account, write.runeId, write.revision)));
            else if (Engine::Rune const* rune = runes.Find(write.runeId))
                transaction->Append(std::string_view(RuneUpsert(account, *rune)));
        }
        if (transaction->GetSize() == 0)
            return;
        _collections.WriteStarted(account);
        _callbacks.AddCallback(CharacterDatabase.AsyncCommitTransaction(transaction)).AfterComplete(
            [this, account](bool success)
            {
                if (!success)
                    LOG_ERROR("module", "Pet rune write for account {} failed", account);
                _collections.WriteFinished(account);
            });
    }

    void PetRuneStore::DeleteAccount(uint32_t account)
    {
        _collections.Erase(account);
        CharacterDatabase.Execute("DELETE FROM `coa_pet_rune` WHERE `account` = {}", account);
    }

    void PetRuneStore::Update()
    {
        _callbacks.ProcessReadyCallbacks();
    }
}
