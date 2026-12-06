import struct
import sys
import tempfile
import unittest
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))

import pet_spells
import sql_reader
from client_dbc import Table

HEADER = struct.Struct('<4s4I')
VISUAL_SOURCE = 47471
VISUAL_CUES_PRE = 18000


def wdbc(name, records, fields, strings):
    block = b'UPDATE YOUR CLIENT!\0\0'
    offsets = {}
    for text in strings:
        offsets[text] = len(block)
        block += text.encode() + b'\0'
    body = b''.join(struct.pack(f'<{fields}I', *record(offsets)) for record in records)
    data = HEADER.pack(b'WDBC', len(records), fields, fields * 4, len(block)) + body + block
    return Table(name, data)


def icon_table(names):
    paths = [f'Interface\\Icons\\{name}' for name in names]
    records = [lambda offsets, index=index, path=path: (index + 1, offsets[path]) for index, path in enumerate(paths)]
    return wdbc('SpellIcon.dbc', records, 2, paths)


def spell_record(spell_id):
    def build(offsets):
        values = [0] * pet_spells.FIELDS
        values[pet_spells.ID] = spell_id
        values[pet_spells.ATTRIBUTES] = 0x10
        values[47] = struct.unpack('<I', struct.pack('<f', 20.0))[0]
        values[131], values[132], values[227] = 250, 251, 7
        values[pet_spells.NAME] = offsets['Execute']
        return values
    return build


def spell_table(ids):
    return wdbc('Spell.dbc', [spell_record(spell_id) for spell_id in ids], pet_spells.FIELDS, ['Execute'])


def presentation(ability, name, retail='', icon='Ability_Rip', visual=VISUAL_SOURCE):
    return {'ability': ability, 'name': name, 'retail_name': retail, 'icon': icon, 'visual_spell': visual}


ICONS = ['Ability_Rip', 'Ability_Bite', 'INV_Misc_Head_Human_01', 'Spell_Shadow_LifeDrain02',
         'Ability_Warrior_Revenge']
ABILITIES = {1: 7, 2: 7, 3: 8}
PRESENTATIONS = [
    presentation(1, 'Rip'),
    presentation(2, 'Rip', icon='Ability_Bite'),
    presentation(2, 'Rip'),
    presentation(3, 'Old Jet', retail='Water Jet', icon='Ability_Bite', visual=0),
]
BASE_HASH = 'ab' * 32


def generate(presentations=PRESENTATIONS, existing=None):
    keys = pet_spells.collect_keys(presentations, ABILITIES)
    assigned = pet_spells.assign_ids(keys, existing or {})
    rows = pet_spells.build_rows(assigned, presentations, ABILITIES,
                                 spell_table([VISUAL_SOURCE, *pet_spells.VISUAL_CUES]), icon_table(ICONS), BASE_HASH)
    return assigned, rows


def row_for(assigned, rows, key):
    return next(row for row in rows if row.values[pet_spells.ID] == assigned[key])


