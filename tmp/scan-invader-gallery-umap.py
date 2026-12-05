"""Extract /Game/Invaders paths and Label_* names from L_InvaderGallery.umap."""
from __future__ import annotations

import re
from pathlib import Path

UMAP = Path(r"e:\Dungeon Core\DungeonCore\Content\Maps\Dev\L_InvaderGallery.umap")
OUT = Path(r"e:\Dungeon Core\tmp\invader-gallery-scan-v1.txt")

data = UMAP.read_bytes()
text = data.decode("latin-1", errors="ignore")

paths = sorted(set(re.findall(r"/Game/Invaders/[A-Za-z0-9_./\-]+", text)))
labels = sorted(set(re.findall(r"Label_[A-Za-z0-9_]+", text)))
actor_labels = sorted(
    set(re.findall(r"(?:PersistentLevel\.)?([A-Za-z0-9_]+(?:_C)?_\d+)", text))
)
# Foot-label style ActorLabels often appear as readable strings
name_hits = sorted(
    set(
        re.findall(
            r"(?:Dwarf|Elf|Thelma|Wizard|Paladin|Gothic|Knight|Eva|Heroic|Terra|Greystone|Kwang|Phase|Aurora|Sparrow|Zinx|Gideon|Boris|Crunch|Rampage|Wanderer|Assassin|Cleric|Thief|Seer|Countess|FengMao|Muriel|Howitzer|Shinbi|Dekker|Kallari|Grux|Steel|Twinblast|Morigesh|Revenant|Khaimera|Wraith|Riktor|Iggy|Scorch|Narbash|Serath|Yin|Belica|Countess)[A-Za-z0-9_]*",
            text,
        )
    )
)

lines: list[str] = []
lines.append(f"file={UMAP}")
lines.append(f"size={UMAP.stat().st_size}")
lines.append(f"path_count={len(paths)}")
lines.append("---PATHS---")
lines.extend(paths)
lines.append("---LABELS---")
lines.extend(labels)
lines.append("---NAME_HITS---")
lines.extend(name_hits)
OUT.write_text("\n".join(lines) + "\n", encoding="utf-8")
print(f"wrote {OUT} paths={len(paths)} labels={len(labels)} names={len(name_hits)}")
