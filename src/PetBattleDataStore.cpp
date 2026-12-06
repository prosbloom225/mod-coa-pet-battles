#include "PetBattleDataStore.h"
#include "Config.h"
#include "DatabaseEnv.h"
#include "Field.h"
#include "Log.h"
#include "ObjectMgr.h"
#include "CryptoHash.h"
#include "QueryResult.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "Util.h"
#include "World.h"
#include <filesystem>
#include <fstream>
#include <string>

namespace CoAPetBattles
{
    namespace
    {
        constexpr size_t MaxLoggedErrors = 20;

        template<typename Reader>
        void ReadRows(char const* query, Reader reader)
        {
            if (QueryResult result = WorldDatabase.Query(query))
            {
                do
                    reader(result->Fetch());
                while (result->NextRow());
            }
        }

        DataSet ReadDataSet()
        {
            DataSet data;
            ReadRows("SELECT `entry`, `name`, `kit`, `wild`, `companion`, `critter`, `synthetic`, `standin`, `icon`, "
                "`scale` FROM `coa_pet_species`", [&data](Field* f)
            {
                Species row { f[0].Get<uint32>(), f[1].Get<std::string>(), f[2].Get<uint32>(), f[3].Get<uint8>() != 0,
                    f[4].Get<uint8>() != 0, f[5].Get<uint8>() != 0, f[6].Get<uint8>() != 0, f[7].Get<uint8>() != 0,
                    f[8].Get<std::string>(), f[9].Get<float>() };
                data.species[row.entry] = row;
            });
            ReadRows("SELECT `species`, `entry` FROM `coa_pet_standin`", [&data](Field* f)
            {
                data.standIns[f[0].Get<uint32>()] = f[1].Get<uint32>();
            });
            ReadRows("SELECT `id`, `name`, `family`, `power`, `speed`, `stamina` FROM `coa_pet_kit`", [&data](Field* f)
            {
                Kit row { f[0].Get<uint32>(), f[1].Get<std::string>(), f[2].Get<uint8>(), f[3].Get<int16>(),
                    f[4].Get<int16>(), f[5].Get<int16>() };
                data.kits[row.id] = row;
            });
            ReadRows("SELECT `kit`, `slot`, `unlock_level`, `ability` FROM `coa_pet_kit_ability`", [&data](Field* f)
            {
                data.kitAbilities.push_back({ f[0].Get<uint32>(), f[1].Get<uint8>(), f[2].Get<uint8>(),
                    f[3].Get<uint32>() });
            });
            ReadRows("SELECT `id`, `name`, `family`, `cooldown`, `description`, `base` FROM `coa_pet_ability`",
                [&data](Field* f)
            {
                Ability row { f[0].Get<uint32>(), f[1].Get<std::string>(), f[2].Get<int8>(), f[3].Get<uint8>(),
                    f[4].Get<std::string>(), f[5].Get<uint32>() };
                data.abilities[row.id] = row;
            });
            ReadRows("SELECT `ability`, `turn_index`, `turn`, `event` FROM `coa_pet_ability_turn`", [&data](Field* f)
            {
                data.turns.push_back({ f[0].Get<uint32>(), f[1].Get<uint8>(), f[2].Get<uint8>(), f[3].Get<uint8>() });
            });
            ReadRows("SELECT `ability`, `turn_index`, `effect_index`, `property`, `aura`, `param0`, `param1`, `param2`, "
                "`param3`, `param4`, `param5` FROM `coa_pet_ability_effect`", [&data](Field* f)
            {
                AbilityEffect row { f[0].Get<uint32>(), f[1].Get<uint8>(), f[2].Get<uint8>(), f[3].Get<uint16>(),
                    f[4].Get<uint32>(), {} };
                for (size_t i = 0; i < row.params.size(); ++i)
                    row.params[i] = f[5 + i].Get<int32>();
                data.effects.push_back(row);
            });
            ReadRows("SELECT `property`, `param_index`, `label` FROM `coa_pet_effect_property`", [&data](Field* f)
            {
                data.labels.push_back({ f[0].Get<uint16>(), f[1].Get<uint8>(), f[2].Get<std::string>() });
            });
            ReadRows("SELECT `id`, `name` FROM `coa_pet_state`", [&data](Field* f)
            {
                State row { f[0].Get<uint16>(), f[1].Get<std::string>() };
                data.states[row.id] = row;
            });
            ReadRows("SELECT `aura`, `state`, `value` FROM `coa_pet_aura_state`", [&data](Field* f)
            {
                data.auraStates.push_back({ f[0].Get<uint32>(), f[1].Get<std::string>(), f[2].Get<int32>() });
            });
            ReadRows("SELECT `level`, `wins`, `xp_per_win` FROM `coa_pet_xp`", [&data](Field* f)
            {
                XpLevel row { f[0].Get<uint8>(), f[1].Get<uint16>(), f[2].Get<uint16>() };
                data.xp[row.level] = row;
            });
            ReadRows("SELECT `zone`, `name`, `pet_level_min`, `pet_level_max`, `mob_level_min`, `mob_level_max` "
                "FROM `coa_pet_zone`", [&data](Field* f)
            {
                Zone row { f[0].Get<uint32>(), f[1].Get<std::string>(), f[2].Get<uint8>(), f[3].Get<uint8>(),
                    f[4].Get<uint8>(), f[5].Get<uint8>() };
                data.zones[row.zone] = row;
            });
            ReadRows("SELECT `zone`, `species` FROM `coa_pet_zone_species`", [&data](Field* f)
            {
                data.zoneSpecies.push_back({ f[0].Get<uint32>(), f[1].Get<uint32>() });
            });
            ReadRows("SELECT `species`, `slot`, `option`, `unlock_level`, `ability`, `name`, `retail_name`, `icon`, "
                "`tooltip`, `visual_spell`, `ranged`, `visual_mode`, `pre_spell`, `hop`, `spell_deals_damage`, "
                "`goes_first` FROM `coa_pet_presentation`", [&data](Field* f)
            {
                data.presentations.push_back({ f[0].Get<uint32>(), f[1].Get<uint8>(), f[2].Get<uint8>(),
                    f[3].Get<uint8>(), f[4].Get<uint32>(), f[5].Get<std::string>(), f[6].Get<std::string>(),
                    f[7].Get<std::string>(), f[8].Get<std::string>(), f[9].Get<uint32>(), f[10].Get<uint8>() != 0,
                    f[11].Get<std::string>(), f[12].Get<uint32>(), f[13].Get<uint8>() != 0, f[14].Get<uint8>() != 0,
                    f[15].Get<uint8>() != 0 });
            });
            ReadRows("SELECT `species`, `width`, `height`, `silhouette` FROM `coa_pet_model_size`", [&data](Field* f)
            {
                ModelSize row { f[0].Get<uint32>(), f[1].Get<float>(), f[2].Get<float>(), f[3].Get<float>() };
                data.modelSizes[row.species] = row;
            });
            ReadRows("SELECT `display`, `silhouette` FROM `coa_pet_display_size`", [&data](Field* f)
            {
                DisplaySize row { f[0].Get<uint32>(), f[1].Get<float>() };
                data.displaySizes[row.display] = row;
            });
            ReadRows("SELECT `spell`, `species` FROM `coa_pet_companion`", [&data](Field* f)
            {
                Companion row { f[0].Get<uint32>(), f[1].Get<uint32>() };
                data.companions[row.spell] = row;
            });
            ReadRows("SELECT `species`, `breed`, `stamina`, `power`, `speed` FROM `coa_pet_breed`", [&data](Field* f)
            {
                data.breeds[f[0].Get<uint32>()][f[1].Get<uint8>()] = {
                    f[2].Get<int16>(), f[3].Get<int16>(), f[4].Get<int16>() };
            });
            ReadRows("SELECT `breed`, `stamina`, `power`, `speed` FROM `coa_pet_breed_default`", [&data](Field* f)
            {
                data.defaultBreeds[f[0].Get<uint8>()] = { f[1].Get<int16>(), f[2].Get<int16>(), f[3].Get<int16>() };
            });
            ReadRows("SELECT `boss_entry`, `species`, `map`, `encounter`, `level`, `health_multiplier`, "
                "`damage_multiplier` FROM `coa_pet_boss`", [&data](Field* f)
            {
                BossDef row;
                row.bossEntry = f[0].Get<uint32>();
                row.species = f[1].Get<uint32>();
                row.map = f[2].Get<uint32>();
                if (!f[3].IsNull())
                    row.encounter = f[3].Get<uint8>();
                row.level = f[4].Get<uint8>();
                if (!f[5].IsNull())
                    row.healthMultiplier = f[5].Get<float>();
                if (!f[6].IsNull())
                    row.damageMultiplier = f[6].Get<float>();
                data.bosses[row.bossEntry] = row;
            });
            if (WorldDatabase.Query("SHOW TABLES LIKE 'coa_pet_spell'"))
                ReadRows("SELECT `id`, `role`, `key` FROM `coa_pet_spell`", [&data](Field* f)
                {
                    data.petSpells.push_back({ f[0].Get<uint32>(), f[1].Get<std::string>(), f[2].Get<std::string>() });
                });
            if (!WorldDatabase.Query("SHOW TABLES LIKE 'coa_pet_rune_drop'"))
            {
                LOG_WARN("server.loading", "Pet battle rune tables missing; runes stay disabled");
                return data;
            }
            ReadRows("SELECT `stat`, `grade`, `base`, `increment`, `max` FROM `coa_pet_rune_main`", [&data](Field* f)
            {
                data.runes.main[{ Engine::RuneStat(f[0].Get<uint8>()), f[1].Get<uint8>() }] = {
                    f[2].Get<float>(), f[3].Get<float>(), int32_t(f[4].Get<uint32>()) };
            });
            ReadRows("SELECT `stat`, `grade`, `roll_min`, `roll_max` FROM `coa_pet_rune_sub`", [&data](Field* f)
            {
                data.runes.sub[{ Engine::RuneStat(f[0].Get<uint8>()), f[1].Get<uint8>() }] = {
                    int32_t(f[2].Get<uint32>()), int32_t(f[3].Get<uint32>()) };
            });
            ReadRows("SELECT `slot`, `stat` FROM `coa_pet_rune_slot` ORDER BY `slot`, `stat`", [&data](Field* f)
            {
                data.runes.slotMains[f[0].Get<uint8>()].push_back(Engine::RuneStat(f[1].Get<uint8>()));
            });
            ReadRows("SELECT `id`, `name`, `pieces`, `effect`, `value`, `chance`, `rounds`, `pool` "
                "FROM `coa_pet_rune_set`", [&data](Field* f)
            {
                Engine::RuneSetDef set;
                set.id = f[0].Get<uint8>();
                set.name = f[1].Get<std::string>();
                set.pieces = f[2].Get<uint8>();
                set.effect = f[3].Get<std::string>();
                set.value = f[4].Get<float>();
                set.chance = f[5].Get<float>();
                set.rounds = f[6].Get<uint8>();
                set.pool = f[7].Get<std::string>();
                data.runes.sets[set.id] = set;
            });
            ReadRows("SELECT `min_level`, `max_level`, `boss`, `min_grade`, `max_grade`, `w_normal`, `w_magic`, "
                "`w_rare`, `w_hero`, `w_legend` FROM `coa_pet_rune_drop` ORDER BY `boss`, `min_level`",
                [&data](Field* f)
            {
                data.runes.bands.push_back({ f[0].Get<uint8>(), f[1].Get<uint8>(), f[2].Get<uint8>() != 0,
                    f[3].Get<uint8>(), f[4].Get<uint8>(), { f[5].Get<uint32>(), f[6].Get<uint32>(), f[7].Get<uint32>(),
                    f[8].Get<uint32>(), f[9].Get<uint32>() } });
            });
            return data;
        }

