<!--
Ruleset & Templates guide. Moved from doc/DM Helper Ruleset and Templates.md in WP4 (2026-12-05) and updated:
- 3.5e added (no conditions, no spellbook); 2024 uses the 5e monster sheet; Daggerheart uses "none" initiative.
- Initiative types corrected ("group-monsters", "none"); the Options dialog changes initiative only, not health.
- Conditions: there is no in-app condition editor (K14); per-campaign deltas exist only in the XML.
- spell5e.xml is the spell *template*; spellbook.xml is the spell *library* (user data).
- Customising safely: the user ruleset file, and the data-file update rules (from dev/architecture/data-files.md).
- Monster limited-use resources (perRoundResources) and their manual reset (K7).
- K23 (fixed 2026-12-05): combatantDone in ruleset.xml is read (the old lower-case name still works).
- 2027-01-01: Shadowdark and Deathbringer added (templates, sheets, bestiaries converted from the SRD 5.1).
- Source-file links were turned into plain names: the shipped guide can't link into the source tree.
Audience: DMs who customise rule sets, and developers. Keep the anchors stable.
-->

# Overview {#rs-overview}

DMHelper supports more than one role-playing system. The differences between systems (how initiative is rolled,
how hit points and damage work, what a character sheet and a monster's stat block look like, which conditions exist)
are kept in a small set of pluggable parts, together called the **ruleset and template system**.

A *ruleset* combines:

- two **rule strategies**: one for initiative and one for health;
- **data templates** that list the fields a character, monster or spell has (for example `character5e.xml`);
- **UI templates** that lay those fields out on screen (for example `character5e.ui`);
- a **conditions** list (for example `conditions-5e.xml`);
- optional extras: a default bestiary, a spellbook, the spell template and spell sheet, and the in-battle combatant
  sheet.

DMHelper ships these rulesets:

| Ruleset | Initiative | Health | Character sheet | Monster sheet | Bestiary | Spellbook | Conditions |
|---|---|---|---|---|---|---|---|
| **DnD 5e 2014** | `5e` | `5e` | `character5e` | `monster5e` | `DMHelperBestiary.xml` | Yes | `conditions-5e.xml` |
| **DnD 5e 2024** | `5e` | `5e` | `character5e-2024` | `monster5e` | `DMHelperBestiary.xml` | Yes | `conditions-5e.xml` |
| **DnD 3.5e** | `5e` | `5e` | `character3-5e` | `monster3-5e` | `DMHelperBestiary3-5e.xml` | No | None |
| **DnD 2e** | `2e` | `5e` | `character2e` | `monster2e` | `DMHelperBestiary2e.xml` | No | None |
| **Daggerheart** | `none` | `daggerheart` | `character-daggerheart` | `monster-daggerheart` | `DMHelperBestiary-daggerheart.xml` | No | `conditions-daggerheart.xml` |
| **Shadowdark** | `5e` | `5e` | `character-shadowdark` | `monster-shadowdark` | `DMHelperBestiary-shadowdark.xml` | No | None |
| **Deathbringer** | `group` | `5e` | `character-deathbringer` | `monster-deathbringer` | `DMHelperBestiary-deathbringer.xml` | No | None |

New rulesets can be added without changing DMHelper's code, as long as the existing initiative and health strategies
fit the system.

The Shadowdark and Deathbringer bestiaries are the monsters of the D&D 5e System Reference Document 5.1, converted
by formula to the Shadowdark stat line: level, AC, HP, attacks (ATK), movement (MV), the six ability modifiers and
alignment. Deathbringer monsters also have a skull rating. The conversion rules are listed in each bestiary file's
licence text.

**Who this guide is for.** Sections [1](#rs-overview) to [4](#rs-customise) are for DMs who want to adjust a
ruleset: a house-ruled character sheet, extra conditions, a homebrew monster field. The later sections are a
reference for authors of complete rulesets and for DMHelper developers.

# Core concepts {#rs-concepts}

## Ruleset {#rs-ruleset}

A ruleset is stored *in each campaign*. It's created from a ruleset template when you make a new campaign, and saved
in the campaign file, so a campaign always reopens with the same rules and files, even if the shipped rulesets change.

## Ruleset template {#rs-template}

A ruleset *template* describes one available ruleset. Templates are read from `ruleset.xml` (and from your own
ruleset file, if you have one) when DMHelper starts, and they're what the **Rule Template** list in the **New
Campaign** dialog shows. A campaign remembers the name of the template it was created from, plus any changes you
made for that campaign.

## Rule strategies {#rs-strategies}

Two strategies decide the system-specific parts of combat:

| Strategy | Decides |
|---|---|
| Initiative | How initiative is rolled and how combatants are put in turn order. |
| Health | How hit points, damage and death work, and whether hit points count up or down. |

Each strategy has a *type* string that rulesets refer to:

| Initiative type | Name in DMHelper | Behaviour |
|---|---|---|
| `5e` | D&D 5e Standard Initiative | d20 + initiative modifier; highest first; ties go to the higher modifier. |
| `2e` | D&D 2e Standard Initiative | d10 + weapon speed; **lowest** first. |
| `group` | Group Initiative for Players and Monsters | One roll for the party, one for the monsters. |
| `group-monsters` | Group Initiative for Monsters | Characters roll individually; monsters share one roll. |
| `none` | No Initiative | No rolling or sorting. |

| Health type | Name in DMHelper | Behaviour |
|---|---|---|
| `5e` | D&D 5e Hit Points | Counts down; dead or unconscious at 0. Damage stops at 0; healing can go above maximum. |
| `daggerheart` | Daggerheart Hit Points | Counts up as damage is marked; dead at the maximum. Stays between 0 and the maximum. |

## Template object {#rs-template-object}

A *template object* is the data of one character, monster or spell. Its fields are read and written by name (for
example `name`, `level`, `armor_class`), so the template system can handle any sheet without knowing the game.

## Template factory {#rs-template-factory}

A *template factory* is bound to one data template file. It knows which fields exist, their types and defaults, loads
the matching UI file, and connects each on-screen widget to its field.

## Field formats and computed fields {#rs-formats}

A field can have a *display format* (`dmhFormat`) that adds a prefix or suffix, pads digits or shows a sign, and a
*compute expression* (`dmhCompute`) that derives it from other fields, such as an ability modifier from an ability
score. See [Properties for UI files](#rs-ui-properties).

## Resources {#rs-resources}

A *resource* is a "current / maximum" pair: hit points, spell slots, hit dice, uses of an ability. On a sheet it's
shown as a counter or a row of tick boxes, and players and DMs mark uses by clicking.

Monster templates also have a list of **limited-use abilities**, `perRoundResources`. Each entry has a `name`, a `max`
and a `recharge` (`turn`, `round`, `shortRest` or `longRest`). In battles, each monster shows these as counters with a
use button and a reset button. The `recharge` value is shown as a label only: DMHelper doesn't refill counters
automatically. Use the reset button.

# Rulesets and your data folder {#rs-data-folder}

DMHelper keeps a copy of all ruleset files in your user data folder (`%APPDATA%\DMHelper` on Windows,
`~/Library/Application Support/DMHelper` on macOS), and release builds read them from there.

- **Files that make DMHelper work:** rulesets, character and monster sheet layouts, conditions and the spell sheet
  layout. These are updated automatically the first time you start a new version. If you had changed one of them,
  your version is saved in the `backup` folder first, so nothing is lost. To customise these safely, set up your own
  ruleset file in **Options** instead of editing the originals.
- **Your content:** bestiaries, the spellbook, quick reference, calendar, equipment, shops, random tables and
  images. DMHelper never overwrites these during an update. New versions may ship updated copies, but you keep yours.

Files you add to the data folder yourself are never touched. **Reset File Locations** in **Options** puts *every*
shipped file back, including your bestiary and spellbook; any file you had changed is moved to the `backup` folder
first, with `reset` in its name.

In short: **don't edit the shipped templates in place.** Your changes would be replaced by the next update (you'd
find them in `backup`). Make your own copies and a ruleset file that points at them, as described next.

<!-- Wording from dev/architecture/data-files.md "User-facing summary". Change that file first. -->

# Customise a ruleset safely {#rs-customise}

## Make your own ruleset file {#rs-user-file}

1. Make a folder for your rules, for example `Documents\DMHelper Rules`.
2. Copy the files you want to change from your data folder into it, and rename them, for example
   `character5e.xml` → `character5e-house.xml`, and `ui\character5e.ui` → `ui\character5e-house.ui`.
3. In the same folder, create a ruleset file, for example `my-rulesets.xml`:

   ```xml
   <?xml version="1.0" encoding="UTF-8"?>
   <root>
     <ruleset name="DnD 5e 2014 (house rules)" initiative="5e" health="5e"
              characterdata="./character5e-house.xml" characterui="./ui/character5e-house.ui"
              monsterdata="./monster5e.xml" monsterui="./ui/monster5e.ui" combatantui="./ui/combatant5e.ui"
              bestiary="DMHelperBestiary.xml" spellbook="spellbook.xml"
              spelldata="./spell5e.xml" spellui="./ui/spellbook5e.ui"
              conditions="conditions-5e.xml"/>
   </root>
   ```

   Paths are relative to **your** ruleset file. Copy every file the entry names into your folder (or write the full
   path to the original).
4. In DMHelper, open **Options** › **File Locations** and set **Custom Ruleset File** to `my-rulesets.xml`.
5. Restart DMHelper. Your ruleset now appears in the **New Campaign** dialog's **Rule Template** list.

Give your ruleset a name of its own, so it's clear which one a campaign uses.
<!-- VERIFY (user): a user ruleset whose files are all in the user's folder loads (RuleFactory::readRuleset stores
     _rulesetDir per template; R07 says unresolved names fall back to DnD 5e 2014). Behaviour with a duplicate
     ruleset name is untested. -->

## Change an existing campaign's files {#rs-campaign-files}

A campaign stores its own file paths, so you can switch one campaign to your files without touching the others:
open **Options** with the campaign open, and on the **Campaign** tab browse for the **Character Data Template:**,
**Character UI Template:**, **Monster Data Template:**, **Monster UI Template:**, **Bestiary File:** or **Conditions
File:**.

::: warning
Changing a **data** template can lose fields that the new template doesn't have. DMHelper warns you first. Back up
the campaign before you switch.
:::

The **Initiative** rule can also be changed there. The health rule can't be changed for an existing campaign.

## Add or remove conditions {#rs-conditions}

DMHelper has no screen for editing the list of conditions itself (K14). To change it, copy the conditions file, edit
the copy (see [Add or remove a condition](#rs-edit-condition)), and point your ruleset (or the campaign's
**Conditions File:**) at it. Each campaign can also store additions and changes to its conditions in the campaign file,
but there's currently no way to make those from inside DMHelper.

DnD 3.5e and DnD 2e have no conditions file.

## The "Done" tick box and hit point direction {#rs-flags}

Each campaign can show a **Done** tick box on combatants, and count hit points down or up. You choose both in the
**New Campaign** dialog and can change them on the **Campaign** tab of **Options**.

In a ruleset entry, `hitPointsCountDown="0"` makes new campaigns count up, and `combatantDone="1"` makes them start
with the **Done** tick box on.

# How a ruleset is loaded {#rs-loading}

## At startup {#rs-load-startup}

1. The rule factory reads `ruleset.xml` from the data folder (release builds) or the application folder (debug
   builds), then your own ruleset file, if one is set. Each entry becomes a ruleset template. Paths in an entry are
   relative to the file it came from.
2. The monster and spellbook factories and the quick reference are set up with the default ruleset, so they work
   before a campaign is opened.

## When you create a campaign {#rs-load-new}

1. The **New Campaign** dialog lists the ruleset templates.
2. Picking one fills in its initiative, movement, data and UI files and bestiary. You can change any of them.
3. On **OK**, a ruleset is made from the template (plus your changes) and attached to the new campaign. The initiative
   and health strategies are created from their type strings.

## When you open a campaign {#rs-load-open}

1. The campaign's `<ruleset>` element names its template; the template is looked up. If there's no template with
   that name, **DnD 5e 2014** is used.
2. The campaign's own settings (initiative, file paths, condition changes, flags) are applied on top.
3. The strategies and conditions are created, and the campaign's characters and monsters are read with the matching
   templates.

## When a sheet is shown {#rs-load-sheet}

1. The sheet loads the ruleset's `.ui` file.
2. Every widget with a `dmhValue` property is filled from the matching field, with its `dmhFormat` applied.
3. Edits are written back to the field. Computed widgets refresh when the fields they use change.

# Create a new ruleset {#rs-new}

A new ruleset is new data templates, new UI templates and a new ruleset entry, plus new C++ strategies if none of the
existing initiative or health rules fit.

## Add rule strategies (only if needed) {#rs-new-strategies}

This needs a DMHelper build:

1. Subclass `RuleInitiative` and/or `RuleHealth`, with a unique type string.
2. Implement their methods: rolling, sorting and comparing for initiative; applying damage, counting direction and
   when a combatant is dead or incapacitated for health.
3. Add the new `.cpp` and `.h` files to the explicit source list in `CMakeLists.txt` (the build doesn't glob).
4. Register the types in `RuleFactory` (`createRuleInitiative()` / `createRuleHealth()` and the name lists).

If an existing strategy fits (group initiative is generic, for example), skip this and use its type string.

## Write the data templates {#rs-new-data}

Make the system's templates, for example:

- `character-mysystem.xml`: the character sheet's fields;
- `monster-mysystem.xml`: the monster sheet's fields;
- `conditions-mysystem.xml`: the conditions (optional);
- a spell template (optional).

Templates use the `dmh:` vocabulary:

```xml
<dmh:template>
    <dmh:attribute type="dmh:string"   name="name"/>
    <dmh:attribute type="dmh:integer"  name="level" default="1"/>
    <dmh:attribute type="dmh:boolean"  name="inspiration"/>
    <dmh:attribute type="dmh:resource" name="hit-points"/>
    <dmh:attribute type="dmh:dice"     name="hit-dice" default="1d8"/>

    <dmh:element   type="dmh:html"     name="notes"/>

    <dmh:element   type="dmh:list"     name="spellSlots">
        <dmh:attribute type="dmh:integer"  name="level"/>
        <dmh:attribute type="dmh:resource" name="slots"/>
    </dmh:element>
</dmh:template>
```

| Type | Stored as | Used for |
|---|---|---|
| `dmh:string` | Attribute or text | Names, short text |
| `dmh:integer` | Attribute | Numbers. A value that isn't a whole number loads as 0. |
| `dmh:boolean` | Attribute (`0` / `1`) | Tick boxes |
| `dmh:resource` | Attribute (`current,max`) | Hit points, slots, uses |
| `dmh:dice` | Attribute (`1d8+2`) | Damage, hit dice |
| `dmh:html` | Element (escaped HTML) | Rich text |
| `dmh:list` | Repeated elements | Lists of sub-records |

::: note
Keep numbers in `dmh:integer` and `dmh:dice` fields simple. `5 (10)` or `1-2 HD: 19` load as 0; put the full text in
a separate `dmh:string` field. The 3.5e monster template does this with `armor_class_detail` and `hit_dice_detail`.
Some 2e and Daggerheart bestiary entries still have this problem (K18).
:::

## Lay out the sheets in Qt Designer {#rs-new-ui}

Build the sheets in Qt Designer:

- `ui/character-mysystem.ui`
- `ui/monster-mysystem.ui`
- `ui/combatant-mysystem.ui`: the combatant's row in the battle tracker.

Give every widget that shows a field the dynamic property `dmhValue`, set to the field's name. Add `dmhFormat`,
`dmhCompute`, `dmhWidget` or `dmhCondition` where needed (see [Properties for UI files](#rs-ui-properties)). Build the
whole layout in the `.ui` file; edit `.ui` files in Qt Designer only, never by hand.

## Register the ruleset {#rs-new-register}

Add an entry to your ruleset file (or, for a ruleset that ships with DMHelper, to `resources/ruleset.xml`):

```xml
<ruleset name="My System"
         initiative="group"
         health="5e"
         characterdata="./character-mysystem.xml"
         characterui="./ui/character-mysystem.ui"
         monsterdata="./monster-mysystem.xml"
         monsterui="./ui/monster-mysystem.ui"
         combatantui="./ui/combatant-mysystem.ui"
         bestiary="DMHelperBestiary-mysystem.xml"
         conditions="conditions-mysystem.xml"
         hitPointsCountDown="1"
         movement="distance"/>
```

The `name` is what the **New Campaign** dialog shows.

| Attribute | Meaning |
|---|---|
| `initiative`, `health` | Strategy type strings (see [Rule strategies](#rs-strategies)). |
| `characterdata`, `characterui` | Character template and sheet. |
| `monsterdata`, `monsterui` | Monster template and sheet. |
| `combatantui` | The combatant row in battles. |
| `bestiary` | The default bestiary for new campaigns. |
| `spellbook`, `spelldata`, `spellui` | The spell library, spell template and spell sheet. Leave out for no spellbook. |
| `conditions` | The conditions file. Leave out for no conditions. |
| `quickref` | The quick reference cards (in the `quickref_data.xml` format) shown by **Reference** on the **DMHelper** tab. Leave out for no quick reference: the button is then hidden. |
| `dmscreen` | The DM screen's tables (see [Make a DM screen](#rs-edit-dmscreen)) shown by **DM Screen** on the **DMHelper** tab. Leave out for no DM screen: the button is then hidden. |
| `hitPointsCountDown` | `1` (default) counts down; `0` counts up. |
| `movement` | `distance` for one speed in feet, or `range;short;medium;long` for range bands (Daggerheart uses `range;10;30;100`). |
| `combatantDone` | `1` shows the **Done** tick box on combatants; `0` (default) doesn't. |

## Ship it {#rs-new-ship}

For a ruleset that ships *with* DMHelper (a developer task):

- add new `.cpp`/`.h` files to `CMakeLists.txt`;
- put the data and UI files in `resources/` and `resources/ui/`. They're copied to the user's data folder on start;
- classify any new file in `dev/architecture/data-files.md`. Templates matching `monster*`, `character*` or
  `conditions*`, and DM screens matching `dmscreen*`, are refreshed on update automatically; a new spell template
  must be added to `APP_OWNED_CORE_DATA_PATTERNS` by name;
- optionally ship a starter bestiary in `bestiary/`, named in the entry's `bestiary` attribute.

# Change an existing ruleset {#rs-edit}

Work on your own copies (see [Customise a ruleset safely](#rs-customise)).

## Add a field {#rs-edit-field}

1. Add the `<dmh:attribute>` or `<dmh:element>` to your copy of the data template.
2. In Qt Designer, add a widget to your copy of the `.ui` file and set its `dmhValue` to the field name.
3. Existing characters and monsters show the field's `default` until someone edits it.

Don't rename or retype existing fields: campaigns and bestiaries aren't converted, so the old values would be lost.

## Change a computed value or a format {#rs-edit-format}

Edit the widget's `dmhCompute` or `dmhFormat` property in Qt Designer. No code change is needed. For example,
`int;0..20;signed;prefix:AC ` shows the number with a sign, limits it to 0 to 20, and puts "AC " in front, while the
stored value stays a plain number.

## Add or remove a condition {#rs-edit-condition}

Edit your copy of the conditions file. Each condition has an `id`, a `title`, an `icon`, a `description` and,
optionally, a `group` for related conditions (like the levels of exhaustion). Campaigns that use the file pick up the
changes the next time they're opened.

## Make a DM screen {#rs-edit-dmscreen}

A DM screen is an XML file of tabs and tables. DMHelper builds the screen from it when it opens, so you only write
data. Start from a copy of a shipped one (`dmscreen5e.xml`, `dmscreen5e-2024.xml` or `dmscreen-daggerheart.xml`) and
name your copy in your ruleset entry's `dmscreen` attribute.

```xml
<dmscreen name="My System">
  <attribution>Credits and licence text, shown at the bottom of every tab.</attribution>
  <tab title="Weapons">
    <row>
      <section title="Melee Weapons" split="2">
        <column key="name" title="Name"/>
        <column key="damage" title="Damage"/>
        <column key="notes" title="Notes" wrap="1" width="300"/>
        <group title="Swords">
          <item name="Longsword" damage="1d8" notes="Versatile"/>
        </group>
      </section>
    </row>
  </tab>
</dmscreen>
```

| Element | Meaning |
|---|---|
| `tab` | One tab. Write `&&` for an `&` in its `title`. |
| `row` | Sections side by side. A `section` directly in a `tab` gets a row of its own. |
| `section` | A titled table. `split="2"` (or more) shows a long table as that many columns of rows side by side. |
| `column` | A table column. Each `item` attribute named after a column's `key` fills that cell. `align` is `left`, `center` or `right`; `wrap="1"` wraps long text at `width` pixels. |
| `group` | A heading row across the table, with its items inside. |
| `item`, `subitem` | A row of the table; a `subitem` inside an `item` is shown indented under it. |
| `note` | A paragraph under the table. A section with only notes shows just the text. |

DMHelper reads the file the first time you open the DM screen after opening the campaign, so reopen the campaign to
see your changes. If the file can't be read, **DM Screen** shows a warning.

## Tune combat behaviour {#rs-edit-combat}

Change `initiative`, `health`, `hitPointsCountDown` or `movement` on your ruleset entry (see the table under
[Register the ruleset](#rs-new-register)). New campaigns use the new values; existing campaigns keep their own settings.

# Reference: data files {#rs-ref-xml}

All in `resources/` (copied to the data folder). "App-owned" files are refreshed on update; "user data" never is
(see [Rulesets and your data folder](#rs-data-folder)).

| File | Owner | What it is |
|---|---|---|
| `ruleset.xml` (+ `ruleset.xsd`) | App | The list of rulesets. Read at startup. |
| `character5e.xml` | App | D&D 5e (2014) character template. |
| `character5e-2024.xml` | App | D&D 5e (2024) character template, with species. |
| `character3-5e.xml` | App | D&D 3.5e character template. |
| `character2e.xml` | App | AD&D 2nd edition character template. |
| `character-daggerheart.xml` | App | Daggerheart character template (hope, stress, evasion, domains...). |
| `character-shadowdark.xml` | App | Shadowdark character template (ancestry, title, luck token, gear slots, talents...). |
| `character-deathbringer.xml` | App | Deathbringer character template: the Shadowdark one plus times downed and Prestige Talents. |
| `character.xsd` | App | Schema for the `dmh:template` vocabulary. |
| `monster5e.xml` | App | D&D 5e monster template, used by both 5e rulesets. Includes `perRoundResources`. |
| `monster3-5e.xml` | App | D&D 3.5e monster template. `armor_class_detail` and `hit_dice_detail` hold the full AC and HD text; the shipped sheet doesn't show them yet. |
| `monster2e.xml` | App | AD&D 2e monster template. |
| `monster-daggerheart.xml` | App | Daggerheart adversary template. |
| `monster-shadowdark.xml` | App | Shadowdark monster template. `movement` holds the Shadowdark text ("double near (fly)"); `speed` holds the distance in feet, which the movement overlay uses. |
| `monster-deathbringer.xml` | App | Deathbringer monster template: the Shadowdark one plus `skull_rating`. |
| `conditions-5e.xml` | App | D&D 5e conditions, including the exhaustion group. |
| `conditions-daggerheart.xml` | App | Daggerheart conditions. |
| `spell5e.xml` | App | The spell **template**: the fields a spell has. |
| `spellbook.xml` (+ `spellbook.xsd`) | User | The spell **library**: the spells themselves. |
| `DMHelperBestiary*.xml` | User | The bestiaries, one per system. |
| `dmscreen5e.xml`, `dmscreen5e-2024.xml`, `dmscreen-daggerheart.xml` | App | The DM screens of the D&D 5e (2014 and 2024) and Daggerheart rulesets. |
| `equipment.xml` (+ `.xsd`) | User | Equipment and magic items, for the market generator. |
| `shops.xml` (+ `.xsd`) | User | Settlement sizes, shops and their odds, for the market generator. |
| `calendar.xml` (+ `.xsd`) | User | Calendars: months, weekdays, leap years and special days. |
| `quickref_data.xml` (+ `.xsd`) | User | The quick reference cards. |
| `tables/` | User | Random tables, one file per table. Add your own. |
| `dmh_default_frame.png`, `dmh_default_mask.png` | User | The default token frame and mask for the token editor. |

# Reference: UI files {#rs-ref-ui}

All in `resources/ui/`. Each is a Qt Designer file; widgets carry the `dmh*` properties described in [Properties for
UI files](#rs-ui-properties). All are app-owned.

| File | Used for |
|---|---|
| `character5e.ui`, `character5e-2024.ui`, `character3-5e.ui`, `character2e.ui`, `character-daggerheart.ui`, `character-shadowdark.ui`, `character-deathbringer.ui` | Character sheets. |
| `monster5e.ui`, `monster3-5e.ui`, `monster2e.ui`, `monster-daggerheart.ui`, `monster-shadowdark.ui`, `monster-deathbringer.ui` | Monster sheets in the bestiary. (`monster5e-2024.ui` ships too, but no shipped ruleset uses it.) |
| `combatant5e.ui` | The combatant row in battles, for the 5e, 3.5e, 2e, Shadowdark and Deathbringer rulesets. |
| `combatant-daggerheart.ui` | The combatant row in Daggerheart battles. |
| `condition.ui` | One condition in the condition picker. |
| `action.ui` | One monster action, reaction or legendary action. |
| `feature.ui` | One feature, trait or talent (any list entry with a name and a description). |
| `experience.ui` | One Daggerheart experience. |
| `resource.ui` | One "current / maximum" counter. |
| `spellSlot.ui` | One spell slot level. |
| `spellbook5e.ui` | The spell sheet in the spellbook. |

# Properties for UI files {#rs-ui-properties}

Bindings are Qt Designer *dynamic properties* on a widget. Add them with the **+** button in Designer's property
editor.

## dmhValue {#rs-prop-value}

The name of the field the widget shows. Needed on every bound widget, for example `name`, `armor_class`,
`hit-points`. Inside a list entry, use the field name within the entry.

## dmhWidget {#rs-prop-widget}

A hint for widgets that need more than reading and writing a value. `resource` turns the widget into a "current /
maximum" counter; `spellSlot` uses the spell-slot version. A list's scroll area names the `.ui` file to use for each
entry.

## dmhFormat {#rs-prop-format}

A format, with parts separated by semicolons:

- `int` or `string`: the kind of value;
- `min..max`: limit a number to a range;
- `signed`: always show `+` on positive numbers;
- `pad:N`: pad a number to N digits;
- `prefix:TEXT`, `suffix:TEXT`: text before or after the value;
- `separator:TEXT`: show each `/` in a text value as TEXT, for example `separator:|` shows thresholds `7/14` as
  `7|14`;
- `resource:current`, `resource:max`: for a resource field (a current and a maximum, such as hit points `5/7`), show
  and edit only the current value, or only the maximum.

The format is applied for display and removed before the value is stored: you see `AC 15`, the field holds `15`.

## dmhCompute {#rs-prop-compute}

An arithmetic expression using other fields of the same sheet, for example `(dexterity - 10) / 2` for a 5e ability
modifier. Computed widgets are read-only and update when the fields they use change.

## dmhCondition {#rs-prop-condition}

Shows the widget only when a condition is true, so one sheet can hold fields that apply only sometimes. Conditions
compare fields with `==`, `!=`, `>=`, `<=`, `>` or `<`, joined with "and".
<!-- VERIFY (user): dmhCondition syntax (R20: AND-joined comparisons); no shipped sheet uses it yet. -->

# Appendix: files not to edit by hand {#rs-dont-edit .unnumbered}

- `*.ui`: always edit in Qt Designer.
- The shipped files in your data folder: copy them and edit the copies (see [Customise a ruleset
  safely](#rs-customise)).
- For developers: `*.qrc` only with care, and never the prebuilt binary folders (`vlc*/`, `bin-*/`).

# Appendix: glossary {#rs-glossary .unnumbered}

| Term | Meaning |
|---|---|
| Ruleset | A campaign's bundle of rule strategies, templates and files. |
| Ruleset template | An entry in `ruleset.xml` or your own ruleset file: the recipe for new campaigns. |
| Rule strategy | The initiative or health rule, chosen by type string. |
| Data template | A `dmh:template` XML file that lists a sheet's fields. |
| UI template | A Qt Designer `.ui` file with `dmh*` properties. |
| Template object | One character, monster or spell. |
| Resource | A "current / maximum" field. |
| Limited-use ability | A monster's `perRoundResources` entry: a counter with a manual reset. |
| Condition | A status such as *blinded*, *grappled* or *restrained*. |
| Condition delta | A campaign's changes to its ruleset's conditions, stored in the campaign file. |
| App-owned file | A shipped file DMHelper refreshes on update, with a backup of your copy. |
| User data | A file DMHelper never overwrites on update. |
