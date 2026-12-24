"""Places dungeon-find exhibits 61-66 (south wall, facing the room), 67-71 and 75 (back row) in L_ItemsGallery. Safe to re-run: replaces its own pieces only."""
import unreal, math
E="/Game/Environments/"; TAG="GalleryFinds"
S=unreal.get_editor_subsystem(unreal.EditorActorSubsystem); LE=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
W=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
assert W.get_name()=="L_ItemsGallery","Open L_ItemsGallery first"
for a in S.get_all_level_actors():
    if a.actor_has_tag(TAG): S.destroy_actor(a)
AC=E+"AncientCrypt/Meshes/"; SC=E+"SoulCave/Environment/Meshes/"; CC=E+"Cave_Camp/Meshes/"
CR=E+"Crystal_Cave/Meshes/"; SW=E+"Modular_Sewer_Kit/Meshes/"
OM=E+"Scene_OldMine/Assets/Megascans/3D_Assets/"
POOL=E+"Cave_Camp/Materials/MI_water_01"
GLOW=CR.replace("Meshes","Materials")+"MI_GlowCrystalls"  # ships violet (reserved for Will); recoloured blue in mesh() below
BR=[SC+"Bricks/SM_Cave_Brick_01"+c for c in "abd"]
ROCK=CC+"Rocks/SM_rock_01"
# part: mesh,(x,y,z),(roll,pitch,yaw),scale,{slot:material}
def P(m,x=0,y=0,z=0,yaw=0,s=1,roll=0,pitch=0,mats=None): return (m,(x,y,z),(roll,pitch,yaw),s if isinstance(s,tuple) else (s,s,s),mats or {})
mana=[P(CR+"SM_CrystalCluster_D_01",0,0,6,20,1.0,mats={0:GLOW}),P(CR+"SM_Crystalls_A",78,30,0,40,.8,mats={0:GLOW}),P(CR+"SM_Crystalls_A",-74,34,0,200,.65,mats={0:GLOW}),
  P(ROCK,52,-28,4,30,.75),P(ROCK,-50,-30,2,140,.8),P(ROCK,30,56,-6,250,.5),P(ROCK,-34,60,-6,10,.45)]
relic=[P(AC+"SM_RitualStoneTable_low",0,89,0,90),P(AC+"Props/SM_RitualProps_Book",0,14,100,0,1.3),P(AC+"Props/SM_Skull",0,-12,100,0,1.5),
  P(AC+"Props/SM_RitualProps_Knife",44,12,100,60,1.4),P(AC+"SM_Candle_low_004",-78,-14,100),P(AC+"SM_Candle_low_005",-62,4,100,90),
  P(AC+"SM_Candle_low_004",80,-16,100,120),P(AC+"SM_Candle_low_003",66,-26,100,40),P(AC+"Props/SM_CandleCup",-128,10,0),P(AC+"Props/SM_CandleCup",128,10,0,90)]
bones=[P(AC+"Props/SM_Skull",0,24,14,82,4,pitch=42),P(ROCK,-6,-86,62,20,1.15),P(ROCK,-58,-84,24,130,.8),P(ROCK,56,-88,26,220,.9),
  P(AC+"Props/SM_Bone_01",70,48,18,60,3),P(AC+"Props/SM_Bone_02",-78,46,18,28,3.2),
  P(AC+"Props/SM_Bone_02",-88,-40,70,10,3.4,pitch=68),P(AC+"Props/SM_Bone_02",92,-46,62,-14,3.2,pitch=110),
  P(AC+"Props/SM_Bone_01",-40,-72,20,95,2.6),P(AC+"Props/SM_Bone_01",118,10,10,10,1.6),P(AC+"Props/SM_Bone_02",-10,88,9,-12,1.5)]
COL=AC+"Modular/SM_Column2"; BLK=SW+"Concrete_block/SM_concrete_01"
door=[P(E+"Mayan_Cave/Meshes/SM_Door_01",0,0,0,0,(1,1,.86)),P(COL,-104,0,0,0,(.62,.62,.56)),P(COL,104,0,0,0,(.62,.62,.56))]
door+=[P(SC+"Bricks/SM_Cave_Brick_01a",-104+52*i,2,287,90,(1.3,1.04,1.1)) for i in range(5)]
for r,n in enumerate((3,3,3,2,2)):
    for i in range(n):
        o=(-50 if r%2==0 else -46)+50*i+(0 if r<3 else (r-3)*8)
        door.append(P(BR[(r+i)%3],o,30,13+25*r,90+(r*7+i*5)%7-3))