        std::string SpellDbcMarker()
        {
            std::filesystem::path const path = std::filesystem::path(sWorld->GetDataPath()) / "dbc" / "Spell.dbc";
            std::ifstream file(path, std::ios::binary | std::ios::ate);
            if (!file)
                return {};
            std::vector<uint8> bytes(static_cast<size_t>(file.tellg()));
            file.seekg(0);
            if (!file.read(reinterpret_cast<char*>(bytes.data()), std::streamsize(bytes.size())))
                return {};
            return PetSpellMarker(ByteArrayToHexStr(Acore::Crypto::SHA256::GetDigestOf(bytes.data(), bytes.size())));
        }

        std::string PetSpellsUnusable(std::vector<PetSpell> const& spells)
        {
            std::vector<uint32_t> unknown;
            std::optional<std::string> markerName;
            for (PetSpell const& spell : spells)
            {
                SpellInfo const* info = sSpellMgr->GetSpellInfo(spell.id);
                if (!info)
                    unknown.push_back(spell.id);
                else if (spell.role == "marker")
                    markerName = info->SpellName[0] ? info->SpellName[0] : "";
            }
            if (!unknown.empty())
                return std::to_string(unknown.size()) + " registry spells are not in spell_dbc (first " +
                    std::to_string(unknown.front()) + ")";
            std::string const expected = SpellDbcMarker();
            if (markerName && *markerName != expected)
                return "the marker spell is '" + *markerName + "' but the server's Spell.dbc gives '" + expected +
                    "'; regenerate the pet spells";
            return {};
        }

