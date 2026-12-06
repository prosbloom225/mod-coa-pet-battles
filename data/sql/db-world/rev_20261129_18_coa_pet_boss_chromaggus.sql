-- Boss pet: Chromaggus (14020), drafted by boss_pet_draft.py
DELETE FROM `coa_pet_kit` WHERE `id` = 5100160;
INSERT INTO `coa_pet_kit` (`id`, `name`, `family`, `power`, `speed`, `stamina`) VALUES
(5100160, 'Chromaggus', 1, 506, 468, 700);
DELETE FROM `coa_pet_ability` WHERE `id` IN (5100161, 5100162, 5100163, 5100164, 5100165, 5100166);
INSERT INTO `coa_pet_ability` (`id`, `name`, `family`, `cooldown`, `description`, `base`) VALUES
(5100161, 'Flame Breath', 1, 0, '[StandardAccuracy(1,1)] |cffffffffHit Chance|r  Deals [StandardDamage(1,1)] [petTypeName(abilityPetType())] damage instantly. The enemy continues to  |cFFFF2020Burn|r for [StandardDamage(1,1,500)] additional [petTypeName(abilityPetType())] damage per round for [duration(1,2)] |4round:rounds.', 0),
(5100162, 'Corrosive Acid', 5, 0, '[StandardAccuracy(1,1)] |cffffffffHit Chance|r  Splashes the target with corrosive acid, causing [StandardDamage(1,1)] [School()] damage instantly and [StandardDamage(1,1,446)] [School()] damage each round and increases damage taken by up to [abs(abilityStateMod(71,446))*AttackBonus()] for [duration(1,2)] |4round:rounds;.', 0),
(5100163, 'Time Lapse', 7, 5, '[StandardAccuracy(1,1)] |cffffffffHit Chance|r  Stun the target for [duration(1,1)] |4round:rounds;.', 0),
(5100164, 'Frost Burn', 6, 0, '[StandardAccuracy(1,1)] |cffffffffHit Chance|r  |cFF0070DDChills|r the target, dealing [StandardDamage(1,1)] [School()] damage and reducing their speed by [abs(abilityStateMod(25,154))]% for [duration(1,2)] |4round:rounds.', 0),
(5100165, 'Engulfing Shadows', 3, 3, '[StandardAccuracy(1,1)] |cffffffffHit Chance|r  Drains the enemy of [points(1,1)]% of their maximum health.  The user is healed for [points(1,3)]% of the health drained.', 1043),
(5100166, 'Brood Affliction: Black', 5, 3, '[StandardAccuracy(1,1)] |cffffffffHit Chance|r  Call nightmares onto the enemy, dealing [StandardDamage(1,1)] [School()] damage and causing the target to receive [abs(abilityStateMod(66,793))]% less healing for [duration(1,2)] |4round:rounds.', 0);
DELETE FROM `coa_pet_ability_turn` WHERE `ability` IN (5100161, 5100162, 5100163, 5100164, 5100165, 5100166);
INSERT INTO `coa_pet_ability_turn` (`ability`, `turn_index`, `turn`, `event`) VALUES
(5100161, 1, 0, 255),
(5100162, 1, 0, 255),
(5100163, 1, 0, 255),
(5100164, 1, 0, 255),
(5100165, 1, 1, 6),
(5100165, 2, 0, 255),
(5100166, 1, 0, 255);
DELETE FROM `coa_pet_ability_effect` WHERE `ability` IN (5100161, 5100162, 5100163, 5100164, 5100165, 5100166);
INSERT INTO `coa_pet_ability_effect` (`ability`, `turn_index`, `effect_index`, `property`, `aura`, `param0`, `param1`, `param2`, `param3`, `param4`, `param5`) VALUES
(5100161, 1, 1, 24, 0, 16, 100, 0, 0, 0, 0),
(5100161, 1, 2, 54, 500, 1, 100, 4, 0, 0, 0),
(5100162, 1, 1, 24, 0, 10, 100, 0, 0, 0, 0),
(5100162, 1, 2, 54, 446, 1, 100, 2, 0, 0, 0),
(5100163, 1, 1, 178, 927, 1, 100, 1, 149, 0, 1),
(5100164, 1, 1, 24, 0, 10, 100, 0, 0, 0, 0),
(5100164, 1, 2, 50, 415, 1, 100, 2, 0, 0, 0),
(5100165, 1, 1, 31, 0, 32, 0, 0, 0, 0, 0),
(5100165, 2, 1, 62, 0, 10, 100, 0, 0, 0, 0),
(5100165, 2, 2, 158, 0, 0, 0, 0, 0, 0, 0),
(5100165, 2, 3, 32, 0, 300, 100, 0, 0, 0, 0),
(5100166, 1, 1, 24, 0, 25, 100, 0, 0, 0, 0),
(5100166, 1, 2, 50, 1732, 1, 100, 2, 0, 0, 0);
DELETE FROM `coa_pet_kit_ability` WHERE `kit` = 5100160;
INSERT INTO `coa_pet_kit_ability` (`kit`, `slot`, `unlock_level`, `ability`) VALUES
(5100160, 0, 1, 5100161),
(5100160, 1, 2, 5100162),
(5100160, 2, 4, 5100163),
(5100160, 0, 10, 5100164),
(5100160, 1, 15, 5100165),
(5100160, 2, 20, 5100166);
DELETE FROM `coa_pet_species` WHERE `entry` = 14020;
INSERT INTO `coa_pet_species` (`entry`, `name`, `kit`, `wild`, `companion`, `critter`, `synthetic`, `standin`, `icon`, `scale`) VALUES
(14020, 'Chromaggus', 5100160, 0, 0, 0, 0, 1, 'spell_fire_burnout', 0.0);
DELETE FROM `coa_pet_presentation` WHERE `species` = 14020;
INSERT INTO `coa_pet_presentation` (`species`, `slot`, `option`, `unlock_level`, `ability`, `name`, `retail_name`, `icon`, `tooltip`, `visual_spell`, `ranged`, `visual_mode`, `pre_spell`, `hop`, `spell_deals_damage`, `goes_first`) VALUES
(14020, 0, 1, 1, 5100161, 'Flame Breath', 'Flame Breath', 'spell_fire_burnout', '[StandardAccuracy(1,1)] |cffffffffHit Chance|r  Deals [StandardDamage(1,1)] [petTypeName(abilityPetType())] damage instantly. The enemy continues to  |cFFFF2020Burn|r for [StandardDamage(1,1,500)] additional [petTypeName(abilityPetType())] damage per round for [duration(1,2)] |4round:rounds.', 2111035, 1, 'ranged', 0, 0, 0, 0),
(14020, 1, 1, 2, 5100162, 'Corrosive Acid', 'Corrosion', 'Ability_Rogue_DeviousPoisons', '[StandardAccuracy(1,1)] |cffffffffHit Chance|r  Hits the target, causing [StandardDamage(1,1)] [School()] damage instantly and [StandardDamage(1,1,446)] [School()] damage each round and increases damage taken by up to [abs(abilityStateMod(71,446))*AttackBonus()] for [duration(1,2)] |4round:rounds;.', 2111053, 1, 'ranged', 0, 0, 0, 0),
(14020, 2, 1, 4, 5100163, 'Time Lapse', 'Bash', 'nhi_timewarp_Border', '[StandardAccuracy(1,1)] |cffffffffHit Chance|r  Stun the target for [duration(1,1)] |4round:rounds;.', 2111077, 1, 'ranged', 0, 0, 0, 0),
(14020, 0, 2, 10, 5100164, 'Frost Burn', 'Frost Shock', 'spell_frost_ring_of_frost', '[StandardAccuracy(1,1)] |cffffffffHit Chance|r  |cFF0070DDChills|r the target, dealing [StandardDamage(1,1)] [School()] damage and reducing their speed by [abs(abilityStateMod(25,154))]% for [duration(1,2)] |4round:rounds.', 2111060, 1, 'ranged', 0, 0, 0, 0),
(14020, 1, 2, 15, 5100165, 'Engulfing Shadows', 'Drain Blood', 'Ability_Warlock_ShadowFlame', '[StandardAccuracy(1,1)] |cffffffffHit Chance|r  Drains the enemy of [points(1,1)]% of their maximum health.  The user is healed for [points(1,3)]% of the health drained.', 2111067, 1, 'ranged', 0, 0, 0, 0),
(14020, 2, 2, 20, 5100166, 'Brood Affliction: Black', 'Nightmare', 'INV_Misc_Head_Dragon_Black', '[StandardAccuracy(1,1)] |cffffffffHit Chance|r  Hits the target, dealing [StandardDamage(1,1)] [School()] damage and causing the target to receive [abs(abilityStateMod(66,793))]% less healing for [duration(1,2)] |4round:rounds.', 2111015, 1, 'ranged', 0, 0, 0, 0);
DELETE FROM `coa_pet_boss` WHERE `boss_entry` = 14020;
INSERT INTO `coa_pet_boss` (`boss_entry`, `species`, `map`, `encounter`, `level`, `health_multiplier`, `damage_multiplier`, `comment`) VALUES
(14020, 14020, 469, 6, 25, NULL, NULL, 'Chromaggus');
INSERT INTO `creature_template` (`entry`, `difficulty_entry_1`, `difficulty_entry_2`, `difficulty_entry_3`, `KillCredit1`, `KillCredit2`, `name`, `subname`, `IconName`, `gossip_menu_id`, `minlevel`, `maxlevel`, `exp`, `faction`, `npcflag`, `speed_walk`, `speed_run`, `speed_swim`, `speed_flight`, `detection_range`, `rank`, `dmgschool`, `DamageModifier`, `BaseAttackTime`, `RangeAttackTime`, `BaseVariance`, `RangeVariance`, `unit_class`, `unit_flags`, `unit_flags2`, `dynamicflags`, `family`, `type`, `type_flags`, `lootid`, `pickpocketloot`, `skinloot`, `PetSpellDataId`, `VehicleId`, `mingold`, `maxgold`, `AIName`, `MovementType`, `HoverHeight`, `HealthModifier`, `ManaModifier`, `ArmorModifier`, `ExperienceModifier`, `RacialLeader`, `movementId`, `RegenHealth`, `CreatureImmunitiesId`, `flags_extra`, `ScriptName`, `VerifiedBuild`)
SELECT * FROM (SELECT 9814020 AS `entry`, 0 AS `difficulty_entry_1`, 0 AS `difficulty_entry_2`, 0 AS `difficulty_entry_3`, 0 AS `KillCredit1`, 0 AS `KillCredit2`, `src`.`name` AS `name`, `src`.`subname` AS `subname`, `src`.`IconName` AS `IconName`, 0 AS `gossip_menu_id`, 60 AS `minlevel`, 60 AS `maxlevel`, `src`.`exp` AS `exp`, 35 AS `faction`, 0 AS `npcflag`, `src`.`speed_walk` AS `speed_walk`, `src`.`speed_run` AS `speed_run`, `src`.`speed_swim` AS `speed_swim`, `src`.`speed_flight` AS `speed_flight`, `src`.`detection_range` AS `detection_range`, 0 AS `rank`, `src`.`dmgschool` AS `dmgschool`, `src`.`DamageModifier` AS `DamageModifier`, `src`.`BaseAttackTime` AS `BaseAttackTime`, `src`.`RangeAttackTime` AS `RangeAttackTime`, `src`.`BaseVariance` AS `BaseVariance`, `src`.`RangeVariance` AS `RangeVariance`, `src`.`unit_class` AS `unit_class`, 0 AS `unit_flags`, 0 AS `unit_flags2`, 0 AS `dynamicflags`, `src`.`family` AS `family`, IF(`src`.`type` = 12, 1, `src`.`type`) AS `type`, 0 AS `type_flags`, 0 AS `lootid`, 0 AS `pickpocketloot`, 0 AS `skinloot`, 0 AS `PetSpellDataId`, 0 AS `VehicleId`, 0 AS `mingold`, 0 AS `maxgold`, '' AS `AIName`, 0 AS `MovementType`, `src`.`HoverHeight` AS `HoverHeight`, `src`.`HealthModifier` AS `HealthModifier`, `src`.`ManaModifier` AS `ManaModifier`, `src`.`ArmorModifier` AS `ArmorModifier`, `src`.`ExperienceModifier` AS `ExperienceModifier`, `src`.`RacialLeader` AS `RacialLeader`, `src`.`movementId` AS `movementId`, `src`.`RegenHealth` AS `RegenHealth`, `src`.`CreatureImmunitiesId` AS `CreatureImmunitiesId`, 0 AS `flags_extra`, '' AS `ScriptName`, `src`.`VerifiedBuild` AS `VerifiedBuild` FROM `creature_template` AS `src` WHERE `src`.`entry` = 14020) AS `coa_new`
ON DUPLICATE KEY UPDATE `difficulty_entry_1` = `coa_new`.`difficulty_entry_1`, `difficulty_entry_2` = `coa_new`.`difficulty_entry_2`, `difficulty_entry_3` = `coa_new`.`difficulty_entry_3`, `KillCredit1` = `coa_new`.`KillCredit1`, `KillCredit2` = `coa_new`.`KillCredit2`, `name` = `coa_new`.`name`, `subname` = `coa_new`.`subname`, `IconName` = `coa_new`.`IconName`, `gossip_menu_id` = `coa_new`.`gossip_menu_id`, `minlevel` = `coa_new`.`minlevel`, `maxlevel` = `coa_new`.`maxlevel`, `exp` = `coa_new`.`exp`, `faction` = `coa_new`.`faction`, `npcflag` = `coa_new`.`npcflag`, `speed_walk` = `coa_new`.`speed_walk`, `speed_run` = `coa_new`.`speed_run`, `speed_swim` = `coa_new`.`speed_swim`, `speed_flight` = `coa_new`.`speed_flight`, `detection_range` = `coa_new`.`detection_range`, `rank` = `coa_new`.`rank`, `dmgschool` = `coa_new`.`dmgschool`, `DamageModifier` = `coa_new`.`DamageModifier`, `BaseAttackTime` = `coa_new`.`BaseAttackTime`, `RangeAttackTime` = `coa_new`.`RangeAttackTime`, `BaseVariance` = `coa_new`.`BaseVariance`, `RangeVariance` = `coa_new`.`RangeVariance`, `unit_class` = `coa_new`.`unit_class`, `unit_flags` = `coa_new`.`unit_flags`, `unit_flags2` = `coa_new`.`unit_flags2`, `dynamicflags` = `coa_new`.`dynamicflags`, `family` = `coa_new`.`family`, `type` = `coa_new`.`type`, `type_flags` = `coa_new`.`type_flags`, `lootid` = `coa_new`.`lootid`, `pickpocketloot` = `coa_new`.`pickpocketloot`, `skinloot` = `coa_new`.`skinloot`, `PetSpellDataId` = `coa_new`.`PetSpellDataId`, `VehicleId` = `coa_new`.`VehicleId`, `mingold` = `coa_new`.`mingold`, `maxgold` = `coa_new`.`maxgold`, `AIName` = `coa_new`.`AIName`, `MovementType` = `coa_new`.`MovementType`, `HoverHeight` = `coa_new`.`HoverHeight`, `HealthModifier` = `coa_new`.`HealthModifier`, `ManaModifier` = `coa_new`.`ManaModifier`, `ArmorModifier` = `coa_new`.`ArmorModifier`, `ExperienceModifier` = `coa_new`.`ExperienceModifier`, `RacialLeader` = `coa_new`.`RacialLeader`, `movementId` = `coa_new`.`movementId`, `RegenHealth` = `coa_new`.`RegenHealth`, `CreatureImmunitiesId` = `coa_new`.`CreatureImmunitiesId`, `flags_extra` = `coa_new`.`flags_extra`, `ScriptName` = `coa_new`.`ScriptName`, `VerifiedBuild` = `coa_new`.`VerifiedBuild`;
DELETE FROM `creature_template_model` WHERE `CreatureID` = 9814020;
INSERT INTO `creature_template_model` (`CreatureID`, `Idx`, `CreatureDisplayID`, `DisplayScale`, `Probability`, `VerifiedBuild`) SELECT 9814020, `Idx`, `CreatureDisplayID`, `DisplayScale`, `Probability`, `VerifiedBuild` FROM `creature_template_model` WHERE `CreatureID` = 14020;
DELETE FROM `creature_equip_template` WHERE `CreatureID` = 9814020;
INSERT INTO `creature_equip_template` (`CreatureID`, `ID`, `ItemID1`, `ItemID2`, `ItemID3`, `VerifiedBuild`) SELECT 9814020, `ID`, `ItemID1`, `ItemID2`, `ItemID3`, `VerifiedBuild` FROM `creature_equip_template` WHERE `CreatureID` = 14020;
