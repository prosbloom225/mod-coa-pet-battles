DELETE FROM `spell_dbc` WHERE `ID` BETWEEN 15099990 AND 15099996;
INSERT INTO `spell_dbc` (`ID`, `Attributes`, `CastingTimeIndex`, `RangeIndex`, `EquippedItemClass`, `Effect_1`,
    `ImplicitTargetA_1`, `Name_Lang_enUS`, `Name_Lang_Mask`, `DefenseType`, `SchoolMask`) VALUES
(15099990, 0, 1, 1, -1, 2, 6, 'Battle Pet Ally Strike (Physical, melee)', 16712190, 2, 1),
(15099991, 0, 1, 1, -1, 2, 6, 'Battle Pet Ally Strike (Physical, ranged)', 16712190, 3, 1),
(15099992, 0, 1, 1, -1, 2, 6, 'Battle Pet Ally Strike (Arcane)', 16712190, 1, 64),
(15099993, 0, 1, 1, -1, 2, 6, 'Battle Pet Ally Strike (Nature)', 16712190, 1, 8),
(15099994, 0, 1, 1, -1, 2, 6, 'Battle Pet Ally Strike (Frost)', 16712190, 1, 16),
(15099995, 0, 1, 1, -1, 2, 6, 'Battle Pet Ally Strike (Fire)', 16712190, 1, 4),
(15099996, 0, 1, 1, -1, 2, 6, 'Battle Pet Ally Strike (Shadow)', 16712190, 1, 32);