        void CheckPetSpells(DataSet& data)
        {
            if (data.petSpells.empty())
                return;
            std::string const problem = PetSpellsUnusable(data.petSpells);
            if (problem.empty())
            {
                data.petSpellMarker = SpellDbcMarker();
                return;
            }
            LOG_ERROR("server.loading", "Pet ability spells disabled: {}", problem);
            data.petSpells.clear();
        }

        void LogPetSpells(Engine::Catalog const& catalog, DataSet const& data)
        {
            if (catalog.PetSpellsReady())
                LOG_INFO("server.loading", "Loaded {} pet ability spells", data.petSpells.size());
            else
                LOG_WARN("server.loading", "Pet ability spells off: {}", catalog.PetSpellProblem());
        }

        void LogReport(Report const& report)
        {
            for (std::string const& warning : report.warnings)
                LOG_WARN("server.loading", "Pet battle data: {}", warning);
            for (size_t i = 0; i < report.errors.size() && i < MaxLoggedErrors; ++i)
                LOG_ERROR("server.loading", "Pet battle data: {}", report.errors[i]);
            if (!report.errors.empty())
                LOG_ERROR("server.loading", "Pet battle data has {} errors and {} warnings; pet battles stay disabled",
                    report.errors.size(), report.warnings.size());
        }
    }

