#ifndef COA_PET_BATTLE_STORE_PET_RUNE_STORE_H
#define COA_PET_BATTLE_STORE_PET_RUNE_STORE_H

#include "AsyncCallbackProcessor.h"
#include "Runes.h"
#include "Transaction.h"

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
        static std::vector<Engine::Rune> Load(uint32_t account);

        RuneCollections _collections;
        AsyncCallbackProcessor<TransactionCallback> _callbacks;
    };
}

#define sPetRunes CoAPetBattles::Store::PetRuneStore::instance()

#endif
