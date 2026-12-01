import hashlib
import os
import re
import unittest
from pathlib import Path

CLIENT = Path(__file__).resolve().parents[2] / 'client'
ADDONS = CLIENT / 'AddOns'
MANIFEST = CLIENT / 'MANIFEST.sha256'
COA_ADDON_CHANGES = {'AddOns/wotlk_pets/Pets.lua', 'AddOns/wotlk_petbattle/Battle.lua', 'AddOns/wotlk_pets/Runes.lua',
                     'AddOns/wotlk_pets/wotlk_pets.toc'}
OPENERS = {'function', 'if', 'do', 'repeat'}
CLOSERS = {'end', 'until'}


def lua_words(text):
    words = []
    position = 0
    while position < len(text):
        if text.startswith('--', position):
            long = re.match(r'--\[(=*)\[', text[position:])
            if long:
                position = text.index(']' + long.group(1) + ']', position) + len(long.group(1)) + 2
            else:
                newline = text.find('\n', position)
                position = len(text) if newline < 0 else newline
            continue
        long = re.match(r'\[(=*)\[', text[position:])
        if long:
            position = text.index(']' + long.group(1) + ']', position) + len(long.group(1)) + 2
            continue
        char = text[position]
        if char in '"\'':
            position += 1
            while text[position] != char:
                if text[position] == '\n':
                    raise ValueError(f'unterminated string at {position}')
                position += 2 if text[position] == '\\' else 1
            position += 1
            continue
        word = re.match(r'[A-Za-z_]\w*', text[position:])
        if word:
            words.append(word.group(0))
            position += len(word.group(0))
            continue
        position += 1
    return words


def lua_blocks_balance(text):
    depth = 0
    for word in lua_words(text):
        if word in OPENERS:
            depth += 1
        elif word in CLOSERS:
            depth -= 1
            if depth < 0:
                return False
    return depth == 0


def manifest():
    rows = {}
    for line in MANIFEST.read_text(encoding='utf-8').splitlines():
        digest, path = line.split(None, 1)
        rows[path.strip()] = digest
    return rows


class ClientAddonsTest(unittest.TestCase):
    def test_manifest_matches_files(self):
        rows = manifest()
        files = {p.relative_to(CLIENT).as_posix() for p in ADDONS.rglob('*') if p.is_file()}
        self.assertEqual(set(rows), files)
        for path, digest in rows.items():
            self.assertEqual(hashlib.sha256((CLIENT / path).read_bytes()).hexdigest(), digest, path)

    def test_tocs_load_their_files(self):
        tocs = list(ADDONS.glob('*/*.toc'))
        self.assertEqual(sorted(t.parent.name for t in tocs), ['AcoreLib', 'wotlk_petbattle', 'wotlk_pets'])
        for toc in tocs:
            lines = toc.read_text(encoding='utf-8').splitlines()
            self.assertIn('## Interface: 30300', lines, toc.name)
            for name in (line.strip() for line in lines if line.strip() and not line.startswith('#')):
                self.assertTrue((toc.parent / name).is_file(), f'{toc.name}: {name}')

    def test_every_addon_action_reaches_the_server(self):
        source = (CLIENT.parent / 'src' / 'CoAPetBattles.cpp').read_text(encoding='utf-8')
        forwarded = set()
        for actions, module in re.findall(r'for \(char const\* action : \{([^}]*)\}\)\s*Forward\("(\w+)", action\)',
                                          source):
            forwarded |= {(module, action) for action in re.findall(r'"(\w+)"', actions)}
        sent = set()
        for path in ADDONS.rglob('*.lua'):
            sent |= set(re.findall(r'Send\("(pb[jt])", "(\w+)"', path.read_text(encoding='utf-8')))
        gm_tools = {('pbt', 'fx'), ('pbt', 'trace'), ('pbt', 'bad')}
        self.assertEqual(sorted(sent - gm_tools - forwarded), [])

    def test_lua_blocks_balance(self):
        for path in ADDONS.rglob('*.lua'):
            self.assertTrue(lua_blocks_balance(path.read_text(encoding='utf-8')), path.name)

    def test_block_checker_catches_a_missing_end(self):
        self.assertTrue(lua_blocks_balance('local function f() if x then return "end" end end -- end'))
        self.assertFalse(lua_blocks_balance('local function f() if x then return 1 end'))
        self.assertFalse(lua_blocks_balance('for i = 1, 2 do end end'))

    def test_rune_tab_is_loaded_after_the_journal(self):
        lines = (ADDONS / 'wotlk_pets' / 'wotlk_pets.toc').read_text(encoding='utf-8').splitlines()
        self.assertLess(lines.index('Pets.lua'), lines.index('Runes.lua'))

    def test_matches_upstream_when_available(self):
        upstream = os.environ.get('PET_BATTLES_UPSTREAM')
        if not upstream:
            self.skipTest('PET_BATTLES_UPSTREAM is not set')
        for path in manifest().keys() - COA_ADDON_CHANGES:
            source = Path(upstream) / 'addons' / Path(path).relative_to('AddOns')
            self.assertEqual(source.read_bytes(), (CLIENT / path).read_bytes(), path)


if __name__ == '__main__':
    unittest.main()
