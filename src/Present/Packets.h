#ifndef COA_PET_BATTLE_PRESENT_PACKETS_H
#define COA_PET_BATTLE_PRESENT_PACKETS_H

#include <cstdint>

class Player;
class Unit;
struct CreatureTemplate;

namespace CoAPetBattles::Battle
{
    struct CombatLogEntry;
}

namespace CoAPetBattles::Present
{
    void SendVisualCast(Unit* caster, Unit* target, uint32_t spell, uint32_t art = 0);
    void SendVisualAura(Unit* target, uint32_t spell, bool on, uint32_t art = 0);
    void SendCreatureRecord(Player* player, CreatureTemplate const& creature, uint32_t entry, uint32_t display);
    void SendCombatLog(Player* player, Unit* source, Unit* target, Battle::CombatLogEntry const& entry);
}

#endif
