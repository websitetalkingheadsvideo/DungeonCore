"""Add Tagline + ShortDescription to character-sheets.json and schema."""

from __future__ import annotations

import json
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SHEETS_PATH = ROOT / "Data" / "character-sheets.json"
SCHEMA_PATH = ROOT / "Data" / "character-sheet.schema.json"

# Draft flavor for L_MonsterTierGallery defenders (30). Invaders get empty stubs.
DEFENDER_COPY: dict[str, tuple[str, str]] = {
    "Orcs.Worker": (
        "Pick and shovel, not a warband.",
        "Goblin-orc digger that expands tunnels and re-arms traps between raids. Barely fights; flees when invaders breach.",
    ),
    "Orcs.Minion": (
        "Stocky line fodder with a war cry.",
        "Cheap melee fighter spawned in packs. Holds ground with combo strikes and a short buff shout.",
    ),
    "Orcs.Elite": (
        "Chokepoint bruiser with a rush.",
        "Tougher orc champion: heavy cleave and a bull rush to slam invaders into traps or walls.",
    ),
    "Orcs.Boss": (
        "Chamber anchor — soak and slam.",
        "One-per-chamber tank. Taunts to eat damage, then shield-slams anyone who commits into its leash.",
    ),
    "Orcs.Hero": (
        "Narbash — drums and discipline.",
        "Paragon war-drummer Hero. March! buffs allies; Thump punishes close clusters. Rare spawn replace.",
    ),
    "EvilFairies.Worker": (
        "Tiny builder under glamour.",
        "Dark-fairy laborer for dig and trap reset. Avoids combat; keeps the warren lit and armed.",
    ),
    "EvilFairies.Minion": (
        "Needle from the dark.",
        "Fodder caster with a ranged burst and a short glamour disrupt. Cheap swarm for Sunken Ruins corridors.",
    ),
    "EvilFairies.Elite": (
        "Bramble and curse.",
        "Elite fairy that lashes with bramble and lands cursed glamours to peel tanks from the party.",
    ),
    "EvilFairies.Boss": (
        "Matron of the withering court.",
        "Boss matron: bramble patches lock space; withering glam drains fights that linger in her room.",
    ),
    "EvilFairies.Hero": (
        "The Fey — Opaline harvest.",
        "Paragon Fey Hero (Opaline default). Harvest Nettles and Bramble Patch — pick-a-fairy encounter target.",
    ),
    "Fungal.Worker": (
        "Mycelium shovel crew.",
        "Fungal digger that expands the warren and resets traps. Soft body, soft combat — hide on raid intel.",
    ),
    "Fungal.Minion": (
        "Spore jab, then rot.",
        "Standard fungal grunt: jab applies spores; bloat rot rewards invaders who stand still.",
    ),
    "Fungal.Elite": (
        "Infested knight of the mycelium.",
        "Elite with spore cleave and a mycelium rush into packed parties. Holds fungal chokepoints.",
    ),
    "Fungal.Boss": (
        "Myconid golem — living wall.",
        "Veteran golem boss. Spore bulwark soaks the room; golem slam punishes the front line.",
    ),
    "Fungal.Hero": (
        "Fungal Queen — roots and spores.",
        "Named Hero: Spores for area denial, Roots to pin runners. Replaces a scheduled fungal spawn on Hero roll.",
    ),
    "Spiders.Worker": (
        "Silk and stone — tunnel spinner.",
        "Worker arachnid for dig/build and trap reset. Not a combat spawn; clears out when the raid starts.",
    ),
    "Spiders.Minion": (
        "Blue tarantula fodder.",
        "Cheap spider minion for volume. Skitter melee that softens parties before elites arrive.",
    ),
    "Spiders.Elite": (
        "Karakurt — venom choke.",
        "Elite widow-line spider. Holds corridors with venom pressure and mobility on silk paths.",
    ),
    "Spiders.Boss": (
        "Tarantula — room predator.",
        "Boss spider for chamber control. Big body, big leash — forces parties to fight on its terms.",
    ),
    "Spiders.Hero": (
        "Peacock — display of death.",
        "Named Peacock Hero. Rare replace spawn; flashy mesh, lethal kit for the warren’s apex.",
    ),
    "Undead.Worker": (
        "Zombie shovel — slow, tireless.",
        "Undead digger. Digs and resets traps; combat is an afterthought. Collapses when raiders push hard.",
    ),
    "Undead.Minion": (
        "Bone fodder with a swing.",
        "Skeleton minion line. Cheap melee volume for Gothic halls; dies fast, respawns cheaper.",
    ),
    "Undead.Elite": (
        "Mummy — wrapped pressure.",
        "Elite mummy bruiser for chokepoints. Slow, durable, and mean when the party is bottled.",
    ),
    "Undead.Boss": (
        "Lich — chamber spell throne.",
        "Boss caster/tank hybrid for the crypt apex. Anchors the room; punishes overextension.",
    ),
    "Undead.Hero": (
        "Sevarog — siphon and subjugate.",
        "Paragon tank Hero. Siphon and Subjugate — rare Hero replace on undead spawn rolls.",
    ),
    "Mutants.Worker": (
        "Raw-flesh digger.",
        "Flesh-mutant laborer. Digs tunnels and resets traps; flees raids. Same art line as the boss, smaller read.",
    ),
    "Mutants.Minion": (
        "Stocky flesh runt.",
        "Shorter mutant minion. Packs into rooms as fodder; same flesh family as worker, meaner bite.",
    ),
    "Mutants.Elite": (
        "Scaled flesh bruiser.",
        "Elite currently shares worker mesh; read comes from scale and aggression. Holds mutant corridors.",
    ),
    "Mutants.Boss": (
        "Mutant Boss — maw and bulk.",
        "Hi3D boss of the flesh line. Chamber threat with bulk and maw pressure; Hollow Walker stays alternate.",
    ),
    "Mutants.Hero": (
        "Rampage — Paragon brute.",
        "Paragon Rampage Hero. Full anim set, no CC skeleton. Rare replace on mutant spawn rolls.",
    ),
}


