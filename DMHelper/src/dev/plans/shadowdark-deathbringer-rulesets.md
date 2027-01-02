# Plan: Shadowdark and Deathbringer rulesets

Status: **withdrawn, 2027-01-02.** The user had both rulesets removed: the `ruleset.xml` entries, templates, sheets,
bestiaries, `dev/tools/convert_5e_bestiary.py` and the guide text. None of the files named below exist any more. The
rest of this plan is kept unchanged as a record of what was built on 2027-01-01.

Neither the user nor Claude knows these games first-hand: every rules statement
below comes from the publishers' pages, reviews and previews, and is marked *(check)* where the rulebook must confirm
it.

**Decided 2027-01-01 (user):**
- D1: the user checked the legal side and it's fine. The product may say "Supports Shadowdark RPG and Deathbringer
  RPG", so the rulesets are named **Shadowdark** and **Deathbringer**. The user is asking the Shadowdark owner whether
  the quickstart PDF's contents (monsters) may be included. Until then the bestiaries ship only converted SRD content.
- D2: the bestiaries are the 325 SRD 5.1 (OGL) monsters, converted by formula to the Shadowdark stat line by
  `dev/tools/convert_5e_bestiary.py`, with the OGL text, a Section 15 notice and the Shadowdark attribution line.

- D3 (2027-01-01): the user approved creating the four sheets. They were generated in the style of the Daggerheart
  sheets (every field bound by `dmhValue`, every list through `feature.ui`) and opened in Qt Creator for the user to
  re-save.

**Built 2027-01-01 (phases 1–3 and 5):** `resources/character-shadowdark.xml`, `resources/monster-shadowdark.xml`,
`resources/character-deathbringer.xml`, `resources/monster-deathbringer.xml`, the four `resources/ui/*-shadowdark.ui`
and `*-deathbringer.ui` sheets, `bestiary/DMHelperBestiary-shadowdark.xml`, `bestiary/DMHelperBestiary-deathbringer.xml`,
`dev/tools/convert_5e_bestiary.py`, and the two `ruleset.xml` entries (`5e` and `group` initiative, `5e` health,
`combatant5e.ui`). Guides updated (ruleset tables, Rule Template list, characters table, conditions, spellbook, DM
Screen, licence notices). Build and CTest pass (`ruleset_data_Shadowdark`, `ruleset_data_Deathbringer`,
`ruleset_character_player_field` with 7 templates). Checked in the app:
- a Shadowdark campaign: character sheet, bestiary sheet, and two Aboleths in a battle (initiative d20 − 1, 60 HP,
  AC 17);
- a Deathbringer campaign: group initiative and the skull rating in the bestiary.

**Changes found while building:**
- All character lists are name + description, so they can use the existing `feature.ui`. No new entry widgets were
  needed.
- Bestiary html fields must be in CDATA, and shipped bestiaries must carry the current `BESTIARY_MINOR_VERSION` (2.4).
  Otherwise DMHelper takes the conversion path and writes a `_converted_` backup when it loads the file. The
  Daggerheart bestiary was moved from 2.3 to 2.4 on 2027-01-01 (for `<monster>` files both paths read the same). The
  5e, 3.5e and 2e bestiaries still say 2.3.

**Left:** phase 4 (`clockwise` turn order) only if asked; D8 (a rules check by someone with the books); the
quickstart monsters if The Arcane Library agrees.

