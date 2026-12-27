"""Pictures of L_RatNest through a temporary scene-capture camera (removed afterwards, map not re-saved)."""
import unreal, json
A=unreal.get_editor_subsystem(unreal.EditorActorSubsystem); w=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
RL=unreal.RenderingLibrary; V=unreal.Vector
roof=([a for a in A.get_all_level_actors() if a.get_actor_label()=="RatNest_Roof"] or [None])[0]
rt=RL.create_render_target2d(w,1280,720,unreal.TextureRenderTargetFormat.RTF_RGBA8_SRGB)
for J in json.load(open("E:/Dungeon Core/tmp/ratnest-views.json")):
    p,t=V(*J["pos"]),V(*J["at"])
    s=A.spawn_actor_from_class(unreal.SceneCapture2D,p,unreal.MathLibrary.find_look_at_rotation(p,t),transient=True); c=s.capture_component2d
    c.set_editor_property("texture_target",rt); c.set_editor_property("capture_source",unreal.SceneCaptureSource.SCS_FINAL_COLOR_LDR); c.set_editor_property("fov_angle",float(J.get("fov",80)))
    c.set_editor_property("capture_every_frame",False); c.set_editor_property("always_persist_rendering_state",True)
    if J.get("noroof"): c.hide_actor_components(roof)
    for i in range(24): c.capture_scene()
    RL.export_render_target(w,rt,"E:/Dungeon Core/tmp","ratnest-%s.png"%J["name"]); A.destroy_actor(s)
unreal.log("RN shots done")
