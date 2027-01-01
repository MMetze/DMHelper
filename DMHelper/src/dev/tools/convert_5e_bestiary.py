"""Convert DMHelper's D&D 5e SRD bestiary into Shadowdark- and Deathbringer-style bestiaries.

Usage (from DMHelper/src):
    python dev/tools/convert_5e_bestiary.py

Reads bestiary/DMHelperBestiary.xml (SRD 5.1, Open Game License 1.0a) and writes
bestiary/DMHelperBestiary-shadowdark.xml and bestiary/DMHelperBestiary-deathbringer.xml, which match the templates
resources/monster-shadowdark.xml and resources/monster-deathbringer.xml.

The conversion is a formula, not a hand conversion. The rules are printed into each output file's licence block as
well, so a DM can see how a number was made:
- Level (LV): CR 0 gives LV 0. Otherwise the average, rounded, of two estimates: the 5e hit dice count minus one,
  and a CR curve (CR below 1 gives 1, CR 1-5 gives CR + 1, then 0.75 LV per CR). Hit dice alone rate humanoids too
  high; CR alone rates big monsters too low.
- HP: LV x 4.5 (at least 2), rounded down, plus the CON modifier; at least 1.
- AC, size and the six ability modifiers are kept.
- Attacks: the 5e bonus minus the 5e proficiency bonus for its CR, plus half the LV (rounded down). Damage keeps the
  dice (plus any 'plus ... damage' dice) and drops flat modifiers. Whatever else a hit does (a check, a grapple)
  becomes a feature named after the attack. Multiattack sets the attack counts. Ranged attacks are tagged near or
  far, and melee attacks with more than 5 ft reach near.
- Movement: up to 35 ft is near, up to 65 ft double near, more is triple near; fly/swim/climb/burrow are added in
  brackets. The original 5e speed stays in 'speed' for DMHelper's movement overlay.
- Alignment: lawful is L; chaotic, evil and non-lawful are C; everything else is N.
- Text: distances become close (5 ft), near (up to 30 ft) or far; saving throws become checks with DCs 12, 15 or 18;
  advantage/disadvantage become ADV/DISADV; average damage numbers are dropped.
- Legendary actions are left out. Reactions become features marked (Reaction).
- Deathbringer only: skull rating from LV (0-2: 1, 3-5: 2, 6-9: 3, 10-14: 4, 15+: 5).
"""

import math
import os
import re
import sys
import xml.etree.ElementTree as ET
from xml.sax.saxutils import escape, quoteattr

SOURCE = os.path.join("bestiary", "DMHelperBestiary.xml")
OUTPUTS = {
    "shadowdark": os.path.join("bestiary", "DMHelperBestiary-shadowdark.xml"),
    "deathbringer": os.path.join("bestiary", "DMHelperBestiary-deathbringer.xml"),
}
BESTIARY_MAJOR_VERSION = "2"
BESTIARY_MINOR_VERSION = "4"  # DMHelper::BESTIARY_MINOR_VERSION (dmversion.h); an older value makes DMHelper convert and rewrite the file

XP_TO_CR = {
    0: 0, 10: 0, 25: 0.125, 50: 0.25, 100: 0.5, 200: 1, 450: 2, 700: 3, 1100: 4, 1800: 5, 2300: 6, 2900: 7,
    3900: 8, 5000: 9, 5900: 10, 7200: 11, 8400: 12, 10000: 13, 11500: 14, 13000: 15, 15000: 16, 18000: 17,
    20000: 18, 22000: 19, 25000: 20, 33000: 21, 41000: 22, 50000: 23, 62000: 24, 75000: 25, 90000: 26,
    105000: 27, 120000: 28, 135000: 29, 155000: 30,
}
LOW_CR_MAX = 5
HIGH_CR_LEVELS_PER_CR = 0.75
HP_PER_LEVEL = 4.5
MIN_HP_LEVEL = 0.5
CLOSE_FEET = 5
NEAR_FEET = 30
MOVE_NEAR_FEET = 35
MOVE_DOUBLE_NEAR_FEET = 65
DC_NORMAL_MAX_5E = 13
DC_HARD_MAX_5E = 16
DC_NORMAL, DC_HARD, DC_EXTREME = 12, 15, 18
SKULL_LEVELS = [(2, 1), (5, 2), (9, 3), (14, 4)]
MAX_SKULLS = 5

ABILITIES = ["strength", "dexterity", "constitution", "intelligence", "wisdom", "charisma"]
ABBR = {"Strength": "STR", "Dexterity": "DEX", "Constitution": "CON", "Intelligence": "INT", "Wisdom": "WIS",
        "Charisma": "CHA"}
NUMBER_WORDS = {"one": 1, "two": 2, "three": 3, "four": 4, "five": 5, "six": 6}
NUMBER_PATTERN = "|".join(NUMBER_WORDS)

