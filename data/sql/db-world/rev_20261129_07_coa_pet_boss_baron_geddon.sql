-- Boss pet: Baron Geddon (12056), drafted by boss_pet_draft.py
DELETE FROM `coa_pet_kit` WHERE `id` = 5100050;
INSERT INTO `coa_pet_kit` (`id`, `name`, `family`, `power`, `speed`, `stamina`) VALUES
(5100050, 'Baron Geddon', 6, 464, 549, 587);
DELETE FROM `coa_pet_ability` WHERE `id` IN (5100051, 5100052, 5100053, 5100054, 5100055, 5100056);
INSERT INTO `coa_pet_ability` (`id`, `name`, `family`, `cooldown`, `description`, `base`) VALUES
(5100051, 'Fire Strike', 6, 0, '[StandardAccuracy(1,1)] |cffffffffHit Chance|r  Blasts the enemy with fire, dealing [StandardDamage(1, 1)] [School()] damage.', 0),
(5100052, 'Living Bomb', 9, 3, '[StandardAccuracy(1,1)] |cffffffffHit Chance|r  Deals [StandardDamage(1,1)] [School()] damage and calls in a bombing run.  After [duration(1,2)] |4round:rounds the bombs will arrive, dealing [StandardDamage(getProcIndex(PROC_ON_AURA_REMOVED, 819),1,819)] [School()] damage to the current enemy pet.', 0),
(5100053, 'Inferno', 6, 0, 'Ignites the caster, causing them to deal [StandardDamage(1,1,408)] [School()] damage to the current enemy pet every round. Lasts [duration(1,1)] |4round:rounds.', 0),
(5100054, 'Fierce Fire Strike', 6, 4, '[StandardAccuracy(1,1)] |cffffffffHit Chance|r  Deals [StandardDamage(1,1)] [School()] damage.  Deals [StandardDamage(1,3)] [School()] additional damage if the target is |cFFFF2020Burning|r.', 0),
(5100055, 'Ignite Powers', 6, 0, '[StandardAccuracy(1,1)] |cffffffffHit Chance|r  Deals [StandardDamage(1,1)] [School()] damage instantly. The enemy |cFFFF2020Burns|r for [StandardDamage(1,1,177)] additional [School()] damage per round for [duration(1,2)] |4round:rounds;.', 0),
(5100056, 'Engulf in Flames', 6, 3, '[StandardAccuracy(1,1)] |cffffffffHit Chance|r  Engulfs the enemy in dark flame, dealing [StandardDamage(1,1)] [School()] damage and causing the target to receive [abs(abilityStateMod(66,793))]% less healing for [duration(1,2)] |4round:rounds.', 0);
DELETE FROM `coa_pet_ability_turn` WHERE `ability` IN (5100051, 5100052, 5100053, 5100054, 5100055, 5100056);
INSERT INTO `coa_pet_ability_turn` (`ability`, `turn_index`, `turn`, `event`) VALUES
(5100051, 1, 0, 255),
(5100052, 1, 0, 255),
(5100053, 1, 0, 255),
(5100054, 1, 0, 255),
(5100055, 1, 0, 255),
(5100056, 1, 0, 255);
DELETE FROM `coa_pet_ability_effect` WHERE `ability` IN (5100051, 5100052, 5100053, 5100054, 5100055, 5100056);
INSERT INTO `coa_pet_ability_effect` (`ability`, `turn_index`, `effect_index`, `property`, `aura`, `param0`, `param1`, `param2`, `param3`, `param4`, `param5`) VALUES
(5100051, 1, 1, 222, 0, 21, 100, 40, 0, 0, 0),
(5100052, 1, 1, 24, 0, 10, 100, 0, 0, 0, 0),
(5100052, 1, 2, 50, 819, 0, 100, 3, 0, 0, 0),
(5100053, 1, 1, 26, 408, 0, 100, 9, 0, 0, 0),
(5100054, 1, 1, 24, 0, 30, 100, 0, 0, 0, 0),
(5100054, 1, 2, 158, 0, 0, 0, 0, 0, 0, 0),
(5100054, 1, 3, 29, 0, 10, 100, 0, 34, 0, 0),
(5100055, 1, 1, 24, 0, 12, 100, 0, 0, 0, 0),
(5100055, 1, 2, 54, 177, 1, 100, 4, 0, 0, 0),
(5100056, 1, 1, 24, 0, 25, 100, 0, 0, 0, 0),
(5100056, 1, 2, 50, 793, 1, 100, 2, 0, 0, 0);
DELETE FROM `coa_pet_kit_ability` WHERE `kit` = 5100050;
INSERT INTO `coa_pet_kit_ability` (`kit`, `slot`, `unlock_level`, `ability`) VALUES
(5100050, 0, 1, 5100051),
(5100050, 1, 2, 5100052),
(5100050, 2, 4, 5100053),
(5100050, 0, 10, 5100054),
(5100050, 1, 15, 5100055),
(5100050, 2, 20, 5100056);
DELETE FROM `coa_pet_species` WHERE `entry` = 12056;
INSERT INTO `coa_pet_species` (`entry`, `name`, `kit`, `wild`, `companion`, `critter`, `synthetic`, `standin`, `icon`, `scale`) VALUES
(12056, 'Baron Geddon', 5100050, 0, 0, 0, 0, 1, 'inv_elemental_mote_fire01', 0.0);
DELETE FROM `coa_pet_presentation` WHERE `species` = 12056;
INSERT INTO `coa_pet_presentation` (`species`, `slot`, `option`, `unlock_level`, `ability`, `name`, `retail_name`, `icon`, `tooltip`, `visual_spell`, `ranged`, `visual_mode`, `pre_spell`, `hop`, `spell_deals_damage`, `goes_first`) VALUES
(12056, 0, 1, 1, 5100051, 'Fire Strike', 'Burn', 'inv_elemental_mote_fire01', '[StandardAccuracy(1,1)] |cffffffffHit Chance|r  Hits the target, dealing [StandardDamage(1, 1)] [School()] damage.', 2105749, 0, 'melee', 0, 0, 0, 0),
(12056, 1, 1, 2, 5100052, 'Living Bomb', 'Bombing Run', 'Ability_Mage_LivingBomb', '[StandardAccuracy(1,1)] |cffffffffHit Chance|r  Deals [StandardDamage(1,1)] [School()] damage and turns the target into a living bomb.  After [duration(1,2)] |4round:rounds the bomb explodes, dealing [StandardDamage(getProcIndex(PROC_ON_AURA_REMOVED, 819),1,819)] [School()] damage to the current enemy pet.', 2105702, 1, 'ranged', 0, 0, 0, 0),
(12056, 2, 1, 4, 5100053, 'Inferno', 'Immolation', 'spell_fire_elemental_totem', 'Ignites the caster, causing them to deal [StandardDamage(1,1,408)] [School()] damage to the current enemy pet every round. Lasts [duration(1,1)] |4round:rounds.', 2105740, 1, 'ranged', 0, 0, 0, 0),
(12056, 0, 2, 10, 5100054, 'Fierce Fire Strike', 'Conflagrate', 'inv_elemental_mote_fire01', '[StandardAccuracy(1,1)] |cffffffffHit Chance|r  Deals [StandardDamage(1,1)] [School()] damage.  Deals [StandardDamage(1,3)] [School()] additional damage if the target is |cFFFF2020Burning|r.', 2105750, 0, 'melee', 0, 0, 0, 0),
(12056, 1, 2, 15, 5100055, 'Ignite Powers', 'Immolate', 'Spell_Fire_Incinerate', '[StandardAccuracy(1,1)] |cffffffffHit Chance|r  Deals [StandardDamage(1,1)] [School()] damage instantly. The enemy |cFFFF2020Burns|r for [StandardDamage(1,1,177)] additional [School()] damage per round for [duration(1,2)] |4round:rounds;.', 2105718, 1, 'ranged', 0, 0, 0, 0),
(12056, 2, 2, 20, 5100056, 'Engulf in Flames', 'Darkflame', 'spell_fire_immolation', '[StandardAccuracy(1,1)] |cffffffffHit Chance|r  Hits the target, dealing [StandardDamage(1,1)] [School()] damage and causing the target to receive [abs(abilityStateMod(66,793))]% less healing for [duration(1,2)] |4round:rounds.', 2105752, 1, 'ranged', 0, 0, 0, 0);
DELETE FROM `coa_pet_boss` WHERE `boss_entry` = 12056;
INSERT INTO `coa_pet_boss` (`boss_entry`, `species`, `map`, `encounter`, `level`, `health_multiplier`, `damage_multiplier`, `comment`) VALUES
(12056, 12056, 409, 5, 25, NULL, NULL, 'Baron Geddon');
INSERT INTO `creature_template` (`entry`, `difficulty_entry_1`, `difficulty_entry_2`, `difficulty_entry_3`, `KillCredit1`, `KillCredit2`, `name`, `subname`, `IconName`, `gossip_menu_id`, `minlevel`, `maxlevel`, `exp`, `faction`, `npcflag`, `speed_walk`, `speed_run`, `speed_swim`, `speed_flight`, `detection_range`, `rank`, `dmgschool`, `DamageModifier`, `BaseAttackTime`, `RangeAttackTime`, `BaseVariance`, `RangeVariance`, `unit_class`, `unit_flags`, `unit_flags2`, `dynamicflags`, `family`, `type`, `type_flags`, `lootid`, `pickpocketloot`, `skinloot`, `PetSpellDataId`, `VehicleId`, `mingold`, `maxgold`, `AIName`, `MovementType`, `HoverHeight`, `HealthModifier`, `ManaModifier`, `ArmorModifier`, `ExperienceModifier`, `RacialLeader`, `movementId`, `RegenHealth`, `CreatureImmunitiesId`, `flags_extra`, `ScriptName`, `VerifiedBuild`)
SELECT * FROM (SELECT 9812056 AS `entry`, 0 AS `difficulty_entry_1`, 0 AS `difficulty_entry_2`, 0 AS `difficulty_entry_3`, 0 AS `KillCredit1`, 0 AS `KillCredit2`, `src`.`name` AS `name`, `src`.`subname` AS `subname`, `src`.`IconName` AS `IconName`, 0 AS `gossip_menu_id`, 60 AS `minlevel`, 60 AS `maxlevel`, `src`.`exp` AS `exp`, 35 AS `faction`, 0 AS `npcflag`, `src`.`speed_walk` AS `speed_walk`, `src`.`speed_run` AS `speed_run`, `src`.`speed_swim` AS `speed_swim`, `src`.`speed_flight` AS `speed_flight`, `src`.`detection_range` AS `detection_range`, 0 AS `rank`, `src`.`dmgschool` AS `dmgschool`, `src`.`DamageModifier` AS `DamageModifier`, `src`.`BaseAttackTime` AS `BaseAttackTime`, `src`.`RangeAttackTime` AS `RangeAttackTime`, `src`.`BaseVariance` AS `BaseVariance`, `src`.`RangeVariance` AS `RangeVariance`, `src`.`unit_class` AS `unit_class`, 0 AS `unit_flags`, 0 AS `unit_flags2`, 0 AS `dynamicflags`, `src`.`family` AS `family`, IF(`src`.`type` = 12, 1, `src`.`type`) AS `type`, 0 AS `type_flags`, 0 AS `lootid`, 0 AS `pickpocketloot`, 0 AS `skinloot`, 0 AS `PetSpellDataId`, 0 AS `VehicleId`, 0 AS `mingold`, 0 AS `maxgold`, '' AS `AIName`, 0 AS `MovementType`, `src`.`HoverHeight` AS `HoverHeight`, `src`.`HealthModifier` AS `HealthModifier`, `src`.`ManaModifier` AS `ManaModifier`, `src`.`ArmorModifier` AS `ArmorModifier`, `src`.`ExperienceModifier` AS `ExperienceModifier`, `src`.`RacialLeader` AS `RacialLeader`, `src`.`movementId` AS `movementId`, `src`.`RegenHealth` AS `RegenHealth`, `src`.`CreatureImmunitiesId` AS `CreatureImmunitiesId`, 0 AS `flags_extra`, '' AS `ScriptName`, `src`.`VerifiedBuild` AS `VerifiedBuild` FROM `creature_template` AS `src` WHERE `src`.`entry` = 12056) AS `coa_new`
ON DUPLICATE KEY UPDATE `difficulty_entry_1` = `coa_new`.`difficulty_entry_1`, `difficulty_entry_2` = `coa_new`.`difficulty_entry_2`, `difficulty_entry_3` = `coa_new`.`difficulty_entry_3`, `KillCredit1` = `coa_new`.`KillCredit1`, `KillCredit2` = `coa_new`.`KillCredit2`, `name` = `coa_new`.`name`, `subname` = `coa_new`.`subname`, `IconName` = `coa_new`.`IconName`, `gossip_menu_id` = `coa_new`.`gossip_menu_id`, `minlevel` = `coa_new`.`minlevel`, `maxlevel` = `coa_new`.`maxlevel`, `exp` = `coa_new`.`exp`, `faction` = `coa_new`.`faction`, `npcflag` = `coa_new`.`npcflag`, `speed_walk` = `coa_new`.`speed_walk`, `speed_run` = `coa_new`.`speed_run`, `speed_swim` = `coa_new`.`speed_swim`, `speed_flight` = `coa_new`.`speed_flight`, `detection_range` = `coa_new`.`detection_range`, `rank` = `coa_new`.`rank`, `dmgschool` = `coa_new`.`dmgschool`, `DamageModifier` = `coa_new`.`DamageModifier`, `BaseAttackTime` = `coa_new`.`BaseAttackTime`, `RangeAttackTime` = `coa_new`.`RangeAttackTime`, `BaseVariance` = `coa_new`.`BaseVariance`, `RangeVariance` = `coa_new`.`RangeVariance`, `unit_class` = `coa_new`.`unit_class`, `unit_flags` = `coa_new`.`unit_flags`, `unit_flags2` = `coa_new`.`unit_flags2`, `dynamicflags` = `coa_new`.`dynamicflags`, `family` = `coa_new`.`family`, `type` = `coa_new`.`type`, `type_flags` = `coa_new`.`type_flags`, `lootid` = `coa_new`.`lootid`, `pickpocketloot` = `coa_new`.`pickpocketloot`, `skinloot` = `coa_new`.`skinloot`, `PetSpellDataId` = `coa_new`.`PetSpellDataId`, `VehicleId` = `coa_new`.`VehicleId`, `mingold` = `coa_new`.`mingold`, `maxgold` = `coa_new`.`maxgold`, `AIName` = `coa_new`.`AIName`, `MovementType` = `coa_new`.`MovementType`, `HoverHeight` = `coa_new`.`HoverHeight`, `HealthModifier` = `coa_new`.`HealthModifier`, `ManaModifier` = `coa_new`.`ManaModifier`, `ArmorModifier` = `coa_new`.`ArmorModifier`, `ExperienceModifier` = `coa_new`.`ExperienceModifier`, `RacialLeader` = `coa_new`.`RacialLeader`, `movementId` = `coa_new`.`movementId`, `RegenHealth` = `coa_new`.`RegenHealth`, `CreatureImmunitiesId` = `coa_new`.`CreatureImmunitiesId`, `flags_extra` = `coa_new`.`flags_extra`, `ScriptName` = `coa_new`.`ScriptName`, `VerifiedBuild` = `coa_new`.`VerifiedBuild`;
DELETE FROM `creature_template_model` WHERE `CreatureID` = 9812056;
INSERT INTO `creature_template_model` (`CreatureID`, `Idx`, `CreatureDisplayID`, `DisplayScale`, `Probability`, `VerifiedBuild`) SELECT 9812056, `Idx`, `CreatureDisplayID`, `DisplayScale`, `Probability`, `VerifiedBuild` FROM `creature_template_model` WHERE `CreatureID` = 12056;
DELETE FROM `creature_equip_template` WHERE `CreatureID` = 9812056;
INSERT INTO `creature_equip_template` (`CreatureID`, `ID`, `ItemID1`, `ItemID2`, `ItemID3`, `VerifiedBuild`) SELECT 9812056, `ID`, `ItemID1`, `ItemID2`, `ItemID3`, `VerifiedBuild` FROM `creature_equip_template` WHERE `CreatureID` = 12056;
