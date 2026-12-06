DROP TABLE IF EXISTS `coa_pet_boss_spawn`;
CREATE TABLE `coa_pet_boss_spawn` (
  `instance_id` INT UNSIGNED NOT NULL,
  `boss_entry` INT UNSIGNED NOT NULL,
  `map` SMALLINT UNSIGNED NOT NULL,
  `x` FLOAT NOT NULL,
  `y` FLOAT NOT NULL,
  `z` FLOAT NOT NULL,
  `o` FLOAT NOT NULL,
  `state` TINYINT UNSIGNED NOT NULL DEFAULT 0,
  PRIMARY KEY (`instance_id`, `boss_entry`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

DROP TABLE IF EXISTS `coa_pet_boss_victory`;
CREATE TABLE `coa_pet_boss_victory` (
  `account` INT UNSIGNED NOT NULL,
  `boss_entry` INT UNSIGNED NOT NULL,
  `wins` INT UNSIGNED NOT NULL DEFAULT 0,
  `first_win` INT UNSIGNED NOT NULL DEFAULT 0,
  `last_win` INT UNSIGNED NOT NULL DEFAULT 0,
  PRIMARY KEY (`account`, `boss_entry`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;
