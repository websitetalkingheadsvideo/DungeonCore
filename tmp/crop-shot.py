"""Tile the newest four screenshots into rig_backups/_to_delete/cave4.jpg."""
import glob, os
from PIL import Image
root = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
files = sorted(glob.glob(os.path.join(root, "DungeonCore/Saved/Screenshots/WindowsEditor/*.png")), key=os.path.getmtime)[-4:]
out = Image.new("RGB", (1810, 1010))
for k, f in enumerate(files):
    i = Image.open(f).convert("RGB"); w, h = i.size
    out.paste(i.crop((int(w * .15), int(h * .1), int(w * .68), int(h * .69))).resize((900, 500)), ((k % 2) * 910, (k // 2) * 510))
out.save(os.path.join(root, "rig_backups/_to_delete/cave4.jpg"), quality=88)
