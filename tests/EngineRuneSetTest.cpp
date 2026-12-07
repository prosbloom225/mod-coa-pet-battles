#include "Engine/Round.h"
#include "Engine/RuneBattle.h"
#include "FixtureReader.h"
#include <gtest/gtest.h>
#include <algorithm>

using namespace CoAPetBattles;
using namespace CoAPetBattles::Engine;

namespace
{
    constexpr uint32_t Strike = 900201;
    constexpr uint32_t StunOnly = 900202;
    constexpr uint32_t StunStrike = 900203;
    constexpr uint32_t StunAura = 900210;

    class ConstantRng : public Rng
    {
    public:
        explicit ConstantRng(int32_t value) : _value(value) { }
        int32_t Roll(int32_t lo, int32_t hi) override { return std::clamp(_value, lo, hi); }
        double Fraction() override { return 0; }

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

    Catalog const& SetCatalog()
    {
        static DataSet const data = []
        {
            DataSet d = Fixtures::LoadData();
            AddAbility(d, Strike, "Strike", { { 0, 0, 0, 24, 0, { 20, 100, 0, 0, 0, 0 } } });
            AddAbility(d, StunAura, "Stunned", {});
            AddAbility(d, StunOnly, "Stun Only", { { 0, 0, 0, 54, StunAura, { 0, 100, 1, 0, 0, 0 } } });
            AddAbility(d, StunStrike, "Stun Strike", { { 0, 0, 0, 24, 0, { 20, 100, 0, 0, 0, 0 } },
                { 0, 0, 0, 54, StunAura, { 0, 100, 1, 0, 0, 0 } } });
            d.auraStates.push_back({ StunAura, "Mechanic_IsStunned", 1 });
            return d;
        }();
        static Catalog const catalog(data, Settings());
        return catalog;
    }

    PetAbility AbilityOf(uint32_t id)
    {
        AbilityDef const& def = *SetCatalog().Ability(id);
        PetAbility ability;
        ability.id = id;
        ability.name = def.name;
        ability.retailName = def.name;
        ability.family = def.family;
        for (Turn const& turn : def.turns)
            (turn.event == 255 ? ability.turns : ability.procs).push_back(turn);
        return ability;
    }

    Pet MakePet(uint32_t ability, std::string const& family = "Beast", double hp = 1000, double speed = 100)
    {
        Pet pet;
        pet.name = family + " pet";
        pet.family = family;
        pet.level = 25;
        pet.quality = 4;
        pet.max = 1000;
        pet.baseMax = 1000;
        pet.hp = hp;
        pet.power = 100;
        pet.speed = speed;
        pet.abil[0] = AbilityOf(ability);
        return pet;
    }

    RuneSetDef Def(uint8_t id, double value, double chance, uint8_t rounds)
    {
        RuneSetDef def;
        def.id = id;
        def.value = value;
        def.chance = chance;
        def.rounds = rounds;
        return def;
    }

    Pet With(Pet pet, std::vector<RuneSetDef> const& sets)
    {
        PetRuneBonus bonus;
        for (RuneSetDef const& def : sets)
        {
            bonus.specialSets.push_back(def.id);
            bonus.specialDefs.push_back(def);
        }
        ApplyRunes(pet, bonus, {});
        return pet;
    }

    size_t Count(std::vector<Event> const& events, std::string const& kind, std::string const& side)
    {
        return size_t(std::count_if(events.begin(), events.end(),
            [&](Event const& e) { return e.kind == kind && e.Has("side") && e.Text("side") == side; }));
    }

    bool HasDodge(std::vector<Event> const& events, std::string const& text)
    {
        return std::any_of(events.begin(), events.end(),
            [&](Event const& e) { return e.kind == "dodge" && e.Has("text") && e.Text("text") == text; });
    }

