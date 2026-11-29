import argparse
import json
import subprocess
import sys
from dataclasses import asdict, dataclass, field
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[3]
sys.path.insert(0, str(HERE))

import fixture_format
import sql_reader
import sql_writer

FAMILIES = ('Humanoid', 'Dragonkin', 'Flying', 'Undead', 'Critter', 'Magic', 'Elemental', 'Beast', 'Aquatic',
            'Mechanical')
CREATURE_TYPE_FAMILY = {1: 'Beast', 2: 'Dragonkin', 4: 'Elemental', 6: 'Undead', 7: 'Humanoid', 8: 'Critter',
                        9: 'Mechanical'}
STAT_BUDGET = 2000
BOSS_LEVEL = 25
UNLOCK_LEVELS = {(0, 1): 1, (1, 1): 2, (2, 1): 4, (0, 2): 10, (1, 2): 15, (2, 2): 20}

DAMAGE_EFFECTS = {'SPELL_EFFECT_SCHOOL_DAMAGE', 'SPELL_EFFECT_WEAPON_PERCENT_DAMAGE', 'SPELL_EFFECT_WEAPON_DAMAGE',
                  'SPELL_EFFECT_NORMALIZED_WEAPON_DMG', 'SPELL_EFFECT_WEAPON_DAMAGE_NOSCHOOL',
                  'SPELL_EFFECT_ENVIRONMENTAL_DAMAGE', 'SPELL_EFFECT_HEALTH_LEECH'}
HEAL_EFFECTS = {'SPELL_EFFECT_HEAL', 'SPELL_EFFECT_HEAL_PCT', 'SPELL_EFFECT_HEAL_MAX_HEALTH'}
AURA_EFFECTS = {'SPELL_EFFECT_APPLY_AURA', 'SPELL_EFFECT_PERSISTENT_AREA_AURA', 'SPELL_EFFECT_APPLY_AREA_AURA_PARTY',
                'SPELL_EFFECT_APPLY_AREA_AURA_RAID', 'SPELL_EFFECT_APPLY_AREA_AURA_FRIEND',
                'SPELL_EFFECT_APPLY_AREA_AURA_PET', 'SPELL_EFFECT_APPLY_AREA_AURA_OWNER'}
ENEMY_AURA_EFFECTS = {'SPELL_EFFECT_APPLY_AREA_AURA_ENEMY'}
PERIODIC_DAMAGE_AURAS = {'SPELL_AURA_PERIODIC_DAMAGE', 'SPELL_AURA_PERIODIC_DAMAGE_PERCENT', 'SPELL_AURA_PERIODIC_LEECH'}
TRIGGER_AURAS = {'SPELL_AURA_PERIODIC_TRIGGER_SPELL', 'SPELL_AURA_PERIODIC_TRIGGER_SPELL_WITH_VALUE'}
CONTROL_AURAS = {'SPELL_AURA_MOD_STUN', 'SPELL_AURA_MOD_FEAR', 'SPELL_AURA_MOD_CONFUSE', 'SPELL_AURA_MOD_ROOT',
                 'SPELL_AURA_MOD_SILENCE', 'SPELL_AURA_MOD_PACIFY', 'SPELL_AURA_MOD_PACIFY_SILENCE'}
HEAL_AURAS = {'SPELL_AURA_PERIODIC_HEAL', 'SPELL_AURA_OBS_MOD_HEALTH'}
SELF_TARGETS = {'TARGET_UNIT_CASTER', 'TARGET_UNIT_MASTER', 'TARGET_UNIT_PET'}
KIND_ORDER = ('direct_damage', 'delayed_damage', 'periodic_damage', 'control', 'debuff', 'buff', 'heal', 'dummy')

PET_DAMAGE_PROPS = {24, 222, 96, 62, 384, 385}
PET_APPLY_PROPS = {26, 63, 50, 52, 178, 54, 172}
MAIN_TURN = 255
CANDIDATE_RULES = {
    'direct_damage': 'hit',
    'delayed_damage': 'aura_damage',
    'periodic_damage': 'aura_damage',
    'debuff': 'aura_state',
    'buff': 'aura_state',
    'control': 'aura_control',
    'heal': 'heal',
}