door+=[P(BR[1],72,62,12,40),P(BR[2],-58,66,12,-20),P(ROCK,88,46,4,10,.4)]
rubble=[P(SC+"Bricks/SM_Cave_Brick_Pile02",0,0,0,0,1.25),P(ROCK,70,-40,26,60,.9),P(ROCK,-62,-50,24,200,1.0),P(ROCK,6,-30,60,120,.75),
  P(ROCK,-100,50,8,15,.5),P(ROCK,104,58,6,80,.45),P(BR[0],50,96,12,30),P(BR[1],-40,104,12,-50),P(BR[2],20,40,66,70,1,roll=20),
  P(OM+"Ind_Min_Beam_Round_Wood_Worn_01/SM_Ind_Min_Beam_Round_Wood_Worn_01",30,20,72,35,1.1,pitch=-28),
  P(CC+"Props_02/SM_plank_03",-60,40,58,120,1,pitch=30)]
basin=[]
for c in range(2):
    for i in range(12):
        a=30*i+15*c; r=math.radians(a); basin.append(P(BR[(i+c)%3],92*math.cos(r),92*math.sin(r),12+24*c,a,(1.05,1.0,.97)))
basin+=[P("/Engine/BasicShapes/Cylinder",0,0,14,0,(1.75,1.75,.02),mats={0:E+"SoulCave/Environment/Materials/Rocks/MI_Cave_Rock_Small"}),
  P("/Engine/BasicShapes/Cylinder",0,0,38,0,(1.7,1.7,.01),mats={0:POOL}),
  P(ROCK,0,-96,62,20,1.05),P(ROCK,-54,-92,40,110,.8),P(ROCK,56,-90,38,250,.75),
  P(SW+"Water_stream/SM_water_stream_02",0,-62,104,90,(.3,.24,.36),mats={0:POOL})]
AL=E+"Alien_Cave_Biome/Meshes/"; BIO=E+"Alien_Cave_Biome/Materials/MI_Alien_biomass_0"; PR=CC+"Props_02/"; US=E+"Underwater_Shipwreck/Meshes/"
FALLS=E+"Modular_Sewer_Kit/Materials/Water/MI_water_01"  # ships brown; recoloured blue in mesh()
CYL="/Engine/BasicShapes/Cylinder"; STONE=SC.replace("Meshes","Materials")+"Rocks/MI_Cave_Rock_Small"; EGG=AL+"Egg/SM_egg"; MUD=AC+"SM_Dungeon_Mud_01a"
def ring(n,rx,ry,meshes,z,s,skip=()):
    o=[]
    for i in range(n):
        a=2*math.pi*i/n
        if i in skip: continue
        o.append(P(meshes[i%len(meshes)],rx*math.cos(a),ry*math.sin(a),z+(i*7)%9-4,(i*137)%360,s*(.85+.3*((i*5)%7)/6)))
    return o
eggs=[P(MUD,0,0,0,0,(1.25,1.15,1.3),mats={0:BIO+"1"}),P(AL+"Alien_organism/SM_alien_organism_07",0,-50,6,0,.75),P(AL+"Alien_organism/SM_alien_organism_13",-86,-30,-14,80,.5),P(AL+"Alien_organism/SM_alien_organism_13",88,-40,-14,200,.5)]
eggs+=[P(EGG,x,y,z,(i*77)%360,k,roll=r) for i,(x,y,z,k,r) in enumerate(((0,34,14,1.9,0),(-52,30,12,1.6,-8),(50,38,12,1.5,8),(-26,70,10,1.2,0),(30,78,10,1.1,6),(-92,54,8,1.1,-10),(90,66,8,1.2,10),(-4,-44,50,1.7,0),(44,-34,42,1.2,14)))]
eggs+=[P(AL+"Plants/SM_plant_group_02",-112,4,6,30,.8),P(AL+"Plants/SM_plant_group_01",116,8,6,200,.8)]
creep=[P(MUD,0,0,0,0,(1.48,1.48,1.1),mats={0:BIO+"1"}),P(AL+"Alien_organism/SM_alien_organism_12",-62,-56,2,30,.5),P(AL+"Alien_organism/SM_alien_organism_08",70,-34,0,110,.5),
 P(AL+"Alien_organism/SM_alien_organism_13",-30,62,-4,250,.38),P(AL+"Plants/SM_plant_group_03",74,70,8,0,.6),P(AL+"Plants/SM_plant_group_01",-104,40,8,90,.7)]