    RuneSetDef const Despair = Def(RuneSet::Despair, 0, 25, 1);
    RuneSetDef const Vampire = Def(RuneSet::Vampire, 35, 0, 0);
    RuneSetDef const Revenge = Def(RuneSet::Revenge, 0, 15, 0);
    RuneSetDef const Shield = Def(RuneSet::Shield, 15, 0, 3);
    RuneSetDef const Will = Def(RuneSet::Will, 0, 0, 1);
    RuneSetDef const Destroy = Def(RuneSet::Destroy, 30, 4, 0);
    RuneSetDef const Seal = Def(RuneSet::Seal, 0, 15, 2);
}

TEST(CoAPetBattlesRuneSets, DespairStunsThenGrantsImmunity)
{
    ConstantRng rng(1);
    Battle battle(SetCatalog(), { With(MakePet(Strike), { Despair }) }, { MakePet(Strike, "Beast", 1000, 50) }, rng);
    RoundResult const first = Round(battle, "A1", "A1");
    EXPECT_EQ(Count(first.events, "stunned", "E"), 1u);
    RoundResult const second = Round(battle, "A1", "A1");
    EXPECT_EQ(Count(second.events, "stunned", "E"), 0u);
    EXPECT_EQ(Count(second.events, "act", "E"), 1u);
}

TEST(CoAPetBattlesRuneSets, VampireHealsShareOfDamage)
{
    ConstantRng rng(100);
    Battle battle(SetCatalog(), { With(MakePet(Strike, "Beast", 500), { Vampire }) },
        { MakePet(Strike, "Beast", 1000, 50) }, rng);
    RoundResult const result = Round(battle, "A1", "A1");
    Event const* hit = nullptr;
    Event const* heal = nullptr;
    for (Event const& e : result.events)
    {
        if (!hit && e.kind == "dmg" && e.Text("tside") == "E")
            hit = &e;
        if (!heal && e.kind == "heal" && e.Text("side") == "P")
            heal = &e;
    }
    ASSERT_NE(hit, nullptr);
    ASSERT_NE(heal, nullptr);
    EXPECT_DOUBLE_EQ(heal->Number("amt"), std::floor(hit->Number("dmg") * 0.35));
}

TEST(CoAPetBattlesRuneSets, RevengeCountersOnceWithoutProcs)
{
    ConstantRng rng(1);
    Battle battle(SetCatalog(), { MakePet(Strike) },
        { With(MakePet(Strike, "Beast", 500, 50), { Revenge, Vampire }) }, rng);
    RoundResult const result = Round(battle, "A1", "A1");
    size_t counters = 0;
    size_t enemyHits = 0;
    for (Event const& e : result.events)
        if (e.kind == "dmg" && e.Text("side") == "E")
        {
            ++enemyHits;
            counters += e.Flag("runeCounter") ? 1 : 0;
        }
    EXPECT_EQ(counters, 1u);
    EXPECT_EQ(enemyHits, 2u);
    EXPECT_EQ(Count(result.events, "heal", "E"), 1u);
    auto const initialHit = std::find_if(result.events.begin(), result.events.end(), [](Event const& event)
    {
        return event.kind == "dmg" && event.Text("side") == "P";
    });
    ASSERT_NE(initialHit, result.events.end());
    EXPECT_TRUE(initialHit->Flag("more"));
    auto const counterHit = std::find_if(std::next(initialHit), result.events.end(), [](Event const& event)
    {
        return event.kind == "dmg" && event.Text("side") == "E" && event.Flag("runeCounter");
    });
    ASSERT_NE(counterHit, result.events.end());
    EXPECT_FALSE(counterHit->Flag("more"));
}

TEST(CoAPetBattlesRuneSets, RevengeSkipsNonDamagingSlotOne)
{
    ConstantRng rng(1);
    Battle battle(SetCatalog(), { MakePet(Strike) }, { With(MakePet(StunOnly, "Beast", 1000, 50), { Revenge }) },
        rng);
    RoundResult const result = Round(battle, "A1", "A1");
    for (Event const& e : result.events)
        EXPECT_FALSE(e.kind == "dmg" && e.Flag("runeCounter"));
}

TEST(CoAPetBattlesRuneSets, ShieldAbsorbsBeforeHealth)
{
    std::vector<Pet> team { With(MakePet(Strike), { Shield }), MakePet(Strike) };
    ApplyTeamRunes(team);
    for (Pet const& pet : team)
        EXPECT_TRUE(std::any_of(pet.auras.begin(), pet.auras.end(),
            [](Aura const& a) { return a.id == RuneShieldAuraId && Get(a.states, "Rune_Absorb") == 150; }));
    ConstantRng rng(100);
    Battle battle(SetCatalog(), { MakePet(Strike) }, { team[0], MakePet(Strike) }, rng);
    Round(battle, "A1", "A1");
    EXPECT_DOUBLE_EQ(battle.At(Side::E, 1).hp, 1000);
}

TEST(CoAPetBattlesRuneSets, ShieldShowsItsRemainingAbsorbUntilSpent)
{
    std::vector<Pet> team { With(MakePet(Strike), { Shield }) };
    ApplyTeamRunes(team);
    std::map<std::string, std::string> tips;
    EXPECT_EQ(StatusString(SetCatalog(), team[0], &tips), "Rune Shield~Spell_Holy_PowerWordShield~3~1~0");
    EXPECT_EQ(tips["Rune Shield"], "Absorbs the next 150 damage.");
    for (Aura& aura : team[0].auras)
        if (aura.id == RuneShieldAuraId)
            aura.states[RuneAbsorbState] = 0;
    EXPECT_TRUE(StatusList(SetCatalog(), team[0]).empty());
}

TEST(CoAPetBattlesRuneSets, TwoShieldWearersShowOneCombinedShield)
{
    std::vector<Pet> team { With(MakePet(Strike), { Shield }), With(MakePet(Strike), { Shield }) };
    ApplyTeamRunes(team);
    std::map<std::string, std::string> tips;
    EXPECT_EQ(StatusString(SetCatalog(), team[1], &tips), "Rune Shield~Spell_Holy_PowerWordShield~3~1~0");
    EXPECT_EQ(tips["Rune Shield"], "Absorbs the next 300 damage.");
}

TEST(CoAPetBattlesRuneSets, WillBlocksFirstRoundHarm)
{
    std::vector<Pet> team { With(MakePet(Strike, "Beast", 1000, 50), { Will }) };
    ApplyTeamRunes(team);
    ConstantRng rng(100);
    Battle battle(SetCatalog(), { MakePet(StunOnly) }, team, rng);
    RoundResult const first = Round(battle, "A1", "A1");
    EXPECT_TRUE(HasDodge(first.events, "Immune!"));
    EXPECT_EQ(Count(first.events, "stunned", "E"), 0u);
    RoundResult const second = Round(battle, "A1", "A1");
    EXPECT_EQ(Count(second.events, "stunned", "E"), 1u);
}

TEST(CoAPetBattlesRuneSets, DestroyErodesMaxHealthWithCap)
{
    ConstantRng rng(100);
    Battle small(SetCatalog(), { With(MakePet(Strike), { Destroy }) }, { MakePet(Strike, "Beast", 1000, 50) }, rng);
    Round(small, "A1", "A1");
    EXPECT_DOUBLE_EQ(small.At(Side::E, 1).max, 964);
    Pet strong = With(MakePet(Strike), { Destroy });
    strong.power = 400;
    Battle big(SetCatalog(), { strong }, { MakePet(Strike, "Beast", 1000, 50) }, rng);
    Round(big, "A1", "A1");
    EXPECT_DOUBLE_EQ(big.At(Side::E, 1).max, 960);
}

TEST(CoAPetBattlesRuneSets, SealSuppressesFamilyPassive)
{
    ConstantRng plainRng(1);
    Battle plain(SetCatalog(), { MakePet(Strike) }, { MakePet(Strike, "Humanoid", 500, 50) }, plainRng);
    EXPECT_EQ(Count(Round(plain, "A1", "A1").events, "heal", "E"), 1u);
    ConstantRng sealRng(1);
    Battle sealed(SetCatalog(), { With(MakePet(Strike), { Seal }) }, { MakePet(Strike, "Humanoid", 500, 50) }, sealRng);
    EXPECT_EQ(Count(Round(sealed, "A1", "A1").events, "heal", "E"), 0u);
}

TEST(CoAPetBattlesRuneSets, TeamSetsApplyToWholeTeam)
{
    TeamRuneAura team;
    team.powerPct = 10;
    team.resist = 3.6;
    Pet pet = MakePet(Strike);
    ApplyRunes(pet, {}, team);
    EXPECT_DOUBLE_EQ(pet.power, 110);
    ASSERT_EQ(pet.auras.size(), 1u);
    EXPECT_DOUBLE_EQ(Get(pet.auras[0].states, RuneResistState), 3.6);
}

TEST(CoAPetBattlesRuneSets, DespairStunIsLabelledDespair)
{
    ConstantRng rng(1);
    Battle battle(SetCatalog(), { With(MakePet(Strike), { Despair }) }, { MakePet(Strike, "Beast", 1000, 50) }, rng);
    RoundResult const result = Round(battle, "A1", "A1");
    bool labelled = false;
    for (Event const& e : result.events)
        if (e.kind == "stunned" && e.Has("label"))
        {
            EXPECT_EQ(e.Text("label"), "Despair");
            labelled = true;
        }
    EXPECT_TRUE(labelled);
    EXPECT_EQ(AuraName(SetCatalog(), RuneSealAuraId), "Seal");
}