@dataclass
class BossStats:
    health: float
    damage: float
    attack_time: float

    @property
    def speed(self):
        return 1.0 / self.attack_time if self.attack_time else 0.0


@dataclass
class SpellUse:
    idx: int
    spell: int
    effect: int
    kind: str
    followed: list
    first_ms: int
    period_ms: int
    hp_pct: int
    target: int
    name: str = ''


@dataclass
class Candidate:
    ability: int
    name: str
    description: str
    cooldown: int
    kits: int
    family: int
    effects: list = field(default_factory=list)


def family_for_creature_type(creature_type):
    name = CREATURE_TYPE_FAMILY.get(creature_type)
    return (name, FAMILIES.index(name)) if name else None


def stat_modifiers(boss, peers):
    peers = [peer for peer in peers if peer.health > 0] or [boss]
    if len(peers) == 1:
        share = round(STAT_BUDGET / 3)
        return share, share, share

    def ratio(value, values):
        mean = sum(values) / len(values)
        return value / mean if mean else 1.0

    health = ratio(boss.health, [p.health for p in peers])
    damage = ratio(boss.damage, [p.damage for p in peers])
    speed = ratio(boss.speed, [p.speed for p in peers])
    budget = STAT_BUDGET * min(1.0, boss.health / max(p.health for p in peers))
    total = health + damage + speed
    return round(budget * damage / total), round(budget * speed / total), round(budget * health / total)


def effect_kinds(record, lookup):
    kinds = []
    duration = record.get('duration_ms', 0)
    for effect in record['effects']:
        name, aura, target = effect['effect'], effect['aura'], effect['target']
        if name in DAMAGE_EFFECTS:
            kinds.append('direct_damage')
        elif name in HEAL_EFFECTS:
            kinds.append('heal')
        elif name in AURA_EFFECTS or name in ENEMY_AURA_EFFECTS:
            on_self = name not in ENEMY_AURA_EFFECTS and target in SELF_TARGETS
            if aura in PERIODIC_DAMAGE_AURAS:
                kinds.append('periodic_damage')
            elif aura in TRIGGER_AURAS:
                triggered = lookup(effect['trigger']) if effect['trigger'] else None
                if triggered and 'direct_damage' in effect_kinds(triggered, lookup):
                    single = effect['amplitude'] and duration and effect['amplitude'] >= duration
                    kinds.append('delayed_damage' if single else 'periodic_damage')
                else:
                    kinds.append('buff' if on_self else 'debuff')
            elif aura in CONTROL_AURAS:
                kinds.append('control')
            elif aura in HEAL_AURAS:
                kinds.append('heal')
            elif aura == 'SPELL_AURA_DUMMY':
                kinds.append('dummy')
            elif aura:
                kinds.append('buff' if on_self else 'debuff')
        elif name == 'SPELL_EFFECT_DUMMY':
            kinds.append('dummy')
        elif name == 'SPELL_EFFECT_TRIGGER_SPELL' and effect['trigger']:
            triggered = lookup(effect['trigger'])
            if triggered:
                kinds.extend(effect_kinds(triggered, lookup))
    return kinds


def classify(spell_id, effect_spell, damage_info, lookup):
    chain = [spell_id]
    current = spell_id
    effect_unused = bool(effect_spell)
    for _ in range(6):
        record = lookup(current)
        if not record:
            return 'unknown', chain
        kinds = effect_kinds(record, lookup)
        real = [kind for kind in KIND_ORDER if kind in kinds and kind != 'dummy']
        if real:
            return real[0], chain
        following = damage_info.get(current)
        if not following and effect_unused:
            following, effect_unused = effect_spell, False
        if not following or following in chain:
            return 'unknown', chain
        chain.append(following)
        current = following
    return 'unknown', chain


