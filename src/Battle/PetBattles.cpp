#include "PetBattles.h"
#include "Bag.h"
#include "Boss/BossPets.h"
#include "CellImpl.h"
#include "Creature.h"
#include "GameTime.h"
#include "GridNotifiers.h"
#include "GridNotifiersImpl.h"
#include "Log.h"
#include "Map.h"
#include "MapMgr.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "ScriptMgr.h"
#include "SpellAuraEffects.h"
#include "DatabaseEnv.h"
#include "DBCStores.h"
#include "GameObject.h"
#include "Group.h"
#include "Item.h"
#include "Battle/RuneRewards.h"
#include "Chat.h"
#include "Engine/PetFactory.h"
#include "Engine/RuneFactory.h"
#include "Mail.h"
#include "PetBattleDataStore.h"
#include "Present/Packets.h"
#include "Player.h"
#include "Protocol/AddonChannel.h"
#include "Protocol/RuneMessages.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "Store/PetJournalStore.h"
#include "Store/PetRuneStore.h"
#include "TemporarySummon.h"
#include "World.h"
#include "WorldSession.h"
#include <cmath>
#include <random>

namespace CoAPetBattles::Battle
{
    namespace
    {
        constexpr float Ahead = 4.5f;
        constexpr float Aside = 2.2f;
        constexpr float Lift = 1.0f;
        constexpr float MaxRange = 40.0f;
        constexpr uint32_t PeacefulFaction = 35;
        constexpr uint32_t StandInHealth = 1000;
        constexpr float LungeGap = 1.1f;
        constexpr float JumpSpeedXY = 9.0f;
        constexpr float JumpSpeedZ = 2.5f;
        constexpr uint32_t PrimeGuardSeconds = 5;
        constexpr int32_t FoodCategory = 11;
        constexpr uint32_t CrateObject = 193761;
        constexpr float CrateScale = 3.6f;
        constexpr uint32_t NormalPhase = 1;
        constexpr uint32_t AllPhases = 0x7FFFFFFF;
        constexpr float FollowBehind = 2.0f;
        constexpr float FollowAside = 1.0f;
        constexpr float FollowLeave = 22.0f;
        constexpr float FollowRefollow = 4.0f;
        constexpr float FollowDistance = 1.8f;
        constexpr float FollowAngle = 2.6f;
        constexpr float FollowMinRate = 1.4f;
        constexpr uint64_t WatchdogMs = 5000;
        constexpr float RangedChase = 8.0f;
        constexpr uint8 WildXpDifficulty = 5;
        constexpr uint32 PartyExperienceAura = 818059;
        constexpr float MeleeGap = 0.5f;

        struct StandInOf
        {
            Player const* player;

            bool operator()(Creature* creature) const
            {
                return creature->IsSummon() && creature->ToTempSummon()->GetSummonerGUID() == player->GetGUID() &&
                    creature->GetFaction() == PeacefulFaction && creature->GetMaxHealth() == StandInHealth &&
                    creature->IsInWorld();
            }
        };

        Player* Find(uint64_t character)
        {
            return ObjectAccessor::FindConnectedPlayer(ObjectGuid::Create<HighGuid::Player>(
                static_cast<ObjectGuid::LowType>(character)));
        }

        uint64_t Character(Player* player)
        {
            return player->GetGUID().GetCounter();
        }

        size_t Index(Side side)
        {
            return side == Side::P ? 0 : 1;
        }
    }

    namespace
    {
        uint32_t StoreInBags(Player* player, uint32_t item, uint32_t count)
        {
            ItemPosCountVec dest;
            uint32 noSpace = 0;
            player->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, item, count, &noSpace);
            uint32_t const stored = count - std::min(count, noSpace);
            if (!stored || dest.empty())
                return 0;
            Item* added = player->StoreNewItem(dest, item, true);
            if (!added)
                return 0;
            player->SendNewItem(added, stored, true, false);
            return stored;
        }

        void MailItems(Player* player, uint32_t item, uint32_t count)
        {
            ItemTemplate const* proto = sObjectMgr->GetItemTemplate(item);
            if (!proto)
                return;
            CharacterDatabaseTransaction transaction = CharacterDatabase.BeginTransaction();
            MailDraft draft("Runes of Descension", "Your bags were full after your pet battle, so your Runes of "
                "Descension are enclosed.");
            while (count)
            {
                uint32_t const stack = std::min(count, std::max<uint32_t>(1, proto->GetMaxStackSize()));
                if (Item* mailed = Item::CreateItem(item, stack, player))
                {
                    mailed->SaveToDB(transaction);
                    draft.AddItem(mailed);
                }
                count -= stack;
            }
            draft.SendMailTo(transaction, MailReceiver(player), MailSender(MAIL_NORMAL, 0), MAIL_CHECK_MASK_COPIED);
            CharacterDatabase.CommitTransaction(transaction);
        }

