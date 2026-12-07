#include "Packets.h"
#include "Battle/Battles.h"
#include "CreatureData.h"
#include "GameTime.h"
#include "Opcodes.h"
#include "Player.h"
#include "Protocol/AddonChannel.h"
#include "SpellAuraDefines.h"
#include "SpellDefines.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "Unit.h"
#include "WorldPacket.h"
#include "WorldSession.h"

namespace CoAPetBattles::Present
{
    namespace
    {
        constexpr uint8_t VisualAuraSlot = 63;
        constexpr uint32_t CastPending = 0x00000001;
        constexpr uint32_t CastTrajectory = 0x00000002;
        constexpr uint32_t CastGo = 0x00000100;
        constexpr uint32_t CastNoCooldown = 0x00040000;
        constexpr uint32_t TargetUnit = 0x00000002;
        constexpr uint8_t AuraEffect0 = 0x01;
        constexpr uint8_t AuraCaster = 0x08;
        constexpr uint8_t AuraPositive = 0x10;

        void SendToSet(Unit* source, WorldPacket const& borrowed, WorldPacket const* patched)
        {
            if (!patched)
            {
                source->SendMessageToSet(&borrowed, true);
                return;
            }
            if (!source->IsInWorld())
                return;
            for (auto const& [guid, player] : source->GetObjectVisibilityContainer().GetVisiblePlayersMap())
                player->SendDirectMessage(sAddonChannel->PetSpells(player) ? patched : &borrowed);
        }

        WorldPacket SpellStart(Unit* caster, Unit* target, uint32_t spell)
        {
            WorldPacket start(SMSG_SPELL_START, 8 + 8 + 4 + 4 + 4 + 4 + 8);
            start << caster->GetPackGUID();
            start << caster->GetPackGUID();
            start << uint8(0);
            start << uint32(spell);
            start << uint32(CastPending | CastTrajectory);
            start << int32(0);
            start << uint32(TargetUnit);
            start << target->GetPackGUID();
            return start;
        }

        WorldPacket SpellGo(Unit* caster, Unit* target, uint32_t spell, uint32_t now)
        {
            WorldPacket go(SMSG_SPELL_GO, 8 + 8 + 4 + 4 + 4 + 1 + 8 + 1 + 4 + 8);
            go << caster->GetPackGUID();
            go << caster->GetPackGUID();
            go << uint8(0);
            go << uint32(spell);
            go << uint32(CastPending | CastGo | CastNoCooldown);
            go << uint32(now);
            go << uint8(1);
            go << target->GetGUID();
            go << uint8(0);
            go << uint32(TargetUnit);
            go << target->GetPackGUID();
            return go;
        }

        WorldPacket AuraUpdate(Unit* target, uint32_t spell, bool on)
        {
            WorldPacket data(SMSG_AURA_UPDATE, 8 + 1 + 4 + 3);
            data << target->GetPackGUID();
            data << uint8(VisualAuraSlot);
            if (!on)
                data << uint32(0);
            else
            {
                data << uint32(spell);
                data << uint8(AuraEffect0 | AuraCaster | AuraPositive);
                data << uint8(target->GetLevel());
                data << uint8(0);
            }
            return data;
        }
    }

    void SendVisualCast(Unit* caster, Unit* target, uint32_t spell, uint32_t art)
    {
        if (!caster || !target || !spell)
            return;
        uint32_t const now = GameTime::GetGameTimeMS().count();
        uint32_t const patched = art != spell ? art : 0;
        WorldPacket const start = SpellStart(caster, target, spell);
        WorldPacket const patchedStart = patched ? SpellStart(caster, target, patched) : WorldPacket();
        SendToSet(caster, start, patched ? &patchedStart : nullptr);
        WorldPacket const go = SpellGo(caster, target, spell, now);
        WorldPacket const patchedGo = patched ? SpellGo(caster, target, patched, now) : WorldPacket();
        SendToSet(caster, go, patched ? &patchedGo : nullptr);
    }

    void SendVisualAura(Unit* target, uint32_t spell, bool on, uint32_t art)
    {
        if (!target || !spell)
            return;
        uint32_t const patched = on && art != spell ? art : 0;
        WorldPacket const data = AuraUpdate(target, spell, on);
        WorldPacket const patchedData = patched ? AuraUpdate(target, patched, on) : WorldPacket();
        SendToSet(target, data, patched ? &patchedData : nullptr);
    }

