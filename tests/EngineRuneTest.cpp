#include "Engine/Round.h"
#include "Engine/RuneBattle.h"
#include "Engine/RuneFactory.h"
#include "FixtureReader.h"
#include "RuneFixture.h"
#include <gtest/gtest.h>
#include <algorithm>

using namespace CoAPetBattles;
using namespace CoAPetBattles::Engine;

namespace
{
    constexpr uint32_t Strike = 900101;
    constexpr uint32_t StunStrike = 900102;
    constexpr uint32_t StunAura = 900110;

    class ConstantRng : public Rng
    {
    public:
        explicit ConstantRng(int32_t value) : _value(value) { }
        int32_t Roll(int32_t lo, int32_t hi) override { ++rolls; return std::clamp(_value, lo, hi); }
        double Fraction() override { return 0; }
        size_t rolls = 0;

    private:
        int32_t _value;
    };

    void AddAbility(DataSet& data, uint32_t id, std::string const& name, std::vector<AbilityEffect> const& effects)
    {
        data.abilities[id] = { id, name, 7, 0, "", 0 };
        if (effects.empty())
            return;
        data.turns.push_back({ id, 1, 0, 255 });
        for (size_t e = 0; e < effects.size(); ++e)
        {
            AbilityEffect effect = effects[e];
            effect.ability = id;
            effect.turnIndex = 1;
            effect.effectIndex = static_cast<uint8_t>(e + 1);
            data.effects.push_back(effect);
        }
    }

    Catalog const& RuneCatalog()
    {
        static DataSet const data = []
        {
            DataSet d = Fixtures::LoadData();
            AddAbility(d, Strike, "Strike", { { 0, 0, 0, 24, 0, { 20, 100, 0, 0, 0, 0 } } });
            AddAbility(d, StunAura, "Stunned", {});
            AddAbility(d, StunStrike, "Stun Strike", { { 0, 0, 0, 54, StunAura, { 0, 100, 1, 0, 0, 0 } } });
            d.auraStates.push_back({ StunAura, "Mechanic_IsStunned", 1 });
            return d;
        }();
        static Catalog const catalog(data, Settings());
        return catalog;
    }

    PetAbility AbilityOf(uint32_t id)
    {
        AbilityDef const& def = *RuneCatalog().Ability(id);
        PetAbility ability;
        ability.id = id;
        ability.name = def.name;
        ability.retailName = def.name;
        ability.family = def.family;
        for (Turn const& turn : def.turns)
            (turn.event == 255 ? ability.turns : ability.procs).push_back(turn);
        return ability;
    }

    Pet MakePet(uint32_t ability, double hp = 1000)
    {
        Pet pet;
        pet.name = "Beast pet";
        pet.family = "Beast";
        pet.level = 25;
        pet.quality = 4;
        pet.max = 1000;
        pet.baseMax = 1000;
        pet.hp = hp;
        pet.power = 100;
        pet.speed = 100;
        pet.abil[0] = AbilityOf(ability);
        return pet;
    }

    Pet Runed(Pet pet, PetRuneBonus const& bonus, TeamRuneAura const& team = {})
    {
        ApplyRunes(pet, bonus, team);
        return pet;
    }

    Event const* First(std::vector<Event> const& events, std::string const& kind)
    {
        for (Event const& event : events)
            if (event.kind == kind)
                return &event;
        return nullptr;
    }

    double HitOnEnemy(Pet attacker, Pet defender, int32_t roll)
    {
        ConstantRng rng(roll);
        defender.speed = 1;
        Battle battle(RuneCatalog(), { attacker }, { defender }, rng);
        for (Event const& event : Round(battle, "A1", "A1").events)
            if (event.kind == "dmg" && event.Text("tside") == "E")
                return event.Number("dmg");
        return -1;
    }

}

TEST(CoAPetBattlesEngine, ApplyRunesWithEmptyBonusAddsNoAura)
{
    Pet const plain = MakePet(Strike, 640);
    Pet const runed = Runed(plain, {});
    EXPECT_TRUE(runed.auras.empty());
    EXPECT_DOUBLE_EQ(runed.max, plain.max);
    EXPECT_DOUBLE_EQ(runed.hp, plain.hp);
    EXPECT_DOUBLE_EQ(runed.power, plain.power);
    EXPECT_DOUBLE_EQ(runed.runeHealth, 1);
}