    namespace
    {
        double ReadDecimal(std::string const& key, double fallback)
        {
            std::string const text = sConfigMgr->GetOption<std::string>(key, DecimalText(fallback));
            if (std::optional<double> value = ParseDecimal(text))
                return *value;
            LOG_ERROR("server.loading", "{} '{}' is not a decimal number; using {}", key, text, fallback);
            return fallback;
        }

        uint32_t Whole(std::string const& name, uint32_t fallback)
        {
            return sConfigMgr->GetOption<uint32>("CoAPetBattles.Wild." + name, fallback);
        }

        float Distance(std::string const& name, float fallback)
        {
            return float(ReadDecimal("CoAPetBattles.Wild." + name, fallback));
        }

        WildSettings ReadWild()
        {
            WildSettings wild;
            wild.enabled = sConfigMgr->GetOption<bool>("CoAPetBattles.Wild.Enable", wild.enabled);
            wild.tickMs = Whole("TickMs", wild.tickMs);
            wild.blipMs = Whole("BlipMs", wild.blipMs);
            wild.search = Distance("Search", wild.search);
            wild.spacing = Distance("Spacing", wild.spacing);
            wild.maxArea = Whole("MaxArea", wild.maxArea);
            wild.cooldownSeconds = Whole("CooldownSeconds", wild.cooldownSeconds);
            wild.lifetimeSeconds = Whole("LifetimeSeconds", wild.lifetimeSeconds);
            wild.leave = Distance("Leave", wild.leave);
            wild.awayGraceSeconds = Whole("AwayGraceSeconds", wild.awayGraceSeconds);
            wild.moveRescan = Distance("MoveRescan", wild.moveRescan);
            wild.rescanIdleSeconds = Whole("RescanIdleSeconds", wild.rescanIdleSeconds);
            wild.talkRange = Distance("TalkRange", wild.talkRange);
            wild.challengeRange = Distance("ChallengeRange", wild.challengeRange);
            wild.spotMin = Distance("SpotMin", wild.spotMin);
            wild.spotMax = Distance("SpotMax", wild.spotMax);
            wild.maxHeightDifference = Distance("MaxHeightDifference", wild.maxHeightDifference);
            wild.tries = Whole("Tries", wild.tries);
            wild.fallbackDistance = Distance("FallbackDistance", wild.fallbackDistance);
            wild.wander = Distance("Wander", wild.wander);
            wild.companionLevel = Whole("CompanionLevel", wild.companionLevel);
            wild.companionChance = std::min<uint32_t>(100, Whole("CompanionChance", wild.companionChance));
            wild.secondCompanionLevel = Whole("SecondCompanionLevel", wild.secondCompanionLevel);
            wild.secondCompanionChance = std::min<uint32_t>(100,
                Whole("SecondCompanionChance", wild.secondCompanionChance));
            return wild;
        }

