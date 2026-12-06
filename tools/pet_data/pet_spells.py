import argparse
import hashlib
import re
import struct
import subprocess
import sys
from collections import Counter
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[3]
sys.path.insert(0, str(HERE))
sys.path.insert(0, str(ROOT / 'apps/coa-dbc'))

from client_dbc import Table
from sql_writer import literal

FIRST_ID = 15000000
LAST_ID = 15099989
FIELDS = 234
VISUAL_CUES = (52096, 12244, 47292, 60957)
FAMILIES = ('Humanoid', 'Dragonkin', 'Flying', 'Undead', 'Critter', 'Magic', 'Elemental', 'Beast', 'Aquatic',
            'Mechanical')
ABILITY_SCHOOL = {0: 1, 1: 4, 2: 1, 3: 32, 4: 1, 5: 64, 6: 8, 7: 1, 8: 16, 9: 1}
PASSIVES = (('Recovery', 'INV_Misc_Head_Human_01'), ('Vampire', 'Spell_Shadow_LifeDrain02'),
            ('Revenge', 'Ability_Warrior_Revenge'))
ROLES = ('identity', 'passive', 'art', 'marker')
ART_NAME = 'Pet Battle Visual'
HIDDEN = 0x80 | 0x100
LANG_MASK = 16712190
DUMMY = 3
APPLY_AURA = 6
DUMMY_AURA = 4
TEN_SECONDS = 1
TARGET_ENEMY = 6
DURATION, AURA = 40, 95
ART_FIELDS = (47, 131, 132, 227)
RANGE_ANYWHERE = 13
NAME, RANK, DESCRIPTION, TOOLTIP = 136, 153, 170, 187
NAME_MASK, RANK_MASK, DESCRIPTION_MASK, TOOLTIP_MASK = 152, 169, 186, 203
ID, ATTRIBUTES, CASTING_TIME, RANGE, EQUIPPED_CLASS = 0, 4, 28, 46, 68
EFFECT, TARGET_A, ICON, DEFENSE, SCHOOL = 71, 86, 133, 213, 225
SPELL_DBC_SCHEMA = ROOT / 'data/sql/base/db_world/spell_dbc.sql'


class GenerationError(ValueError):
    pass


def display_name(presentation):
    return presentation['retail_name'] or presentation['name']


def most_common(counter):
    return sorted(counter.items(), key=lambda item: (-item[1], item[0]))[0][0]


def collect_keys(presentations, abilities):
    names = sorted({display_name(row) for row in presentations})
    visuals = sorted({row[column] for row in presentations for column in ('visual_spell', 'pre_spell')
                      if row.get(column)} | set(VISUAL_CUES))
    keys = [('identity', name) for name in names]
    keys += [('passive', name) for name, _ in PASSIVES]
    keys += [('art', str(visual)) for visual in visuals]
    keys.append(('marker', ''))
    return keys


def identity_traits(presentations, abilities):
    icons, families = {}, {}
    for row in presentations:
        name = display_name(row)
        icons.setdefault(name, Counter())[row['icon']] += 1
        families.setdefault(name, Counter())[abilities[row['ability']]] += 1
    return {name: (most_common(icons[name]), most_common(families[name])) for name in icons}


def assign_ids(keys, existing):
    assigned = {key: existing[key] for key in keys if key in existing}
    taken = set(existing.values())
    next_id = max(taken, default=FIRST_ID - 1) + 1
    for key in sorted((key for key in keys if key not in existing), key=lambda key: (ROLES.index(key[0]), key[1])):
        while next_id in taken:
            next_id += 1
        if next_id > LAST_ID:
            raise GenerationError(f'the reserved range {FIRST_ID}-{LAST_ID} is full')
        assigned[key] = next_id
        taken.add(next_id)
        next_id += 1
    return assigned


def icon_ids(icon_table):
    ids = {}
    for index in range(icon_table.rows):
        ident, offset = struct.unpack_from('<2I', icon_table.record(index))
        path = icon_table.string(offset).decode('latin1')
        ids.setdefault(path.replace('/', '\\').split('\\')[-1].lower(), ident)
    return ids


def spell_records(spell_table):
    return {struct.unpack_from('<I', spell_table.record(index))[0]: index for index in range(spell_table.rows)}


def marker_name(base_hash):
    return f'Pet Spells {base_hash[:16]}'


def check_inputs(keys, traits, icons, records):
    missing_icons = sorted({icon for name, (icon, _) in traits.items() if icon.lower() not in icons} |
                           {icon for _, icon in PASSIVES if icon.lower() not in icons})
    missing_visuals = sorted(int(key) for role, key in keys if role == 'art' and int(key) not in records)
    if missing_icons or missing_visuals:
        raise GenerationError(f'missing from SpellIcon.dbc: {missing_icons}; missing from Spell.dbc: {missing_visuals}')