def boss_spells(schedule, damage_info, lookup):
    uses = []
    for row in sorted(schedule, key=lambda r: r['idx']):
        kind, chain = classify(row['spell'], row.get('effect') or None, damage_info, lookup)
        record = lookup(row['spell'])
        uses.append(SpellUse(row['idx'], row['spell'], row.get('effect') or 0, kind, chain, row['first_ms'],
                             row['period_ms'], row['hp_pct'], row['target'], record['name'] if record else ''))
    return uses


def pet_signatures(data):
    states = {}
    for aura, state, value in data.get('coa_pet_aura_state', []):
        states.setdefault(aura, []).append((state, value))
    main_turns = {}
    for ability, turn_index, _, event in data.get('coa_pet_ability_turn', []):
        main_turns.setdefault(ability, set())
        if event == MAIN_TURN:
            main_turns[ability].add(turn_index)
    effects = {}
    for row in data.get('coa_pet_ability_effect', []):
        effects.setdefault(row[0], []).append(row)
    signatures = {}
    for ability, *_ in data.get('coa_pet_ability', []):
        mains = main_turns.get(ability, set())
        if not mains:
            continue
        props = {row[3] for row in effects.get(ability, []) if row[1] in mains}
        auras = {row[4] for row in effects.get(ability, []) if row[1] in mains and row[3] in PET_APPLY_PROPS}
        aura_states = {state for aura in auras for state, _ in states.get(aura, [])}
        aura_damage = any(row[3] in PET_DAMAGE_PROPS for aura in auras for row in effects.get(aura, []))
        signatures[ability] = {
            'hit': bool(props & PET_DAMAGE_PROPS) and not auras,
            'aura_damage': aura_damage,
            'aura_control': 'Mechanic_IsStunned' in aura_states,
            'aura_state': bool(aura_states) and 'Mechanic_IsStunned' not in aura_states and not aura_damage,
        }
    return signatures, effects


def closest_abilities(kind, data, limit=5):
    rule = CANDIDATE_RULES.get(kind)
    if not rule:
        return []
    signatures, effects = pet_signatures(data)
    kit_use = {}
    for _, _, _, ability in data.get('coa_pet_kit_ability', []):
        kit_use[ability] = kit_use.get(ability, 0) + 1
    candidates = []
    for ability, name, family, cooldown, description, _ in data.get('coa_pet_ability', []):
        signature = signatures.get(ability)
        if not signature:
            continue
        matches = 'heal' in description.lower() if rule == 'heal' else signature[rule]
        if matches:
            candidates.append(Candidate(ability, name, description, cooldown, kit_use.get(ability, 0), family,
                                        effects.get(ability, [])))
    candidates.sort(key=lambda c: (-c.kits, c.ability))
    return candidates[:limit]


def literal(value):
    return 'NULL' if value is None else sql_writer.literal(value)


def rows_sql(table, columns, rows):
    body = ',\n'.join('(' + ', '.join(literal(value) for value in row) + ')' for row in rows)
    names = ', '.join(f'`{column}`' for column in columns)
    return f'INSERT INTO `{table}` ({names}) VALUES\n{body};\n'


