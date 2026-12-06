import argparse
import hashlib
import re
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))

import mpq
import pet_spells
import sql_reader
from client_dbc import Table

MEMBER = 'DBFilesClient\\Spell.dbc'
PATCH_NAME = re.compile(r'patch-[A-Za-z0-9]+\.MPQ')


def package(base_dbc, sql, output):
    if not PATCH_NAME.fullmatch(Path(output).name):
        raise pet_spells.GenerationError(f'{Path(output).name} is not a patch-<suffix>.MPQ name')
    base_bytes = Path(base_dbc).read_bytes()
    base_hash = hashlib.sha256(base_bytes).hexdigest()
    rows = pet_spells.rows_from_sql(sql_reader.read([sql]), pet_spells.spell_dbc_columns())
    marked = pet_spells.marker_hash(rows)
    if marked != base_hash[:len(marked)]:
        raise pet_spells.GenerationError(f'{sql} was generated for Spell.dbc {marked}, '
                                         f'but {base_dbc} is {base_hash[:len(marked)]}; regenerate the SQL')
    dbc = pet_spells.client_dbc(Table(Path(base_dbc).name, base_bytes), rows)
    mpq.write(output, [(MEMBER, dbc)])
    if mpq.read(output, MEMBER) != dbc:
        raise mpq.MpqError(f'{output}: {MEMBER} does not read back identically')
    return len(rows), hashlib.sha256(Path(output).read_bytes()).hexdigest()


def main(argv=None):
    parser = argparse.ArgumentParser(description='Package the optional pet spell patch.')
    parser.add_argument('--base-dbc', required=True)
    parser.add_argument('--sql', required=True)
    parser.add_argument('--output', required=True)
    arguments = parser.parse_args(argv)
    count, digest = package(arguments.base_dbc, arguments.sql, arguments.output)
    print(f'{arguments.output}: {count} pet spells, sha256 {digest}')


if __name__ == '__main__':
    main()
