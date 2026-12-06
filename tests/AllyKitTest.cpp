#include "AllyFixture.h"
#include "Engine/Rules.h"
#include <gtest/gtest.h>
#include <string_view>

using namespace CoAPetBattles;
using namespace CoAPetBattles::Ally;
using namespace CoAPetBattles::AllyFixture;

namespace
{
    using Pairs = std::vector<std::pair<double, double>>;

    int32_t Family(std::string_view name)
    {
        for (size_t index = 0; index < Engine::Families.size(); ++index)
            if (name == Engine::Families[index])
                return int32_t(index);
        return -1;
    }

    Pairs Yields(std::vector<RoundYield> const& yields)
    {
        Pairs pairs;
        for (RoundYield const& yield : yields)
            pairs.emplace_back(yield.damagePoints, yield.healPoints);
        return pairs;
    }
}

TEST(CoAPetBattlesAllyKit, KelpfinKitHasWaterJetHealingWaveAndFrogKiss)
{
    AllyKit const kit = KelpfinKit();
    ASSERT_EQ(kit.abilities.size(), 3u);

    AllyAbility const* waterJet = Find(kit, 118);
    ASSERT_NE(waterJet, nullptr);
    EXPECT_EQ(waterJet->slot, 1);
    EXPECT_EQ(Yields(waterJet->cast), (Pairs { { 20, 0 } }));
    EXPECT_EQ(waterJet->cooldown, 0u);
    EXPECT_EQ(waterJet->accuracy, 100u);
    EXPECT_EQ(waterJet->visualSpell, 61685u);
    EXPECT_TRUE(waterJet->ranged);
    EXPECT_EQ(waterJet->damageSpell, DamageSpell::Frost);

    AllyAbility const* healingWave = Find(kit, 123);
    ASSERT_NE(healingWave, nullptr);
    EXPECT_EQ(healingWave->slot, 2);
    EXPECT_EQ(Yields(healingWave->cast), (Pairs { { 0, 30 } }));
    EXPECT_EQ(healingWave->cooldown, 3u);
    EXPECT_EQ(healingWave->visualSpell, 53426u);

    AllyAbility const* frogKiss = Find(kit, 233);
    ASSERT_NE(frogKiss, nullptr);
    EXPECT_EQ(frogKiss->slot, 3);
    EXPECT_DOUBLE_EQ(frogKiss->rampStart, 10);
    EXPECT_DOUBLE_EQ(frogKiss->rampStep, 10);
    EXPECT_DOUBLE_EQ(frogKiss->rampMax, 30);
    EXPECT_EQ(frogKiss->cooldown, 1u);
    EXPECT_EQ(frogKiss->visualSpell, 61685u);
    EXPECT_TRUE(frogKiss->aura.empty());
    EXPECT_EQ(frogKiss->modRounds, 0u);
}

TEST(CoAPetBattlesAllyKit, AuraTicksCountForTheirDuration)
{
    std::optional<AllyAbility> const siphon = Convert(212, 1);
    ASSERT_TRUE(siphon);
    EXPECT_EQ(siphon->cooldown, 0u);
    EXPECT_EQ(Yields(siphon->cast), (Pairs { { 0, 0 } }));
    EXPECT_EQ(Yields(siphon->aura), (Pairs { { 4, 4 }, { 4, 4 }, { 4, 4 } }));
}

TEST(CoAPetBattlesAllyKit, DebuffOnTheTargetBecomesTargetMods)
{
    std::optional<AllyAbility> const mark = Convert(990001, 2);
    ASSERT_TRUE(mark);
    EXPECT_DOUBLE_EQ(mark->targetMods.takenPercent, 50);
    EXPECT_EQ(mark->modRounds, 3u);
    EXPECT_EQ(mark->cooldown, 4u);
    EXPECT_DOUBLE_EQ(mark->selfMods.dealtPercent, 0);
    EXPECT_DOUBLE_EQ(mark->selfMods.critChance, 0);
    EXPECT_DOUBLE_EQ(mark->selfMods.accuracy, 0);
    EXPECT_TRUE(mark->aura.empty());
}

TEST(CoAPetBattlesAllyKit, PercentHealsAreSkipped)
{
    EXPECT_FALSE(Convert(990003, 1));
}

