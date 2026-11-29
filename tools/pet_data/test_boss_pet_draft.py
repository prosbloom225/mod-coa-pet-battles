import sys
import unittest
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))

import boss_pet_draft as draft


def spell(spell_id, name, *effects, duration=0, icon=1):
    record = {'id': spell_id, 'name': name, 'duration_ms': duration, 'icon': icon, 'effects': []}
    for effect, aura, target, trigger, amplitude in effects:
        record['effects'].append({'effect': effect, 'aura': aura, 'target': target, 'trigger': trigger,
                                  'amplitude': amplitude})
    return record


SPELLS = {
    10: spell(10, 'Shadow Bolt', ('SPELL_EFFECT_DUMMY', '', 'TARGET_UNIT_TARGET_ENEMY', 0, 0)),
    11: spell(11, 'Shadow Bolt Damage', ('SPELL_EFFECT_SCHOOL_DAMAGE', '', 'TARGET_UNIT_TARGET_ENEMY', 0, 0)),
    12: spell(12, 'Shadow Bolt Effect', ('SPELL_EFFECT_DUMMY', '', 'TARGET_UNIT_TARGET_ENEMY', 0, 0)),
    20: spell(20, 'Impending Doom', ('SPELL_EFFECT_APPLY_AURA', 'SPELL_AURA_PERIODIC_TRIGGER_SPELL_WITH_VALUE',
                                     'TARGET_UNIT_SRC_AREA_ENEMY', 21, 10000), duration=10000),
    21: spell(21, 'Impending Doom Damage', ('SPELL_EFFECT_SCHOOL_DAMAGE', '', 'TARGET_UNIT_TARGET_ENEMY', 0, 0)),
    30: spell(30, 'Weaken', ('SPELL_EFFECT_APPLY_AURA', 'SPELL_AURA_MOD_DAMAGE_PERCENT_DONE',
                             'TARGET_UNIT_TARGET_ENEMY', 0, 0), duration=20000),
    31: spell(31, 'Harden', ('SPELL_EFFECT_APPLY_AURA', 'SPELL_AURA_MOD_DAMAGE_PERCENT_TAKEN',
                             'TARGET_UNIT_CASTER', 0, 0), duration=20000),
    40: spell(40, 'Burn', ('SPELL_EFFECT_APPLY_AURA', 'SPELL_AURA_PERIODIC_DAMAGE', 'TARGET_UNIT_TARGET_ENEMY', 0,
                           3000), duration=12000),
    50: spell(50, 'Bash', ('SPELL_EFFECT_APPLY_AURA', 'SPELL_AURA_MOD_STUN', 'TARGET_UNIT_TARGET_ENEMY', 0, 0),
              duration=3000),
    60: spell(60, 'Mend', ('SPELL_EFFECT_HEAL', '', 'TARGET_UNIT_CASTER', 0, 0)),
    70: spell(70, 'Cleave', ('SPELL_EFFECT_WEAPON_PERCENT_DAMAGE', '', 'TARGET_UNIT_TARGET_ENEMY', 0, 0)),
}


def lookup(spell_id):
    return SPELLS.get(spell_id)


def pet_data():
    return {
        'coa_pet_ability': [
            [1, 'Claw', 7, 0, 'Claws the enemy.', 0],
            [2, 'Shadow Slash', 5, 0, 'Deals Shadow damage.', 0],
            [3, 'Weakening Howl', 7, 3, 'Reduces damage dealt.', 0],
            [4, 'Weakened', 7, 0, '', 0],
            [5, 'Healing Wave', 6, 3, 'Heals the user.', 0],
            [6, 'Doom Mark', 5, 4, 'Deals damage after 3 rounds.', 0],
            [7, 'Doomed', 5, 0, '', 0],
            [8, 'Stun Strike', 7, 4, 'Stuns the target.', 0],
            [9, 'Stunned', 7, 0, '', 0],
        ],
        'coa_pet_ability_turn': [
            [1, 1, 0, 255], [2, 1, 0, 255], [3, 1, 0, 255], [5, 1, 0, 255], [6, 1, 0, 255], [7, 1, 0, 3],
            [8, 1, 0, 255],
        ],
        'coa_pet_ability_effect': [
            [1, 1, 1, 24, 0, 20, 100, 0, 0, 0, 0],
            [2, 1, 1, 24, 0, 22, 95, 0, 0, 0, 0],
            [3, 1, 1, 26, 4, 0, 100, 3, 0, 0, 0],
            [5, 1, 1, 27, 0, 30, 100, 0, 0, 0, 0],
            [6, 1, 1, 26, 7, 0, 100, 3, 0, 0, 0],
            [7, 1, 1, 24, 0, 40, 100, 0, 0, 0, 0],
            [8, 1, 1, 24, 0, 10, 100, 0, 0, 0, 0],
            [8, 1, 2, 26, 9, 0, 100, 1, 0, 0, 0],
        ],
        'coa_pet_aura_state': [[4, 'Mod_DamageDealtPercent', -25], [9, 'Mechanic_IsStunned', 1]],
        'coa_pet_kit_ability': [[100, 0, 1, 1], [101, 0, 1, 1], [102, 0, 1, 2], [103, 1, 2, 3]],
        'coa_pet_presentation': [
            [10, 0, 1, 1, 2, 'Shadow Slash', 'Shadow Slash', 'Icon_A', '[StandardDamage(1,1)] Shadow.', 500, 1,
             'ranged', 0, 0, 1, 0],
            [11, 1, 1, 2, 6, 'Doom Mark', 'Doom Mark', 'Icon_B', 'Doom in [duration(1,1)] rounds.', 600, 1,
             'ranged', 0, 0, 0, 0],
        ],
    }


