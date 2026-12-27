"""Rats running in and out of every hole in L_RatNest: a looping, auto-playing sequence. Safe to re-run."""
import unreal, json, math
U=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem); A=unreal.get_editor_subsystem(unreal.EditorActorSubsystem); LV=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
w=U.get_editor_world(); V=unreal.Vector
if U.get_game_world() or "L_RatNest" not in w.get_path_name(): raise RuntimeError("open L_RatNest and stop Play first")
for a in A.get_all_level_actors():
    if str(a.get_folder_path())=="RatNest/Rats": A.destroy_actor(a)
D=json.load(open("E:/Dungeon Core/tmp/ratnest-paths.json"))
P=lambda r,d,z=20:(r*math.cos(math.radians(d)),r*math.sin(math.radians(d)),z)
def tun(k,rev=False,r0=250,r1=250):
    p=D[k][::-1] if rev else D[k]; R=[math.hypot(q[0],q[1]) for q in p]; i=next(n for n,r in enumerate(R) if r>=r0); j=len(p)-next(n for n,r in enumerate(R[::-1]) if r>=r1); return [tuple(q) for q in p[i:j]]
def line(*pts):                              # polar waypoints -> dense points, interpolated in r/angle/z
    o=[]
    for (r0,a0,z0),(r1,a1,z1) in zip(pts,pts[1:]):
        n=max(2,int(math.hypot(r1-r0,math.radians(a1-a0)*(r0+r1)/2)/3))
        o+=[P(r0+(r1-r0)*i/n,a0+(a1-a0)*i/n,z0+(z1-z0)*i/n) for i in range(n)]
    return o
big=(tun("T1")+line((248,78,20),(222,83,20),(222,96,20),(248,101,20))+tun("T2")+line((248,131,20),(222,136,20),(222,150,20),(248,155,20))
  +tun("T3",r1=290)+line((286,180.5,130),(277,184,125),(275,215,75),(275,242,30),(245,252,20),(212,262,20),(205,270,20),(212,278,20),(245,290,20),(275,299,30),(275,322,68),(277,342,112),(286,345.5,114))
  +tun("T4",True,r0=290)+line((248,22,20),(222,27,20),(222,40,20),(248,45,20)))
nest=lambda t,r=146:(r*math.cos(math.radians(t)),45+r*math.sin(math.radians(t)),20)
mid=[nest(t) for t in range(160,428,1)]
def seg(a,b): n=max(1,int(math.dist(a,b)/3)); return [tuple(a[k]+(b[k]-a[k])*i/n for k in range(3)) for i in range(n)]
t2=tun("T2"); small=t2+seg(t2[-1],P(225,133))+seg(P(225,133),mid[0])+mid+seg(mid[-1],P(222,99))+seg(P(222,99),t2[0])
def smooth(p,cm):
    n=len(p); k=int(cm*3/3); g=[math.exp(-.5*(i*3/cm)**2) for i in range(-k,k+1)]; s=sum(g); return [tuple(sum(g[i+k]*p[(j+i)%n][c] for i in range(-k,k+1))/s for c in range(len(p[0]))) for j in range(n)]
def resample(p,step=3.0):
    q=p+[p[0]]; d=[0]
    for a,b in zip(q,q[1:]): d.append(d[-1]+math.dist(a,b))
    n=int(d[-1]/step); o=[];i=0
    for k in range(n):
        s=d[-1]*k/n
        while d[i+1]<s: i+=1
        f=(s-d[i])/max(1e-6,d[i+1]-d[i]); o.append(tuple(q[i][c]+(q[i+1][c]-q[i][c])*f for c in range(3)))
    return o,d[-1]
