"""Lists every open Unreal editor: its process id, level and unsaved work. Changes nothing."""
import sys, time, json
sys.path.insert(0, r"C:\Program Files\Epic Games\UE_5.8\Engine\Plugins\Experimental\PythonScriptPlugin\Content\Python")
from remote_execution import RemoteExecution, RemoteExecutionConfig, MODE_EVAL_STATEMENT, MODE_EXEC_STATEMENT
r=RemoteExecution(RemoteExecutionConfig()); r.start(); time.sleep(4)
for n in list(r.remote_nodes):
    r.open_command_connection(n["node_id"])
    o=r.run_command("import os,unreal;E=unreal.EditorLoadingAndSavingUtils;U=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem);print('ED',os.getpid(),U.get_editor_world().get_path_name(),'play',bool(U.get_game_world()),'unsaved',[str(p.get_name()) for p in list(E.get_dirty_content_packages())+list(E.get_dirty_map_packages())])",unattended=True,exec_mode=MODE_EXEC_STATEMENT)
    print([x["output"] for x in o["output"]]); r.close_command_connection()
r.stop()