class Row:

    def __init__(self, values, texts):
        self.values = values
        self.texts = texts


def named_row(spell_id, name, description, icon, school, attributes):
    values = [0] * FIELDS
    values[ID] = spell_id
    values[ATTRIBUTES] = attributes
    values[CASTING_TIME] = 1
    values[RANGE] = RANGE_ANYWHERE
    values[EQUIPPED_CLASS] = 0xFFFFFFFF
    values[EFFECT] = DUMMY
    values[TARGET_A] = TARGET_ENEMY
    values[ICON] = icon
    values[DEFENSE] = 2 if school == 1 else 1
    values[SCHOOL] = school
    return Row(values, (name, '', description, ''))


def art_row(spell_id, source):
    row = named_row(spell_id, ART_NAME, '', source[ICON], 1, HIDDEN)
    row.values[EFFECT] = APPLY_AURA
    row.values[AURA] = DUMMY_AURA
    row.values[DURATION] = TEN_SECONDS
    for index in ART_FIELDS:
        row.values[index] = source[index]
    return row


def build_rows(assigned, presentations, abilities, spell_table, icon_table, base_hash):
    keys = list(assigned)
    traits = identity_traits(presentations, abilities)
    icons = icon_ids(icon_table)
    records = spell_records(spell_table)
    check_inputs(keys, traits, icons, records)
    rows = []
    for key in sorted(assigned, key=assigned.get):
        role, value = key
        spell_id = assigned[key]
        if role == 'identity':
            icon, family = traits[value]
            rows.append(named_row(spell_id, value, f'Pet battle ability ({FAMILIES[family]}).', icons[icon.lower()],
                                  ABILITY_SCHOOL[family], 0))
        elif role == 'passive':
            icon = dict(PASSIVES)[value]
            rows.append(named_row(spell_id, value, 'Pet battle passive.', icons[icon.lower()], 1, 0))
        elif role == 'art':
            source = struct.unpack_from(f'<{FIELDS}I', spell_table.record(records[int(value)]))
            rows.append(art_row(spell_id, source))
        else:
            rows.append(named_row(spell_id, marker_name(base_hash), '', 1, 1, HIDDEN))
    for row in rows:
        for mask in (NAME_MASK, RANK_MASK, DESCRIPTION_MASK, TOOLTIP_MASK):
            row.values[mask] = LANG_MASK
    return rows


def spell_dbc_columns(path=SPELL_DBC_SCHEMA):
    text = Path(path).read_text(encoding='utf-8')
    body = text[text.index('CREATE TABLE'):text.index('PRIMARY KEY')]
    columns = re.findall(r'^\s*`(\w+)` (\w+(?: unsigned)?)', body, re.M)
    if len(columns) != FIELDS:
        raise GenerationError(f'spell_dbc has {len(columns)} columns, expected {FIELDS}')
    return columns


def string_fields(columns):
    return [index for index, (_, kind) in enumerate(columns) if kind in ('varchar', 'text')]


def text_for(row, index):
    for start, text in zip((NAME, RANK, DESCRIPTION, TOOLTIP), row.texts):
        if start <= index < start + 16:
            return text
    return ''


def sql_value(row, index, kind):
    raw = row.values[index]
    if kind in ('varchar', 'text'):
        return text_for(row, index)
    if kind == 'float':
        return struct.unpack('<f', struct.pack('<I', raw))[0]
    if kind == 'int':
        return struct.unpack('<i', struct.pack('<I', raw))[0]
    return raw


def write_sql(path, assigned, rows, columns):
    registry = sorted((spell_id, role, value) for (role, value), spell_id in assigned.items())
    lines = [
        'CREATE TABLE IF NOT EXISTS `coa_pet_spell` (',
        '  `id` INT UNSIGNED NOT NULL,',
        "  `role` ENUM('identity','passive','art','marker') NOT NULL,",
        '  `key` VARCHAR(100) NOT NULL,',
        '  PRIMARY KEY (`id`),',
        '  UNIQUE KEY `role_key` (`role`, `key`)',
        ') ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_bin;',
        'DELETE FROM `coa_pet_spell`;',
        'INSERT INTO `coa_pet_spell` (`id`, `role`, `key`) VALUES',
        ',\n'.join('(' + ', '.join(literal(value) for value in entry) + ')' for entry in registry) + ';',
    ]
    names = ', '.join(f'`{name}`' for name, _ in columns)
    for start in range(0, len(rows), 200):
        batch = rows[start:start + 200]
        low, high = (FIRST_ID, LAST_ID) if start == 0 else (batch[0].values[ID], batch[-1].values[ID])
        lines.append(f'DELETE FROM `spell_dbc` WHERE `ID` BETWEEN {low} AND {high};')
        values = ',\n'.join('(' + ', '.join(literal(sql_value(row, index, kind))
                                            for index, (_, kind) in enumerate(columns)) + ')' for row in batch)
        lines.append(f'INSERT INTO `spell_dbc` ({names}) VALUES\n{values};')
    Path(path).write_text('\n'.join(lines) + '\n', encoding='utf-8')