FIRE=(150,70)
camp=[P(PR+"SM_tent_12",-110,-20,2,0,.95),P(CC+"SM_bed",-150,-20,2,0,.85),P(PR+"SM_crate_group_01",130,-125,0,0,.9),P(PR+"SM_barrel_03",30,-120,0,0,.9),P(PR+"SM_bag",60,-70,12,40,.9),
 P(PR+"SM_crate_01",235,-20,0,70,.9),P(CC+"SM_bottle",232,-22,38,0,.8),P(PR+"SM_crate_01",60,120,0,20,.75)]
camp+=[P(US+"Stones/SM_stone_01",FIRE[0]+42*math.cos(i*.785),FIRE[1]+42*math.sin(i*.785),1,i*50,.5) for i in range(8)]
camp+=[P(PR+"SM_small_wood",FIRE[0]+18*math.cos(i*1.257),FIRE[1]+18*math.sin(i*1.257),4,math.degrees(i*1.257)+180,.8,pitch=32) for i in range(5)]
R2=CC+"Rocks/SM_rock_02"; R3=CC+"Rocks/SM_rock_03"
fall=[P(CYL,0,60,8,0,(3.3,2.3,.02),mats={0:STONE}),P(CYL,0,60,26,0,(3.2,2.2,.01),mats={0:POOL})]+[P(x,163*math.cos(t),60+118*math.sin(t),12,i*97,k) for i,(x,t,k) in enumerate((R if False else (ROCK,j*.45-.35,.62+.1*(j%3)) for j in range(9)))]
fall+=[P(R2,0,-110,60,10,1.2),P(R2,-120,-100,60,80,1.05),P(R2,120,-100,60,190,1.05),P(R2,-96,-110,190,140,1.05),P(R2,98,-110,190,300,1.05),P(R2,0,-120,185,60,1.05),
 P(R3,-86,-100,305,20,1.05),P(R3,88,-100,300,120,1.05),P(R2,0,-130,300,220,.8),P(ROCK,-60,-30,40,60,.9),P(ROCK,66,-26,36,10,.8),
 P(SW+"Water_stream/SM_water_stream_02",0,-62,342,90,(.58,.52,1.64),mats={0:FALLS})]
cath=[P(AC+"SM_Cube01",-250,-170,0,0,(5,3.4,.06),mats={0:E+"AncientCrypt/Materials/M_WA_Inst4"}),P(AC+"Modular/SM_Main_Room_Arc_Wall_01",220,-135,6,0,.44),P(E+"GothicCathedral/Meshes/SM_Altar_A",0,-80,6,90,.3),
 P(AC+"SM_Cube01",-215,-168,6,0,(4.3,.12,4.4),mats={0:E+"AncientCrypt/Materials/M_WA_Inst"}),P(AC+"SM_SM_Carpet_02",0,75,6,0,(.5,.85,1)),P(COL,-215,-90,6,0,.72),P(COL,215,-90,6,0,.72),P(AC+"Props/SM_WoodBench",-135,60,6,0,.55),P(AC+"Props/SM_WoodBench",135,60,6,0,.55),P(AC+"Props/SM_WoodBench",-135,125,6,0,.55),P(AC+"Props/SM_WoodBench",135,125,6,0,.55),
 P(AC+"SM_Stone_Statue_02a",-140,-85,6,0,.75),P(AC+"SM_Stone_Statue_02a",140,-85,6,0,.75),P(AC+"Props/SM_CandleCup",-62,10,6),P(AC+"Props/SM_CandleCup",62,10,6)]