        double ReadMultiplier(std::string const& key)
        {
            std::string const text = sConfigMgr->GetOption<std::string>(key, "1");
            if (std::optional<double> value = ParseMultiplier(text))
                return *value;
            LOG_ERROR("server.loading", "{} '{}' is not a positive number; using 1", key, text);
            return 1.0;
        }

        BossSettings ReadBoss()
        {
            BossSettings boss;
            boss.enabled = sConfigMgr->GetOption<bool>("CoAPetBattles.Boss.Enable", boss.enabled);
            boss.healthMultiplier = ReadMultiplier("CoAPetBattles.Boss.HealthMultiplier");
            boss.damageMultiplier = ReadMultiplier("CoAPetBattles.Boss.DamageMultiplier");
            return boss;
        }

        double AllyDecimal(std::string const& name, double fallback)
        {
            return ReadDecimal("CoAPetBattles.Ally." + name, fallback);
        }

        AllySettings ReadAlly()
        {
            AllySettings ally;
            ally.enabled = sConfigMgr->GetOption<bool>("CoAPetBattles.Ally.Enable", ally.enabled);
            ally.minOwnerLevel = sConfigMgr->GetOption<uint8>("CoAPetBattles.Ally.MinOwnerLevel", ally.minOwnerLevel);
            ally.roundSeconds = AllyDecimal("RoundSeconds", ally.roundSeconds);
            ally.healBelowPercent = AllyDecimal("HealBelowPercent", ally.healBelowPercent);
            ally.dpsAtAnchor = AllyDecimal("Dps", ally.dpsAtAnchor);
            ally.healPointAtAnchor = AllyDecimal("HealPoint", ally.healPointAtAnchor);
            ally.anchorItemLevel = AllyDecimal("AnchorItemLevel", ally.anchorItemLevel);
            ally.growth = AllyDecimal("Growth", ally.growth);
            ally.growthStep = AllyDecimal("GrowthStep", ally.growthStep);
            if (ally.roundSeconds <= 0 || ally.growth <= 0 || ally.growthStep <= 0)
            {
                LOG_ERROR("server.loading", "CoAPetBattles.Ally.RoundSeconds, Growth and GrowthStep must be positive; "
                    "using defaults");
                AllySettings const defaults;
                ally.roundSeconds = defaults.roundSeconds;
                ally.growth = defaults.growth;
                ally.growthStep = defaults.growthStep;
            }
            return ally;
        }

        double RuneDecimal(std::string const& name, double fallback)
        {
            return ReadDecimal("CoAPetBattles.Runes." + name, fallback);
        }

        uint32_t RuneWhole(std::string const& name, uint32_t fallback)
        {
            return sConfigMgr->GetOption<uint32>("CoAPetBattles.Runes." + name, fallback);
        }