class FamilyTest(unittest.TestCase):
    def test_family_map(self):
        self.assertEqual(draft.family_for_creature_type(7), ('Humanoid', 0))
        self.assertEqual(draft.family_for_creature_type(2), ('Dragonkin', 1))
        self.assertEqual(draft.family_for_creature_type(1), ('Beast', 7))
        self.assertEqual(draft.family_for_creature_type(4), ('Elemental', 6))
        self.assertEqual(draft.family_for_creature_type(6), ('Undead', 3))
        self.assertEqual(draft.family_for_creature_type(8), ('Critter', 4))
        self.assertEqual(draft.family_for_creature_type(9), ('Mechanical', 9))
        self.assertIsNone(draft.family_for_creature_type(3))
        self.assertIsNone(draft.family_for_creature_type(5))
        self.assertIsNone(draft.family_for_creature_type(10))


class StatTest(unittest.TestCase):
    def peers(self):
        return [draft.BossStats(1000, 20, 2000), draft.BossStats(2000, 10, 2000), draft.BossStats(3000, 30, 1000)]

    def test_stat_strongest_gets_full_budget(self):
        peers = self.peers()
        power, speed, stamina = draft.stat_modifiers(peers[2], peers)
        self.assertAlmostEqual(power + speed + stamina, 2000, delta=2)

    def test_stat_weaker_boss_smaller_total(self):
        peers = self.peers()
        power, speed, stamina = draft.stat_modifiers(peers[0], peers)
        self.assertAlmostEqual(power + speed + stamina, round(2000 * 1000 / 3000), delta=2)
        self.assertEqual((power, speed, stamina), (296, 222, 148))

    def test_stat_split_follows_ratios(self):
        peers = self.peers()
        power, speed, stamina = draft.stat_modifiers(peers[1], peers)
        self.assertLess(power, stamina)
        self.assertEqual(speed, round(2000 * 2000 / 3000 * 0.75 / (0.5 + 0.75 + 1.0)))

    def test_stat_boss_above_every_peer_keeps_full_budget(self):
        peers = self.peers()
        power, speed, stamina = draft.stat_modifiers(draft.BossStats(7000, 16, 2000), peers)
        self.assertAlmostEqual(power + speed + stamina, 2000, delta=2)

    def test_stat_single_boss_even_split(self):
        boss = draft.BossStats(5000, 16, 2000)
        self.assertEqual(draft.stat_modifiers(boss, [boss]), (667, 667, 667))
        self.assertEqual(draft.stat_modifiers(boss, []), (667, 667, 667))