lake=[P(CYL,0,0,6,0,(5.0,3.1,.02),mats={0:STONE}),P(CYL,0,0,24,0,(4.95,3.05,.01),mats={0:POOL})]+ring(22,246,152,[ROCK,R3,ROCK],8,.5)
lake+=[P(US+"Ground_detail/SM_ground_detail_02",20,-10,24,20,(.5,.42,1)),P(R3,40,-34,40,60,.55),P(ROCK,-12,-30,34,10,.5),P(CC+"Grasss_02/SM_grass_02",-20,18,32,0,.7),P(CC+"Biome/Meshes/Vegetation/SM_bush_01".replace("Meshes/Biome","Biome") if False else E+"Cave_Camp/Biome/Meshes/Vegetation/SM_bush_01",66,4,34,40,.6),P(US+"Grass_02/SM_plant_01_Group",-190,-104,14,0,.7),P(US+"Grass_02/SM_plant_01_Group",200,80,14,120,.6),P(US+"Stones/SM_stone_02",24,34,30,0,.8)]
NORTH=[("Raw_Mana_Stone","Raw Mana Stone",-80,mana,95),("Strange_Relic","Strange Relic",528,relic,75),("Great_Bones","Great Bones",1138,bones,115),
 ("Sealed_Door","Sealed Door",1747,door,85),("Rubble_Pile","Rubble Pile",2357,rubble,130),("Spring_Basin","Spring Basin",2967,basin,125)]
SOUTH=[("Alien_Egg_Clutch","Alien Egg Clutch",-80,eggs,120),("Biomass_Creep_Tile","Biomass Creep Tile",528,creep,155),("Bandit_Camp","Bandit Camp",1138,camp,165),
 ("Waterfall","Waterfall",1747,fall,190),("Cathedral_Interior","Cathedral Interior",2357,cath,175),("Lake_and_Island","Lake and Island",2967,lake,185)]
SY=770.0; K=unreal.AttachmentRule.KEEP_WORLD
def fin(a,label,folder,extra=()):
    a.set_actor_label(label); a.set_folder_path(folder); a.tags=[TAG]+list(extra)
def mesh(m,x,y,z,r,s,mats):
    o=unreal.load_asset(m); assert o,m
    a=S.spawn_actor_from_object(o,unreal.Vector(x,y,z),unreal.Rotator(roll=r[0],pitch=r[1],yaw=r[2]))
    a.set_actor_scale3d(unreal.Vector(*s)); c=a.static_mesh_component; c.set_mobility(unreal.ComponentMobility.MOVABLE)
    for i,mm in mats.items():
        c.set_material(i,unreal.load_asset(mm))
        if mm==GLOW:
            d=c.create_dynamic_material_instance(i,unreal.load_asset(mm))
            for n,v in (("Inner_Color",(0,.1,.5,1)),("Out_Color",(.06,.32,1,1)),("Deep_Paralax_Color",(0,.16,.6,1)),("F0_reflection",(.02,.03,.06,1))): d.set_vector_parameter_value(n,unreal.LinearColor(*v))
            d.set_texture_parameter_value("BaseColor_texture",unreal.load_asset(CR.replace("Meshes","Textures")+"Gemstone/T_GemSurface004_D"))
        if mm==FALLS:
            d=c.create_dynamic_material_instance(i,unreal.load_asset(mm))
            for n,v in (("Base Color 1",(.42,.6,.85,1)),("Base Color 2",(.03,.09,.24,1))): d.set_vector_parameter_value(n,unreal.LinearColor(*v))
        if mm==POOL:
            d=c.create_dynamic_material_instance(i,unreal.load_asset(mm)); f="stream" in m
            for n,v in (("Base Color",(.13,.18,.3,1) if f else (.03,.08,.2,1) if s[0]>2 else (.04,.13,.2,1)),("Emissive Color",(.025,.045,.1,1) if f else (.004,.03,.055,1))): d.set_vector_parameter_value(n,unreal.LinearColor(*v))
            d.set_scalar_parameter_value("Emissive",1); d.set_scalar_parameter_value("FadeDistance",20)
    return a