        void GiveRod(Player* player, uint32_t item, uint32_t count)
        {
            if (!sObjectMgr->GetItemTemplate(item))
                return;
            DeliverRod(count, [player, item](uint32_t want) { return StoreInBags(player, item, want); },
                [player, item](uint32_t rest) { MailItems(player, item, rest); });
        }
    }

    class ServerWorld : public World
    {
    public:
        struct Place
        {
            uint32_t map = 0;
            float x = 0;
            float y = 0;
            float z = 0;
            std::array<std::array<float, 4>, 2> pets {};
        };

        void Send(uint64_t character, std::string_view module, std::string_view action,
            std::string const& payload) override
        {
            sAddonChannel->Send(Find(character), module, action, payload);
        }

        bool Online(uint64_t character) const override
        {
            Player* player = Find(character);
            return player && player->IsInWorld();
        }

        bool Alive(uint64_t character) const override
        {
            Player* player = Find(character);
            return player && player->IsAlive();
        }

        bool InCombat(uint64_t character) const override
        {
            Player* player = Find(character);
            return player && player->IsInCombat();
        }

        bool Gm(uint64_t character) const override
        {
            Player* player = Find(character);
            return player && player->GetSession() && player->GetSession()->GetSecurity() >= SEC_GAMEMASTER;
        }

        uint32_t Account(uint64_t character) const override
        {
            Player* player = Find(character);
            return player && player->GetSession() ? player->GetSession()->GetAccountId() : 0;
        }

        void MarkOrigin(uint64_t character) override
        {
            Player* player = Find(character);
            if (!player)
                return;
            Place place;
            place.map = player->GetMapId();
            place.x = player->GetPositionX();
            place.y = player->GetPositionY();
            place.z = player->GetPositionZ();
            float const o = player->GetOrientation();
            float const fx = std::cos(o);
            float const fy = std::sin(o);
            float const lx = -std::sin(o);
            float const ly = std::cos(o);
            for (Side side : { Side::P, Side::E })
            {
                float const across = side == Side::P ? Aside : -Aside;
                place.pets[Index(side)] = { place.x + fx * Ahead + lx * across, place.y + fy * Ahead + ly * across,
                    place.z + Lift, 0 };
            }
            for (Side side : { Side::P, Side::E })
            {
                auto& me = place.pets[Index(side)];
                auto const& other = place.pets[Index(Engine::Other(side))];
                float facing = std::atan2(other[1] - me[1], other[0] - me[0]);
                if (facing < 0)
                    facing += 6.2832f;
                me[3] = facing;
            }
            _places[character] = place;
        }

        bool Away(uint64_t character) const override
        {
            Player* player = Find(character);
            auto const place = _places.find(character);
            if (!player || place == _places.end())
                return true;
            return player->GetMapId() != place->second.map ||
                player->GetDistance(place->second.x, place->second.y, place->second.z) > MaxRange;
        }

        std::optional<Spawned> Spawn(uint64_t character, Side side, uint32_t species, uint32_t display) override
        {
            Player* player = Find(character);
            auto const place = _places.find(character);
            if (!player || place == _places.end())
                return std::nullopt;
            uint32_t const standIn = StandInEntry(sPetBattleData->Data(), species);
            uint32_t const entry = standIn ? standIn : species;
            auto const& at = place->second.pets[Index(side)];
            TempSummon* summon = player->SummonCreature(entry, at[0], at[1], at[2], at[3], TEMPSUMMON_MANUAL_DESPAWN);
            if (!summon)
                return std::nullopt;
            summon->SetReactState(REACT_PASSIVE);
            summon->ReplaceAllUnitFlags(UnitFlags(0));
            summon->SetFaction(PeacefulFaction);
            if (display)
                summon->SetDisplayId(display);
            summon->SetMaxHealth(StandInHealth);
            summon->SetHealth(StandInHealth);
            summon->SetRegeneratingHealth(false);
            _summons[++_lastHandle] = { character, side, summon->GetGUID(), summon->GetMapId(),
                summon->GetInstanceId() };
            return Spawned { _lastHandle, summon->GetDisplayId() };
        }

        void Scale(uint64_t handle, double scale) override
        {
            if (Creature* creature = StandIn(handle))
                creature->SetObjectScale(static_cast<float>(scale));
        }

        void Despawn(uint64_t handle) override
        {
            if (Creature* creature = StandIn(handle))
                creature->DespawnOrUnsummon();
            _summons.erase(handle);
        }

        std::vector<uint32_t> Displays(uint32_t species) const override
        {
            std::vector<uint32_t> displays;
            if (CreatureTemplate const* creature = sObjectMgr->GetCreatureTemplate(species))
                for (CreatureModel const& model : creature->Models)
                    displays.push_back(model.CreatureDisplayID);
            return displays;
        }

        uint32_t UnixNow() const override
        {
            return static_cast<uint32_t>(GameTime::GetGameTime().count());
        }

        Store::Journal* JournalOf(uint64_t character) override
        {
            return sPetJournals->For(Find(character));
        }

        void Flush(Store::Journal& journal) override
        {
            sPetJournals->Flush(journal);
        }

        void FlushRelease(Store::Journal& journal, std::function<void(bool)> complete) override
        {
            sPetJournals->Flush(journal, std::move(complete));
        }

        void SyncCompanions(uint64_t character) override
        {
            sPetJournals->SyncCompanions(Find(character));
        }

        void Show(uint64_t handle, uint64_t other, Cue const& cue) override
        {
            auto const record = _summons.find(handle);
            if (cue.kind == CueKind::Uncrate)
            {
                RemoveCrate(cue.character);
                return;
            }
            Creature* creature = StandIn(handle);
            if (!creature || record == _summons.end())
                return;
            auto const place = _places.find(record->second.character);
            switch (cue.kind)
            {
                case CueKind::Cast:
                {
                    Creature* target = other ? StandIn(other) : nullptr;
                    Present::SendVisualCast(creature, target ? target : creature, cue.value, cue.art);
                    break;
                }
                case CueKind::Effect:
                    Present::SendVisualCast(creature, creature, cue.value, cue.art);
                    break;
                case CueKind::Aura:
                case CueKind::Unaura:
                    Present::SendVisualAura(creature, cue.value, cue.kind == CueKind::Aura, cue.art);
                    break;
                case CueKind::Emote:
                    creature->HandleEmoteCommand(cue.value);
                    break;
                case CueKind::Face:
                    if (place != _places.end())
                        creature->SetFacingTo(place->second.pets[Index(record->second.side)][3]);
                    break;
                case CueKind::Lunge:
                    if (Creature* target = Opponent(record->second))
                    {
                        float const dx = target->GetPositionX() - creature->GetPositionX();
                        float const dy = target->GetPositionY() - creature->GetPositionY();
                        float const distance = std::sqrt(dx * dx + dy * dy);
                        if (distance >= 0.1f)
                        {
                            float const k = std::max(0.0f, distance - LungeGap) / distance;
                            creature->GetMotionMaster()->MovePoint(0, creature->GetPositionX() + dx * k,
                                creature->GetPositionY() + dy * k, target->GetPositionZ());
                        }
                    }
                    break;
                case CueKind::Back:
                case CueKind::Jump:
                    if (place != _places.end())
                    {
                        auto const& home = place->second.pets[Index(record->second.side)];
                        if (cue.kind == CueKind::Jump)
                            creature->GetMotionMaster()->MoveJump(home[0], home[1], home[2], JumpSpeedXY, JumpSpeedZ);
                        else
                            creature->GetMotionMaster()->MovePoint(0, home[0], home[1], home[2]);
                    }
                    break;
                case CueKind::Health:
                    creature->SetMaxHealth(StandInHealth);
                    creature->SetHealth(std::max<uint32_t>(1, std::min<uint32_t>(cue.value, StandInHealth)));
                    break;
                case CueKind::Crate:
                    PlaceCrate(record->second.character, creature);
                    break;
                case CueKind::Uncrate:
                    break;
            }
        }

        void Prime(uint64_t character, uint32_t entry, uint32_t species, uint32_t display) override
        {
            if (CreatureTemplate const* creature = sObjectMgr->GetCreatureTemplate(species))
                Present::SendCreatureRecord(Find(character), *creature, entry, display);
        }

        std::optional<uint32_t> PrimeAll(uint64_t character) override
        {
            Player* player = Find(character);
            if (!player)
                return std::nullopt;
            uint32_t const now = UnixNow();
            auto const last = _primed.find(character);
            if (last != _primed.end() && now - last->second < PrimeGuardSeconds)
                return std::nullopt;
            _primed[character] = now;
            Store::Journal* journal = sPetJournals->For(player);
            uint32_t count = 0;
            for (auto const& [species, row] : sPetBattleData->Data().species)
                if (CreatureTemplate const* creature = sObjectMgr->GetCreatureTemplate(species))
                {
                    ++count;
                    Store::OwnedPet const* owned = journal ? journal->PetOfSpecies(species) : nullptr;
                    Present::SendCreatureRecord(player, *creature, species, owned ? owned->display : 0);
                }
            return count;
        }

        std::optional<uint8_t> FoodLevel(uint32_t item) override
        {
            ItemTemplate const* food = sObjectMgr->GetItemTemplate(item);
            if (!food || food->Class != ITEM_CLASS_CONSUMABLE || food->SubClass != ITEM_SUBCLASS_FOOD ||
                food->Spells[0].SpellCategory != FoodCategory)
                return std::nullopt;
            return static_cast<uint8_t>(std::max<uint32_t>(1, std::min<uint32_t>(food->RequiredLevel, 255)));
        }

        bool HasItem(uint64_t character, uint32_t item) override
        {
            Player* player = Find(character);
            return player && player->HasItemCount(item, 1);
        }

        void TakeItem(uint64_t character, uint32_t item) override
        {
            if (Player* player = Find(character))
                player->DestroyItemCount(item, 1, true);
        }

        void Summon(uint64_t character, uint32_t petId) override
        {
            sPetBattles->Followers().Summon(character, petId);
        }
        void Dismiss(uint64_t character) override { sPetBattles->Followers().Dismiss(character); }
        uint32_t Follower(uint64_t character) override
        {
            Store::Journal const* journal = JournalOf(character);
            return journal ? journal->SpeciesForPet(sPetBattles->Followers().Follower(character)) : 0;
        }
        uint32_t FollowerId(uint64_t character) override { return sPetBattles->Followers().Follower(character); }

        void DismissReleasedFollowers(uint32_t account, uint32_t petId) override
        {
            sPetBattles->Followers().DismissMatching(petId, [this, account](uint64_t character)
            {
                return Account(character) == account;
            });
        }
        void Suppress(uint64_t character, bool on) override { sPetBattles->Followers().Suppress(character, on); }

        void PetSpellPatch(uint64_t character, Protocol::PatchState state) override
        {
            Player* player = Find(character);
            if (!player)
                return;
            sAddonChannel->SetPetSpells(player, state == Protocol::PatchState::Patched);
            if (state == Protocol::PatchState::Stale)
                ChatHandler(player->GetSession()).SendSysMessage("Your pet spell patch is out of date, so pet "
                    "abilities keep their stand-in names. Install the current patch-ZZZZ.MPQ to see them by name.");
        }

        void Log(uint64_t character, CombatLogEntry const& entry) override
        {
            if (!sPetBattleData->CombatLog())
                return;
            Player* player = Find(character);
            Creature* source = StandIn(entry.source);
            Creature* target = StandIn(entry.target);
            if (player && source && target)
                Present::SendCombatLog(player, source, target, entry);
        }

        std::vector<Engine::PetRuneBonus> RuneBonuses(uint64_t character,
            std::vector<uint32_t> const& petIds) override
        {
            Player* player = Find(character);
            Store::RuneCollection* runes = sPetRunes->For(player);
            Store::Journal* journal = sPetJournals->For(player);
            std::vector<Engine::PetRuneBonus> bonuses;
            if (!runes || !journal)
                return bonuses;
            for (uint32_t petId : petIds)
            {
                Store::OwnedPet const* pet = journal->Pet(petId);
                bonuses.push_back(pet ? Engine::ComputeBonus(sPetBattleData->Data().runes, sPetBattleData->Runes(),
                    runes->EquippedOn(petId)) : Engine::PetRuneBonus {});
            }
            return bonuses;
        }

        void RuneVictory(uint64_t character, std::vector<uint8_t> const& defeatedEnemyLevels, bool boss) override
        {
            Player* player = Find(character);
            Store::RuneCollection* runes = sPetRunes->For(player);
            Engine::RuneData const& data = sPetBattleData->Data().runes;
            if (!player || !runes || data.Empty() || defeatedEnemyLevels.empty())
                return;
            Engine::RuneSettings const& settings = sPetBattleData->Runes();
            static Engine::SeededRng rng(std::random_device {}());
            uint32_t refund = 0;
            std::vector<std::pair<std::string, uint8_t>> titles;
            uint8_t highestEnemyLevel = 0;
            for (uint8_t enemyLevel : defeatedEnemyLevels)
            {
                highestEnemyLevel = std::max(highestEnemyLevel, enemyLevel);
                Engine::Rune const rolled = Engine::RollRune(data, settings, enemyLevel, boss, rng);
                if (!rolled.grade)
                    continue;
                std::string const title = Engine::RuneTitle(data, rolled);
                Store::RuneAdd const added = runes->Add(rolled, settings);
                if (Engine::Rune const* stored = runes->Find(added.id))
                    Send(character, "pbj", "rdrop2", Protocol::RuneMessage(data, *stored));
                refund += added.refund;
                if (added.id)
                    titles.emplace_back(title, rolled.grade);
                else
                    ChatHandler(player->GetSession()).SendSysMessage("Your rune storage is full: " + title +
                        " was sold for " + std::to_string(refund) + " Runes of Descension.");
            }
            sPetRunes->Flush(*runes);
            if (!titles.empty())
                ChatHandler(player->GetSession()).SendSysMessage("Your pets found " + std::to_string(titles.size()) +
                    (titles.size() == 1 ? " rune: " : " runes: ") + [&titles]
                    {
                        std::string message;
                        for (auto const& [title, grade] : titles)
                            message += (message.empty() ? "" : ", ") + std::to_string(grade) + "-star " + title;
                        return message + ".";
                    }());
            GiveRod(player, settings.rodItem, RodForWin(settings, highestEnemyLevel, boss) + refund);
            Send(character, "pbj", "rod2", std::to_string(player->GetItemCount(settings.rodItem)));
        }

        Store::RuneCollection* RunesOf(uint64_t character) override
        {
            return sPetRunes->For(Find(character));
        }

        void FlushRunes(Store::RuneCollection& runes) override
        {
            sPetRunes->Flush(runes);
        }

        Engine::RuneData const* RuneDataOf() const override
        {
            return &sPetBattleData->Data().runes;
        }

        Engine::RuneSettings const* RuneSettingsOf() const override
        {
            return &sPetBattleData->Runes();
        }

        uint32_t ItemCount(uint64_t character, uint32_t item) override
        {
            Player* player = Find(character);
            return player ? player->GetItemCount(item) : 0;
        }

        bool TakeItems(uint64_t character, uint32_t item, uint32_t count) override
        {
            Player* player = Find(character);
            if (!player || player->GetItemCount(item) < count)
                return false;
            player->DestroyItemCount(item, count, true);
            return true;
        }

        void GiveItems(uint64_t character, uint32_t item, uint32_t count) override
        {
            if (Player* player = Find(character))
                GiveRod(player, item, count);
        }

        void RunesInBattle(uint64_t character, bool inBattle) override
        {
            if (uint32_t const account = Account(character))
                if (Store::RuneCollection* runes = sPetRunes->Get(account))
                    runes->SetInBattle(inBattle);
        }

        void BossVictory(uint64_t character, uint32_t bossEntry) override
        {
            if (uint32_t const account = Account(character))
                sBossPets->RecordVictory(account, bossEntry);
        }

        void WildVictory(uint64_t character) override
        {
            Player* winner = Find(character);
            if (!winner || !winner->IsInWorld())
                return;
            RewardWildVictory(winner);
            if (Group* group = winner->GetGroup())
                for (GroupReference* ref = group->GetFirstMember(); ref; ref = ref->next())
                    if (Player* member = ref->GetSource())
                        if (member != winner && member->IsInWorld() && member->IsAtGroupRewardDistance(winner))
                            RewardWildVictory(member);
        }

        static void RewardWildVictory(Player* player)
        {
            if (player->GetLevel() >= sWorld->getIntConfig(CONFIG_MAX_PLAYER_LEVEL) ||
                sScriptMgr->OnPlayerShouldBeRewardedWithMoneyInsteadOfExp(player))
                return;
            uint8 level = player->GetLevel();
            sScriptMgr->OnPlayerBeforeGetLevelForXPGain(player, level);
            QuestXPEntry const* row = sQuestXPStore.LookupEntry(level);
            if (!row)
                return;
            uint32 xp = uint32(row->Exp[WildXpDifficulty] * player->GetQuestRate(false, level));
            bool const recruitAFriend = player->GetsRecruitAFriendBonus(true);
            bool const noBonusExperience = sScriptMgr->OnPlayerHasNoBonusExperience(player);
            xp = uint32(xp * player->GetTotalAuraMultiplier(SPELL_AURA_MOD_XP_QUEST_PCT,
                [recruitAFriend, noBonusExperience](AuraEffect const* effect)
                {
                    if (effect->GetId() == PartyExperienceAura && recruitAFriend)
                        return false;
                    return !noBonusExperience || effect->GetAmount() <= 0;
                }));
            if (!xp)
                return;
            sScriptMgr->OnPlayerGiveXP(player, xp, nullptr, PlayerXPSource::XPSOURCE_QUEST);
            player->GiveXP(xp, nullptr);
        }

        void Refused(uint64_t character, std::string const& command) override
        {
            LOG_INFO("module", "Pet battle: character {} sent '{}', which is not offered; the turn is sent again",
                character, command.substr(0, 40));
        }

        uint32_t SweepStandIns(uint64_t character, float yards) override
        {
            Player* player = Find(character);
            if (!player)
                return 0;
            std::list<Creature*> standIns;
            StandInOf check { player };
            Acore::CreatureListSearcher<StandInOf> searcher(player, standIns, check);
            Cell::VisitObjects(player, searcher, yards);
            uint32_t removed = 0;
            for (Creature* creature : standIns)
            {
                if (Tracked(creature->GetGUID()) || sPetBattles->IsFollower(creature->GetGUID()))
                    continue;
                creature->DespawnOrUnsummon();
                ++removed;
            }
            return removed;
        }

        size_t StandIns(uint64_t character) const
        {
            Player* player = Find(character);
            if (!player)
                return 0;
            std::list<Creature*> standIns;
            StandInOf check { player };
            Acore::CreatureListSearcher<StandInOf> searcher(player, standIns, check);
            Cell::VisitObjects(player, searcher, MaxRange * 2);
            return standIns.size();
        }

        void Forget(uint64_t character)
        {
            _places.erase(character);
            _primed.erase(character);
            RemoveCrate(character);
        }

    private:
        struct StandInRecord
        {
            uint64_t character = 0;
            Side side = Side::P;
            ObjectGuid guid;
            uint32_t map = 0;
            uint32_t instance = 0;
        };

        Creature* StandIn(uint64_t handle) const
        {
            auto const found = _summons.find(handle);
            if (found == _summons.end())
                return nullptr;
            Map* map = sMapMgr->FindMap(found->second.map, found->second.instance);
            return map ? map->GetCreature(found->second.guid) : nullptr;
        }

        Creature* Opponent(StandInRecord const& record) const
        {
            for (auto const& [handle, other] : _summons)
                if (other.character == record.character && other.side != record.side)
                    return StandIn(handle);
            return nullptr;
        }

        bool Tracked(ObjectGuid guid) const
        {
            for (auto const& [handle, record] : _summons)
                if (record.guid == guid)
                    return true;
            return false;
        }

        void PlaceCrate(uint64_t character, Creature* over)
        {
            RemoveCrate(character);
            GameObject* crate = over->GetMap()->SummonGameObject(CrateObject, over->GetPositionX(),
                over->GetPositionY(), over->GetPositionZ(), over->GetOrientation(), 0, 0, 0, 0, 0);
            if (!crate)
                return;
            crate->SetObjectScale(CrateScale);
            _crates[character] = { crate->GetGUID(), crate->GetMapId(), crate->GetInstanceId() };
        }

        void RemoveCrate(uint64_t character)
        {
            auto const found = _crates.find(character);
            if (found == _crates.end())
                return;
            if (Map* map = sMapMgr->FindMap(found->second.map, found->second.instance))
                if (GameObject* crate = map->GetGameObject(found->second.guid))
                {
                    crate->SetRespawnTime(0);
                    crate->Delete();
                }
            _crates.erase(found);
        }

        struct CrateRecord
        {
            ObjectGuid guid;
            uint32_t map = 0;
            uint32_t instance = 0;
        };

        std::map<uint64_t, Place> _places;
        std::map<uint64_t, StandInRecord> _summons;
        std::map<uint64_t, CrateRecord> _crates;
        std::map<uint64_t, uint32_t> _primed;
        uint64_t _lastHandle = 0;
    };

    class ServerFollowerWorld : public Follow::FollowerWorld
    {
    public:
        bool Online(uint64_t character) const override
        {
            return Find(character) != nullptr;
        }

        bool Wanted(uint64_t character) const override
        {
            Player* player = Find(character);
            if (!player || !player->IsInWorld() || !player->IsAlive() || player->IsMounted())
                return false;
            uint32_t const phase = player->GetPhaseMask();
            return phase == NormalPhase || phase >= AllPhases;
        }

        bool Owns(uint64_t character, uint32_t petId) const override
        {
            Store::Journal* journal = sPetJournals->For(Find(character));
            return journal && journal->Pet(petId);
        }

        std::optional<uint64_t> SpawnFollower(uint64_t character, uint32_t petId) override
        {
            Player* player = Find(character);
            Store::Journal* journal = sPetJournals->For(player);
            Store::OwnedPet const* pet = journal ? journal->Pet(petId) : nullptr;
            if (!player || !pet)
                return std::nullopt;
            uint32_t const species = pet->species;
            float const o = player->GetOrientation();
            float const x = player->GetPositionX() - std::cos(o) * FollowBehind + std::cos(o + 1.57f) * FollowAside;
            float const y = player->GetPositionY() - std::sin(o) * FollowBehind + std::sin(o + 1.57f) * FollowAside;
            uint32_t const standIn = StandInEntry(sPetBattleData->Data(), species);
            TempSummon* summon = player->SummonCreature(standIn ? standIn : species, x, y, player->GetPositionZ(), o,
                TEMPSUMMON_MANUAL_DESPAWN);
            if (!summon)
                return std::nullopt;
            summon->SetReactState(REACT_PASSIVE);
            summon->SetFaction(PeacefulFaction);
            summon->SetUnitFlag(UnitFlags(UNIT_FLAG_NOT_SELECTABLE | UNIT_FLAG_NON_ATTACKABLE));
            summon->SetCreatorGUID(player->GetGUID());
            uint32_t display = pet->display;
            if (display)
                summon->SetDisplayId(display);
            else if ((display = summon->GetDisplayId()) && journal->SetDisplayOnce(petId, display))
            {
                sPetJournals->Flush(*journal);
                if (CreatureTemplate const* creature = sObjectMgr->GetCreatureTemplate(species))
                    Present::SendCreatureRecord(player, *creature, species, display);
            }
            if (Battles* battles = sPetBattles->Registry())
                summon->SetObjectScale(static_cast<float>(battles->GetScale().ScaleOf(species, display)));
            summon->SetPhaseMask(NormalPhase, true);
            _followers[++_lastHandle] = { summon->GetGUID(), summon->GetMapId(), summon->GetInstanceId() };
            return _lastHandle;
        }

        void DespawnFollower(uint64_t handle) override
        {
            if (Creature* creature = Resolve(handle))
                creature->DespawnOrUnsummon();
            _followers.erase(handle);
        }

        bool Near(uint64_t character, uint64_t handle) const override
        {
            Player* player = Find(character);
            Creature* creature = Resolve(handle);
            float const leave = sPetBattles->Allies().Engaged(character) ? MaxRange : FollowLeave;
            return player && creature && creature->GetMapId() == player->GetMapId() &&
                player->GetDistance(creature) <= leave;
        }

        void Pace(uint64_t character, uint64_t handle) override
        {
            Player* player = Find(character);
            Creature* creature = Resolve(handle);
            if (!player || !creature || sPetBattles->Allies().Engaged(character))
                return;
            creature->SetSpeed(MOVE_RUN, std::max(FollowMinRate, player->GetSpeed(MOVE_RUN) / 7.0f * 1.3f), true);
            if (creature->GetMotionMaster()->GetCurrentMovementGeneratorType() != FOLLOW_MOTION_TYPE ||
                player->GetDistance(creature) > FollowRefollow)
                creature->GetMotionMaster()->MoveFollow(player, FollowDistance, FollowAngle, MOTION_SLOT_ACTIVE, false,
                    false);
        }

        void SendFollow(uint64_t character, uint32_t petId) override
        {
            if (Player* player = Find(character))
                if (Store::Journal* journal = sPetJournals->For(player))
                {
                    Battles const* battles = sPetBattles->Registry();
                    bool const ownedIds = battles && battles->UsesOwnedIds(character);
                    sAddonChannel->Send(player, "pbj", ownedIds ? "follow2" : "follow",
                        std::to_string(ownedIds ? petId : journal->SpeciesForPet(petId)));
                }
        }

        void Save(uint64_t character, uint32_t petId) override
        {
            if (petId)
            {
                Store::Journal const* journal = sPetJournals->For(Find(character));
                if (!journal)
                    return;
                CharacterDatabase.Execute("INSERT INTO `coa_pet_follower` (`guid`, `pet_id`) SELECT {}, {} "
                    "WHERE NOT EXISTS (SELECT 1 FROM `coa_pet_journal` "
                    "WHERE `account` = {} AND `pet_id` = {} AND `source` = {}) "
                    "ON DUPLICATE KEY UPDATE `pet_id` = VALUES(`pet_id`)", character, petId, journal->Account(),
                    petId, static_cast<uint8_t>(Store::PetSource::Released));
            }
            else
                CharacterDatabase.Execute("DELETE FROM `coa_pet_follower` WHERE `guid` = {}", character);
        }

        std::optional<uint32_t> Saved(uint64_t character) override
        {
            QueryResult result = CharacterDatabase.Query("SELECT `pet_id` FROM `coa_pet_follower` WHERE `guid` = {}",
                character);
            if (!result)
                return std::nullopt;
            return (*result)[0].Get<uint32>();
        }

        Creature* Pet(uint64_t handle) const
        {
            return Resolve(handle);
        }

        bool Holds(ObjectGuid guid) const
        {
            for (auto const& [handle, record] : _followers)
                if (record.guid == guid)
                    return true;
            return false;
        }

    private:
        struct Record
        {
            ObjectGuid guid;
            uint32_t map = 0;
            uint32_t instance = 0;
        };

        Creature* Resolve(uint64_t handle) const
        {
            auto const found = _followers.find(handle);
            if (found == _followers.end())
                return nullptr;
            Map* map = sMapMgr->FindMap(found->second.map, found->second.instance);
            Creature* creature = map ? map->GetCreature(found->second.guid) : nullptr;
            return creature && creature->IsInWorld() ? creature : nullptr;
        }

        std::map<uint64_t, Record> _followers;
        uint64_t _lastHandle = 0;
    };

    class ServerAllyWorld : public Ally::AllyWorld
    {
    public:
        explicit ServerAllyWorld(ServerFollowerWorld& followers) : _followers(followers) { }

        bool Eligible(uint64_t character) const override
        {
            Player* player = Find(character);
            return player && _followers.Wanted(character) &&
                player->GetLevel() >= sPetBattleData->Ally().minOwnerLevel && !sPetBattles->InBattle(player);
        }

        std::optional<uint64_t> Target(uint64_t character) const override
        {
            Player* player = Find(character);
            if (!player || !player->IsInCombat())
                return std::nullopt;
            Unit* target = player->GetVictim();
            if (!target)
                target = player->GetSelectedUnit();
            if (!target || !target->IsInWorld() || !target->IsAlive() || target->GetMapId() != player->GetMapId() ||
                !player->IsValidAttackTarget(target) || !FightsOwnerSide(player, target))
                return std::nullopt;
            return target->GetGUID().GetRawValue();
        }

        double HealthPercent(uint64_t character) const override
        {
            Player* player = Find(character);
            return player ? player->GetHealthPct() : 100;
        }

        std::vector<std::optional<Ally::EquippedItem>> Equipment(uint64_t character) const override
        {
            std::vector<std::optional<Ally::EquippedItem>> slots;
            Player* player = Find(character);
            for (uint8 slot = EQUIPMENT_SLOT_START; slot < EQUIPMENT_SLOT_END; ++slot)
            {
                if (slot == EQUIPMENT_SLOT_TABARD || slot == EQUIPMENT_SLOT_RANGED || slot == EQUIPMENT_SLOT_OFFHAND ||
                    slot == EQUIPMENT_SLOT_BODY)
                    continue;
                Item* item = player ? player->GetItemByPos(INVENTORY_SLOT_BAG_0, slot) : nullptr;
                ItemTemplate const* proto = item ? item->GetTemplate() : nullptr;
                if (proto)
                    slots.push_back(Ally::EquippedItem { proto->ItemLevel, proto->Quality == ITEM_QUALITY_HEIRLOOM });
                else
                    slots.push_back(std::nullopt);
            }
            return slots;
        }

        std::optional<Ally::AllyKit> Kit(uint64_t character) const override
        {
            Store::OwnedPet const* pet = OwnedFollower(character);
            std::shared_ptr<Engine::Catalog const> catalog = sPetBattleData->Catalog();
            if (!pet || !catalog || !catalog->Species(pet->species) || !DamageSpellsLoaded())
                return std::nullopt;
            Engine::SeededRng rng(pet->id);
            std::array<int32_t, 3> const picks { pet->picks[0], pet->picks[1], pet->picks[2] };
            Engine::Pet const built = Engine::NewPet(*catalog, pet->species, pet->level, picks, rng, pet->quality,
                std::nullopt, pet->breed);
            Ally::AllyKit kit = Ally::BuildKit(*catalog, built);
            size_t const before = kit.abilities.size();
            Ally::FillMissingVisuals(kit, ServerSpell, MostUsedVisual());
            if (size_t const dropped = before - kit.abilities.size())
                LOG_INFO("module", "Battle pet ally {} (species {}): {} abilities without a usable visual spell were "
                    "left out", pet->id, pet->species, dropped);
            return kit;
        }

        std::pair<double, double> PetLevelQuality(uint64_t character) const override
        {
            Store::OwnedPet const* pet = OwnedFollower(character);
            return pet ? std::make_pair(double(pet->level), double(pet->quality)) : std::make_pair(1.0, 1.0);
        }

        Ally::AllyRuneMods Runes(uint64_t character) const override
        {
            Ally::AllyRuneMods mods;
            Store::OwnedPet const* pet = OwnedFollower(character);
            Store::RuneCollection* runes = sPetRunes->For(Find(character));
            std::shared_ptr<Engine::Catalog const> catalog = sPetBattleData->Catalog();
            Engine::SpeciesDef const* def = pet && catalog ? catalog->Species(pet->species) : nullptr;
            if (!runes || !def)
                return mods;
            uint8_t const maxLevel = catalog->Config().maxLevel;
            uint8_t const level = std::min<uint8_t>(pet->level, maxLevel);
            Engine::PetRuneBonus const bonus = Engine::ComputeBonus(sPetBattleData->Data().runes,
                sPetBattleData->Runes(), runes->EquippedOn(pet->id));
            if (bonus.Empty())
                return mods;
            Engine::Stats const base = Engine::StatsForPet(*def, level, pet->quality, maxLevel, pet->breed);
            Engine::Stats const runed = Engine::ApplyStats(base, bonus, {});
            auto const ratio = [](double after, double before) { return before > 0 ? after / before : 1.0; };
            mods.powerRatio = ratio(runed.power, base.power);
            mods.speedRatio = ratio(runed.speed, base.speed);
            mods.healthRatio = ratio(runed.health, base.health);
            mods.critChance = bonus.critChance;
            mods.critDamage = bonus.critDamage;
            mods.accuracy = bonus.accuracy;
            return mods;
        }

        void Strike(uint64_t character, uint64_t handle, uint64_t target, uint32_t amount, bool crit,
            uint32_t visualSpell, uint32_t damageSpell, uint32_t identitySpell, bool ranged, bool closeIn) override
        {
            Player* owner = Find(character);
            Creature* pet = _followers.Pet(handle);
            Unit* victim = owner ? ObjectAccessor::GetUnit(*owner, ObjectGuid(target)) : nullptr;
            SpellInfo const* spell = sSpellMgr->GetSpellInfo(damageSpell);
            if (!owner || !pet || !victim || !victim->IsAlive() || !spell || !ServerSpell(visualSpell))
                return;
            Approach(handle, pet, victim, closeIn);
            float const reach = ranged ? MaxRange : pet->GetMeleeRange(victim);
            if (!pet->IsInMap(victim) || pet->GetDistance(victim) > reach)
                return;
            SpellNonMeleeDamage damage(owner, victim, spell, spell->GetSchoolMask());
            owner->CalculateSpellDamageTaken(&damage, int32(amount), spell, BASE_ATTACK, false);
            owner->DealSpellDamage(&damage, false);
            Present::SendVisualCast(pet, victim, visualSpell, ArtCopy(visualSpell));
            Present::SendCombatLog(owner, pet, victim, { LogKind::Damage, 0, 0, visualSpell, damage.damage,
                damage.overkill, crit, false, spell->GetSchoolMask(), identitySpell });
        }

        void Heal(uint64_t character, uint64_t handle, uint32_t amount, uint32_t visualSpell,
            uint32_t identitySpell) override
        {
            Player* owner = Find(character);
            Creature* pet = _followers.Pet(handle);
            if (!owner || !pet || !owner->IsAlive())
                return;
            Unit::DealHeal(owner, owner, amount);
            Present::SendVisualCast(pet, owner, visualSpell, ArtCopy(visualSpell));
            Present::SendCombatLog(owner, pet, owner, { LogKind::Heal, 0, 0, visualSpell, amount, 0, false, false, 0,
                identitySpell });
        }

        void Follow(uint64_t character, uint64_t handle) override
        {
            if (_chasing.erase(handle))
                if (Creature* pet = _followers.Pet(handle))
                    pet->GetMotionMaster()->MoveIdle();
            _followers.Pace(character, handle);
        }

    private:
        static uint32_t ArtCopy(uint32_t visual)
        {
            std::shared_ptr<Engine::Catalog const> catalog = sPetBattleData->Catalog();
            return catalog ? catalog->ArtCopy(visual) : 0;
        }

        static bool FightsOwnerSide(Player* player, Unit* target)
        {
            if (target->IsInCombatWith(player))
                return true;
            if (Group* group = player->GetGroup())
                for (GroupReference* ref = group->GetFirstMember(); ref; ref = ref->next())
                    if (Player* member = ref->GetSource())
                        if (member != player && target->IsInCombatWith(member))
                            return true;
            return false;
        }

        static bool ServerSpell(uint32_t spell)
        {
            return spell && sSpellMgr->GetSpellInfo(spell);
        }

        static bool DamageSpellsLoaded()
        {
            static bool const loaded = []
            {
                std::string missing;
                for (uint32_t spell : Ally::DamageSpell::All)
                    if (!ServerSpell(spell))
                        missing += (missing.empty() ? "" : ", ") + std::to_string(spell);
                if (!missing.empty())
                    LOG_ERROR("module", "Battle pet allies are disabled: their damage spells {} are missing from "
                        "spell_dbc", missing);
                return missing.empty();
            }();
            return loaded;
        }

        static uint32_t MostUsedVisual()
        {
            std::map<uint32_t, uint32_t> uses;
            for (Presentation const& presentation : sPetBattleData->Data().presentations)
                if (ServerSpell(presentation.visualSpell))
                    ++uses[presentation.visualSpell];
            auto const best = std::max_element(uses.begin(), uses.end(),
                [](auto const& a, auto const& b) { return a.second < b.second; });
            return best == uses.end() ? 0 : best->first;
        }

        static Store::OwnedPet const* OwnedFollower(uint64_t character)
        {
            Store::Journal* journal = sPetJournals->For(Find(character));
            return journal ? journal->Pet(sPetBattles->Followers().Follower(character)) : nullptr;
        }

        void Approach(uint64_t handle, Creature* pet, Unit* victim, bool closeIn)
        {
            auto const chasing = _chasing.find(handle);
            bool const same = chasing != _chasing.end() &&
                chasing->second == std::make_pair(victim->GetGUID(), closeIn);
            if (same && pet->GetMotionMaster()->GetCurrentMovementGeneratorType() == FOLLOW_MOTION_TYPE)
                return;
            _chasing[handle] = { victim->GetGUID(), closeIn };
            float const side = Position::NormalizeOrientation(victim->GetAngle(pet) - victim->GetOrientation());
            pet->GetMotionMaster()->MoveFollow(victim, closeIn ? MeleeGap : RangedChase, side, MOTION_SLOT_ACTIVE,
                false, false);
        }

        ServerFollowerWorld& _followers;
        std::map<uint64_t, std::pair<ObjectGuid, bool>> _chasing;
    };

    PetBattles* PetBattles::instance()
    {
        static PetBattles battles;
        return &battles;
    }

    PetBattles::PetBattles() : _world(std::make_unique<ServerWorld>()),
        _followerWorld(std::make_unique<ServerFollowerWorld>()),
        _followers(std::make_unique<Follow::Registry>(*_followerWorld, _scheduler)), _rng(std::random_device {}()),
        _allyWorld(std::make_unique<ServerAllyWorld>(*_followerWorld)),
        _allies(std::make_unique<Ally::Registry>(*_allyWorld, *_followers, _scheduler, sPetBattleData->Ally(), _rng))
    {
        _scheduler.Every(WatchdogMs, [this]
        {
            if (_battles)
                _battles->Watchdog();
        });
    }

    PetBattles::~PetBattles() = default;

    Battles* PetBattles::Current()
    {
        std::shared_ptr<Engine::Catalog const> catalog = sPetBattleData->Catalog();
        if (!sPetBattleData->IsLoaded() || !catalog)
            return nullptr;
        if (catalog != _catalog && _battles)
        {
            _catalog = catalog;
            _battles->UseCatalog(_catalog);
        }
        else if (catalog != _catalog)
        {
            _catalog = catalog;
            _battles = std::make_unique<Battles>(_catalog, sPetBattleData->Data(),
                [](uint32_t species) -> std::optional<std::pair<double, double>>
                {
                    CreatureTemplate const* creature = sObjectMgr->GetCreatureTemplate(species);
                    if (!creature || creature->Models.empty())
                        return std::nullopt;
                    CreatureModelInfo const* info = sObjectMgr->GetCreatureModelInfo(creature->Models.front().CreatureDisplayID);
                    if (!info)
                        return std::nullopt;
                    return std::make_pair(static_cast<double>(info->bounding_radius),
                        static_cast<double>(info->combat_reach));
                }, *_world, _scheduler, _rng);
        }
        return _battles.get();
    }

    void PetBattles::Update(uint32_t diff)
    {
        _scheduler.RunUntil(_scheduler.Now() + diff);
    }

    void PetBattles::Message(Player* player, std::string const& module, std::string const& action,
        std::string const& payload)
    {
        if (Battles* battles = player ? Current() : nullptr)
            battles->Message(Character(player), module, action, payload);
    }

    bool PetBattles::Challenge(Player* player, std::string const& enemies)
    {
        Battles* battles = player ? Current() : nullptr;
        return battles && battles->Challenge(Character(player), enemies);
    }

    bool PetBattles::StartWild(Player* player, std::vector<EnemySpec> enemies)
    {
        Battles* battles = player ? Current() : nullptr;
        return battles && battles->Start(Character(player), std::move(enemies));
    }

    bool PetBattles::StartBoss(Player* player, BossDef const& boss)
    {
        Battles* battles = player ? Current() : nullptr;
        if (!battles)
            return false;
        BossSettings const& settings = sPetBattleData->Boss();
        EnemySpec enemy;
        enemy.species = boss.species;
        enemy.level = boss.level;
        enemy.quality = 4;
        enemy.breed = Engine::RollBreed(*battles->GetCatalog(), boss.species, _rng);
        enemy.boss = boss.bossEntry;
        enemy.healthMultiplier = BossHealthMultiplier(boss, settings);
        enemy.damageMultiplier = BossDamageMultiplier(boss, settings);
        return battles->Start(Character(player), std::vector<EnemySpec> { enemy });
    }

    Follow::Registry& PetBattles::Followers()
    {
        return *_followers;
    }

    Ally::Registry& PetBattles::Allies()
    {
        return *_allies;
    }

    Battles* PetBattles::Registry()
    {
        return Current();
    }

    bool PetBattles::IsFollower(ObjectGuid guid) const
    {
        return _followerWorld->Holds(guid);
    }

    void PetBattles::Login(Player* player)
    {
        if (player && player->GetSession() && !player->GetSession()->IsBot())
            _followers->Login(Character(player));
    }

    void PetBattles::Logout(Player* player)
    {
        if (!player)
            return;
        _followers->Logout(Character(player));
        if (_battles && ::World::IsStopped())
            _battles->Abandon(Character(player));
        else if (_battles)
            _battles->Logout(Character(player));
        _world->Forget(Character(player));
    }

    void PetBattles::Shutdown()
    {
        if (_battles)
            _battles->EndAll();
    }

    bool PetBattles::InBattle(Player* player) const
    {
        return player && _battles && _battles->InBattle(Character(player));
    }

    bool PetBattles::ToggleAutoplay(Player* player)
    {
        return player && _battles && _battles->ToggleAutoplay(Character(player));
    }

    FeedOutcome PetBattles::FeedHurtPets(Player* player, std::optional<uint32_t> onlyItem)
    {
        if (!player || !_battles)
            return {};
        std::map<uint32_t, uint32_t> counts;
        auto const add = [&counts, onlyItem](Item const* item)
        {
            if (item && (!onlyItem || item->GetEntry() == *onlyItem))
                counts[item->GetEntry()] += item->GetCount();
        };
        for (uint8 slot = INVENTORY_SLOT_ITEM_START; slot < INVENTORY_SLOT_ITEM_END; ++slot)
            add(player->GetItemByPos(INVENTORY_SLOT_BAG_0, slot));
        for (uint8 bag = INVENTORY_SLOT_BAG_START; bag < INVENTORY_SLOT_BAG_END; ++bag)
            if (Bag const* container = player->GetBagByPos(bag))
                for (uint32 slot = 0; slot < container->GetBagSize(); ++slot)
                    add(container->GetItemByPos(static_cast<uint8>(slot)));
        std::vector<Store::Food> foods;
        for (auto const& [item, count] : counts)
            if (std::optional<uint8_t> const level = _world->FoodLevel(item))
                foods.push_back({ item, *level, count });
        FeedOutcome outcome = _battles->FeedHurtPets(Character(player), foods);
        outcome.noFood = foods.empty();
        return outcome;
    }

    size_t PetBattles::StandIns(Player* player) const
    {
        return player ? _world->StandIns(Character(player)) : 0;
    }

    std::vector<Engine::Pet> PetBattles::Enemies(Player* player) const
    {
        return player && _battles ? _battles->EnemiesOf(Character(player)) : std::vector<Engine::Pet>();
    }
}
