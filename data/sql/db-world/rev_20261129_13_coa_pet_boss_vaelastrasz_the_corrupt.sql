-- Boss pet: Vaelastrasz the Corrupt (13020), drafted by boss_pet_draft.py
DELETE FROM `coa_pet_kit` WHERE `id` = 5100110;
INSERT INTO `coa_pet_kit` (`id`, `name`, `family`, `power`, `speed`, `stamina`) VALUES
(5100110, 'Vaelastrasz the Corrupt', 1, 389, 308, 265);
DELETE FROM `coa_pet_ability` WHERE `id` IN (5100111, 5100112, 5100113, 5100114, 5100115, 5100116);
INSERT INTO `coa_pet_ability` (`id`, `name`, `family`, `cooldown`, `description`, `base`) VALUES
(5100111, 'Draconic Cleave', 7, 0, '[StandardAccuracy(1,1)] |cffffffffHit Chance|r  Deals [StandardDamage(1,1)] [School()] damage to the enemy\'s active pet and [StandardDamage(1,2)] [School()] damage to the enemy\'s backline pets.', 0),
(5100112, 'Scorching Breath', 1, 0, '[StandardAccuracy(1,1)] |cffffffffHit Chance|r  Deals [StandardDamage(1,1)] [petTypeName(abilityPetType())] damage instantly. The enemy continues to  |cFFFF2020Burn|r for [StandardDamage(1,1,500)] additional [petTypeName(abilityPetType())] damage per round for [duration(1,2)] |4round:rounds.', 0),
(5100113, 'Rage Eruption', 6, 3, '[StandardAccuracy(1,1)] |cffffffffHit Chance|r  Calls forth a wave of fel power, dealing [StandardDamage(1,1)] [School()] damage to all enemy pets.', 2539),
(5100114, 'Fierce Blow', 7, 0, '[StandardAccuracy(1,1)] |cffffffffHit Chance|r  Smash the enemy, dealing [StandardDamage(1, 1)] [School()] damage.', 0),
(5100115, 'Tail Sweep', 1, 0, '[StandardAccuracy(1,1)] |cffffffffHit Chance|r  Deals [StandardDamage(1,2)] [School()] damage, or [StandardDamage(1,1)] [School()] damage if the user strikes last.', 0),
(5100116, 'Concentrating', 0, 3, 'The user shrugs off attacks, reducing all damage taken by 50% for 2 rounds.', 0);
DELETE FROM `coa_pet_ability_turn` WHERE `ability` IN (5100111, 5100112, 5100113, 5100114, 5100115, 5100116);
INSERT INTO `coa_pet_ability_turn` (`ability`, `turn_index`, `turn`, `event`) VALUES
(5100111, 1, 0, 255),
(5100112, 1, 0, 255),
(5100113, 1, 0, 255),
(5100114, 1, 0, 255),
(5100115, 1, 0, 255),
(5100116, 1, 0, 255);
DELETE FROM `coa_pet_ability_effect` WHERE `ability` IN (5100111, 5100112, 5100113, 5100114, 5100115, 5100116);
INSERT INTO `coa_pet_ability_effect` (`ability`, `turn_index`, `effect_index`, `property`, `aura`, `param0`, `param1`, `param2`, `param3`, `param4`, `param5`) VALUES
(5100111, 1, 1, 24, 0, 12, 100, 0, 0, 0, 0),
(5100111, 1, 2, 24, 0, 5, 100, 0, 0, 0, 0),
(5100111, 1, 3, 24, 0, 5, 100, 0, 0, 0, 0),
(5100112, 1, 1, 24, 0, 16, 100, 0, 0, 0, 0),
(5100112, 1, 2, 54, 500, 1, 100, 4, 0, 0, 0),
(5100113, 1, 1, 24, 0, 8, 100, 0, 0, 0, 0),
(5100113, 1, 2, 24, 0, 8, 100, 0, 0, 0, 0),
(5100113, 1, 3, 24, 0, 8, 100, 0, 0, 0, 0),
(5100114, 1, 1, 222, 0, 22, 100, 60, 0, 0, 0),
(5100115, 1, 1, 385, 0, 25, 100, 0, 0, 0, 0),
(5100115, 1, 2, 384, 0, 18, 100, 0, 0, 0, 0),
(5100116, 1, 1, 85, 0, 161, 0, 0, 0, 0, 0),
(5100116, 1, 2, 26, 224, 0, 100, 2, 0, 0, 0);
DELETE FROM `coa_pet_kit_ability` WHERE `kit` = 5100110;
INSERT INTO `coa_pet_kit_ability` (`kit`, `slot`, `unlock_level`, `ability`) VALUES
(5100110, 0, 1, 5100111),
(5100110, 1, 2, 5100112),
(5100110, 2, 4, 5100113),
(5100110, 0, 10, 5100114),
(5100110, 1, 15, 5100115),
(5100110, 2, 20, 5100116);
DELETE FROM `coa_pet_species` WHERE `entry` = 13020;
INSERT INTO `coa_pet_species` (`entry`, `name`, `kit`, `wild`, `companion`, `critter`, `synthetic`, `standin`, `icon`, `scale`) VALUES
(13020, 'Vaelastrasz the Corrupt', 5100110, 0, 0, 0, 0, 1, 'nhi_fieryswipes_Border', 0.0);
DELETE FROM `coa_pet_presentation` WHERE `species` = 13020;
INSERT INTO `coa_pet_presentation` (`species`, `slot`, `option`, `unlock_level`, `ability`, `name`, `retail_name`, `icon`, `tooltip`, `visual_spell`, `ranged`, `visual_mode`, `pre_spell`, `hop`, `spell_deals_damage`, `goes_first`) VALUES
(13020, 0, 1, 1, 5100111, 'Draconic Cleave', 'Swipe', 'nhi_fieryswipes_Border', '[StandardAccuracy(1,1)] |cffffffffHit Chance|r  Deals [StandardDamage(1,1)] [School()] damage to the enemy\'s active pet and [StandardDamage(1,2)] [School()] damage to the enemy\'s backline pets.', 2110602, 0, 'melee', 0, 0, 0, 0),
(13020, 1, 1, 2, 5100112, 'Scorching Breath', 'Flame Breath', 'custom_T_Nhance_RPG_Icons_FireBreath_Border', '[StandardAccuracy(1,1)] |cffffffffHit Chance|r  Deals [StandardDamage(1,1)] [petTypeName(abilityPetType())] damage instantly. The enemy continues to  |cFFFF2020Burn|r for [StandardDamage(1,1,500)] additional [petTypeName(abilityPetType())] damage per round for [duration(1,2)] |4round:rounds.', 2110608, 1, 'ranged', 0, 0, 0, 0),
(13020, 2, 1, 4, 5100113, 'Rage Eruption', 'Fel Nova', 'spell_shaman_firenova', '[StandardAccuracy(1,1)] |cffffffffHit Chance|r  Hits the target, dealing [StandardDamage(1,1)] [School()] damage to all enemy pets.', 2110617, 1, 'ranged', 0, 0, 0, 0),
(13020, 0, 2, 10, 5100114, 'Fierce Blow', 'Smash', 'Ability_Rogue_Ambush', '[StandardAccuracy(1,1)] |cffffffffHit Chance|r  Hits the target, dealing [StandardDamage(1, 1)] [School()] damage.', 975011, 0, 'melee', 0, 0, 0, 0),
(13020, 1, 2, 15, 5100115, 'Tail Sweep', 'Tail Sweep', 'INV_Misc_MonsterScales_05', '[StandardAccuracy(1,1)] |cffffffffHit Chance|r  Deals [StandardDamage(1,2)] [School()] damage, or [StandardDamage(1,1)] [School()] damage if the user strikes last.', 2110604, 0, 'melee', 0, 0, 0, 0),
(13020, 2, 2, 20, 5100116, 'Concentrating', 'Staggered Steps', 'Ability_Hibernation', 'The user shrugs off attacks, reducing all damage taken by 50% for 2 rounds.', 2110642, 1, 'ranged', 0, 0, 0, 0);
DELETE FROM `coa_pet_boss` WHERE `boss_entry` = 13020;
INSERT INTO `coa_pet_boss` (`boss_entry`, `species`, `map`, `encounter`, `level`, `health_multiplier`, `damage_multiplier`, `comment`) VALUES
(13020, 13020, 469, 1, 25, NULL, NULL, 'Vaelastrasz the Corrupt');
INSERT INTO `creature_template` (`entry`, `difficulty_entry_1`, `difficulty_entry_2`, `difficulty_entry_3`, `KillCredit1`, `KillCredit2`, `name`, `subname`, `IconName`, `gossip_menu_id`, `minlevel`, `maxlevel`, `exp`, `faction`, `npcflag`, `speed_walk`, `speed_run`, `speed_swim`, `speed_flight`, `detection_range`, `rank`, `dmgschool`, `DamageModifier`, `BaseAttackTime`, `RangeAttackTime`, `BaseVariance`, `RangeVariance`, `unit_class`, `unit_flags`, `unit_flags2`, `dynamicflags`, `family`, `type`, `type_flags`, `lootid`, `pickpocketloot`, `skinloot`, `PetSpellDataId`, `VehicleId`, `mingold`, `maxgold`, `AIName`, `MovementType`, `HoverHeight`, `HealthModifier`, `ManaModifier`, `ArmorModifier`, `ExperienceModifier`, `RacialLeader`, `movementId`, `RegenHealth`, `CreatureImmunitiesId`, `flags_extra`, `ScriptName`, `VerifiedBuild`)
SELECT * FROM (SELECT 9813020 AS `entry`, 0 AS `difficulty_entry_1`, 0 AS `difficulty_entry_2`, 0 AS `difficulty_entry_3`, 0 AS `KillCredit1`, 0 AS `KillCredit2`, `src`.`name` AS `name`, `src`.`subname` AS `subname`, `src`.`IconName` AS `IconName`, 0 AS `gossip_menu_id`, 60 AS `minlevel`, 60 AS `maxlevel`, `src`.`exp` AS `exp`, 35 AS `faction`, 0 AS `npcflag`, `src`.`speed_walk` AS `speed_walk`, `src`.`speed_run` AS `speed_run`, `src`.`speed_swim` AS `speed_swim`, `src`.`speed_flight` AS `speed_flight`, `src`.`detection_range` AS `detection_range`, 0 AS `rank`, `src`.`dmgschool` AS `dmgschool`, `src`.`DamageModifier` AS `DamageModifier`, `src`.`BaseAttackTime` AS `BaseAttackTime`, `src`.`RangeAttackTime` AS `RangeAttackTime`, `src`.`BaseVariance` AS `BaseVariance`, `src`.`RangeVariance` AS `RangeVariance`, `src`.`unit_class` AS `unit_class`, 0 AS `unit_flags`, 0 AS `unit_flags2`, 0 AS `dynamicflags`, `src`.`family` AS `family`, IF(`src`.`type` = 12, 1, `src`.`type`) AS `type`, 0 AS `type_flags`, 0 AS `lootid`, 0 AS `pickpocketloot`, 0 AS `skinloot`, 0 AS `PetSpellDataId`, 0 AS `VehicleId`, 0 AS `mingold`, 0 AS `maxgold`, '' AS `AIName`, 0 AS `MovementType`, `src`.`HoverHeight` AS `HoverHeight`, `src`.`HealthModifier` AS `HealthModifier`, `src`.`ManaModifier` AS `ManaModifier`, `src`.`ArmorModifier` AS `ArmorModifier`, `src`.`ExperienceModifier` AS `ExperienceModifier`, `src`.`RacialLeader` AS `RacialLeader`, `src`.`movementId` AS `movementId`, `src`.`RegenHealth` AS `RegenHealth`, `src`.`CreatureImmunitiesId` AS `CreatureImmunitiesId`, 0 AS `flags_extra`, '' AS `ScriptName`, `src`.`VerifiedBuild` AS `VerifiedBuild` FROM `creature_template` AS `src` WHERE `src`.`entry` = 13020) AS `coa_new`
ON DUPLICATE KEY UPDATE `difficulty_entry_1` = `coa_new`.`difficulty_entry_1`, `difficulty_entry_2` = `coa_new`.`difficulty_entry_2`, `difficulty_entry_3` = `coa_new`.`difficulty_entry_3`, `KillCredit1` = `coa_new`.`KillCredit1`, `KillCredit2` = `coa_new`.`KillCredit2`, `name` = `coa_new`.`name`, `subname` = `coa_new`.`subname`, `IconName` = `coa_new`.`IconName`, `gossip_menu_id` = `coa_new`.`gossip_menu_id`, `minlevel` = `coa_new`.`minlevel`, `maxlevel` = `coa_new`.`maxlevel`, `exp` = `coa_new`.`exp`, `faction` = `coa_new`.`faction`, `npcflag` = `coa_new`.`npcflag`, `speed_walk` = `coa_new`.`speed_walk`, `speed_run` = `coa_new`.`speed_run`, `speed_swim` = `coa_new`.`speed_swim`, `speed_flight` = `coa_new`.`speed_flight`, `detection_range` = `coa_new`.`detection_range`, `rank` = `coa_new`.`rank`, `dmgschool` = `coa_new`.`dmgschool`, `DamageModifier` = `coa_new`.`DamageModifier`, `BaseAttackTime` = `coa_new`.`BaseAttackTime`, `RangeAttackTime` = `coa_new`.`RangeAttackTime`, `BaseVariance` = `coa_new`.`BaseVariance`, `RangeVariance` = `coa_new`.`RangeVariance`, `unit_class` = `coa_new`.`unit_class`, `unit_flags` = `coa_new`.`unit_flags`, `unit_flags2` = `coa_new`.`unit_flags2`, `dynamicflags` = `coa_new`.`dynamicflags`, `family` = `coa_new`.`family`, `type` = `coa_new`.`type`, `type_flags` = `coa_new`.`type_flags`, `lootid` = `coa_new`.`lootid`, `pickpocketloot` = `coa_new`.`pickpocketloot`, `skinloot` = `coa_new`.`skinloot`, `PetSpellDataId` = `coa_new`.`PetSpellDataId`, `VehicleId` = `coa_new`.`VehicleId`, `mingold` = `coa_new`.`mingold`, `maxgold` = `coa_new`.`maxgold`, `AIName` = `coa_new`.`AIName`, `MovementType` = `coa_new`.`MovementType`, `HoverHeight` = `coa_new`.`HoverHeight`, `HealthModifier` = `coa_new`.`HealthModifier`, `ManaModifier` = `coa_new`.`ManaModifier`, `ArmorModifier` = `coa_new`.`ArmorModifier`, `ExperienceModifier` = `coa_new`.`ExperienceModifier`, `RacialLeader` = `coa_new`.`RacialLeader`, `movementId` = `coa_new`.`movementId`, `RegenHealth` = `coa_new`.`RegenHealth`, `CreatureImmunitiesId` = `coa_new`.`CreatureImmunitiesId`, `flags_extra` = `coa_new`.`flags_extra`, `ScriptName` = `coa_new`.`ScriptName`, `VerifiedBuild` = `coa_new`.`VerifiedBuild`;
DELETE FROM `creature_template_model` WHERE `CreatureID` = 9813020;
INSERT INTO `creature_template_model` (`CreatureID`, `Idx`, `CreatureDisplayID`, `DisplayScale`, `Probability`, `VerifiedBuild`) SELECT 9813020, `Idx`, `CreatureDisplayID`, `DisplayScale`, `Probability`, `VerifiedBuild` FROM `creature_template_model` WHERE `CreatureID` = 13020;
DELETE FROM `creature_equip_template` WHERE `CreatureID` = 9813020;
INSERT INTO `creature_equip_template` (`CreatureID`, `ID`, `ItemID1`, `ItemID2`, `ItemID3`, `VerifiedBuild`) SELECT 9813020, `ID`, `ItemID1`, `ItemID2`, `ItemID3`, `VerifiedBuild` FROM `creature_equip_template` WHERE `CreatureID` = 13020;