class PetSpellsTest(unittest.TestCase):

    def test_identity_per_display_name(self):
        assigned, rows = generate()
        identities = sorted(value for role, value in assigned if role == 'identity')
        self.assertEqual(identities, ['Rip', 'Water Jet'])
        rip = row_for(assigned, rows, ('identity', 'Rip'))
        self.assertEqual(rip.texts[0], 'Rip')
        self.assertEqual(rip.values[pet_spells.ICON], ICONS.index('Ability_Rip') + 1)
        self.assertEqual(rip.values[pet_spells.SCHOOL], 1)
        self.assertEqual(rip.values[pet_spells.ATTRIBUTES], 0)
        jet = row_for(assigned, rows, ('identity', 'Water Jet'))
        self.assertEqual(jet.values[pet_spells.SCHOOL], 16)
        self.assertEqual(jet.values[pet_spells.DEFENSE], 1)

    def test_art_copy_keeps_art_and_hides(self):
        assigned, rows = generate()
        art = row_for(assigned, rows, ('art', str(VISUAL_SOURCE)))
        source = spell_record(0)({'Execute': 0})
        for index in pet_spells.ART_FIELDS:
            self.assertEqual(art.values[index], source[index], index)
        self.assertEqual(art.values[pet_spells.ATTRIBUTES], 0x180)
        self.assertEqual(art.values[pet_spells.EFFECT], pet_spells.APPLY_AURA)
        self.assertEqual(art.values[pet_spells.AURA], pet_spells.DUMMY_AURA)
        self.assertEqual(art.values[pet_spells.EQUIPPED_CLASS], 0xFFFFFFFF)
        self.assertEqual(art.texts[0], pet_spells.ART_NAME)
        with_pre = PRESENTATIONS + [dict(presentation(1, 'Rip'), pre_spell=VISUAL_CUES_PRE)]
        self.assertIn(('art', str(VISUAL_CUES_PRE)), pet_spells.collect_keys(with_pre, ABILITIES))
        cues = {value for role, value in assigned if role == 'art'}
        self.assertTrue({str(cue) for cue in pet_spells.VISUAL_CUES} <= cues)

    def test_passive_rows(self):
        assigned, rows = generate()
        for name, icon in pet_spells.PASSIVES:
            row = row_for(assigned, rows, ('passive', name))
            self.assertEqual(row.texts[0], name)
            self.assertEqual(row.values[pet_spells.ICON], ICONS.index(icon) + 1)
            self.assertEqual(row.values[pet_spells.ATTRIBUTES], 0)

    def test_marker_names_base_hash(self):
        assigned, rows = generate()
        marker = row_for(assigned, rows, ('marker', ''))
        self.assertEqual(marker.texts[0], 'Pet Spells ' + BASE_HASH[:16])
        self.assertEqual(marker.values[pet_spells.ATTRIBUTES], 0x180)

    def test_all_string_fields_filled(self):
        _, rows = generate()
        columns = pet_spells.spell_dbc_columns()
        strings = pet_spells.string_fields(columns)
        for row in rows:
            self.assertTrue(row.texts[0])
            for index in strings:
                self.assertIsInstance(pet_spells.sql_value(row, index, columns[index][1]), str)
            for mask in (pet_spells.NAME_MASK, pet_spells.RANK_MASK, pet_spells.DESCRIPTION_MASK,
                         pet_spells.TOOLTIP_MASK):
                self.assertEqual(row.values[mask], pet_spells.LANG_MASK)

    def test_ids_stable_across_reorder_and_append(self):
        first, _ = generate()
        grown = list(reversed(PRESENTATIONS)) + [presentation(1, 'Bite', icon='Ability_Bite')]
        second, _ = generate(grown, first)
        for key, spell_id in first.items():
            self.assertEqual(second[key], spell_id)
        self.assertEqual(second[('identity', 'Bite')], max(first.values()) + 1)

    def test_id_range_exhausted_raises(self):
        existing = {('identity', 'Rip'): pet_spells.LAST_ID}
        with self.assertRaisesRegex(pet_spells.GenerationError, 'is full'):
            pet_spells.assign_ids([('identity', 'Rip'), ('identity', 'Bite')], existing)

    def test_missing_icon_and_visual_listed(self):
        broken = PRESENTATIONS + [presentation(1, 'Claw', icon='Ability_Missing', visual=999)]
        keys = pet_spells.collect_keys(broken, ABILITIES)
        assigned = pet_spells.assign_ids(keys, {})
        with self.assertRaises(pet_spells.GenerationError) as raised:
            pet_spells.build_rows(assigned, broken, ABILITIES, spell_table([VISUAL_SOURCE, *pet_spells.VISUAL_CUES]),
                                  icon_table(ICONS), BASE_HASH)
        self.assertIn('Ability_Missing', str(raised.exception))
        self.assertIn('999', str(raised.exception))

    def test_sql_round_trips(self):
        assigned, rows = generate()
        columns = pet_spells.spell_dbc_columns()
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / 'spells.sql'
            pet_spells.write_sql(path, assigned, rows, columns)
            tables = sql_reader.read([path])
        self.assertEqual(sorted(tuple(row) for row in tables['coa_pet_spell']),
                         sorted((spell_id, role, key) for (role, key), spell_id in assigned.items()))
        written = {row[0]: row for row in tables['spell_dbc']}
        self.assertEqual(len(written), len(rows))
        for row in rows:
            read = written[row.values[pet_spells.ID]]
            for index, (_, kind) in enumerate(columns):
                self.assertEqual(read[index], pet_spells.sql_value(row, index, kind), columns[index][0])


if __name__ == '__main__':
    unittest.main()