SHADOWDARK_NOTICE = ("DMHelper is an independent product published under the Shadowdark RPG Third-Party License and "
                     "is not affiliated with The Arcane Library, LLC.")
DEATHBRINGER_NOTICE = ("This bestiary is an independent product for use with Deathbringer RPG and is not affiliated "
                       "with its publishers.")
SECTION_15 = [
    "15 COPYRIGHT NOTICE",
    "Open Game License v 1.0a Copyright 2000, Wizards of the Coast, LLC.",
    "System Reference Document 5.1 Copyright 2016, Wizards of the Coast, Inc.; Authors Mike Mearls, Jeremy Crawford, "
    "Chris Perkins, Rodney Thompson, Peter Lee, James Wyatt, Robert J. Schwalb, Bruce R. Cordell, Chris Sims, and "
    "Steve Townshend, based on original material by E. Gary Gygax and Dave Arneson.",
    "DMHelper converted bestiary Copyright 2027, the DMHelper authors.",
]


def proficiency(cr):
    if cr < 5:
        return 2
    return 2 + math.ceil((cr - 4) / 4)


def band(feet):
    if feet <= CLOSE_FEET:
        return "close"
    if feet <= NEAR_FEET:
        return "near"
    return "far"


def move_band(feet):
    if feet <= MOVE_NEAR_FEET:
        return "near"
    if feet <= MOVE_DOUBLE_NEAR_FEET:
        return "double near"
    return "triple near"


def signed(value):
    return "+%d" % value if value >= 0 else "%d" % value


def sd_dc(dc):
    if dc <= DC_NORMAL_MAX_5E:
        return DC_NORMAL
    if dc <= DC_HARD_MAX_5E:
        return DC_HARD
    return DC_EXTREME


def convert_text(text):
    text = " ".join((text or "").split())
    text = re.sub(r"DC (\d+) (Strength|Dexterity|Constitution|Intelligence|Wisdom|Charisma) saving throws?",
                  lambda m: "DC %d %s check" % (sd_dc(int(m.group(1))), ABBR[m.group(2)]), text)
    text = re.sub(r"DC (\d+) (Strength|Dexterity|Constitution|Intelligence|Wisdom|Charisma)(?: \([\w ]+\))? check",
                  lambda m: "DC %d %s check" % (sd_dc(int(m.group(1))), ABBR[m.group(2)]), text)
    text = re.sub(r"(Strength|Dexterity|Constitution|Intelligence|Wisdom|Charisma) saving throws?",
                  lambda m: "%s checks" % ABBR[m.group(1)], text)
    text = re.sub(r"(Strength|Dexterity|Constitution|Intelligence|Wisdom|Charisma) \(([\w ]+)\) checks?",
                  lambda m: "%s checks (%s)" % (ABBR[m.group(1)], m.group(2).lower()), text)
    text = re.sub(r"\bsaving throws?\b", "check", text)
    text = re.sub(r"\b(failed|successful) saves?\b", r"\1 check", text)
    text = re.sub(r"\b\d+ \((\d+d\d+)(?: ?[+\-\u2212] ?\d+)?\)", r"\1", text)
    text = re.sub(r"\b(\d+)-(?:foot|ft\.?)(?:-radius| radius)?", lambda m: band(int(m.group(1))) + "-sized", text)
    text = re.sub(r"\b(\d+)/(\d+) (?:ft\.|feet)", lambda m: band(int(m.group(1))), text)
    text = re.sub(r"\b(\d+) (?:ft\.|feet|foot)", lambda m: band(int(m.group(1))), text)
    text = re.sub(r"\bdisadvantage\b", "DISADV", text)
    text = re.sub(r"\badvantage\b", "ADV", text)
    text = re.sub(r"\bhit point maximum\b", "max HP", text)
    text = re.sub(r"\bhit points\b", "HP", text)
    text = re.sub(r"^[,;]?\s*(?:and|plus)?\s*", "", text)
    return text[:1].upper() + text[1:]


def level_from_cr(cr):
    if cr <= LOW_CR_MAX:
        return cr + 1
    return LOW_CR_MAX + 1 + (cr - LOW_CR_MAX) * HIGH_CR_LEVELS_PER_CR


def level_for(cr, hit_dice):
    if cr == 0:
        return 0
    match = re.match(r"\s*(\d+)d", hit_dice or "")
    count = int(match.group(1)) if match else 1
    from_dice = max(1, count - 1)
    from_cr = level_from_cr(max(cr, 0)) if cr >= 1 else 1
    return max(1, int(math.floor((from_dice + from_cr) / 2 + 0.5)))


def hit_points_for(level, con_mod):
    return max(1, int(max(level, MIN_HP_LEVEL) * HP_PER_LEVEL) + con_mod)