        std::array<uint32_t, 6> RuneGradeList(std::string const& name, std::array<uint32_t, 6> const& fallback)
        {
            std::string const text = sConfigMgr->GetOption<std::string>("CoAPetBattles.Runes." + name, "");
            if (text.empty())
                return fallback;
            if (std::optional<std::array<uint32_t, 6>> parsed = ParseGradeList(text))
                return *parsed;
            LOG_ERROR("server.loading", "CoAPetBattles.Runes.{} '{}' is not six whole numbers; using defaults", name,
                text);
            return fallback;
        }

        Engine::RuneSettings ReadRunes()
        {
            Engine::RuneSettings runes;
            runes.costBase = RuneGradeList("CostBase", runes.costBase);
            runes.sellToken = RuneGradeList("SellToken", runes.sellToken);
            runes.sellPercent = std::min<uint32_t>(100, RuneWhole("SellPercent", runes.sellPercent));
            runes.rodItem = RuneWhole("RodItem", runes.rodItem);
            runes.rodPerWin = RuneWhole("RodPerWin", runes.rodPerWin);
            runes.rodMinEnemyLevel = uint8_t(std::min<uint32_t>(255, RuneWhole("RodMinEnemyLevel",
                runes.rodMinEnemyLevel)));
            runes.storageCap = RuneWhole("StorageCap", runes.storageCap);
            runes.innateChance = std::min<uint32_t>(100, RuneWhole("InnateChance", runes.innateChance));
            runes.intangibleChance = std::min<uint32_t>(100, RuneWhole("IntangibleChance", runes.intangibleChance));
            runes.wildRunes = sConfigMgr->GetOption<bool>("CoAPetBattles.Runes.WildRunes", runes.wildRunes);
            runes.wildRuneLevelMin = uint8_t(std::min<uint32_t>(15,
                RuneWhole("WildRuneLevelMin", runes.wildRuneLevelMin)));
            runes.wildRuneLevelMax = uint8_t(std::min<uint32_t>(15,
                RuneWhole("WildRuneLevelMax", runes.wildRuneLevelMax)));
            runes.wildRuneLevelAt20 = uint8_t(std::min<uint32_t>(15,
                RuneWhole("WildRuneLevelAt20", runes.wildRuneLevelAt20)));
            runes.wildRuneLevelAt25 = uint8_t(std::min<uint32_t>(15,
                RuneWhole("WildRuneLevelAt25", runes.wildRuneLevelAt25)));
            runes.bossRunes = sConfigMgr->GetOption<bool>("CoAPetBattles.Runes.BossRunes", runes.bossRunes);
            return runes;
        }
    }

    PetBattleDataStore* PetBattleDataStore::instance()
    {
        static PetBattleDataStore store;
        return &store;
    }

    void PetBattleDataStore::LoadSettings()
    {
        _enabled = sConfigMgr->GetOption<bool>("CoAPetBattles.Enable", true);
        Settings settings;
        settings.maxLevel = sConfigMgr->GetOption<uint8>("CoAPetBattles.MaxLevel", settings.maxLevel);
        std::string const weights = sConfigMgr->GetOption<std::string>("CoAPetBattles.QualityWeights", "55 28 13 4");
        if (std::optional<std::array<uint32_t, 4>> parsed = ParseQualityWeights(weights))
            settings.qualityWeights = *parsed;
        else
            LOG_ERROR("server.loading", "CoAPetBattles.QualityWeights '{}' is not four whole numbers; using defaults",
                weights);
        settings.captureHealth = ReadDecimal("CoAPetBattles.CaptureHealth", settings.captureHealth);
        settings.regenPercent = sConfigMgr->GetOption<uint32>("CoAPetBattles.RegenPercent", settings.regenPercent);
        settings.regenSeconds = sConfigMgr->GetOption<uint32>("CoAPetBattles.RegenSeconds", settings.regenSeconds);
        settings.fedPercent = sConfigMgr->GetOption<uint32>("CoAPetBattles.FedPercent", settings.fedPercent);
        settings.fedStepSeconds = sConfigMgr->GetOption<uint32>("CoAPetBattles.FedStepSeconds",
            settings.fedStepSeconds);
        settings.fedSeconds = sConfigMgr->GetOption<uint32>("CoAPetBattles.FedSeconds", settings.fedSeconds);
        settings.xpStep = ReadDecimal("CoAPetBattles.XpStep", settings.xpStep);
        settings.xpBonusStep = ReadDecimal("CoAPetBattles.XpBonusStep", settings.xpBonusStep);
        settings.evenWildXpRate = ReadDecimal("CoAPetBattles.Wild.EvenLevelXpRate", settings.evenWildXpRate);
        settings.evenWildLevelGap = sConfigMgr->GetOption<uint8>("CoAPetBattles.Wild.EvenLevelGap",
            settings.evenWildLevelGap);
        _settings = settings;
        _wild = ReadWild();
        _boss = ReadBoss();
        _ally = ReadAlly();
        _runes = ReadRunes();
        _combatLog = sConfigMgr->GetOption<bool>("CoAPetBattles.CombatLog.Enable", true);
        if (_loaded)
            _catalog = std::make_shared<Engine::Catalog const>(_data, _settings);
    }

