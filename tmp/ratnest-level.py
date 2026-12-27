"""Builds /Game/Maps/Dev/L_RatNest: cave rock + dressing. Safe to re-run: rebuilds everything in the RatNest folder."""
import unreal, math, random
random.seed(11)
MAP="/Game/Maps/Dev/L_RatNest"; E="/Game/Environments/"
U=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem); A=unreal.get_editor_subsystem(unreal.EditorActorSubsystem); LV=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
V,R=unreal.Vector,unreal.Rotator
if U.get_game_world(): raise RuntimeError("PIE running")
dm=[str(p.get_name()) for p in unreal.EditorLoadingAndSavingUtils.get_dirty_map_packages()]
cur=U.get_editor_world().get_path_name().split(".")[0]
if cur!=MAP:
    if dm: raise RuntimeError("unsaved map open: %s"%dm)
    ok=LV.load_level(MAP) if unreal.EditorAssetLibrary.does_asset_exist(MAP) else LV.new_level(MAP)
    unreal.log("RN level %s"%ok)
for a in A.get_all_level_actors():
    if str(a.get_folder_path()).startswith("RatNest"): A.destroy_actor(a)
w=U.get_editor_world(); w.get_world_settings().set_editor_property("default_game_mode",unreal.load_class(None,"/Game/Maps/Dev/BP_GalleryMode.BP_GalleryMode_C"))
cache={}
def L(p):
    if p not in cache:
        cache[p]=unreal.load_asset(p)
        if not cache[p]: unreal.log("RN MISSING %s"%p)
    return cache[p]
def ground(x,y,top=60):                       # height of the dirt at x,y
    h=unreal.SystemLibrary.line_trace_single(w,V(x,y,top),V(x,y,top-90),unreal.TraceTypeQuery.TRACE_TYPE_QUERY1,True,[],unreal.DrawDebugTrace.NONE,True)
    return h.to_tuple()[4].z if h else 0.0
def mesh(p,x,y,z,yaw=0,pitch=0,roll=0,s=1.0,label=None,folder="Props",mat=None,rest=True,col=False):
    m=L(p)
    if not m: return
    a=A.spawn_actor_from_class(unreal.StaticMeshActor,V(x,y,z),R(roll=roll,pitch=pitch,yaw=yaw))
    c=a.static_mesh_component; c.set_static_mesh(m); a.set_actor_scale3d(s if isinstance(s,V) else V(s,s,s))
    if mat: c.set_material(0,L(mat))
    if not col: c.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
    if rest: z+=ground(x,y)
    if rest:                                  # sit the lowest point on z, centred on x,y
        o,e=a.get_actor_bounds(False); l=a.get_actor_location(); a.set_actor_location(V(l.x+x-o.x,l.y+y-o.y,l.z+z-(o.z-e.z)),False,False)
    a.set_actor_label(label or p.split("/")[-1].replace("SM_","")); a.set_folder_path("RatNest/"+folder); return a
P=lambda r,d:(r*math.cos(math.radians(d)),r*math.sin(math.radians(d)))
cave=mesh(E+"RatNest/SM_RatNest_Cave",0,0,0,label="RatNest_Cave",folder="Cave",rest=False,col=True)
roof=mesh(E+"RatNest/SM_RatNest_Roof",0,0,0,label="RatNest_Roof",folder="Cave",rest=False,col=True)
# ---- the nest, back of the cave
NX,NY=0,45
SC=E+"SoulCave/Environment/Meshes/"; DRY=E+"SoulCave/Environment/Materials/Foliage/MI_Cave_LeafPiles_Dry"
mesh(SC+"Nature/SM_Cave_Leaf_Pile01",NX,NY,-3,yaw=20,s=V(.85,.85,1.0),mat=DRY,folder="Nest")
mesh(SC+"Nature/SM_Cave_Leaf_Pile01",NX+6,NY,7,yaw=140,s=V(.6,.6,1.1),mat=DRY,folder="Nest")
mesh(SC+"Nature/SM_Cave_Leaf_Pile01",NX-4,NY+4,20,yaw=250,s=V(.38,.38,.9),mat=DRY,folder="Nest")
CC=E+"Cave_Camp/Meshes/"
for i in range(110):                            # ring of gnawed sticks woven round the nest
    d=i*360/110+random.uniform(-6,6); r=random.uniform(72,118); x,y=P(r,d)
    mesh(CC+"Props_02/SM_small_wood",NX+x,NY+y,random.uniform(0,30)*max(0,1-(r-72)/50),yaw=d+90+random.uniform(-42,42),pitch=90+random.uniform(-20,20),s=V(random.uniform(.22,.42),random.uniform(.22,.42),random.uniform(.55,1.1)),folder="Nest")
