# Pet battle client addons

These addons are based on azerothcore-linux-server commit 22bb7f3. The CoA journal uses the version 2 protocol
for individual pet copies, breed stats, team selection and release. The server also accepts the original species
protocol. Players need all three addons in the client's `Interface/AddOns/`.

- `AcoreLib` — the hidden addon-whisper transport (`ACORE` prefix) and the hello/ping handshake.
- `wotlk_petbattle` — the battle window: abilities, swaps, the trap, health bars, damage numbers. `/pbtest` holds GM
  tools.
- `wotlk_pets` — the pet journal (`/pets`): pets, abilities, teams, feeding, the follower, the 3D previews, the zone
  levels on the world map and the wild pet blips on the minimap.

`MANIFEST.sha256` pins every file; `tools/pet_data/test_client_addons.py` checks the copies against it (and against an
upstream checkout when `PET_BATTLES_UPSTREAM` names one). `Pets.lua` and `Battle.lua` carry the CoA protocol and
interface changes. Refresh the manifest when updating an addon file.

## Optional pet spell patch

`patch-ZZZZ.MPQ` holds one file, `DBFilesClient\Spell.dbc`: CoA's Spell.dbc with every CoA row unchanged and the
generated pet spells (15000000 onward) appended. It is optional: battles and allies work the same without it.

- **Install**: copy it into the client's `Data/` folder next to the CoA patches. The 3.3.5 client reads each DBC whole
  from the archive that loads last, and lettered patches load in order of their suffix, so the name must sort after
  every CoA patch (`patch-ZZZZ` follows `patch-ZZZLFG`). Delete it to uninstall.
- **Build**: `tools/pet_data/package_pet_spells.py --base-dbc <server dbc>/Spell.dbc --sql
  data/sql/db-world/rev_20261206_01_coa_pet_ability_spells.sql --output patch-ZZZZ.MPQ`. It refuses a base Spell.dbc
  other than the one the SQL was generated for, and reads the archive back before it reports success.
- **Rebuild** whenever CoA ships a new Spell.dbc: a patch built on an older one would hide the newer CoA rows. Run
  `pet_spells.py sql` first, then package again. The marker spell names the base file's hash.