TEST(CoAPetBattlesEngine, ApplyRunesScalesStatsAndHealth)
{
    PetRuneBonus bonus;
    bonus.healthPct = 10;
    bonus.powerPct = 50;
    bonus.speedFlat = 12;
    TeamRuneAura team;
    team.healthPct = 10;
    Pet const pet = Runed(MakePet(Strike, 500), bonus, team);
    EXPECT_DOUBLE_EQ(pet.max, 1200);
    EXPECT_DOUBLE_EQ(pet.baseMax, 1200);
    EXPECT_DOUBLE_EQ(pet.hp, 600);
    EXPECT_DOUBLE_EQ(pet.power, 150);
    EXPECT_DOUBLE_EQ(pet.speed, 112);
    EXPECT_DOUBLE_EQ(pet.runeHealth, 1.2);
    ASSERT_EQ(pet.auras.size(), 1u);
    EXPECT_EQ(pet.auras[0].id, RuneAuraId);
    EXPECT_TRUE(pet.auras[0].perm);
}

TEST(CoAPetBattlesEngine, SavedHealthConvertsBackToBaseHealth)
{
    PetRuneBonus bonus;
    bonus.healthPct = 20;
    Pet pet = Runed(MakePet(Strike, 750), bonus);
    EXPECT_DOUBLE_EQ(pet.hp, 900);
    EXPECT_EQ(SavedHealth(pet), 750u);
    pet.hp = 1;
    EXPECT_EQ(SavedHealth(pet), 1u);
    pet.hp = 0;
    EXPECT_EQ(SavedHealth(pet), 0u);
    Pet plain = MakePet(Strike, 640);
    EXPECT_EQ(SavedHealth(plain), 640u);
}

TEST(CoAPetBattlesEngine, CritDamageBonusRaisesCritMultiplier)
{
    PetRuneBonus bonus;
    bonus.critDamage = 28.8;
    double const plain = HitOnEnemy(MakePet(Strike), MakePet(Strike), 1);
    double const runed = HitOnEnemy(Runed(MakePet(Strike), bonus), MakePet(Strike), 1);
    ASSERT_GT(plain, 0);
    EXPECT_NEAR(runed / plain, 2.288 / 2, 0.01);
}

TEST(CoAPetBattlesEngine, DefenseLowersDamageTaken)
{
    PetRuneBonus bonus;
    bonus.defensePct = 22.68;
    double const plain = HitOnEnemy(MakePet(Strike), MakePet(Strike), 100);
    double const guarded = HitOnEnemy(MakePet(Strike), Runed(MakePet(Strike), bonus), 100);
    ASSERT_GT(plain, 0);
    EXPECT_NEAR(guarded / plain, 1 - 0.2268, 0.01);
}

TEST(CoAPetBattlesEngine, ResistBlocksHarmfulAuraWhenRolled)
{
    PetRuneBonus resist;
    resist.resist = 100;
    {
        ConstantRng rng(1);
        Battle battle(RuneCatalog(), { MakePet(StunStrike) }, { Runed(MakePet(Strike), resist) }, rng);
        RoundResult const result = Round(battle, "A1", "A1");
        EXPECT_EQ(First(result.events, "stunned"), nullptr);
        bool resisted = false;
        for (Event const& event : result.events)
            resisted = resisted || (event.kind == "dodge" && event.Text("text") == "Resisted!");
        EXPECT_TRUE(resisted);
    }
    {
        PetRuneBonus accurate;
        accurate.accuracy = 100;
        ConstantRng rng(1);
        Battle battle(RuneCatalog(), { Runed(MakePet(StunStrike), accurate) }, { Runed(MakePet(Strike), resist) }, rng);
        RoundResult const result = Round(battle, "A1", "A1");
        Event const* stunned = First(result.events, "stunned");
        ASSERT_NE(stunned, nullptr);
        EXPECT_EQ(stunned->Text("side"), "E");
    }
}