def boss_tables(boss_draft, data, ability_base, explicit_standin=None):
    boss = boss_draft['boss']
    entry = boss['entry']
    kit = ability_base
    family = boss_draft['family'][1]
    power, speed, stamina = boss_draft['stats']
    abilities = {row[0]: row for row in data.get('coa_pet_ability', [])}
    presentations = {}
    for row in data.get('coa_pet_presentation', []):
        presentations.setdefault(row[4], row)
    ability_rows, turn_rows, effect_rows, kit_rows, presentation_rows = [], [], [], [], []
    for number, pick in enumerate(boss_draft['picks'], start=1):
        new_id = ability_base + number
        source = abilities[pick['source_ability']]
        ability_rows.append([new_id, pick['name'], source[2], source[3], source[4], source[5]])
        for row in data.get('coa_pet_ability_turn', []):
            if row[0] == source[0]:
                turn_rows.append([new_id] + list(row[1:]))
        for row in data.get('coa_pet_ability_effect', []):
            if row[0] == source[0]:
                effect_rows.append([new_id] + list(row[1:]))
        unlock = UNLOCK_LEVELS[(pick['slot'], pick['option'])]
        kit_rows.append([kit, pick['slot'], unlock, new_id])
        shown = presentations.get(source[0])
        retail = shown[6] if shown else source[1]
        tooltip = shown[8] if shown else source[4]
        ranged, mode, pre, hop, deals, first = shown[10:16] if shown else (1, 'ranged', 0, 0, 0, 0)
        for before, after in pick.get('tooltip_replace', []):
            if before not in tooltip:
                raise SystemExit(f'{pick["name"]}: tooltip has no {before!r}')
            tooltip = tooltip.replace(before, after)
        ranged = pick.get('ranged', ranged)
        mode = pick.get('visual_mode', mode)
        presentation_rows.append([entry, pick['slot'], pick['option'], unlock, new_id, pick['name'], retail,
                                  pick['icon'], tooltip, pick['visual_spell'], ranged, mode, pre, hop, deals, first])
    ids = ', '.join(str(row[0]) for row in ability_rows)
    tables = []
    if explicit_standin:
        tables.append(('coa_pet_standin', f'`species` = {entry}', ['species', 'entry'], [[entry, explicit_standin]]))
    tables += [
        ('coa_pet_kit', f'`id` = {kit}', ['id', 'name', 'family', 'power', 'speed', 'stamina'],
         [[kit, boss['name'], family, power, speed, stamina]]),
        ('coa_pet_ability', f'`id` IN ({ids})', ['id', 'name', 'family', 'cooldown', 'description', 'base'],
         ability_rows),
        ('coa_pet_ability_turn', f'`ability` IN ({ids})', ['ability', 'turn_index', 'turn', 'event'], turn_rows),
        ('coa_pet_ability_effect', f'`ability` IN ({ids})', ['ability', 'turn_index', 'effect_index', 'property',
                                                             'aura', 'param0', 'param1', 'param2', 'param3',
                                                             'param4', 'param5'], effect_rows),
        ('coa_pet_kit_ability', f'`kit` = {kit}', ['kit', 'slot', 'unlock_level', 'ability'], kit_rows),
        ('coa_pet_species', f'`entry` = {entry}', ['entry', 'name', 'kit', 'wild', 'companion', 'critter',
                                                   'synthetic', 'standin', 'icon', 'scale'],
         [[entry, boss['name'], kit, 0, 0, 0, 0, 1, boss_draft['picks'][0]['icon'], 0.0]]),
        ('coa_pet_presentation', f'`species` = {entry}', ['species', 'slot', 'option', 'unlock_level', 'ability',
                                                          'name', 'retail_name', 'icon', 'tooltip', 'visual_spell',
                                                          'ranged', 'visual_mode', 'pre_spell', 'hop',
                                                          'spell_deals_damage', 'goes_first'], presentation_rows),
        ('coa_pet_boss', f'`boss_entry` = {entry}', ['boss_entry', 'species', 'map', 'encounter', 'level',
                                                     'health_multiplier', 'damage_multiplier', 'comment'],
         [[entry, entry, boss['map'], boss.get('encounter'), BOSS_LEVEL, None, None, boss['name']]]),
    ]
    return tables


def write_sql(boss_draft, data, ability_base, explicit_standin=None, template_columns=None):
    boss = boss_draft['boss']
    entry = boss['entry']
    parts = [f'-- Boss pet: {boss["name"]} ({entry}), drafted by boss_pet_draft.py\n']
    for table, where, columns, rows in boss_tables(boss_draft, data, ability_base, explicit_standin):
        parts.append(f'DELETE FROM `{table}` WHERE {where};\n')
        parts.append(rows_sql(table, columns, rows))
    if template_columns:
        parts.append(stand_in_sql(entry, explicit_standin or sql_writer.STAND_IN_BASE + entry, template_columns))
    return ''.join(parts)


def referenced_auras(effect_rows, data, known_abilities):
    effects = {}
    for row in data.get('coa_pet_ability_effect', []):
        effects.setdefault(row[0], []).append(row)
    found, pending = [], [row[4] for row in effect_rows if row[4]]
    while pending:
        aura = pending.pop()
        if aura in found or aura in known_abilities:
            continue
        found.append(aura)
        pending.extend(row[4] for row in effects.get(aura, []) if row[4])
    return sorted(found)