TEST(CoAPetBattlesAllyKit, AnAbilityWithoutAVisualBorrowsADamageVisualFromItsKit)
{
    AllyKit kit = KelpfinKit();
    for (AllyAbility& ability : kit.abilities)
        if (ability.ability == 118)
            ability.visualSpell = 0;
    FillMissingVisuals(kit, [](uint32_t spell) { return spell != 0; }, 99999);
    ASSERT_EQ(kit.abilities.size(), 3u);
    EXPECT_EQ(Find(kit, 118)->visualSpell, 61685u);
    EXPECT_EQ(Find(kit, 123)->visualSpell, 53426u);
}

TEST(CoAPetBattlesAllyKit, AKitWithoutAnyVisualUsesTheFallback)
{
    AllyKit kit = KelpfinKit();
    for (AllyAbility& ability : kit.abilities)
        ability.visualSpell = 0;
    FillMissingVisuals(kit, [](uint32_t spell) { return spell != 0; }, 99999);
    ASSERT_EQ(kit.abilities.size(), 3u);
    for (AllyAbility const& ability : kit.abilities)
        EXPECT_EQ(ability.visualSpell, 99999u);
}

TEST(CoAPetBattlesAllyKit, AbilitiesWithNoUsableVisualAreLeftOut)
{
    AllyKit kit = KelpfinKit();
    for (AllyAbility& ability : kit.abilities)
        if (ability.ability != 123)
            ability.visualSpell = 0;
    FillMissingVisuals(kit, [](uint32_t spell) { return spell == 53426; }, 0);
    ASSERT_EQ(kit.abilities.size(), 3u);
    EXPECT_EQ(Find(kit, 118)->visualSpell, 53426u);

    FillMissingVisuals(kit, [](uint32_t) { return false; }, 0);
    EXPECT_TRUE(kit.abilities.empty());
}

TEST(CoAPetBattlesAllyKit, DamageSpellFollowsTheAbilityFamily)
{
    EXPECT_EQ(DamageSpellFor(Family("Aquatic"), true), DamageSpell::Frost);
    EXPECT_EQ(DamageSpellFor(Family("Undead"), false), DamageSpell::Shadow);
    EXPECT_EQ(DamageSpellFor(Family("Magic"), false), DamageSpell::Arcane);
    EXPECT_EQ(DamageSpellFor(Family("Elemental"), false), DamageSpell::Nature);
    EXPECT_EQ(DamageSpellFor(Family("Dragonkin"), true), DamageSpell::Fire);
    for (std::string_view physical : { "Humanoid", "Flying", "Critter", "Beast", "Mechanical" })
    {
        EXPECT_EQ(DamageSpellFor(Family(physical), false), DamageSpell::PhysicalMelee) << physical;
        EXPECT_EQ(DamageSpellFor(Family(physical), true), DamageSpell::PhysicalRanged) << physical;
    }
    EXPECT_EQ(DamageSpellFor(-1, false), 0u);
    EXPECT_EQ(DamageSpellFor(int32_t(Engine::Families.size()), false), 0u);
}

TEST(CoAPetBattlesAllyKit, DamageOverTimeKeepsItsAbilityFamily)
{
    std::optional<AllyAbility> const siphon = Convert(212, 1);
    ASSERT_TRUE(siphon);
    EXPECT_EQ(siphon->damageSpell, DamageSpell::Shadow);
}

TEST(CoAPetBattlesAllyKit, AllyLogUsesIdentityForPatchedOwner)
{
    DataSet data = Fixtures::LoadData();
    Fixtures::AddFixture(data, "ally_kits.txt");
    Fixtures::AddPetSpells(data, "Pet Spells 0123456789abcdef");
    Engine::Catalog const catalog(data, Settings());
    ASSERT_TRUE(catalog.PetSpellsReady()) << catalog.PetSpellProblem();
    Engine::SeededRng rng(1);
    Engine::Pet const pet = Engine::NewPet(catalog, 2193, 25, std::array<int32_t, 3> { 1, 1, 1 }, rng, 4,
        std::nullopt);

    AllyKit const kit = BuildKit(catalog, pet);
    ASSERT_FALSE(kit.abilities.empty());
    for (AllyAbility const& ability : kit.abilities)
    {
        Engine::PetAbility const* source = pet.Ability(ability.slot);
        ASSERT_NE(source, nullptr);
        EXPECT_EQ(ability.identitySpell, catalog.Identity(source->name));
        EXPECT_NE(ability.identitySpell, 0u);
    }
    for (AllyAbility const& ability : KelpfinKit().abilities)
        EXPECT_EQ(ability.identitySpell, 0u);
}