TEST(CoAPetBattlesEngine, NoRuneAuraDrawsNoExtraRolls)
{
    PetRuneBonus powerOnly;
    powerOnly.powerPct = 10;
    PetRuneBonus resist;
    resist.resist = 50;
    auto const rolls = [](Pet defender)
    {
        ConstantRng rng(100);
        Battle battle(RuneCatalog(), { MakePet(StunStrike) }, { defender }, rng);
        Round(battle, "A1", "A1");
        return rng.rolls;
    };
    size_t const plain = rolls(MakePet(Strike));
    EXPECT_EQ(rolls(Runed(MakePet(Strike), powerOnly)), plain);
    EXPECT_EQ(rolls(Runed(MakePet(Strike), resist)), plain + 1);
}

TEST(CoAPetBattlesEngine, RuneAuraIsNotPresented)
{
    PetRuneBonus bonus;
    bonus.critChance = 10;
    bonus.specialSets = { RuneSet::Despair };
    Pet const pet = Runed(MakePet(Strike), bonus);
    ASSERT_FALSE(pet.auras.empty());
    EXPECT_TRUE(StatusList(RuneCatalog(), pet).empty());
    ConstantRng rng(100);
    Battle battle(RuneCatalog(), { pet }, { MakePet(Strike) }, rng);
    RoundResult const result = Round(battle, "A1", "A1");
    EXPECT_EQ(First(result.events, "buff"), nullptr);
    EXPECT_EQ(First(result.events, "debuff"), nullptr);
}

TEST(CoAPetBattlesEngine, TeamAurasSumAcrossPets)
{
    PetRuneBonus fight;
    fight.team.powerPct = 2.9;
    PetRuneBonus both = fight;
    both.team.resist = 3.6;
    TeamRuneAura const team = SumTeam({ fight, both, {} });
    EXPECT_NEAR(team.powerPct, 5.8, 1e-9);
    EXPECT_NEAR(team.resist, 3.6, 1e-9);
}

TEST(CoAPetBattlesEngine, WildRunesRaiseEnemyStats)
{
    static RuneData const data = Testing::LoadRuneData();
    SeededRng rng(5);
    std::vector<Pet> team { MakePet(Strike), MakePet(Strike) };
    for (Pet& pet : team)
        pet.level = 22;
    ApplyWildRunes(team, data, RuneSettings(), rng);
    for (Pet const& pet : team)
    {
        EXPECT_TRUE(pet.power > 100 || pet.max > 1000 || pet.speed > 100);
        EXPECT_TRUE(std::any_of(pet.auras.begin(), pet.auras.end(), [](Aura const& a) { return a.id == RuneAuraId; }));
    }
}

TEST(CoAPetBattlesEngine, WildRuneLevelTargetsScaleByEnemyLevel)
{
    RuneSettings settings;
    SeededRng lowRng(5);
    std::vector<Rune> const low = RollWildBuild(Testing::LoadRuneData(), settings, 20, lowRng);
    ASSERT_EQ(low.size(), RuneSlotCount);
    for (Rune const& rune : low)
        EXPECT_LE(rune.level, settings.wildRuneLevelAt20);

    SeededRng highRng(5);
    std::vector<Rune> const high = RollWildBuild(Testing::LoadRuneData(), settings, 25, highRng);
    ASSERT_EQ(high.size(), RuneSlotCount);
    for (Rune const& rune : high)
    {
        EXPECT_GE(rune.level, settings.wildRuneLevelMin);
        EXPECT_LE(rune.level, settings.wildRuneLevelAt25);
    }
}

TEST(CoAPetBattlesEngine, NoRuneDataLeavesWildEnemiesAlone)
{
    SeededRng rng(5);
    std::vector<Pet> team { MakePet(Strike) };
    ApplyWildRunes(team, RuneData(), RuneSettings(), rng);
    EXPECT_DOUBLE_EQ(team[0].power, 100);
    EXPECT_TRUE(team[0].auras.empty());
}