def patch_schema() -> None:
    schema = json.loads(SCHEMA_PATH.read_text(encoding="utf-8"))
    props = schema["properties"]
    # Insert after DisplayName for readability
    new_props: dict[str, object] = {}
    for key, value in props.items():
        new_props[key] = value
        if key == "DisplayName":
            new_props["Tagline"] = {
                "type": "string",
                "description": "One-line flavor under the header (gallery / inspect panel).",
            }
            new_props["ShortDescription"] = {
                "type": "string",
                "description": "1–2 sentence blurb for the inspect panel.",
            }
    schema["properties"] = new_props
    SCHEMA_PATH.write_text(
        json.dumps(schema, indent=2, ensure_ascii=False) + "\n",
        encoding="utf-8",
    )


def patch_sheets() -> tuple[int, int]:
    data = json.loads(SHEETS_PATH.read_text(encoding="utf-8"))
    drafted = 0
    stubbed = 0
    for sheet in data["sheets"]:
        sheet_id = sheet["SheetId"]
        if sheet_id in DEFENDER_COPY:
            tagline, short = DEFENDER_COPY[sheet_id]
            sheet["Tagline"] = tagline
            sheet["ShortDescription"] = short
            drafted += 1
        else:
            sheet.setdefault("Tagline", "")
            sheet.setdefault("ShortDescription", "")
            stubbed += 1

        # Stable field order: after DisplayName when present
        ordered: dict[str, object] = {}
        inserted = False
        for key, value in list(sheet.items()):
            if key in ("Tagline", "ShortDescription"):
                continue
            ordered[key] = value
            if key == "DisplayName":
                ordered["Tagline"] = sheet["Tagline"]
                ordered["ShortDescription"] = sheet["ShortDescription"]
                inserted = True
        if not inserted:
            ordered["Tagline"] = sheet["Tagline"]
            ordered["ShortDescription"] = sheet["ShortDescription"]
        sheet.clear()
        sheet.update(ordered)

    SHEETS_PATH.write_text(
        json.dumps(data, indent=2, ensure_ascii=False) + "\n",
        encoding="utf-8",
    )
    return drafted, stubbed


def main() -> None:
    patch_schema()
    drafted, stubbed = patch_sheets()
    print(f"schema_ok drafted={drafted} stubbed={stubbed} total={drafted + stubbed}")


if __name__ == "__main__":
    main()