TQ=unreal.TraceTypeQuery.TRACE_TYPE_QUERY1; NO=unreal.DrawDebugTrace.NONE; SL=unreal.SystemLibrary
def route(p,name):
    p,_=resample(p); p=smooth(p,9); p,L=resample(p); g=[];miss=0
    for x,y,z in p:
        h=SL.line_trace_single(w,V(x,y,z),V(x,y,z-80),TQ,True,[],NO,True)
        if h: g.append(h.to_tuple()[4].z)
        else: miss+=1; g.append(g[-1] if g else 0)
    p=smooth([(a[0],a[1],z) for a,z in zip(p,g)],7); n=len(p)
    hits=[i for i in range(0,n,3) if SL.sphere_trace_single(w,V(p[i][0],p[i][1],p[i][2]+11),V(p[(i+3)%n][0],p[(i+3)%n][1],p[(i+3)%n][2]+11),6.5,TQ,True,[],NO,True)]
    st=max(abs(p[(i+4)%n][2]-p[i][2]) for i in range(n))
    unreal.log("RR %s length %d cm, no-floor %d, touches rock at %d of %d %s, steepest %.0f cm per 12"%(name,L,miss,len(hits),n//3,[tuple(round(c) for c in p[i]) for i in hits[:6]],st)); return p,L
R1,L1=route(big,"big loop"); R2,L2=route(small,"nest loop")
FPS=30; N=int(round(L1/155*FPS/6))*6; laps2=max(1,round(L2 and (N/FPS*150)/L2)); unreal.log("RR %d frames, %.1f s; speeds %.0f and %.0f cm/s (%d laps)"%(N,N/FPS,L1/(N/FPS),L2*laps2/(N/FPS),laps2))
SQ="/Game/Environments/RatNest/LS_RatNest_Runs"
if unreal.EditorAssetLibrary.does_asset_exist(SQ):
    seq=unreal.load_asset(SQ); [b.remove() for b in seq.get_bindings()]
else: seq=unreal.AssetToolsHelpers.get_asset_tools().create_asset("LS_RatNest_Runs","/Game/Environments/RatNest",unreal.LevelSequence,unreal.LevelSequenceFactoryNew())
seq.set_display_rate(unreal.FrameRate(FPS,1)); seq.set_playback_start(0); seq.set_playback_end(N)
sk=unreal.load_asset("/Game/Denizen/RatSwarm/Rat"); an=unreal.load_asset("/Game/Denizen/RatSwarm/Motion/Rat_Run"); LIN=unreal.MovieSceneKeyInterpolation.LINEAR
def pose(p,f,side):
    n=len(p); s=(f%1.0)*n; at=lambda s:(lambda i,u:tuple(p[i%n][c]*(1-u)+p[(i+1)%n][c]*u for c in range(3)))(int(math.floor(s)),s-math.floor(s))
    c=at(s); a,b=at(s+3.5),at(s-3.5); dx,dy,dz=(a[k]-b[k] for k in range(3)); h=math.hypot(dx,dy)
    return c[0]-dy/h*side,c[1]+dx/h*side,c[2]-1.5,math.degrees(math.atan2(dz,h)),math.degrees(math.atan2(dy,dx))
rats=[(R1,1,o,s) for o,s in ((0,0),(.027,4),(.05,-4),(.23,2),(.255,-4),(.49,0),(.515,4),(.70,-3),(.73,3))]+[(R2,laps2,o,s) for o,s in ((0,0),(.06,4),(.45,-4),(.72,2))]
for i,(p,laps,o,side) in enumerate(rats):
    x,y,z,pi,ya=pose(p,o,side)
    a=A.spawn_actor_from_class(unreal.SkeletalMeshActor,V(x,y,z),unreal.Rotator(roll=0,pitch=pi,yaw=ya)); c=a.skeletal_mesh_component; c.set_mobility(unreal.ComponentMobility.MOVABLE)
    c.set_skinned_asset_and_update(sk); c.set_animation_mode(unreal.AnimationMode.ANIMATION_SINGLE_NODE)
    d=c.get_editor_property("animation_data"); d.set_editor_property("anim_to_play",an); d.set_editor_property("saved_looping",True); d.set_editor_property("saved_playing",True); d.set_editor_property("saved_position",(i*.057)%.25); c.set_editor_property("animation_data",d)
    c.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION); a.set_actor_label("Rat_%02d"%(i+1)); a.set_folder_path("RatNest/Rats")
    sec=seq.add_possessable(a).add_track(unreal.MovieScene3DTransformTrack).add_section(); sec.set_range(0,N); ch=sec.get_all_channels()
    for k in (6,7,8): ch[k].set_default(1.0)
    ly=None
    for f in range(0,N+1,3):
        x,y,z,pi,ya=pose(p,o+laps*f/N,side)
        if ly is not None: ya=ly+((ya-ly+180)%360-180)
        ly=ya
        for k,v in ((0,x),(1,y),(2,z),(4,pi),(5,ya)): ch[k].add_key(unreal.FrameNumber(f),v,0.0,unreal.MovieSceneTimeUnit.DISPLAY_RATE,LIN)
    ch[3].set_default(0.0)
sa=A.spawn_actor_from_class(unreal.LevelSequenceActor,V(0,0,0)); sa.set_sequence(seq); ps=sa.get_editor_property("playback_settings"); ps.set_editor_property("auto_play",True)
lc=ps.get_editor_property("loop_count"); lc.set_editor_property("value",-1); ps.set_editor_property("loop_count",lc); sa.set_editor_property("playback_settings",ps); sa.set_actor_label("Rat_Runs"); sa.set_folder_path("RatNest/Rats")
unreal.EditorAssetLibrary.save_asset(SQ); LV.save_current_level(); unreal.log("RR done: %d rats, channels %d"%(len(rats),len(ch)))
