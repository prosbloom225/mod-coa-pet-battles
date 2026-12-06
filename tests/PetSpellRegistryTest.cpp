#include "Engine/Catalog.h"
#include <gtest/gtest.h>

using namespace CoAPetBattles;
using CoAPetBattles::Engine::Catalog;

namespace
{
constexpr uint32_t BiteVisual = 17253;
constexpr uint32_t HowlPreVisual = 18000;

Presentation Row(uint32_t species, uint8_t slot, uint32_t ability, std::string name, std::string retail,
    uint32_t visual, uint32_t preSpell = 0)
{
    Presentation row;
    row.species = species;
    row.slot = slot;
    row.option = 1;
    row.ability = ability;
    row.name = std::move(name);
    row.retailName = std::move(retail);
    row.visualSpell = visual;
    row.preSpell = preSpell;
    return row;
}

DataSet RegistryData()
{
    DataSet data;
    data.species[10] = { 10, "Young Wolf", 100, true, false, false, false, true, "Ability_Hunter_Pet_Wolf", 0.0f };
    data.kits[100] = { 100, "Wolf", 7, 100, 0, 0 };
    data.abilities[1] = { 1, "Bite", 7, 0, "Bites.", 0 };
    data.abilities[2] = { 2, "Howl", 7, 3, "Howls.", 0 };
    data.presentations = { Row(10, 0, 1, "Chomp", "Bite", BiteVisual),
        Row(10, 1, 2, "Howl", "", 0, HowlPreVisual) };
    data.petSpells = {
        { 15000000, "identity", "Bite" }, { 15000001, "identity", "Howl" },
        { 15000002, "passive", "Recovery" }, { 15000003, "passive", "Vampire" },
        { 15000004, "passive", "Revenge" },
        { 15000005, "art", std::to_string(BiteVisual) }, { 15000006, "art", std::to_string(HowlPreVisual) },
        { 15000007, "art", "52096" }, { 15000008, "art", "12244" }, { 15000009, "art", "47292" },
        { 15000010, "art", "60957" }, { 15000011, "marker", "" } };
    return data;
}

Presentation const& KitRow(Catalog const& catalog, int32_t slot)
{
    for (Engine::KitEntry const& entry : catalog.Species(10)->kit)
        if (entry.slot == slot)
            return *entry.presentation;
    throw std::runtime_error("slot missing");
}
}

TEST(PetSpellRegistry, EveryPresentationResolvesItsSpells)
{
    DataSet const data = RegistryData();
    Catalog const catalog(data, Settings());

    EXPECT_EQ(catalog.PetSpellProblem(), "");
    EXPECT_TRUE(catalog.PetSpellsReady());
    EXPECT_EQ(KitRow(catalog, 1).identitySpell, 15000000u);
    EXPECT_EQ(KitRow(catalog, 1).artSpell, 15000005u);
    EXPECT_EQ(KitRow(catalog, 2).identitySpell, 15000001u);
    EXPECT_EQ(KitRow(catalog, 2).artSpell, 0u);
    EXPECT_EQ(KitRow(catalog, 2).preArtSpell, 15000006u);
    EXPECT_EQ(catalog.ArtCopy(52096), 15000007u);
    EXPECT_EQ(catalog.ArtCopy(60957), 15000010u);
    EXPECT_EQ(catalog.Passive("Vampire"), 15000003u);
    EXPECT_EQ(catalog.Marker(), 15000011u);
}

TEST(PetSpellRegistry, MissingRegistryRowsLeaveBorrowedIds)
{
    DataSet data = RegistryData();
    data.petSpells.erase(data.petSpells.begin() + 5);
    Catalog const incomplete(data, Settings());

    EXPECT_FALSE(incomplete.PetSpellsReady());
    EXPECT_NE(incomplete.PetSpellProblem().find("art 17253"), std::string::npos);
    EXPECT_EQ(KitRow(incomplete, 1).identitySpell, 0u);
    EXPECT_EQ(KitRow(incomplete, 1).artSpell, 0u);
    EXPECT_EQ(KitRow(incomplete, 1).visualSpell, BiteVisual);
    EXPECT_EQ(incomplete.ArtCopy(52096), 0u);
    EXPECT_EQ(incomplete.Passive("Vampire"), 0u);
    EXPECT_EQ(incomplete.Marker(), 0u);

    data.petSpells.clear();
    Catalog const absent(data, Settings());
    EXPECT_FALSE(absent.PetSpellsReady());
    EXPECT_NE(absent.PetSpellProblem().find("empty"), std::string::npos);
}

TEST(PetSpellRegistry, IdentityFollowsTheShownName)
{
    Settings original;
    original.retailAbilityNames = false;
    Catalog const catalog(RegistryData(), original);

    EXPECT_FALSE(catalog.PetSpellsReady());
    EXPECT_NE(catalog.PetSpellProblem().find("identity 'Chomp'"), std::string::npos);
}

TEST(PetSpellRegistry, ProblemListsEveryMissingKey)
{
    DataSet data = RegistryData();
    data.petSpells.resize(2);
    Catalog const catalog(data, Settings());

    for (char const* key : { "passive 'Recovery'", "art 52096", "art 18000", "marker" })
        EXPECT_NE(catalog.PetSpellProblem().find(key), std::string::npos) << key;
}

TEST(PetSpellRegistry, MarkerMatchesTheGeneratorsLowercaseHash)
{
    EXPECT_EQ(PetSpellMarker("D3DD607291D2D679AB"), "Pet Spells d3dd607291d2d679");
    EXPECT_EQ(PetSpellMarker("d3dd607291d2d679"), "Pet Spells d3dd607291d2d679");
}