class SpellTest(unittest.TestCase):
    def test_schedule_spells_d0(self):
        schedule = [
            {'idx': 1, 'spell': 10, 'effect': 12, 'first_ms': 5000, 'period_ms': 8000, 'hp_pct': 0, 'target': 1},
            {'idx': 2, 'spell': 20, 'effect': 0, 'first_ms': 7000, 'period_ms': 20000, 'hp_pct': 0, 'target': 3},
        ]
        uses = draft.boss_spells(schedule, {12: 11}, lookup)
        self.assertEqual([use.spell for use in uses], [10, 20])
        self.assertEqual(uses[0].period_ms, 8000)
        self.assertEqual(uses[0].kind, 'direct_damage')
        self.assertEqual(uses[0].followed, [10, 12, 11])
        self.assertEqual(uses[1].kind, 'delayed_damage')

    def test_dummy_followed_to_effect(self):
        self.assertEqual(draft.classify(10, None, {12: 11}, lookup)[0], 'unknown')
        kind, chain = draft.classify(10, 12, {12: 11}, lookup)
        self.assertEqual(kind, 'direct_damage')
        self.assertEqual(chain, [10, 12, 11])

    def test_classify_kinds(self):
        self.assertEqual(draft.classify(30, None, {}, lookup)[0], 'debuff')
        self.assertEqual(draft.classify(31, None, {}, lookup)[0], 'buff')
        self.assertEqual(draft.classify(40, None, {}, lookup)[0], 'periodic_damage')
        self.assertEqual(draft.classify(50, None, {}, lookup)[0], 'control')
        self.assertEqual(draft.classify(60, None, {}, lookup)[0], 'heal')
        self.assertEqual(draft.classify(70, None, {}, lookup)[0], 'direct_damage')
        self.assertEqual(draft.classify(999, None, {}, lookup)[0], 'unknown')


class CandidateTest(unittest.TestCase):
    def test_closest_ability_same_property(self):
        candidates = draft.closest_abilities('direct_damage', pet_data())
        self.assertEqual([c.ability for c in candidates][:2], [1, 2])
        self.assertNotIn(8, [c.ability for c in candidates])

    def test_closest_ability_kinds(self):
        data = pet_data()
        self.assertEqual([c.ability for c in draft.closest_abilities('debuff', data)], [3])
        self.assertEqual([c.ability for c in draft.closest_abilities('delayed_damage', data)], [6])
        self.assertEqual([c.ability for c in draft.closest_abilities('control', data)], [8])
        self.assertEqual([c.ability for c in draft.closest_abilities('heal', data)], [5])

    def test_candidate_limit(self):
        self.assertLessEqual(len(draft.closest_abilities('direct_damage', pet_data(), limit=1)), 1)


class SqlTest(unittest.TestCase):
    def boss_draft(self, entry=12118):
        return {
            'boss': {'entry': entry, 'name': 'Lucifron', 'map': 409, 'encounter': 0},
            'family': ['Humanoid', 0],
            'stats': [300, 200, 500],
            'picks': [
                {'slot': 0, 'option': 1, 'spell': 10, 'name': 'Shadow Bolt', 'icon': 'Spell_Shadow_ShadowBolt',
                 'visual_spell': 11, 'source_ability': 2},
                {'slot': 1, 'option': 1, 'spell': 20, 'name': 'Impending Doom', 'icon': 'Spell_Shadow_NightOfTheDead',
                 'visual_spell': 21, 'source_ability': 6},
            ],
        }

    def test_sql_contains_boss_rows(self):
        sql = draft.write_sql(self.boss_draft(), pet_data(), ability_base=950000)
        self.assertIn('INSERT INTO `coa_pet_boss`', sql)
        self.assertIn('(12118, 12118, 409, 0, 25', sql)
        self.assertIn('INSERT INTO `coa_pet_species`', sql)
        self.assertIn("(950001, 'Shadow Bolt'", sql)
        self.assertIn('INSERT INTO `coa_pet_ability_effect`', sql)
        self.assertIn('(950001, 1, 1, 24, 0, 22, 95, 0, 0, 0, 0)', sql)
        self.assertNotIn('coa_pet_standin', sql)

    def test_sql_copies_aura_abilities(self):
        sql = draft.write_sql(self.boss_draft(), pet_data(), ability_base=950000)
        self.assertIn("(950002, 'Impending Doom'", sql)
        self.assertIn('(950002, 1, 1, 26, 7, 0, 100, 3, 0, 0, 0)', sql)

    def test_sql_presentation_copies_source_tooltip(self):
        sql = draft.write_sql(self.boss_draft(), pet_data(), ability_base=950000)
        self.assertIn("(12118, 0, 1, 1, 950001, 'Shadow Bolt', 'Shadow Slash', 'Spell_Shadow_ShadowBolt', "
                      "'[StandardDamage(1,1)] Shadow.', 11, 1, 'ranged', 0, 0, 1, 0)", sql)
        self.assertIn('INSERT INTO `coa_pet_kit` (`id`, `name`, `family`, `power`, `speed`, `stamina`) VALUES\n'
                      "(950000, 'Lucifron', 0, 300, 200, 500);", sql)
        self.assertIn('(950000, 0, 1, 950001)', sql)
        self.assertIn('(950000, 1, 2, 950002)', sql)

    def test_sql_pick_overrides_presentation_mode(self):
        boss = self.boss_draft()
        boss['picks'][0]['ranged'] = 0
        boss['picks'][0]['visual_mode'] = 'melee'
        sql = draft.write_sql(boss, pet_data(), ability_base=950000)
        self.assertIn("'[StandardDamage(1,1)] Shadow.', 11, 0, 'melee', 0, 0, 1, 0)", sql)

    def test_sql_tooltip_replace_keeps_numbers(self):
        boss = self.boss_draft()
        boss['picks'][0]['tooltip_replace'] = [['Shadow.', 'Fire.']]
        sql = draft.write_sql(boss, pet_data(), ability_base=950000)
        self.assertIn("'[StandardDamage(1,1)] Fire.', 11,", sql)

    def test_sql_tooltip_replace_refuses_missing_text(self):
        boss = self.boss_draft()
        boss['picks'][0]['tooltip_replace'] = [['Frost', 'Fire']]
        with self.assertRaises(SystemExit):
            draft.write_sql(boss, pet_data(), ability_base=950000)

    def test_sql_standin_above_49999(self):
        sql = draft.write_sql(self.boss_draft(entry=60000), pet_data(), ability_base=950000, explicit_standin=9850100)
        self.assertIn('INSERT INTO `coa_pet_standin` (`species`, `entry`) VALUES\n(60000, 9850100);', sql)

    def test_sql_stand_in_touches_only_its_entry(self):
        sql = draft.write_sql(self.boss_draft(), pet_data(), ability_base=950000,
                              template_columns=['entry', 'name', 'faction', 'ScriptName'])
        self.assertNotIn('DELETE FROM `creature_template` ', sql)
        self.assertIn('SELECT 9812118 AS `entry`, `src`.`name` AS `name`, 35 AS `faction`', sql)
        self.assertIn('WHERE `src`.`entry` = 12118) AS `coa_new`\nON DUPLICATE KEY UPDATE `name` = `coa_new`.`name`', sql)
        self.assertIn('DELETE FROM `creature_template_model` WHERE `CreatureID` = 9812118;', sql)
        self.assertNotIn('BETWEEN', sql)

    def test_sql_no_reward_rows(self):
        sql = draft.write_sql(self.boss_draft(), pet_data(), ability_base=950000)
        self.assertNotIn('375250', sql)
        for table in ('creature_loot_template', 'item_template', 'reference_loot_template', 'player_currency'):
            self.assertNotIn(table, sql)


