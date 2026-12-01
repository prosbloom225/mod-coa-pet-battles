#ifndef COA_PET_BATTLE_STORE_JOURNAL_SQL_H
#define COA_PET_BATTLE_STORE_JOURNAL_SQL_H

#include "Journal.h"
#include <initializer_list>
#include <string>

namespace CoAPetBattles::Store
{
    std::string Upsert(std::string const& table, std::initializer_list<char const*> keys,
        std::initializer_list<char const*> columns, std::initializer_list<uint64_t> values);
    std::string UpsertStatement(Journal const& journal, RowWrite const& write);
}

#endif