    void SendCreatureRecord(Player* player, CreatureTemplate const& creature, uint32_t entry, uint32_t display)
    {
        if (!player || !player->GetSession())
            return;
        WorldPacket data(SMSG_CREATURE_QUERY_RESPONSE, 160);
        data << uint32(entry);
        data << creature.Name;
        data << uint8(0) << uint8(0) << uint8(0);
        data << creature.SubName;
        data << creature.IconName;
        data << uint32(creature.type_flags);
        data << uint32(creature.type);
        data << uint32(creature.family);
        data << uint32(creature.rank);
        data << uint32(creature.KillCredit[0]);
        data << uint32(creature.KillCredit[1]);
        for (uint32_t index = 0; index < 4; ++index)
        {
            if (display)
                data << uint32(index == 0 ? display : 0);
            else
            {
                CreatureModel const* model = creature.GetModelByIdx(index);
                data << uint32(model ? model->CreatureDisplayID : 0);
            }
        }
        data << float(creature.ModHealth);
        data << float(creature.ModMana);
        data << uint8(creature.RacialLeader);
        data << uint32(creature.movementId);
        player->GetSession()->SendPacket(&data);
    }

    void SendCombatLog(Player* player, Unit* source, Unit* target, Battle::CombatLogEntry const& entry)
    {
        uint32_t const logged = Protocol::SpellForRecipient(sAddonChannel->PetSpells(player), entry.spell,
            entry.identity);
        SpellInfo const* spell = logged ? sSpellMgr->GetSpellInfo(logged) : nullptr;
        uint32 const school = entry.school ? entry.school :
            spell ? spell->GetSchoolMask() : uint32(SPELL_SCHOOL_MASK_NORMAL);
        switch (entry.kind)
        {
            case Battle::LogKind::Damage:
            {
                WorldPacket data(SMSG_SPELLNONMELEEDAMAGELOG, 16 + 4 + 4 + 4 + 1 + 4 + 4 + 1 + 1 + 4 + 4 + 1);
                data << target->GetPackGUID();
                data << source->GetPackGUID();
                data << uint32(logged);
                data << uint32(entry.amount);
                data << uint32(entry.overkill);
                data << uint8(school);
                data << uint32(entry.absorbed);
                data << uint32(0);
                data << uint8(0);
                data << uint8(0);
                data << uint32(0);
                data << uint32(entry.crit ? SPELL_HIT_TYPE_CRIT : 0);
                data << uint8(0);
                player->SendDirectMessage(&data);
                break;
            }
            case Battle::LogKind::Periodic:
            {
                WorldPacket data(SMSG_PERIODICAURALOG, 8 + 8 + 4 + 4 + 4 + 4 + 4 + 4 + 4 + 4 + 1);
                data << target->GetPackGUID();
                data << source->GetPackGUID();
                data << uint32(logged);
                data << uint32(1);
                data << uint32(SPELL_AURA_PERIODIC_DAMAGE);
                data << uint32(entry.amount);
                data << uint32(entry.overkill);
                data << uint32(school);
                data << uint32(0);
                data << uint32(0);
                data << uint8(0);
                player->SendDirectMessage(&data);
                break;
            }
            case Battle::LogKind::Heal:
            {
                WorldPacket data(SMSG_SPELLHEALLOG, 8 + 8 + 4 + 4 + 4 + 4 + 1 + 1);
                data << target->GetPackGUID();
                data << source->GetPackGUID();
                data << uint32(logged);
                data << uint32(entry.amount);
                data << uint32(0);
                data << uint32(0);
                data << uint8(entry.crit ? 1 : 0);
                data << uint8(0);
                player->SendDirectMessage(&data);
                break;
            }
            case Battle::LogKind::Miss:
            {
                WorldPacket data(SMSG_SPELLLOGMISS, 4 + 8 + 1 + 4 + 8 + 1);
                data << uint32(logged);
                data << source->GetGUID();
                data << uint8(0);
                data << uint32(1);
                data << target->GetGUID();
                data << uint8(entry.dodge ? SPELL_MISS_DODGE : SPELL_MISS_MISS);
                player->SendDirectMessage(&data);
                break;
            }
            case Battle::LogKind::Kill:
            {
                WorldPacket data(SMSG_PARTYKILLLOG, 8 + 8);
                data << source->GetGUID();
                data << target->GetGUID();
                player->SendDirectMessage(&data);
                break;
            }
        }
    }
}