def fixture_lines(boss_draft, data, ability_base, known_abilities):
    skipped = {'coa_pet_boss', 'coa_pet_standin'}
    rows_by_table = {}
    for table, _, _, rows in boss_tables(boss_draft, data, ability_base):
        if table not in skipped:
            rows_by_table.setdefault(table, []).extend(rows)
    auras = referenced_auras(rows_by_table.get('coa_pet_ability_effect', []), data, known_abilities)
    for table, column in (('coa_pet_ability', 0), ('coa_pet_ability_turn', 0), ('coa_pet_ability_effect', 0),
                          ('coa_pet_aura_state', 0)):
        rows_by_table.setdefault(table, []).extend(row for row in data.get(table, []) if row[column] in auras)
    lines = []
    for table in ('coa_pet_species', 'coa_pet_kit', 'coa_pet_kit_ability', 'coa_pet_ability', 'coa_pet_ability_turn',
                  'coa_pet_ability_effect', 'coa_pet_aura_state', 'coa_pet_presentation'):
        for row in rows_by_table.get(table, []):
            lines.append('\t'.join([table] + [fixture_format.encode_field(str(value)) for value in row]))
    return lines


def stand_in_sql(entry, stand_in, template_columns):
    def expression(column):
        return str(stand_in) if column == 'entry' else sql_writer.template_expression(column)

    columns = ', '.join(f'`{column}`' for column in template_columns)
    selected = ', '.join(f'{expression(column)} AS `{column}`' for column in template_columns)
    updates = ', '.join(f'`{column}` = `coa_new`.`{column}`' for column in template_columns if column != 'entry')
    return (
        f'INSERT INTO `creature_template` ({columns})\n'
        f'SELECT * FROM (SELECT {selected} FROM `creature_template` AS `src` WHERE `src`.`entry` = {entry}) '
        f'AS `coa_new`\nON DUPLICATE KEY UPDATE {updates};\n'
        f'DELETE FROM `creature_template_model` WHERE `CreatureID` = {stand_in};\n'
        'INSERT INTO `creature_template_model` (`CreatureID`, `Idx`, `CreatureDisplayID`, `DisplayScale`, '
        f'`Probability`, `VerifiedBuild`) SELECT {stand_in}, `Idx`, `CreatureDisplayID`, `DisplayScale`, '
        f'`Probability`, `VerifiedBuild` FROM `creature_template_model` WHERE `CreatureID` = {entry};\n'
        f'DELETE FROM `creature_equip_template` WHERE `CreatureID` = {stand_in};\n'
        'INSERT INTO `creature_equip_template` (`CreatureID`, `ID`, `ItemID1`, `ItemID2`, `ItemID3`, '
        f'`VerifiedBuild`) SELECT {stand_in}, `ID`, `ItemID1`, `ItemID2`, `ItemID3`, `VerifiedBuild` '
        f'FROM `creature_equip_template` WHERE `CreatureID` = {entry};\n'
    )


FACT_QUERIES = {
    'boss': 'SELECT ct.`entry`, ct.`name`, ct.`type`, ct.`DamageModifier` AS damage, ct.`BaseAttackTime` AS '
            'attack_time, f.`hp_d0` AS health, b.`boss_id` AS encounter, (SELECT c.`map` FROM `creature` c WHERE '
            'c.`id` = ct.`entry` LIMIT 1) AS map FROM `creature_template` ct LEFT JOIN `coa_boss_flex` f ON '
            'f.`entry` = ct.`entry` LEFT JOIN `coa_boss` b ON b.`entry` = ct.`entry` WHERE ct.`entry` = {entry}',
    'peers': 'SELECT ct.`entry`, ct.`DamageModifier` AS damage, ct.`BaseAttackTime` AS attack_time, f.`hp_d0` AS '
             'health FROM `coa_boss` b JOIN `creature_template` ct ON ct.`entry` = b.`entry` LEFT JOIN '
             '`coa_boss_flex` f ON f.`entry` = b.`entry` WHERE EXISTS (SELECT 1 FROM `creature` c WHERE c.`id` = '
             'b.`entry` AND c.`map` = {map})',
    'schedule': 'SELECT `idx`, `spell_d0` AS spell, `effect_d0` AS effect, `first_ms`, `period_ms`, `hp_pct`, '
                '`target`, `comment` FROM `coa_boss_schedule` WHERE `entry` = {entry} ORDER BY `idx`',
    'damage_info': 'SELECT `spell_id`, `info_d0` FROM `coa_spell_damage_info`',
}


