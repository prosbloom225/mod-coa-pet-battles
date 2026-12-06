import hashlib
import struct
import sys
import tempfile
import unittest
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))

import mpq
import package_pet_spells
import pet_spells
import sql_reader
from client_dbc import Table
from test_pet_spells import ABILITIES, ICONS, PRESENTATIONS, VISUAL_SOURCE, icon_table, spell_table

STRINGS = (pet_spells.NAME, pet_spells.RANK, pet_spells.DESCRIPTION, pet_spells.TOOLTIP)


def base_table():
    return spell_table([VISUAL_SOURCE, *pet_spells.VISUAL_CUES])


def generated_sql(directory, base_hash):
    keys = pet_spells.collect_keys(PRESENTATIONS, ABILITIES)
    assigned = pet_spells.assign_ids(keys, {})
    rows = pet_spells.build_rows(assigned, PRESENTATIONS, ABILITIES, base_table(), icon_table(ICONS), base_hash)
    path = Path(directory) / 'spells.sql'
    pet_spells.write_sql(path, assigned, rows, pet_spells.spell_dbc_columns())
    return path, rows


def string_at(table, offset):
    return table.string(offset).decode('utf-8')


class PackagePetSpellsTest(unittest.TestCase):

    def setUp(self):
        self.directory = tempfile.TemporaryDirectory()
        self.addCleanup(self.directory.cleanup)
        self.base = base_table()
        self.base_path = Path(self.directory.name) / 'Spell.dbc'
        self.base_path.write_bytes(self.base.data)
        self.base_hash = hashlib.sha256(self.base.data).hexdigest()
        self.sql, self.rows = generated_sql(self.directory.name, self.base_hash)

    def client(self):
        rows = pet_spells.rows_from_sql(sql_reader.read([self.sql]), pet_spells.spell_dbc_columns())
        return Table('Spell.dbc', pet_spells.client_dbc(self.base, rows))

    def test_client_dbc_keeps_coa_rows(self):
        client = self.client()
        self.assertEqual(client.rows, self.base.rows + len(self.rows))
        for index in range(self.base.rows):
            self.assertEqual(client.record(index), self.base.record(index))
        base_block = self.base.data[self.base.string_start:]
        self.assertEqual(client.data[client.string_start:client.string_start + len(base_block)], base_block)

    def test_client_rows_match_sql(self):
        client = self.client()
        added = [struct.unpack(f'<{pet_spells.FIELDS}I', client.record(index))
                 for index in range(self.base.rows, client.rows)]
        self.assertEqual(len(added), len(self.rows))
        for record, row in zip(added, self.rows):
            for index in range(pet_spells.FIELDS):
                if not any(start <= index < start + 16 for start in STRINGS):
                    self.assertEqual(record[index], row.values[index], index)
            for start, text in zip(STRINGS, row.texts):
                for locale in range(16):
                    self.assertNotEqual(record[start + locale], 0)
                    self.assertEqual(string_at(client, record[start + locale]), text)

    def test_client_dbc_refuses_taken_ids(self):
        rows = pet_spells.rows_from_sql(sql_reader.read([self.sql]), pet_spells.spell_dbc_columns())
        rows[0].values[pet_spells.ID] = VISUAL_SOURCE
        with self.assertRaisesRegex(pet_spells.GenerationError, str(VISUAL_SOURCE)):
            pet_spells.client_dbc(self.base, rows)

    def test_package_verifies_member(self):
        output = Path(self.directory.name) / 'patch-ZZZZ.MPQ'
        count, digest = package_pet_spells.package(self.base_path, self.sql, output)
        self.assertEqual(count, len(self.rows))
        self.assertEqual(digest, hashlib.sha256(output.read_bytes()).hexdigest())
        self.assertEqual(mpq.read(output, package_pet_spells.MEMBER), self.client().data)
        self.assertEqual(mpq.read(output, '(listfile)'), b'DBFilesClient\\Spell.dbc\r\n')

    def test_package_refuses_stale_base(self):
        self.base_path.write_bytes(self.base.data + b'\0')
        with self.assertRaisesRegex(pet_spells.GenerationError, 'regenerate'):
            package_pet_spells.package(self.base_path, self.sql, Path(self.directory.name) / 'patch-ZZZZ.MPQ')

    def test_package_refuses_bad_name(self):
        with self.assertRaisesRegex(pet_spells.GenerationError, 'patch-'):
            package_pet_spells.package(self.base_path, self.sql, Path(self.directory.name) / 'pets.mpq')

    def test_mpq_round_trips_sectors(self):
        data = bytes(range(256)) * 100 + b'tail'
        output = Path(self.directory.name) / 'patch-T.MPQ'
        mpq.write(output, [('A\\B.dbc', data), ('C.txt', b'')])
        self.assertEqual(mpq.read(output, 'a\\b.dbc'), data)
        self.assertEqual(mpq.read(output, 'C.txt'), b'')
        with self.assertRaisesRegex(mpq.MpqError, 'not found'):
            mpq.read(output, 'missing')


if __name__ == '__main__':
    unittest.main()