def light(n,x,y,z,col,cd,rad,parent):
    a=S.spawn_actor_from_class(unreal.PointLight,unreal.Vector(x,y,z)); c=a.point_light_component
    c.set_mobility(unreal.ComponentMobility.MOVABLE); c.set_intensity_units(unreal.LightUnits.CANDELAS); c.set_intensity(cd)
    c.set_attenuation_radius(rad); c.set_light_color(unreal.LinearColor(*col)); c.set_cast_shadows(False)
    fin(a,n,"Gallery/StoreItems"); a.attach_to_actor(parent,"",K,K,K,False)
MATS=unreal.load_asset
src={a.get_actor_label():a for a in S.get_all_level_actors()}
pl=src["StoreItem_Mending_Node_Plate"]; tx=src["StoreItem_Mending_Node_Label"]
for i,(key,title,x,parts,front,f) in enumerate([q+(1,) for q in NORTH]+[q+(-1,) for q in SOUTH]):
    root=None; Y=-2371.0 if f>0 else SY
    for j,(m,p,r,s,mats) in enumerate(parts):
        a=mesh(m,x+f*p[0],Y+f*p[1],p[2],(r[0],r[1],r[2]+(0 if f>0 else 180)),s,mats)
        if j==0: root=a; fin(a,"StoreItem_"+key,"Gallery/StoreItems",["GalleryExhibit","GalleryIndex_%d"%(29+i)])
        else: fin(a,"StoreItem_%s_%02d"%(key,j),"Gallery/StoreItems/"+key); a.attach_to_actor(root,"",K,K,K,False)
    py=Y+f*max(110,front+25)
    p=S.duplicate_actor(pl); p.set_actor_location(unreal.Vector(x,py,24),False,True); p.set_actor_scale3d(unreal.Vector(.4+.145*len(title),.05,.38)); fin(p,"StoreItem_%s_Plate"%key,"Gallery/StoreItemLabels")
    t=S.duplicate_actor(tx); t.set_actor_location(unreal.Vector(x,py+f*8,24),False,True); t.set_actor_rotation(unreal.Rotator(roll=0,pitch=0,yaw=90*f),True); t.text_render.set_text(title); fin(t,"StoreItem_%s_Label"%key,"Gallery/StoreItemLabels")
    light("StoreItem_%s_Fill"%key,x,Y+f*(260 if f>0 else 330),230 if f>0 else 260,(1,.93,.85,1),{"Sealed_Door":2600,"Rubble_Pile":2200,"Biomass_Creep_Tile":2600,"Alien_Egg_Clutch":7500,"Lake_and_Island":9000,"Cathedral_Interior":7000}.get(key,1100 if f>0 else 5000),700 if f>0 else 850,root)
    if key=="Bandit_Camp":
        e=S.duplicate_actor(src["GalleryFirePit_Row1_Flame"]); e.set_actor_location(unreal.Vector(x-FIRE[0],Y-FIRE[1],22),False,True); e.set_actor_scale3d(unreal.Vector(1.4,1.4,1.4)); fin(e,"StoreItem_Bandit_Camp_Fire","Gallery/StoreItems/"+key); e.attach_to_actor(root,"",K,K,K,False)
        light("StoreItem_Bandit_Camp_FireLight",x-FIRE[0],Y-FIRE[1],60,(1,.5,.18,1),700,480,root)
    if key=="Raw_Mana_Stone": light("StoreItem_%s_Glow"%key,x,Y+40,70,(.35,.6,1,1),14,260,root)
    if key=="Cathedral_Interior":
        for n,dx,dy,dz,cd in (("L",-150,-20,170,500),("R",150,-20,170,500),("Altar",0,-125,150,350)): light("StoreItem_Cathedral_Interior_Glow_"+n,x-dx,Y-dy,dz,(1,.68,.36,1),cd,330,root)
    if key=="Alien_Egg_Clutch": light("StoreItem_Alien_Egg_Clutch_Glow",x,Y+20,120,(1,.6,.2,1),500,300,root)
    if key=="Spring_Basin": light("StoreItem_%s_Glint"%key,x,Y+10,150,(.75,.9,1,1),40,200,root)
    if key=="Strange_Relic":
        for n,dx in (("L",-72),("R",76)): light("StoreItem_%s_Candle_%s"%(key,n),x+dx,Y+5,142,(1,.62,.28,1),7,220,root)
S.set_selected_level_actors([])
unreal.log("FINDS saved=%s"%LE.save_current_level())