def mysql_rows(defaults_file, database, query):
    result = subprocess.run(['mysql', f'--defaults-file={defaults_file}', '-D', database, '--batch', '-e', query],
                            capture_output=True, text=True)
    if result.returncode != 0:
        raise SystemExit(f'mysql failed: {result.stderr.strip()}')
    output = result.stdout.splitlines()
    if not output:
        return []
    header = output[0].split('\t')
    rows = []
    for line in output[1:]:
        values = [None if value == 'NULL' else value for value in line.split('\t')]
        rows.append({name: (sql_reader.number(value) if value and sql_reader.INTEGER.fullmatch(value) else value)
                     for name, value in zip(header, values)})
    return rows


def facts_from_database(entry, defaults_file, database, map_id=None):
    boss_rows = mysql_rows(defaults_file, database, FACT_QUERIES['boss'].format(entry=int(entry)))
    if not boss_rows:
        raise SystemExit(f'creature {entry} not found')
    boss = boss_rows[0]
    boss['map'] = map_id or boss['map']
    peers = mysql_rows(defaults_file, database, FACT_QUERIES['peers'].format(map=int(boss['map'] or 0)))
    schedule = mysql_rows(defaults_file, database, FACT_QUERIES['schedule'].format(entry=int(entry)))
    damage_info = {row['spell_id']: row['info_d0'] for row in
                   mysql_rows(defaults_file, database, FACT_QUERIES['damage_info'])}
    return {'boss': boss, 'peers': peers, 'schedule': schedule, 'damage_info': damage_info}


def dbc_lookup(dbc_directory):
    viewer = ROOT / 'apps/coa-dbc/coa-dbc-viewer'
    cache = {}

    def record(table, record_id, fields):
        command = [sys.executable, str(viewer), 'record', '--data', str(dbc_directory), '--table', table, '--id',
                   str(record_id)]
        for name in fields:
            command += ['--field', name]
        result = subprocess.run(command, capture_output=True, text=True)
        return json.loads(result.stdout) if result.returncode == 0 and result.stdout.strip() else None

    def lookup(spell_id):
        if spell_id in cache:
            return cache[spell_id]
        raw = record('Spell', spell_id, ['Effect*', 'DurationIndex', 'SpellIconID'])
        if not raw or 'fields' not in raw:
            cache[spell_id] = None
            return None
        values = {f['name']: f for f in raw['fields']}

        def label(name):
            entry = values.get(name)
            return (entry.get('labels') or [''])[0] if entry and entry['value'] else ''

        def value(name):
            entry = values.get(name)
            return entry['value'] if entry else 0

        duration = 0
        if value('DurationIndex'):
            duration_record = record('SpellDuration', value('DurationIndex'), ['Duration*'])
            if duration_record and duration_record.get('fields'):
                duration = duration_record['fields'][0]['value']
        effects = []
        for index in range(3):
            if value(f'Effect[{index}]'):
                effects.append({'effect': label(f'Effect[{index}]'), 'aura': label(f'EffectApplyAuraName[{index}]'),
                                'target': label(f'EffectImplicitTargetA[{index}]'),
                                'trigger': value(f'EffectTriggerSpell[{index}]'),
                                'amplitude': value(f'EffectAmplitude[{index}]')})
        cache[spell_id] = {'id': spell_id, 'name': raw.get('name', ''), 'duration_ms': duration,
                           'icon': value('SpellIconID'), 'effects': effects}
        return cache[spell_id]

    return lookup