    void PetBattleDataStore::Load()
    {
        _loaded = false;
        _catalog.reset();
        _data = DataSet();
        if (!_enabled)
            return;
        if (!WorldDatabase.Query("SHOW TABLES LIKE 'coa_pet_species'"))
        {
            LOG_ERROR("server.loading", "Pet battle tables missing; pet battles stay disabled");
            return;
        }

        DataSet data = ReadDataSet();
        Report const report = Validate(data,
            [](uint32_t entry) { return sObjectMgr->GetCreatureTemplate(entry) != nullptr; });
        LogReport(report);
        if (!report.errors.empty())
            return;

        LOG_INFO("server.loading", "Loaded pet battles: {} species, {} kits, {} kit abilities, {} abilities, {} turns, "
            "{} effects, {} effect labels, {} states, {} aura states, {} xp levels, {} zones, {} zone species, "
            "{} presentations, {} model sizes, {} display sizes, {} companions, {} breed-enabled species, {} bosses",
            data.species.size(), data.kits.size(), data.kitAbilities.size(), data.abilities.size(), data.turns.size(), data.effects.size(),
            data.labels.size(), data.states.size(), data.auraStates.size(), data.xp.size(), data.zones.size(),
            data.zoneSpecies.size(), data.presentations.size(), data.modelSizes.size(), data.displaySizes.size(),
            data.companions.size(), data.breeds.size(), data.bosses.size());
        CheckPetSpells(data);
        _data = std::move(data);
        _catalog = std::make_shared<Engine::Catalog const>(_data, _settings);
        LogPetSpells(*_catalog, _data);
        _loaded = true;
    }

    Species const* PetBattleDataStore::FindSpecies(uint32_t entry) const
    {
        auto const found = _data.species.find(entry);
        return found == _data.species.end() ? nullptr : &found->second;
    }

    Ability const* PetBattleDataStore::FindAbility(uint32_t id) const
    {
        auto const found = _data.abilities.find(id);
        return found == _data.abilities.end() ? nullptr : &found->second;
    }

    Zone const* PetBattleDataStore::FindZone(uint32_t zone) const
    {
        auto const found = _data.zones.find(zone);
        return found == _data.zones.end() ? nullptr : &found->second;
    }

    std::vector<Presentation const*> PetBattleDataStore::PresentationsOf(uint32_t species) const
    {
        std::vector<Presentation const*> rows;
        for (Presentation const& row : _data.presentations)
            if (row.species == species)
                rows.push_back(&row);
        return rows;
    }

    uint32_t PetBattleDataStore::StandInEntry(uint32_t species) const
    {
        return CoAPetBattles::StandInEntry(_data, species);
    }

    BossDef const* PetBattleDataStore::FindBoss(uint32_t bossEntry) const
    {
        auto const found = _data.bosses.find(bossEntry);
        return found == _data.bosses.end() ? nullptr : &found->second;
    }
}
