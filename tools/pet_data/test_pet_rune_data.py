import sys
import unittest
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[3]
sys.path.insert(0, str(HERE))

import sql_reader

WORLD = ROOT / 'data/sql/updates/pending_db_world'
SCHEMA = WORLD / 'rev_20261201_01_coa_pet_rune_schema.sql'
DATA = WORLD / 'rev_20261201_02_coa_pet_rune_data.sql'

HP_FLAT, HP_PCT, POW_FLAT, POW_PCT, DEF_FLAT, DEF_PCT, SPD, CRIT_RATE, CRIT_DMG, RES, ACC = range(1, 12)
FATAL, VIOLENT, NEMESIS, INTANGIBLE = 2, 15, 11, 23


def tables():
    return sql_reader.read([SCHEMA, DATA])


class RuneMainTest(unittest.TestCase):
    def setUp(self):
        self.main = {(row[0], row[1]): tuple(row[2:]) for row in tables()['coa_pet_rune_main']}

    def test_every_used_stat_has_six_grades(self):
        self.assertEqual(len(self.main), 60)
        self.assertNotIn((DEF_FLAT, 6), self.main)

    def test_six_star_pow_percent_is_in_tenths_of_a_percent(self):
        self.assertEqual(self.main[(POW_PCT, 6)][0], 40)
        self.assertAlmostEqual(self.main[(POW_PCT, 6)][1], 10.8, places=2)
        self.assertEqual(self.main[(POW_PCT, 6)][2], 227)

    def test_six_star_flat_curves_are_in_tenths_of_a_point(self):
        self.assertEqual(self.main[(HP_FLAT, 6)][2], 1337)
        self.assertEqual(self.main[(POW_FLAT, 6)][2], 196)
        self.assertEqual(self.main[(SPD, 6)][2], 385)

    def test_crit_rate_main_is_a_direct_percentage(self):
        self.assertEqual(self.main[(CRIT_RATE, 6)][2], 209)


class RuneSubTest(unittest.TestCase):
    def setUp(self):
        self.sub = {(row[0], row[1]): tuple(row[2:]) for row in tables()['coa_pet_rune_sub']}

    def test_every_used_stat_has_six_grades(self):
        self.assertEqual(len(self.sub), 60)

    def test_six_star_rolls(self):
        self.assertEqual(self.sub[(SPD, 6)], (37, 55))
        self.assertEqual(self.sub[(HP_FLAT, 6)], (123, 205))
        self.assertEqual(self.sub[(POW_PCT, 6)], (18, 29))

    def test_minimum_never_exceeds_maximum(self):
        for key, (low, high) in self.sub.items():
            self.assertTrue(1 <= low <= high, key)


class RuneSlotTest(unittest.TestCase):
    def setUp(self):
        self.slots = {}
        for slot, stat in tables()['coa_pet_rune_slot']:
            self.slots.setdefault(slot, []).append(stat)

    def test_fixed_slots(self):
        self.assertEqual(self.slots[1], [POW_FLAT])
        self.assertEqual(self.slots[3], [DEF_PCT])
        self.assertEqual(self.slots[5], [HP_FLAT])

    def test_flat_defense_is_gone(self):
        for stats in self.slots.values():
            self.assertNotIn(DEF_FLAT, stats)

    def test_even_slot_choices(self):
        self.assertIn(SPD, self.slots[2])
        self.assertIn(CRIT_RATE, self.slots[4])
        self.assertIn(CRIT_DMG, self.slots[4])
        self.assertIn(RES, self.slots[6])
        self.assertIn(ACC, self.slots[6])
        self.assertNotIn(SPD, self.slots[6])


class RuneSetTest(unittest.TestCase):
    def setUp(self):
        self.sets = {row[0]: row for row in tables()['coa_pet_rune_set']}

    def test_all_sets_present(self):
        self.assertEqual(sorted(self.sets), list(range(1, 24)))

    def test_fatal_is_four_pieces_of_attack(self):
        self.assertEqual(self.sets[FATAL][1:4], ['Fatal', 4, 'stat'])
        self.assertAlmostEqual(self.sets[FATAL][4], 12.6, places=2)

    def test_violent_and_nemesis_do_not_drop(self):
        self.assertEqual(self.sets[VIOLENT][7], 'none')
        self.assertEqual(self.sets[NEMESIS][7], 'none')

    def test_intangible_is_a_boss_wildcard(self):
        self.assertEqual(self.sets[INTANGIBLE][2:4], [1, 'wildcard'])
        self.assertEqual(self.sets[INTANGIBLE][7], 'boss')


class RuneDropTest(unittest.TestCase):
    def setUp(self):
        self.bands = tables()['coa_pet_rune_drop']

    def test_level_twenty_drops_five_and_six_stars(self):
        band = next(row for row in self.bands if row[0] == 20 and row[2] == 0)
        self.assertEqual(band[1:5], [25, 0, 5, 6])
        self.assertEqual(band[5:], [35, 30, 20, 11, 4])

    def test_bosses_drop_six_stars_of_rare_or_better(self):
        band = next(row for row in self.bands if row[2] == 1)
        self.assertEqual(band[3:5], [6, 6])
        self.assertEqual(band[5:], [0, 0, 40, 40, 20])

    def test_wild_bands_cover_levels_one_to_twenty_five(self):
        covered = sorted(level for row in self.bands if row[2] == 0 for level in range(row[0], row[1] + 1))
        self.assertEqual(covered, list(range(1, 26)))


if __name__ == '__main__':
    unittest.main()
