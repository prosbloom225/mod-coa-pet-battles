-- Pet abilities that no presentation gives a visual take one: a Spell.dbc spell with the ability's own name (the
-- lowest id with a spell visual; its range decides melee or ranged), else the visual its pet family uses most
-- for the same kind of ability (attack or self-cast). Only presentations still without a visual change.
-- Death Coil: Spell.dbc 6789 'Death Coil'
UPDATE `coa_pet_presentation` SET `visual_spell` = 6789, `ranged` = 1, `visual_mode` = 'ranged'
WHERE `ability` = 121 AND `visual_spell` = 0;
-- Tail Sweep: Spell.dbc 15847 'Tail Sweep'
UPDATE `coa_pet_presentation` SET `visual_spell` = 15847, `ranged` = 0, `visual_mode` = 'melee'
WHERE `ability` = 122 AND `visual_spell` = 0;
-- Stampede: Spell.dbc 45876 'Stampede'
UPDATE `coa_pet_presentation` SET `visual_spell` = 45876, `ranged` = 1, `visual_mode` = 'ranged'
WHERE `ability` = 163 AND `visual_spell` = 0;
-- Nut Barrage: family 4 attack default
UPDATE `coa_pet_presentation` SET `visual_spell` = 48570, `ranged` = 0, `visual_mode` = 'melee'
WHERE `ability` = 167 AND `visual_spell` = 0;
-- Healing Flame: family 1 self default
UPDATE `coa_pet_presentation` SET `visual_spell` = 22845, `ranged` = 0, `visual_mode` = 'self'
WHERE `ability` = 168 AND `visual_spell` = 0;
-- Scorched Earth: Spell.dbc 52392 'Scorched Earth'
UPDATE `coa_pet_presentation` SET `visual_spell` = 52392, `ranged` = 1, `visual_mode` = 'ranged'
WHERE `ability` = 172 AND `visual_spell` = 0;
-- Volcano: Spell.dbc 807540 'Volcano'
UPDATE `coa_pet_presentation` SET `visual_spell` = 807540, `ranged` = 1, `visual_mode` = 'ranged'
WHERE `ability` = 176 AND `visual_spell` = 0;
-- Quills: Spell.dbc 560966 'Quills'
UPDATE `coa_pet_presentation` SET `visual_spell` = 560966, `ranged` = 0, `visual_mode` = 'melee'
WHERE `ability` = 184 AND `visual_spell` = 0;
-- Accuracy: Spell.dbc 60340 'Accuracy'
UPDATE `coa_pet_presentation` SET `visual_spell` = 60340, `ranged` = 0, `visual_mode` = 'self'
WHERE `ability` = 188 AND `visual_spell` = 0;
-- Cyclone: Spell.dbc 29538 'Cyclone'
UPDATE `coa_pet_presentation` SET `visual_spell` = 29538, `ranged` = 0, `visual_mode` = 'melee'
WHERE `ability` = 190 AND `visual_spell` = 0;
-- Call Lightning: Spell.dbc 32018 'Call Lightning'
UPDATE `coa_pet_presentation` SET `visual_spell` = 32018, `ranged` = 1, `visual_mode` = 'ranged'
WHERE `ability` = 204 AND `visual_spell` = 0;
-- Call Blizzard: family 6 attack default
UPDATE `coa_pet_presentation` SET `visual_spell` = 49271, `ranged` = 1, `visual_mode` = 'ranged'
WHERE `ability` = 206 AND `visual_spell` = 0;
-- Supercharge: Spell.dbc 10732 'Supercharge'
UPDATE `coa_pet_presentation` SET `visual_spell` = 10732, `ranged` = 0, `visual_mode` = 'self'
WHERE `ability` = 208 AND `visual_spell` = 0;
-- Ion Cannon: family 9 attack default
UPDATE `coa_pet_presentation` SET `visual_spell` = 64382, `ranged` = 1, `visual_mode` = 'ranged'
WHERE `ability` = 209 AND `visual_spell` = 0;
-- Death and Decay: Spell.dbc 37788 'Death and Decay'
UPDATE `coa_pet_presentation` SET `visual_spell` = 37788, `ranged` = 1, `visual_mode` = 'ranged'
WHERE `ability` = 214 AND `visual_spell` = 0;
-- Curse of Doom: Spell.dbc 603 'Curse of Doom'
UPDATE `coa_pet_presentation` SET `visual_spell` = 603, `ranged` = 1, `visual_mode` = 'ranged'
WHERE `ability` = 218 AND `visual_spell` = 0;
-- Photosynthesis: Spell.dbc 62209 'Photosynthesis'
UPDATE `coa_pet_presentation` SET `visual_spell` = 62209, `ranged` = 0, `visual_mode` = 'self'
WHERE `ability` = 268 AND `visual_spell` = 0;
-- Life Exchange: family 5 self default
UPDATE `coa_pet_presentation` SET `visual_spell` = 22845, `ranged` = 0, `visual_mode` = 'self'
WHERE `ability` = 277 AND `visual_spell` = 0;
-- Heartbroken: Spell.dbc 26898 'Heartbroken'
UPDATE `coa_pet_presentation` SET `visual_spell` = 26898, `ranged` = 0, `visual_mode` = 'self'
WHERE `ability` = 279 AND `visual_spell` = 0;
-- Launch Rocket: family 9 attack default
UPDATE `coa_pet_presentation` SET `visual_spell` = 64382, `ranged` = 1, `visual_mode` = 'ranged'
WHERE `ability` = 293 AND `visual_spell` = 0;
-- Lock-On: family 9 attack default
UPDATE `coa_pet_presentation` SET `visual_spell` = 64382, `ranged` = 1, `visual_mode` = 'ranged'
WHERE `ability` = 301 AND `visual_spell` = 0;
-- Plant: family 6 attack default
UPDATE `coa_pet_presentation` SET `visual_spell` = 49271, `ranged` = 1, `visual_mode` = 'ranged'
WHERE `ability` = 303 AND `visual_spell` = 0;
-- Spiked Skin: family 1 self default
UPDATE `coa_pet_presentation` SET `visual_spell` = 22845, `ranged` = 0, `visual_mode` = 'self'
WHERE `ability` = 315 AND `visual_spell` = 0;
-- Thorns: Spell.dbc 467 'Thorns'
UPDATE `coa_pet_presentation` SET `visual_spell` = 467, `ranged` = 0, `visual_mode` = 'self'
WHERE `ability` = 318 AND `visual_spell` = 0;
-- Unholy Ascension: family 3 attack default
UPDATE `coa_pet_presentation` SET `visual_spell` = 47468, `ranged` = 0, `visual_mode` = 'melee'
WHERE `ability` = 321 AND `visual_spell` = 0;
-- Decoy: family 9 self default
UPDATE `coa_pet_presentation` SET `visual_spell` = 55233, `ranged` = 0, `visual_mode` = 'self'
WHERE `ability` = 334 AND `visual_spell` = 0;
-- Banana Barrage: family 7 attack default
UPDATE `coa_pet_presentation` SET `visual_spell` = 48577, `ranged` = 0, `visual_mode` = 'melee'
WHERE `ability` = 352 AND `visual_spell` = 0;
-- Barrel Toss: Spell.dbc 64376 'Barrel Toss'
UPDATE `coa_pet_presentation` SET `visual_spell` = 64376, `ranged` = 1, `visual_mode` = 'ranged'
WHERE `ability` = 354 AND `visual_spell` = 0;
-- Sting: Spell.dbc 56626 'Sting'
UPDATE `coa_pet_presentation` SET `visual_spell` = 56626, `ranged` = 0, `visual_mode` = 'melee'
WHERE `ability` = 359 AND `visual_spell` = 0;
-- Acidic Goo: family 4 attack default
UPDATE `coa_pet_presentation` SET `visual_spell` = 48570, `ranged` = 0, `visual_mode` = 'melee'
WHERE `ability` = 369 AND `visual_spell` = 0;
-- XE-321 Boombot: family 9 self default
UPDATE `coa_pet_presentation` SET `visual_spell` = 55233, `ranged` = 0, `visual_mode` = 'self'
WHERE `ability` = 386 AND `visual_spell` = 0;
-- Tympanic Tantrum: Spell.dbc 62776 'Tympanic Tantrum'
UPDATE `coa_pet_presentation` SET `visual_spell` = 62776, `ranged` = 0, `visual_mode` = 'melee'
WHERE `ability` = 387 AND `visual_spell` = 0;
-- Demolish: Spell.dbc 34625 'Demolish'
UPDATE `coa_pet_presentation` SET `visual_spell` = 34625, `ranged` = 0, `visual_mode` = 'melee'
WHERE `ability` = 390 AND `visual_spell` = 0;
-- Shadowflame: Spell.dbc 47897 'Shadowflame'
UPDATE `coa_pet_presentation` SET `visual_spell` = 47897, `ranged` = 0, `visual_mode` = 'melee'
WHERE `ability` = 393 AND `visual_spell` = 0;
-- Lash: Spell.dbc 6607 'Lash'
UPDATE `coa_pet_presentation` SET `visual_spell` = 6607, `ranged` = 0, `visual_mode` = 'melee'
WHERE `ability` = 394 AND `visual_spell` = 0;
-- Soothing Mists: family 6 self default
UPDATE `coa_pet_presentation` SET `visual_spell` = 55459, `ranged` = 0, `visual_mode` = 'self'
WHERE `ability` = 396 AND `visual_spell` = 0;
-- Stun Seed: family 6 attack default
UPDATE `coa_pet_presentation` SET `visual_spell` = 49271, `ranged` = 1, `visual_mode` = 'ranged'
WHERE `ability` = 402 AND `visual_spell` = 0;
-- Immolation: Spell.dbc 12744 'Immolation'
UPDATE `coa_pet_presentation` SET `visual_spell` = 12744, `ranged` = 0, `visual_mode` = 'self'
WHERE `ability` = 409 AND `visual_spell` = 0;
-- Frost Shock: Spell.dbc 8056 'Frost Shock'
UPDATE `coa_pet_presentation` SET `visual_spell` = 8056, `ranged` = 1, `visual_mode` = 'ranged'
WHERE `ability` = 416 AND `visual_spell` = 0;
-- Jadeskin: family 5 self default
UPDATE `coa_pet_presentation` SET `visual_spell` = 22845, `ranged` = 0, `visual_mode` = 'self'
WHERE `ability` = 431 AND `visual_spell` = 0;
-- Evanescence: family 5 self default
UPDATE `coa_pet_presentation` SET `visual_spell` = 22845, `ranged` = 0, `visual_mode` = 'self'
WHERE `ability` = 440 AND `visual_spell` = 0;
-- Broom: family 0 attack default
UPDATE `coa_pet_presentation` SET `visual_spell` = 11578, `ranged` = 1, `visual_mode` = 'ranged'
WHERE `ability` = 452 AND `visual_spell` = 0;
-- Sandstorm: Spell.dbc 304146 'Sandstorm'
UPDATE `coa_pet_presentation` SET `visual_spell` = 304146, `ranged` = 1, `visual_mode` = 'ranged'
WHERE `ability` = 453 AND `visual_spell` = 0;
-- Sweep: Spell.dbc 26103 'Sweep'
UPDATE `coa_pet_presentation` SET `visual_spell` = 26103, `ranged` = 0, `visual_mode` = 'melee'
WHERE `ability` = 457 AND `visual_spell` = 0;
-- Illuminate: family 5 attack default
UPDATE `coa_pet_presentation` SET `visual_spell` = 64382, `ranged` = 1, `visual_mode` = 'ranged'
WHERE `ability` = 460 AND `visual_spell` = 0;
-- Light: Spell.dbc 975161 'Light'
UPDATE `coa_pet_presentation` SET `visual_spell` = 975161, `ranged` = 0, `visual_mode` = 'melee'
WHERE `ability` = 461 AND `visual_spell` = 0;
-- Agony: family 3 attack default
UPDATE `coa_pet_presentation` SET `visual_spell` = 47468, `ranged` = 0, `visual_mode` = 'melee'
WHERE `ability` = 468 AND `visual_spell` = 0;
-- Blast of Hatred: family 5 attack default
UPDATE `coa_pet_presentation` SET `visual_spell` = 64382, `ranged` = 1, `visual_mode` = 'ranged'
WHERE `ability` = 472 AND `visual_spell` = 0;
-- Magic Hat: family 5 attack default
UPDATE `coa_pet_presentation` SET `visual_spell` = 64382, `ranged` = 1, `visual_mode` = 'ranged'
WHERE `ability` = 478 AND `visual_spell` = 0;
-- Laser: family 5 attack default
UPDATE `coa_pet_presentation` SET `visual_spell` = 64382, `ranged` = 1, `visual_mode` = 'ranged'
WHERE `ability` = 482 AND `visual_spell` = 0;
-- Amplify Magic: Spell.dbc 1008 'Amplify Magic'
UPDATE `coa_pet_presentation` SET `visual_spell` = 1008, `ranged` = 0, `visual_mode` = 'self'
WHERE `ability` = 488 AND `visual_spell` = 0;
-- Flame Breath: Spell.dbc 8873 'Flame Breath'
UPDATE `coa_pet_presentation` SET `visual_spell` = 8873, `ranged` = 0, `visual_mode` = 'melee'
WHERE `ability` = 501 AND `visual_spell` = 0;
-- Alpha Strike: family 2 attack default
UPDATE `coa_pet_presentation` SET `visual_spell` = 52474, `ranged` = 0, `visual_mode` = 'melee'
WHERE `ability` = 504 AND `visual_spell` = 0;
-- Moth Balls: family 2 attack default
UPDATE `coa_pet_presentation` SET `visual_spell` = 52474, `ranged` = 0, `visual_mode` = 'melee'
WHERE `ability` = 507 AND `visual_spell` = 0;
-- Moth Dust: family 2 attack default
UPDATE `coa_pet_presentation` SET `visual_spell` = 52474, `ranged` = 0, `visual_mode` = 'melee'
WHERE `ability` = 508 AND `visual_spell` = 0;
-- Whirlpool: Spell.dbc 526362 'Whirlpool'
UPDATE `coa_pet_presentation` SET `visual_spell` = 526362, `ranged` = 1, `visual_mode` = 'ranged'
WHERE `ability` = 513 AND `visual_spell` = 0;
-- Apocalypse: Spell.dbc 53210 'Apocalypse'
UPDATE `coa_pet_presentation` SET `visual_spell` = 53210, `ranged` = 0, `visual_mode` = 'melee'
WHERE `ability` = 519 AND `visual_spell` = 0;
-- Hawk Eye: family 2 self default
UPDATE `coa_pet_presentation` SET `visual_spell` = 22845, `ranged` = 0, `visual_mode` = 'self'
WHERE `ability` = 521 AND `visual_spell` = 0;
-- Belly Slide: family 6 attack default
UPDATE `coa_pet_presentation` SET `visual_spell` = 49271, `ranged` = 1, `visual_mode` = 'ranged'
WHERE `ability` = 529 AND `visual_spell` = 0;
-- Rebuild: Spell.dbc 10345 'Rebuild'
UPDATE `coa_pet_presentation` SET `visual_spell` = 10345, `ranged` = 0, `visual_mode` = 'self'
WHERE `ability` = 533 AND `visual_spell` = 0;
-- Feign Death: Spell.dbc 5384 'Feign Death'
UPDATE `coa_pet_presentation` SET `visual_spell` = 5384, `ranged` = 0, `visual_mode` = 'self'
WHERE `ability` = 568 AND `visual_spell` = 0;
-- Crystal Prison: Spell.dbc 23015 'Crystal Prison'
UPDATE `coa_pet_presentation` SET `visual_spell` = 23015, `ranged` = 1, `visual_mode` = 'ranged'
WHERE `ability` = 569 AND `visual_spell` = 0;
-- Nature's Ward: family 6 self default
UPDATE `coa_pet_presentation` SET `visual_spell` = 55459, `ranged` = 0, `visual_mode` = 'self'
WHERE `ability` = 574 AND `visual_spell` = 0;
-- Gobble Strike: family 4 attack default
UPDATE `coa_pet_presentation` SET `visual_spell` = 48570, `ranged` = 0, `visual_mode` = 'melee'
WHERE `ability` = 579 AND `visual_spell` = 0;
-- Wild Magic: Spell.dbc 44978 'Wild Magic'
UPDATE `coa_pet_presentation` SET `visual_spell` = 44978, `ranged` = 0, `visual_mode` = 'melee'
WHERE `ability` = 592 AND `visual_spell` = 0;
-- Emerald Presence: family 1 self default
UPDATE `coa_pet_presentation` SET `visual_spell` = 22845, `ranged` = 0, `visual_mode` = 'self'
WHERE `ability` = 597 AND `visual_spell` = 0;
-- Elementium Bolt: family 1 attack default
UPDATE `coa_pet_presentation` SET `visual_spell` = 48570, `ranged` = 0, `visual_mode` = 'melee'
WHERE `ability` = 606 AND `visual_spell` = 0;
-- Cataclysm: Spell.dbc 50980 'Cataclysm'
UPDATE `coa_pet_presentation` SET `visual_spell` = 50980, `ranged` = 0, `visual_mode` = 'melee'
WHERE `ability` = 607 AND `visual_spell` = 0;
-- Competitive Spirit: family 5 attack default
UPDATE `coa_pet_presentation` SET `visual_spell` = 64382, `ranged` = 1, `visual_mode` = 'ranged'
WHERE `ability` = 614 AND `visual_spell` = 0;
-- Spark: Spell.dbc 21027 'Spark'
UPDATE `coa_pet_presentation` SET `visual_spell` = 21027, `ranged` = 1, `visual_mode` = 'ranged'
WHERE `ability` = 617 AND `visual_spell` = 0;
-- Ice Tomb: Spell.dbc 16869 'Ice Tomb'
UPDATE `coa_pet_presentation` SET `visual_spell` = 16869, `ranged` = 1, `visual_mode` = 'ranged'
WHERE `ability` = 624 AND `visual_spell` = 0;
-- Poisoned Branch: family 6 attack default
UPDATE `coa_pet_presentation` SET `visual_spell` = 49271, `ranged` = 1, `visual_mode` = 'ranged'
WHERE `ability` = 630 AND `visual_spell` = 0;
-- Minefield: family 9 attack default
UPDATE `coa_pet_presentation` SET `visual_spell` = 64382, `ranged` = 1, `visual_mode` = 'ranged'
WHERE `ability` = 634 AND `visual_spell` = 0;
-- Sticky Grenade: family 9 attack default
UPDATE `coa_pet_presentation` SET `visual_spell` = 64382, `ranged` = 1, `visual_mode` = 'ranged'
WHERE `ability` = 636 AND `visual_spell` = 0;
-- Egg Barrage: family 4 attack default
UPDATE `coa_pet_presentation` SET `visual_spell` = 48570, `ranged` = 0, `visual_mode` = 'melee'
WHERE `ability` = 642 AND `visual_spell` = 0;
-- Quake: Spell.dbc 26093 'Quake'
UPDATE `coa_pet_presentation` SET `visual_spell` = 26093, `ranged` = 0, `visual_mode` = 'melee'
WHERE `ability` = 644 AND `visual_spell` = 0;
-- Launch: Spell.dbc 16716 'Launch'
UPDATE `coa_pet_presentation` SET `visual_spell` = 16716, `ranged` = 1, `visual_mode` = 'ranged'
WHERE `ability` = 645 AND `visual_spell` = 0;
-- Bombing Run: Spell.dbc 41076 'Bombing Run'
UPDATE `coa_pet_presentation` SET `visual_spell` = 41076, `ranged` = 1, `visual_mode` = 'ranged'
WHERE `ability` = 647 AND `visual_spell` = 0;
-- Whirlwind: Spell.dbc 1680 'Whirlwind'
UPDATE `coa_pet_presentation` SET `visual_spell` = 1680, `ranged` = 0, `visual_mode` = 'self'
WHERE `ability` = 741 AND `visual_spell` = 0;
-- Creeping Fungus: family 3 attack default
UPDATE `coa_pet_presentation` SET `visual_spell` = 47468, `ranged` = 0, `visual_mode` = 'melee'
WHERE `ability` = 743 AND `visual_spell` = 0;
-- Leech Seed: family 6 attack default
UPDATE `coa_pet_presentation` SET `visual_spell` = 49271, `ranged` = 1, `visual_mode` = 'ranged'
WHERE `ability` = 745 AND `visual_spell` = 0;
-- Spore Shrooms: family 6 attack default
UPDATE `coa_pet_presentation` SET `visual_spell` = 49271, `ranged` = 1, `visual_mode` = 'ranged'
WHERE `ability` = 746 AND `visual_spell` = 0;
-- Soul Ward: family 0 self default
UPDATE `coa_pet_presentation` SET `visual_spell` = 55459, `ranged` = 0, `visual_mode` = 'self'
WHERE `ability` = 751 AND `visual_spell` = 0;
-- Screeching Gears: family 9 attack default
UPDATE `coa_pet_presentation` SET `visual_spell` = 64382, `ranged` = 1, `visual_mode` = 'ranged'
WHERE `ability` = 754 AND `visual_spell` = 0;
-- Lucky Dance: family 4 self default
UPDATE `coa_pet_presentation` SET `visual_spell` = 22845, `ranged` = 0, `visual_mode` = 'self'
WHERE `ability` = 757 AND `visual_spell` = 0;
-- Shield Block: Spell.dbc 2565 'Shield Block'
UPDATE `coa_pet_presentation` SET `visual_spell` = 2565, `ranged` = 0, `visual_mode` = 'self'
WHERE `ability` = 760 AND `visual_spell` = 0;
-- Bow Shot: family 0 attack default
UPDATE `coa_pet_presentation` SET `visual_spell` = 11578, `ranged` = 1, `visual_mode` = 'ranged'
WHERE `ability` = 771 AND `visual_spell` = 0;
-- Lovestruck: family 0 attack default
UPDATE `coa_pet_presentation` SET `visual_spell` = 11578, `ranged` = 1, `visual_mode` = 'ranged'
WHERE `ability` = 772 AND `visual_spell` = 0;
-- Shot Through The Heart: family 0 attack default
UPDATE `coa_pet_presentation` SET `visual_spell` = 11578, `ranged` = 1, `visual_mode` = 'ranged'
WHERE `ability` = 773 AND `visual_spell` = 0;
-- Rapid Fire: Spell.dbc 3045 'Rapid Fire'
UPDATE `coa_pet_presentation` SET `visual_spell` = 3045, `ranged` = 0, `visual_mode` = 'melee'
WHERE `ability` = 774 AND `visual_spell` = 0;
-- Perfumed Arrow: family 0 attack default
UPDATE `coa_pet_presentation` SET `visual_spell` = 11578, `ranged` = 1, `visual_mode` = 'ranged'
WHERE `ability` = 775 AND `visual_spell` = 0;
-- Love Potion: family 0 self default
UPDATE `coa_pet_presentation` SET `visual_spell` = 55459, `ranged` = 0, `visual_mode` = 'self'
WHERE `ability` = 776 AND `visual_spell` = 0;
-- Thunderbolt: Spell.dbc 52905 'Thunderbolt'
UPDATE `coa_pet_presentation` SET `visual_spell` = 52905, `ranged` = 0, `visual_mode` = 'self'
WHERE `ability` = 779 AND `visual_spell` = 0;
-- Shriek: Spell.dbc 2100095 'Shriek'
UPDATE `coa_pet_presentation` SET `visual_spell` = 2100095, `ranged` = 1, `visual_mode` = 'ranged'
WHERE `ability` = 784 AND `visual_spell` = 0;
-- Gauss Rifle: family 0 attack default
UPDATE `coa_pet_presentation` SET `visual_spell` = 11578, `ranged` = 1, `visual_mode` = 'ranged'
WHERE `ability` = 788 AND `visual_spell` = 0;
-- U-238 Rounds: family 9 attack default
UPDATE `coa_pet_presentation` SET `visual_spell` = 64382, `ranged` = 1, `visual_mode` = 'ranged'
WHERE `ability` = 789 AND `visual_spell` = 0;
-- Stimpack: family 5 self default
UPDATE `coa_pet_presentation` SET `visual_spell` = 22845, `ranged` = 0, `visual_mode` = 'self'
WHERE `ability` = 791 AND `visual_spell` = 0;
-- Dark Rebirth: Spell.dbc 965055 'Dark Rebirth'
UPDATE `coa_pet_presentation` SET `visual_spell` = 965055, `ranged` = 0, `visual_mode` = 'self'
WHERE `ability` = 795 AND `visual_spell` = 0;
-- Eggnog: family 0 attack default
UPDATE `coa_pet_presentation` SET `visual_spell` = 11578, `ranged` = 1, `visual_mode` = 'ranged'
WHERE `ability` = 835 AND `visual_spell` = 0;
-- Baneling Burst: family 5 attack default
UPDATE `coa_pet_presentation` SET `visual_spell` = 64382, `ranged` = 1, `visual_mode` = 'ranged'
WHERE `ability` = 836 AND `visual_spell` = 0;
-- Centrifugal Hooks: family 5 attack default
UPDATE `coa_pet_presentation` SET `visual_spell` = 64382, `ranged` = 1, `visual_mode` = 'ranged'
WHERE `ability` = 838 AND `visual_spell` = 0;
-- Vicious Streak: family 4 attack default
UPDATE `coa_pet_presentation` SET `visual_spell` = 48570, `ranged` = 0, `visual_mode` = 'melee'
WHERE `ability` = 851 AND `visual_spell` = 0;
-- Flamethrower: Spell.dbc 25029 'Flamethrower'
UPDATE `coa_pet_presentation` SET `visual_spell` = 25029, `ranged` = 0, `visual_mode` = 'melee'
WHERE `ability` = 860 AND `visual_spell` = 0;
-- Darkmoon Curse: family 5 attack default
UPDATE `coa_pet_presentation` SET `visual_spell` = 64382, `ranged` = 1, `visual_mode` = 'ranged'
WHERE `ability` = 869 AND `visual_spell` = 0;
-- High Fiber: family 0 attack default
UPDATE `coa_pet_presentation` SET `visual_spell` = 11578, `ranged` = 1, `visual_mode` = 'ranged'
WHERE `ability` = 941 AND `visual_spell` = 0;
-- Frying Pan: family 9 attack default
UPDATE `coa_pet_presentation` SET `visual_spell` = 64382, `ranged` = 1, `visual_mode` = 'ranged'
WHERE `ability` = 942 AND `visual_spell` = 0;
-- Chop: Spell.dbc 43410 'Chop'
UPDATE `coa_pet_presentation` SET `visual_spell` = 43410, `ranged` = 0, `visual_mode` = 'melee'
WHERE `ability` = 943 AND `visual_spell` = 0;
-- Ironbark: family 6 attack default
UPDATE `coa_pet_presentation` SET `visual_spell` = 49271, `ranged` = 1, `visual_mode` = 'ranged'
WHERE `ability` = 962 AND `visual_spell` = 0;
-- Fire Quills: family 6 attack default
UPDATE `coa_pet_presentation` SET `visual_spell` = 49271, `ranged` = 1, `visual_mode` = 'ranged'
WHERE `ability` = 1027 AND `visual_spell` = 0;
-- Macabre Maraca: family 0 attack default
UPDATE `coa_pet_presentation` SET `visual_spell` = 11578, `ranged` = 1, `visual_mode` = 'ranged'
WHERE `ability` = 1094 AND `visual_spell` = 0;