class DraftTest(unittest.TestCase):
    def facts(self, map_id):
        return {'boss': {'entry': 11502, 'name': 'Ragnaros', 'type': 4, 'damage': 20, 'attack_time': 2000,
                         'health': 900000, 'encounter': 7, 'map': map_id},
                'peers': [], 'schedule': [], 'damage_info': {}}

    def test_draft_needs_a_map(self):
        with self.assertRaises(SystemExit):
            draft.draft(self.facts(None), lookup, pet_data())

    def test_draft_map_override(self):
        self.assertEqual(draft.draft(self.facts(None), lookup, pet_data(), map_id=409)['boss']['map'], 409)
        self.assertEqual(draft.draft(self.facts(409), lookup, pet_data())['boss']['map'], 409)


class FixtureTest(unittest.TestCase):
    def test_fixture_rows_include_referenced_auras(self):
        lines = draft.fixture_lines(SqlTest().boss_draft(), pet_data(), ability_base=950000, known_abilities=set())
        tables = [line.split('\t')[0] for line in lines]
        self.assertIn('coa_pet_species\t12118\tLucifron\t950000\t0\t0\t0\t0\t1\tSpell_Shadow_ShadowBolt\t0.0', lines)
        self.assertIn('coa_pet_ability\t7\tDoomed\t5\t0\t\t0', lines)
        self.assertIn('coa_pet_ability_turn\t7\t1\t0\t3', lines)
        self.assertIn('coa_pet_ability_effect\t7\t1\t1\t24\t0\t40\t100\t0\t0\t0\t0', lines)
        self.assertNotIn('coa_pet_boss', tables)
        self.assertNotIn('coa_pet_standin', tables)

    def test_fixture_skips_known_abilities(self):
        lines = draft.fixture_lines(SqlTest().boss_draft(), pet_data(), ability_base=950000, known_abilities={7})
        self.assertFalse(any(line.startswith('coa_pet_ability_turn\t7\t') for line in lines))
        self.assertFalse(any(line.startswith('coa_pet_ability\t7\t') for line in lines))


if __name__ == '__main__':
    unittest.main()
