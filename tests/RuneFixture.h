#ifndef COA_PET_BATTLES_TESTS_RUNE_FIXTURE_H
#define COA_PET_BATTLES_TESTS_RUNE_FIXTURE_H

#include "Engine/RuneTypes.h"
#include <filesystem>
#include <fstream>
#include <regex>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace CoAPetBattles::Testing
{
    inline std::filesystem::path RuneDataSql()
    {
        std::filesystem::path const relative = std::filesystem::path(__FILE__).parent_path().parent_path()
            .parent_path().parent_path() / "data/sql/updates/pending_db_world/rev_20261201_02_coa_pet_rune_data.sql";
        if (relative.is_absolute())
            return relative;
        for (std::filesystem::path base = std::filesystem::current_path(); ; base = base.parent_path())
        {
            if (std::filesystem::is_regular_file(base / relative))
                return base / relative;
            if (base == base.parent_path())
                throw std::runtime_error("cannot find " + relative.string());
        }
    }

    inline std::vector<std::string> RuneRowFields(std::string row)
    {
        std::vector<std::string> fields;
        std::string field;
        bool quoted = false;
        for (char c : row)
        {
            if (c == '\'')
                quoted = !quoted;
            else if (c == ',' && !quoted)
            {
                fields.push_back(field);
                field.clear();
            }
            else if (c != ' ' || quoted)
                field += c;
        }
        fields.push_back(field);
        return fields;
    }

    inline Engine::RuneData LoadRuneData()
    {
        using Engine::RuneStat;
        Engine::RuneData data;
        std::ifstream file(RuneDataSql());
        std::string line;
        std::string table;
        std::regex const insert("^INSERT INTO `(\\w+)`");
        std::smatch match;
        while (std::getline(file, line))
        {
            if (std::regex_search(line, match, insert))
            {
                table = match[1];
                continue;
            }
            if (line.empty() || line.front() != '(')
                continue;
            std::vector<std::string> const f = RuneRowFields(line.substr(1, line.find_last_of(')') - 1));
            auto const n = [&f](size_t i) { return std::stod(f[i]); };
            auto const u = [&f](size_t i) { return uint8_t(std::stoi(f[i])); };
            if (table == "coa_pet_rune_main")
                data.main[{ RuneStat(u(0)), u(1) }] = { n(2), n(3), int32_t(n(4)) };
            else if (table == "coa_pet_rune_sub")
                data.sub[{ RuneStat(u(0)), u(1) }] = { int32_t(n(2)), int32_t(n(3)) };
            else if (table == "coa_pet_rune_slot")
                data.slotMains[u(0)].push_back(RuneStat(u(1)));
            else if (table == "coa_pet_rune_set")
                data.sets[u(0)] = { u(0), f[1], u(2), f[3], n(4), n(5), u(6), f[7] };
            else if (table == "coa_pet_rune_drop")
                data.bands.push_back({ u(0), u(1), u(2) != 0, u(3), u(4),
                    { uint32_t(n(5)), uint32_t(n(6)), uint32_t(n(7)), uint32_t(n(8)), uint32_t(n(9)) } });
        }
        return data;
    }
}

#endif
