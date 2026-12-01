#ifndef COA_PET_BATTLE_STORE_PET_RUNE_STORE_H
#define COA_PET_BATTLE_STORE_PET_RUNE_STORE_H

#include "AsyncCallbackProcessor.h"
#include "Runes.h"
#include "Transaction.h"
#include <optional>

class Player;

namespace CoAPetBattles::Store
{
    class PetRuneStore
    {
    public:
        static PetRuneStore* instance();

        RuneCollection* Get(uint32_t account);
        RuneCollection* For(Player* player);
        void Login(Player* player);
        void Logout(Player* player);
        void Flush(RuneCollection& runes);
        void DeleteAccount(uint32_t account);
        void Update();

    private:
        static RuneRows Load(uint32_t account);

        bool Available();

        RuneCollections _collections;
        std::optional<bool> _available;
        AsyncCallbackProcessor<TransactionCallback> _callbacks;
    };
}

#define sPetRunes CoAPetBattles::Store::PetRuneStore::instance()

#endif