DAMAGE_SENTENCE = (r"^\s*\d+ \((\d+d\d+)(?: ?[+\-\u2212] ?\d+)?\) \w+ damage"
                   r"((?:,? plus \d+ \(\d+d\d+(?: ?[+\-\u2212] ?\d+)?\) \w+ damage)*)")
FLAT_DAMAGE = r"^\s*(\d+) \w+ damage"
EXTRA_DAMAGE = r"plus \d+ \((\d+d\d+)(?: ?[+\-\u2212] ?\d+)?\) (\w+) damage"


def damage_for(desc):
    """Return (damage, rest): the attack's damage in Shadowdark style and any further hit text (effects)."""
    hit = desc.split("Hit:", 1)[1].strip() if "Hit:" in desc else ""
    match = re.match(DAMAGE_SENTENCE, hit)
    if match:
        parts = [match.group(1)] + ["%s %s" % extra for extra in re.findall(EXTRA_DAMAGE, match.group(2) or "")]
        return " + ".join(parts), hit[match.end():].lstrip(" .")
    match = re.match(FLAT_DAMAGE, hit)
    if match:
        return match.group(1), hit[match.end():].lstrip(" .")
    return "", hit


def range_tag(desc):
    if "Ranged" in desc:
        match = re.search(r"range (\d+)", desc)
        return "far" if (not match or int(match.group(1)) > NEAR_FEET) else "near"
    match = re.search(r"reach (\d+)", desc)
    if match and int(match.group(1)) > CLOSE_FEET:
        return "near"
    return ""


def singular(name):
    return name[:-1] if name.endswith("s") else name


def attack_counts(multiattack, attacks):
    counts = {}
    text = (multiattack or "").lower()
    for attack in attacks:
        key = singular(attack["short"].lower())
        pattern = r"\b(%s)\b (?:\w+ )?(?:attacks? )?(?:with its |with )?%ss?\b" % (NUMBER_PATTERN, re.escape(key))
        match = re.search(pattern, text)
        if match:
            counts[attack["name"]] = NUMBER_WORDS[match.group(1)]
    if not counts and attacks:
        match = re.search(r"\b(%s)\b (?:melee |weapon )*attacks" % NUMBER_PATTERN, text)
        if match:
            counts[attacks[0]["name"]] = NUMBER_WORDS[match.group(1)]
    return counts


def attack_line(attacks, multiattack):
    if not attacks:
        return ""
    counts = attack_counts(multiattack, attacks)

    def one(attack, count):
        tag = (" (%s)" % attack["tag"]) if attack["tag"] else ""
        damage = (" (%s)" % attack["damage"]) if attack["damage"] else ""
        return "%d %s%s %s%s" % (count, attack["short"].lower(), tag, signed(attack["bonus"]), damage)

    joiner = " or " if " or " in (multiattack or "") else " and "
    multi = [one(a, counts[a["name"]]) for a in attacks if a["name"] in counts]
    rest = [one(a, 1) for a in attacks if a["name"] not in counts]
    line = joiner.join(multi)
    if rest:
        line = " or ".join(([line] if line else []) + rest)
    return line


def movement_for(speed):
    """Group the modes by band, walking first: '40 ft., climb 40 ft., fly 80 ft.' -> 'double near (climb), triple
    near (fly)'."""
    bands = {}
    walk = re.match(r"\s*(\d+) ft", speed or "")
    walk_band = move_band(int(walk.group(1))) if (walk and int(walk.group(1)) > 0) else None
    if walk_band:
        bands[walk_band] = []
    for mode, feet in re.findall(r"(fly|swim|climb|burrow) (\d+) ft", speed or ""):
        bands.setdefault(move_band(int(feet)), []).append(mode)
    parts = []
    for name, modes in bands.items():
        parts.append("%s (%s)" % (name, ", ".join(modes)) if modes else name)
    return ", ".join(parts) if parts else "none"


def alignment_for(alignment):
    text = (alignment or "").lower()
    if "non-lawful" in text:
        return "C"
    if "lawful" in text:
        return "L"
    if ("chaotic" in text) or ("evil" in text):
        return "C"
    return "N"


def skulls_for(level):
    for max_level, skulls in SKULL_LEVELS:
        if level <= max_level:
            return skulls
    return MAX_SKULLS


def short_name(name):
    return re.sub(r"\s*\(.*\)$", "", name).strip()


