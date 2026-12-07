#ifndef COA_PET_BATTLES_ENGINE_RUNE_BATTLE_H
#define COA_PET_BATTLES_ENGINE_RUNE_BATTLE_H

#include "Engine/Battle.h"
#include "Engine/BattleTypes.h"
#include "Engine/Rng.h"
#include "Engine/RuneBonus.h"
#include <cstdint>
#include <string>
#include <vector>

namespace CoAPetBattles::Engine
{
    inline constexpr uint32_t RuneAuraId = 0xC0A9F000;
    inline constexpr uint32_t RuneShieldAuraId = 0xC0A9F001;
    inline constexpr uint32_t RuneWillAuraId = 0xC0A9F002;
    inline constexpr uint32_t RuneStunAuraId = 0xC0A9F003;
    inline constexpr uint32_t RuneStunImmuneAuraId = 0xC0A9F004;
    inline constexpr uint32_t RuneSealAuraId = 0xC0A9F005;
    inline constexpr uint32_t RuneAuraLast = 0xC0A9F0FF;
    inline constexpr char const* RuneCritDamageState = "Rune_CritDamage";
    inline constexpr char const* RuneResistState = "Rune_Resist";
    inline constexpr char const* RuneAbsorbState = "Rune_Absorb";
    inline constexpr char const* RuneShieldLabel = "Rune Shield";
    inline constexpr char const* RuneImmuneState = "Rune_Immune";
    inline constexpr char const* RuneStunImmuneState = "Rune_StunImmune";
    inline constexpr char const* RuneSealedState = "Rune_Sealed";

    bool IsRuneAura(uint32_t id);
    std::string RuneAuraName(uint32_t id);
    std::string RuneSetState(uint8_t set);
    bool HasRuneSet(Pet const& pet, uint8_t set);
    double RuneSetValue(Pet const& pet, uint8_t set);
    double RuneSetChance(Pet const& pet, uint8_t set);
    double RuneSetRounds(Pet const& pet, uint8_t set);
    bool PassiveActive(Pet const& pet);

    TeamRuneAura SumTeam(std::vector<PetRuneBonus> const& bonuses);
    void ApplyRunes(Pet& pet, PetRuneBonus const& bonus, TeamRuneAura const& team);
    void ApplyTeamRunes(std::vector<Pet>& team);
    uint32_t SavedHealth(Pet const& pet);
    void ApplyWildRunes(std::vector<Pet>& team, RuneData const& data, RuneSettings const& settings, Rng& rng);
    void ApplyBossRunes(Pet& boss, RuneData const& data, RuneSettings const& settings, uint32_t bossEntry);
    bool WearsRunes(Pet const& pet);

    double AbsorbDamage(Pet& target, double damage);
    bool RuneBlocksAura(Battle& battle, std::vector<Event>& events, Side side, int32_t index, Pet const& source);
    void RuneAura(Battle& battle, Side side, Pet& pet, uint32_t id, std::string const& state, double rounds);
}

#endif