for i in range(8):
    d=i*45+random.uniform(-10,10); x,y=P(random.uniform(88,118),d)
    mesh(E+"Scene_OldMine/Assets/Megascans/3D_Assets/Ind_Aba_Supplies_Plank_Wood_Worn_01/SM_Ind_Aba_Supplies_Plank_Wood_Worn_01",NX+x,NY+y,random.uniform(0,14),yaw=d+90+random.uniform(-30,30),roll=random.uniform(-20,20),s=random.uniform(1,1.6),folder="Nest")
AC=E+"AncientCrypt/Meshes/"
for i,(r,d) in enumerate([(35,200),(60,300),(95,250),(130,215),(150,320),(125,20),(175,265),(105,200),(185,110),(200,235),(70,80)]):
    x,y=P(r,d); mesh(AC+"Props/SM_Bone_0%d"%(1+i%2),NX+x,NY+y,26 if r<65 else 1,yaw=random.uniform(0,360),roll=random.uniform(-10,10),s=random.uniform(.55,.95),folder="Bones")
mesh(AC+"Props/SM_Skull",NX+88,NY-78,4,yaw=-60,roll=18,s=.95,folder="Bones"); mesh(AC+"Props/SM_Skull",-190,-60,1,yaw=30,pitch=12,s=.9,folder="Bones")
# ---- stolen and gnawed things
mesh(AC+"Props/SM_wooden_barrel_piece01",-150,-105,0,yaw=70,s=.75); mesh(AC+"Props/SM_wooden_barrel_piece02",-105,-165,0,yaw=10,s=.7)
mesh(E+"Legendary_Forge/Meshes/Props/SM_basket",150,-95,0,yaw=30,roll=82,s=.9)
mesh(CC+"Props_02/SM_crate_01",195,-30,0,yaw=24,s=.85); mesh(CC+"SM_wooden_glass",128,-55,0,yaw=0,roll=88,s=1.1)
W=E+"Scene_OldMine/Assets/Blueprints/Ind_Min_Cables/SM_Ind_Min_Wire"     # chewed cable, per asset-needs.md
for x,y,d in [(118,18,10),(105,-20,55),(140,30,-20),(-105,95,120),(-70,-55,35),(60,-85,150),(-20,-110,80),(-130,60,70)]:
    mesh(W,x,y,1,yaw=d,pitch=90,s=V(1.8,1.8,random.uniform(.8,1.5)),folder="ChewedCable")
# ---- loose stone at the mouth of every hole (kept off the run itself)
HOLES={"T1_a":(45,0),"T1_b":(78,0),"T2_a":(101,0),"T2_b":(131,0),"T3_low":(155,0),"T4_low":(22,0),"T3_high":(180,106),"T4_high":(346,90)}
for n,(d,z) in HOLES.items():
    if z: continue
    for k in range(7):
        side=random.choice((-1,1)); x,y=P(random.uniform(238,285),d+side*random.uniform(7.5,11))
        mesh(CC+"Small_rocks/SM_rock_0%d"%random.choice((1,2)),x,y,-1,yaw=random.uniform(0,360),s=random.uniform(.5,1.0),folder="HoleRubble")
for r,d,s in [(220,200,.35),(220,307,.35),(255,62,.4),(262,143,.35)]:
    x,y=P(r,d); mesh(CC+"Rocks/SM_rock_01",x,y,-8,yaw=random.uniform(0,360),s=s,folder="HoleRubble")
