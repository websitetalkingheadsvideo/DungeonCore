"""In PIE on the New Game screen: press Start Game."""
import unreal
w = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
for b in unreal.ObjectIterator(unreal.Button):
    if b.get_world() == w and "start" in b.get_name().lower():
        print("PRESS", b.get_path_name()); b.on_clicked.broadcast(); break
else:
    print("no start button", [b.get_name() for b in unreal.ObjectIterator(unreal.Button) if b.get_world() == w][:40])