**Deviations from the text below:** the monster templates also have `monster_type`, `armor_class_detail` (e.g.
"chainmail + shield") and `speed`, the original distance in feet, which DMHelper's movement overlay reads (a number
at the start of `speed`, `battledialogmodelmonsterclass.cpp`). `movement` holds the Shadowdark text ("double near
(fly)"). The Deathbringer "Rolls" modifier mentioned in one conversion guide isn't a field yet *(check)*.

## Short answer: how much does this touch?

Mostly data, not code. A ruleset in DMHelper is one line in `resources/ruleset.xml` pointing at a character
template, a monster template, three `.ui` sheets and a bestiary (see the Ruleset & Templates guide,
`doc-src/ruleset/ruleset.md`). Shadowdark and Deathbringer are both close to old-school D&D, so they can use the
existing 5e health rule and existing turn-order rules. The only possible C++ work is an optional new turn-order rule
for Shadowdark (phase 4).

| | Shadowdark | Deathbringer |
|---|---|---|
| Publisher | The Arcane Library | Professor DM / Roll For Combat (standalone game, 2026) |
| Licence | Shadowdark RPG Third-Party License v1.1: attribution line required; the Shadowdark name and logo are trademarks, not licensed | Not found. Needs the user (D1) |
| Character | Six abilities (3–18, modifiers as in 5e *(check)*), ancestry, class, level, XP, title, alignment, background, deity, HP, AC, attacks, talents, spells, gear slots, coins, languages, luck token *(check)* | Shadowdark-compatible, plus a count of times dropped to 0 HP and the Prestige Talents those give *(check)* |
| Monster | Short stat line: AC, HP (fixed, not rolled), attacks, movement, six ability *modifiers*, alignment, level, special features *(check)* | Shadowdark-compatible stat blocks, plus a skull rating 1–5 (danger signal, not maths) |
| Turn order | Each side rolls (d20 + DEX); highest goes first, then clockwise around the table; the GM is one seat *(check)* | No rolls: whoever starts the fight acts first, then their side |
| Health | HP count down; a PC at 0 is dying on a short timer *(check)* | HP count down; 0 HP twice scars the character and gives a Prestige Talent; the third time, one last automatic critical action, then down |
| Distances | Close / near / far bands *(check)* | Three zones on an 18-inch round mat |
| DM-facing extras | Torches burn one hour of real time: the existing Countdown tool fits | Skull rating on monsters |

## Decisions needed (phase 0)

- **D1. Licences (user).** Read the Shadowdark Third-Party License v1.1 (in the Creator Kit and the core rulebook)
  and whatever Deathbringer publishes. Answer three questions for each game:
  1. May the ruleset appear in DMHelper's **Rule Template** list under the game's name? If not, use a descriptive
     name (e.g. "Old-School (Shadowdark compatible)").
  2. What attribution text is required, and where? The Shadowdark FAQ gives: "[Product] is an independent product
     published under the Shadowdark RPG Third-Party License and is not affiliated with The Arcane Library, LLC."
  3. May the bestiary ship monsters from the rulebook?

  *Recommendation:* until the answers are in, ship no rulebook text, tables or monsters. Only our own field names,
  sheets and sample monsters.
- **D2. Bestiary content.** CTest's `ruleset_data_<name>` check (`smoketestrunner.cpp`) fails if a ruleset's bestiary
  has no named monster, so an empty bestiary breaks the build's test run. Options:
  (a) ship two or three **original** sample monsters written for DMHelper, which also show the format *(recommended)*;
  (b) ship an empty bestiary and let the check accept a ruleset marked as having none;
  (c) ship rulebook monsters, only if D1.3 allows.
- **D3. Who builds the sheets.** Four new `.ui` files (character and monster for each game). Options:
  (a) I copy the 2e sheets and adapt them with your approval, then open them in Qt Creator for you to re-save,
  as done for earlier `.ui` work *(recommended)*;
  (b) you build them in Qt Designer from the field lists in phases 1 and 3.
- **D4. Shadowdark turn order.** (a) First version uses the existing `5e` rule: everyone rolls d20 + DEX and acts
  high to low. Simple, but not the book's clockwise order. (b) Later add a `clockwise` rule (phase 4). *Recommended:
  (a) now, then (b) if a Shadowdark player asks for it.*
- **D5. Deathbringer turn order.** Use the existing `group` rule: the **Roll Initiative** dialog asks for one value
  for PCs and one for monsters, and the DM types the higher one for the side that started *(recommended)*. The
  other option is `none`, where the DM orders the list by hand.
- **D6. Movement.** `movement="distance"` (feet) for both, until someone with the books confirms the band sizes.
  Range bands use the Daggerheart format `range;short;medium;long`, but Shadowdark's *far* has no fixed size and
  Deathbringer's zones are a mat, not distances.
- **D7. Conditions, spellbook, DM Screen.** None in the first version, the same as 2e and 3.5e: no `conditions`,
  `spellbook` or `dmscreen` attribute, so those buttons stay hidden. Each would be rulebook content (D1).
- **D8. Rules check (user, or someone with the books).** Confirm the field lists below, especially every line
  marked *(check)*, before phase 1 starts.

## Design rules for both games

1. **Reuse 5e key names wherever the meaning is the same:** `name`, `size`, `armor_class`, `hit_points`, and
   `strength` … `charisma` for characters. Existing code then works unchanged:
   - `RuleInitiative::initiativeModFor` reads `dexterity` and converts it with the 5e formula (the same table as
     Shadowdark's *(check)*);
   - `RuleHealth5e::rollInitial` uses fixed `hit_points` when the template has no `hit_dice`, which is exactly
     Shadowdark's fixed monster HP;
   - the default HP keys (`RULESET_DEFAULT_*_HP_KEY` in `ruleset.cpp`) need no override attributes.
2. **Monsters store ability modifiers, not scores.** Each bestiary monster also gets `dmh:initiativeMod` set to its
   DEX modifier, as the 3.5e bestiary does, so initiative doesn't try to convert a modifier as if it were a score.
3. **Character templates copy the infrastructure fields** from `character2e.xml` (`_baseID`, `type`, `name`,
   `active`, `expanded`, `row`, `dndBeyondID`, `icon`, `size`, `conditions`) and must have `player`. The CTest
   check `ruleset_character_player_field` requires it.
4. **Templates only add fields later; never rename or retype one** (data-files.md), because bestiaries and
   campaigns aren't migrated.
5. **File names follow the existing patterns**, so no change to `APP_OWNED_CORE_DATA_PATTERNS` is needed:
   `character-<game>.xml` and `monster-<game>.xml` are app-owned (`character*`, `monster*`), `ui/*-<game>.ui` are
   app-owned shipped UI, and `DMHelperBestiary-<game>.xml` is user data (copy if missing).

## Phase 1: Shadowdark data

Files to create:
- `resources/character-shadowdark.xml`: infrastructure fields (rule 3) plus `player`, `ancestry`, `class`, `level`,
  `experience`, `title`, `alignment`, `background`, `deity`, the six abilities, `armorClass`/`hitPoints`/`maximumHp`
  (names as `character2e.xml` uses them, so the combatant row and health keys match), `luck_token` (boolean),
  `gear_slots`, coins (`gold`, `silver`, `copper`), `languages`, and lists `attacks`, `talents`, `spells`,
  `gear`, plus `notes`.
- `resources/monster-shadowdark.xml`: `private`, `name`, `size`, `icon`, `level`, `armor_class`, `hit_points`,
  `attacks` (string), `movement` (string), six modifiers (`str_mod` … `cha_mod`), `alignment`, `description`,
  and a `features` list (name + description) as in `monster-daggerheart.xml`.
- `bestiary/DMHelperBestiary-shadowdark.xml`: per D2; current bestiary major version.

Files to change:
- `resources/ruleset.xml`: one entry, for example
  `name="Shadowdark" initiative="5e" health="5e" movement="distance" characterdata="./character-shadowdark.xml"
  characterui="./ui/character-shadowdark.ui" monsterdata="./monster-shadowdark.xml"
  monsterui="./ui/monster-shadowdark.ui" combatantui="./ui/combatant5e.ui"
  bestiary="DMHelperBestiary-shadowdark.xml" combatantDone="0"`. Name per D1.1.

Check: the install step copies `bestiary/` and `resources/` as folders; confirm the new files reach
`out/build/windows-debug` and the installer without a list change.

## Phase 2: Shadowdark sheets (`.ui`, per D3)

- `resources/ui/character-shadowdark.ui` and `resources/ui/monster-shadowdark.ui`. Widgets bind to template keys by
  object name, so every key in phase 1 needs a widget with exactly that name. A typo fails silently: the field is
  just missing. Check every key against the sheet after saving.
- The combatant row reuses `combatant5e.ui`. Confirm it only reads keys that the Shadowdark templates have.

## Phase 3: Deathbringer

- `resources/character-deathbringer.xml`: the Shadowdark character plus `times_downed` (integer 0–3) and a
  `prestige_talents` list *(check the real field names in the book)*.
- `resources/monster-deathbringer.xml`: the Shadowdark monster plus `skull_rating` (integer 1–5).
- `bestiary/DMHelperBestiary-deathbringer.xml`: per D2.
- `resources/ui/character-deathbringer.ui`, `resources/ui/monster-deathbringer.ui` (per D3; start from the
  Shadowdark sheets).
- `resources/ruleset.xml`: entry with `initiative="group"` (D5), `health="5e"`, `movement` per D6.
- Separate files rather than shared ones, so each game can change without touching the other.

## Phase 4 (optional, per D4 b): `clockwise` turn order

- New `ruleinitiativeclockwise.h/.cpp` (subclass of `RuleInitiative`), added to `CMakeLists.txt`. Registered in
  `RuleFactory::createRuleInitiative` and the type list in `rulefactory.cpp`.
- Roll: one value per PC and one for the monsters, reusing `InitiativeListDialog` as `RuleInitiativeGroup` does.
- Sort: the highest roller first, then the others in seat order: PCs in party order, with the monsters as one seat
  after the last PC. A GM seat setting is left for later.
- CTest: a new `ruleset_initiative_clockwise_order` check with a fixed roll.
- This is the only phase with C++. It changes no serialised class: the type string is already saved per campaign.

## Phase 5: tests and docs (with each phase, not at the end)

- **CTest:** `ruleset_data_<name>` picks up the new entries by itself (templates parse, files exist, bestiary
  loads). `ruleset_character_player_field` covers the new character templates.
- **In the app, per ruleset:**
  - make a new campaign and add a character; the sheet shows every field and saves and reopens;
  - open the bestiary and add a monster to a battle: fixed HP, initiative uses the DEX modifier, and for
    Deathbringer the skull rating shows;
  - roll initiative (`5e` / `group`);
  - save and reopen the campaign.
- **Guides (`doc-src/`):**
  - `ruleset/ruleset.md`: the ruleset table (line ~35) and the data-file table (~420);
  - `users-guide/02-campaigns.md`: the Rule Template list;
  - `users-guide/03-characters.md`: the ruleset table;
  - `07-encounters.md` (conditions), `08-effects.md` (spellbook) and `11-reference.md` (DM Screen): add the new
    rulesets to the "doesn't have" lists;
  - `getting-started.md`: the licence notices (~line 319), with the D1.2 attribution text.
- **Records:** `dev/architecture/data-files.md`, a decision-log line only (the patterns already match); a smoke
  script in `testdata/smoke` (new campaign per ruleset); `docs-project/feature-coverage.csv` rows if the docs
  project is still open.
- Build, CTest and `python docs-project/tools/check_docs.py` after each phase.

## Order and size

| Phase | Needs | Files | C++ |
|---|---|---|---|
| 0 | user | none | no |
| 1 | D1, D2, D8 | 3 new, 1 changed | no |
| 2 | D3 | 2 new `.ui` | no |
| 3 | phase 1–2, D5 | 5 new, 1 changed | no |
| 4 | D4 = b | 2 new, 2 changed + CMake | yes, ~250 lines |
| 5 | with each phase | docs, smoke script | no |

## Risks

- **Licence:** the biggest unknown, and Deathbringer's terms weren't found at all. D1's default ships none of the
  publishers' content.
- **Rules accuracy:** field lists are from previews and reviews. D8 must confirm them before phase 1, because
  renaming a field later isn't allowed (rule 4).
- **Sheets:** silent key/widget name mismatches (phase 2 check).
- **Older DMHelper versions** opening a campaign that uses a new ruleset: check what they show (the campaign
  stores its ruleset's file names; an older install lacks those files).
