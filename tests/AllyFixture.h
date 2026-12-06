#ifndef COA_PET_BATTLE_TESTS_ALLY_FIXTURE_H
#define COA_PET_BATTLE_TESTS_ALLY_FIXTURE_H

#include "Engine/PetFactory.h"
#include "FixtureReader.h"
#include "Follow/AllyKit.h"
#include <optional>

namespace CoAPetBattles::AllyFixture
{
    inline Engine::Catalog const& AllyCatalog()
    {
        static DataSet const data = []
        {
            DataSet loaded = Fixtures::LoadData();
            Fixtures::AddFixture(loaded, "ally_kits.txt");
            return loaded;
        }();
        static Engine::Catalog const catalog(data, Settings());
        return catalog;
    }

    inline Engine::Pet Kelpfin()
    {
        Engine::SeededRng rng(1);
        return Engine::NewPet(AllyCatalog(), 2193, 25, std::array<int32_t, 3> { 1, 1, 1 }, rng, 4, std::nullopt);
    }

    inline Ally::AllyKit KelpfinKit()
    {
        return Ally::BuildKit(AllyCatalog(), Kelpfin());
    }

    inline std::optional<Ally::AllyAbility> Convert(uint32_t id, int32_t slot, uint32_t visualSpell = 0)
    {
        Engine::AbilityDef const* def = AllyCatalog().Ability(id);
        if (!def)
            return std::nullopt;
        Engine::PetAbility ability;
        ability.id = def->id;
        ability.family = def->family;
        ability.cooldown = def->cooldown;
        ability.turns = def->main;
        if (visualSpell)
            ability.vis = visualSpell;
        return Ally::ConvertAbility(AllyCatalog(), ability, slot);
    }

    inline Ally::AllyAbility const* Find(Ally::AllyKit const& kit, uint32_t id)
    {
        for (Ally::AllyAbility const& ability : kit.abilities)
            if (ability.ability == id)
                return &ability;
        return nullptr;
    }
}

#endif