def pet_data_tables():
    world = ROOT / 'data/sql/updates/pending_db_world'
    return sql_reader.read(sorted(path for path in world.glob('rev_*_coa_pet_*.sql')
                                  if '_coa_pet_boss' not in path.name))


def draft(facts, lookup, data, map_id=None):
    boss = dict(facts['boss'])
    boss['map'] = map_id or boss.get('map')
    if not boss['map']:
        raise SystemExit(f'boss {boss["entry"]} has no creature spawn; pass --map with its instance map')
    stats = stat_modifiers(BossStats(boss['health'] or 0, boss['damage'] or 0, boss['attack_time'] or 0),
                           [BossStats(p['health'] or 0, p['damage'] or 0, p['attack_time'] or 0)
                            for p in facts['peers']])
    damage_info = {int(k): v for k, v in facts['damage_info'].items()}
    uses = boss_spells(facts['schedule'], damage_info, lookup)
    family = family_for_creature_type(boss['type'])
    return {
        'boss': {'entry': boss['entry'], 'name': boss['name'], 'map': boss['map'], 'encounter': boss['encounter']},
        'family': list(family) if family else None,
        'stats': list(stats),
        'peers': facts['peers'],
        'spells': [dict(asdict(use), candidates=[asdict(c) for c in closest_abilities(use.kind, data)])
                   for use in uses],
        'picks': [],
    }


def main(arguments=None):
    parser = argparse.ArgumentParser(description='Draft a boss battle pet from a boss\'s live kit.')
    sub = parser.add_subparsers(dest='command', required=True)
    make = sub.add_parser('draft')
    make.add_argument('--boss', type=int, required=True)
    make.add_argument('--dbc', required=True)
    make.add_argument('--facts')
    make.add_argument('--defaults-file')
    make.add_argument('--database', default='acore_world')
    make.add_argument('--map', type=int)
    make.add_argument('--out', required=True)
    fixture = sub.add_parser('fixture')
    fixture.add_argument('--draft', required=True)
    fixture.add_argument('--ability-base', type=int, required=True)
    fixture.add_argument('--out', required=True)
    sql = sub.add_parser('sql')
    sql.add_argument('--draft', required=True)
    sql.add_argument('--ability-base', type=int, required=True)
    sql.add_argument('--explicit-standin', type=int)
    sql.add_argument('--out', required=True)
    args = parser.parse_args(arguments)
    if args.command == 'draft':
        if args.facts:
            facts = json.loads(Path(args.facts).read_text(encoding='utf-8'))
        elif args.defaults_file:
            facts = facts_from_database(args.boss, args.defaults_file, args.database, args.map)
        else:
            parser.error('draft needs --facts or --defaults-file')
        result = draft(facts, dbc_lookup(args.dbc), pet_data_tables(), args.map)
        Path(args.out).write_text(json.dumps(result, indent=2) + '\n', encoding='utf-8')
        return 0
    boss_draft = json.loads(Path(args.draft).read_text(encoding='utf-8'))
    if args.command == 'fixture':
        fixture_path = HERE.parents[1] / 'tests/fixtures/pet_data.txt'
        known = {int(line.split('\t')[1]) for line in fixture_path.read_text(encoding='utf-8').splitlines()
                 if line.startswith('coa_pet_ability\t')}
        lines = fixture_lines(boss_draft, pet_data_tables(), args.ability_base, known)
        Path(args.out).write_text('\n'.join(lines) + '\n', encoding='utf-8')
        return 0
    if not boss_draft.get('family') or len(boss_draft.get('picks', [])) == 0:
        parser.error('the draft needs a family and picks before SQL is written')
    template = ROOT / 'data/sql/base/db_world/creature_template.sql'
    text = write_sql(boss_draft, pet_data_tables(), args.ability_base, args.explicit_standin,
                     sql_writer.creature_template_columns(template))
    Path(args.out).write_text(text, encoding='utf-8')
    return 0


if __name__ == '__main__':
    sys.exit(main())
