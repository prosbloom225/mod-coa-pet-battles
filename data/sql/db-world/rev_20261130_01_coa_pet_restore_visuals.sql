-- Battle pet presentations that rev_20261130_00 left without a visual take the presentation most often used for
-- the same ability elsewhere: its visual spell, range, visual mode, pre-spell, hop and damage flag.
DROP TEMPORARY TABLE IF EXISTS `coa_pet_visual_uses`;
CREATE TEMPORARY TABLE `coa_pet_visual_uses` ENGINE=InnoDB AS
SELECT `ability`, `visual_spell`,
       COUNT(*) AS `uses`,
       MIN(`species` * 256 + `slot` * 16 + `option`) AS `source_option`
FROM `coa_pet_presentation`
WHERE `visual_spell` <> 0
GROUP BY `ability`, `visual_spell`;

DROP TEMPORARY TABLE IF EXISTS `coa_pet_visual_source`;
CREATE TEMPORARY TABLE `coa_pet_visual_source` ENGINE=InnoDB AS
SELECT `p`.`ability`, `p`.`visual_spell`, `p`.`ranged`, `p`.`visual_mode`, `p`.`pre_spell`, `p`.`hop`,
       `p`.`spell_deals_damage`
FROM `coa_pet_presentation` `p`
JOIN (
    SELECT `ability`, `source_option`
    FROM (
        SELECT `ability`, `source_option`,
               ROW_NUMBER() OVER (PARTITION BY `ability` ORDER BY `uses` DESC, `visual_spell`) AS `rank_in_ability`
        FROM `coa_pet_visual_uses`
    ) `ranked`
    WHERE `rank_in_ability` = 1
) `s` ON `s`.`ability` = `p`.`ability`
    AND `s`.`source_option` = `p`.`species` * 256 + `p`.`slot` * 16 + `p`.`option`;

UPDATE `coa_pet_presentation` `p`
JOIN `coa_pet_visual_source` `v` ON `v`.`ability` = `p`.`ability`
SET `p`.`visual_spell` = `v`.`visual_spell`,
    `p`.`ranged` = `v`.`ranged`,
    `p`.`visual_mode` = `v`.`visual_mode`,
    `p`.`pre_spell` = `v`.`pre_spell`,
    `p`.`hop` = `v`.`hop`,
    `p`.`spell_deals_damage` = `v`.`spell_deals_damage`
WHERE `p`.`visual_spell` = 0;

DROP TEMPORARY TABLE `coa_pet_visual_source`;
DROP TEMPORARY TABLE `coa_pet_visual_uses`;