def raw_value(value, kind):
    if kind == 'float':
        return struct.unpack('<I', struct.pack('<f', value))[0]
    return value & 0xFFFFFFFF


def rows_from_sql(tables, columns):
    strings = set(string_fields(columns))
    rows = []
    for record in sorted(tables.get('spell_dbc', [])):
        values = [0 if index in strings else raw_value(value, kind)
                  for index, (value, (_, kind)) in enumerate(zip(record, columns))]
        rows.append(Row(values, tuple(record[start] for start in (NAME, RANK, DESCRIPTION, TOOLTIP))))
    return rows


def marker_hash(rows):
    prefix = marker_name('')
    found = [row.texts[0][len(prefix):] for row in rows if row.texts[0].startswith(prefix)]
    if len(found) != 1:
        raise GenerationError(f'expected one marker spell, found {len(found)}')
    return found[0]


def client_dbc(base, rows):
    if base.fields != FIELDS or base.record_size != FIELDS * 4:
        raise GenerationError(f'{base.name} has {base.fields} fields, expected {FIELDS}')
    taken = set(spell_records(base))
    clashes = sorted(row.values[ID] for row in rows if row.values[ID] in taken)
    if clashes:
        raise GenerationError(f'{base.name} already has spells {clashes[:10]}')
    block = bytearray(base.data[base.string_start:])
    offsets = {}

    def offset(text):
        if text not in offsets:
            offsets[text] = len(block)
            block.extend(text.encode('utf-8') + b'\0')
        return offsets[text]

    records = bytearray()
    for row in rows:
        values = list(row.values)
        for start, text in zip((NAME, RANK, DESCRIPTION, TOOLTIP), row.texts):
            values[start:start + 16] = [offset(text)] * 16
        records += struct.pack(f'<{FIELDS}I', *values)
    header = struct.pack('<4s4I', b'WDBC', base.rows + len(rows), FIELDS, FIELDS * 4, len(block))
    return header + base.data[20:base.string_start] + bytes(records) + bytes(block)


def mysql_rows(defaults, query):
    result = subprocess.run(['mysql', f'--defaults-file={defaults}', '--batch', '--raw', '--skip-column-names',
                             'acore_world', '-e', query], check=True, capture_output=True, text=True)
    return [line.split('\t') for line in result.stdout.splitlines() if line]


def read_database(defaults):
    presentations = [{'ability': int(ability), 'name': name, 'retail_name': retail, 'icon': icon,
                      'visual_spell': int(visual), 'pre_spell': int(pre_spell)}
                     for ability, name, retail, icon, visual, pre_spell in mysql_rows(
                         defaults, 'SELECT `ability`, `name`, `retail_name`, `icon`, `visual_spell`, `pre_spell` '
                                   'FROM `coa_pet_presentation`')]
    abilities = {int(ident): int(family) for ident, family in mysql_rows(
        defaults, 'SELECT `id`, `family` FROM `coa_pet_ability`')}
    exists = mysql_rows(defaults, "SHOW TABLES LIKE 'coa_pet_spell'")
    existing = {(role, value): int(ident) for ident, role, value in mysql_rows(
        defaults, 'SELECT `id`, `role`, `key` FROM `coa_pet_spell`')} if exists else {}
    return presentations, abilities, existing


def generate(defaults, dbc, out):
    presentations, abilities, existing = read_database(defaults)
    spell_path = Path(dbc) / 'Spell.dbc'
    base_hash = hashlib.sha256(spell_path.read_bytes()).hexdigest()
    keys = collect_keys(presentations, abilities)
    assigned = assign_ids(keys, existing)
    rows = build_rows(assigned, presentations, abilities, Table.read(spell_path),
                      Table.read(Path(dbc) / 'SpellIcon.dbc'), base_hash)
    write_sql(out, assigned, rows, spell_dbc_columns())
    roles = Counter(role for role, _ in assigned)
    print(f'{len(rows)} spells ({dict(roles)}), ids {min(assigned.values())}-{max(assigned.values())}, '
          f'base {base_hash[:16]}, wrote {out}')


def main(argv=None):
    parser = argparse.ArgumentParser(description='Generate the pet ability spells.')
    commands = parser.add_subparsers(dest='command', required=True)
    sql = commands.add_parser('sql')
    sql.add_argument('--defaults-file', required=True)
    sql.add_argument('--dbc', required=True)
    sql.add_argument('--out', required=True)
    arguments = parser.parse_args(argv)
    generate(arguments.defaults_file, arguments.dbc, arguments.out)


if __name__ == '__main__':
    main()