def convert_monster(monster):
    get = monster.get
    cr = XP_TO_CR.get(int(get("experience") or 0), 0)
    prof = proficiency(cr)
    mods = {ability: int(get(ability + "Mod") or 0) for ability in ABILITIES}
    level = level_for(cr, get("hit_dice"))

    attacks = []
    features = []
    multiattack = ""
    for entry in (monster.find("actions") if monster.find("actions") is not None else []):
        name = entry.get("name", "")
        desc = " ".join((entry.get("desc") or "").split())
        if name.lower() == "multiattack":
            multiattack = desc
        elif "Attack:" in desc:
            bonus = int(entry.get("attack_bonus") or 0) - prof + level // 2
            damage, effects = damage_for(desc)
            attacks.append({"name": name, "short": short_name(name), "bonus": bonus,
                            "damage": damage, "tag": range_tag(desc)})
            if effects:
                features.append((short_name(name), convert_text(effects)))
        else:
            features.append((name, convert_text(desc)))
    traits = [(entry.get("name", ""), convert_text(entry.get("desc")))
              for entry in (monster.find("special_abilities") if monster.find("special_abilities") is not None else [])]
    features = traits + features
    for entry in (monster.find("reactions") if monster.find("reactions") is not None else []):
        features.append((entry.get("name", "") + " (Reaction)", convert_text(entry.get("desc"))))

    kind = get("type") or ""
    if get("subtype"):
        kind += " (%s)" % get("subtype")
    cr_text = {0.125: "1/8", 0.25: "1/4", 0.5: "1/2"}.get(cr, "%d" % cr)

    return {
        "name": get("name"),
        "size": (get("size") or "medium").lower(),
        "monster_type": kind,
        "level": level,
        "armor_class": get("armor_class") or "10",
        "hit_points": hit_points_for(level, mods["constitution"]),
        "attacks": attack_line(attacks, multiattack),
        "movement": movement_for(get("speed")),
        "speed": get("speed") or "30 ft.",
        "str_mod": mods["strength"], "dex_mod": mods["dexterity"], "con_mod": mods["constitution"],
        "int_mod": mods["intelligence"], "wis_mod": mods["wisdom"], "cha_mod": mods["charisma"],
        "dmh:initiativeMod": mods["dexterity"],
        "alignment": alignment_for(get("alignment")),
        "features": features,
        "description": "Converted from the SRD 5.1 %s (CR %s) by formula." % (get("name"), cr_text),
    }


def write_bestiary(path, monsters, ogl_text, game):
    scalar_order = ["name", "size", "monster_type", "level", "skull_rating", "armor_class", "hit_points", "attacks",
                    "movement", "speed", "str_mod", "dex_mod", "con_mod", "int_mod", "wis_mod", "cha_mod",
                    "dmh:initiativeMod", "alignment"]
    lines = ["<!DOCTYPE DMHelperBestiaryXML>", "<root>",
             ' <bestiary majorversion="%s" minorversion="%s">' % (BESTIARY_MAJOR_VERSION, BESTIARY_MINOR_VERSION)]
    for monster in monsters:
        data = dict(monster)
        if game == "deathbringer":
            data["skull_rating"] = skulls_for(data["level"])
        attributes = ['private="0"'] + ["%s=%s" % (key, quoteattr(str(data[key])))
                                          for key in scalar_order if key in data]
        lines.append("  <monster %s>" % " ".join(attributes))
        # html fields are read from a CDATA section only (TemplateObject::readXMLValues)
        lines.append("   <description><![CDATA[%s]]></description>" % data["description"].replace("]]>", "]]&gt;"))
        if data["features"]:
            lines.append("   <features>")
            for name, description in data["features"]:
                lines.append("    <entry name=%s description=%s/>" % (quoteattr(name), quoteattr(description)))
            lines.append("   </features>")
        lines.append("  </monster>")
    notice = SHADOWDARK_NOTICE if game == "shadowdark" else DEATHBRINGER_NOTICE
    license_lines = [notice,
                     "The monsters in this file are converted by formula from the System Reference Document 5.1. "
                     "All of their statistics and text are Open Game Content. There is no Product Identity in this "
                     "file.",
                     "Conversion rules: see DMHelper/src/dev/tools/convert_5e_bestiary.py."]
    license_lines += ogl_text + SECTION_15
    lines.append("  <license>")
    lines += ["   <element>%s</element>" % escape(text) for text in license_lines]
    lines.append("  </license>")
    lines += [" </bestiary>", "</root>", ""]
    with open(path, "w", encoding="utf-8", newline="\n") as handle:
        handle.write("\n".join(lines))


def main():
    root = ET.parse(SOURCE).getroot()
    bestiary = root.find("bestiary")
    ogl_text = [" ".join((element.text or "").split()) for element in bestiary.find("license")]
    ogl_text = [text for text in ogl_text if not text.startswith("15 COPYRIGHT NOTICE")]
    monsters = [convert_monster(monster) for monster in bestiary.findall("monster")]
    for game, path in OUTPUTS.items():
        write_bestiary(path, monsters, ogl_text, game)
        print("wrote %d monsters to %s" % (len(monsters), path))
    return 0


if __name__ == "__main__":
    sys.exit(main())