# ---- mushrooms, webs
GC=E+"GreenCave/Meshes/"
for m,r,d,s in [("SM_SmallMushrooms_a",250,90,.75),("SM_SmallMushrooms_a",222,189,.7),("SM_SmallMushrooms_a",225,318,.6),("SM_GroundMushrooms_a",240,118,.6),("SM_GroundMushrooms_a",225,8,.55),("SM_MiddleMushrooms_a",262,142,.6)]:
    x,y=P(r,d); mesh(GC+m,x,y,-2,yaw=random.uniform(0,360),s=s,folder="Mushrooms")
# ---- rats, for scale and use
def rat(x,y,z,yaw,pitch=0,t=0.0):
    z=ground(x,y,z+40) if z<20 or z>100 else z
    a=A.spawn_actor_from_class(unreal.SkeletalMeshActor,V(x,y,z),R(roll=0,pitch=pitch,yaw=yaw)); c=a.skeletal_mesh_component
    c.set_skinned_asset_and_update(L("/Game/Denizen/RatSwarm/Rat")); c.set_animation_mode(unreal.AnimationMode.ANIMATION_SINGLE_NODE)
    # standing pose: Rat_Run currently shrinks the rat to 1/100 size (same in L_DenizensGallery)
    a.set_actor_label("Rat"); a.set_folder_path("RatNest/Rats"); return a
# (placed and animated by ratnest-run.py - run that after this)
# ---- light
def pt(x,y,z,i,rad,col,lab,shadow=True):
    a=A.spawn_actor_from_class(unreal.PointLight,V(x,y,z)); k=a.light_component; k.set_mobility(unreal.ComponentMobility.MOVABLE)
    k.set_intensity(i); k.set_attenuation_radius(rad); k.set_light_color(unreal.LinearColor(*col)); k.set_editor_property("source_radius",12.0); k.set_cast_shadows(shadow); a.set_actor_label(lab); a.set_folder_path("RatNest/Lighting")
pt(0,-20,205,1300,900,(1,.74,.48),"Nest_Warm"); pt(0,-520,190,1200,1100,(.55,.7,1),"Doorway_Cool")
pt(-170,120,150,330,500,(1,.8,.6),"Fill_L"); pt(180,110,150,330,500,(1,.8,.6),"Fill_R")
x,y=P(225,90); pt(x,y,45,60,200,(.45,1,.6),"Mushroom_Glow_Back",False); x,y=P(210,191); pt(x,y,40,60,200,(.45,1,.6),"Mushroom_Glow_L",False)
pp=A.spawn_actor_from_class(unreal.PostProcessVolume,V(0,0,0)); pp.unbound=True; s=pp.settings
for k,v in (("auto_exposure_min_brightness",7.0),("auto_exposure_max_brightness",7.0)): s.set_editor_property("override_"+k,True); s.set_editor_property(k,v)
pp.settings=s; pp.set_actor_label("PP_RatNest"); pp.set_folder_path("RatNest/Lighting")
for m in (E+'RatNest/SM_RatNest_Cave',E+'RatNest/SM_RatNest_Roof'):   # full-detail collision, so the tunnels are really open
    m=L(m); ns=m.get_editor_property('nanite_settings')
    if ns.fallback_percent_triangles<1 or ns.fallback_target!=unreal.NaniteFallbackTarget.PERCENT_TRIANGLES:
        ns.fallback_target=unreal.NaniteFallbackTarget.PERCENT_TRIANGLES; ns.fallback_percent_triangles=1.0; m.set_editor_property('nanite_settings',ns); unreal.EditorAssetLibrary.save_loaded_asset(m)
    unreal.log('RN tris %s'%m.get_num_triangles(0))
g=mesh("/Engine/BasicShapes/Cube",0,0,-62,s=V(60,60,.2),label="Ground",folder="Cave",mat=E+"SoulCave/Environment/Materials/Rocks/MI_Cave_Ground_MASTER",rest=False,col=True)
ps=A.spawn_actor_from_class(unreal.PlayerStart,V(0,-700,130),R(roll=0,pitch=0,yaw=90)); ps.set_folder_path("RatNest")
LV.save_current_level(); unreal.log("RN built %d actors in %s"%(len(A.get_all_level_actors()),U.get_editor_world().get_path_name()))
