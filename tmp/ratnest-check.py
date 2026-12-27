"""Can a rat really use every hole? Sweeps a rat-body-sized ball (18 cm) out of each hole, through the tunnel and out the other."""
import unreal, json, math
P=json.load(open("E:/Dungeon Core/tmp/ratnest-paths.json")); w=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
A=unreal.get_editor_subsystem(unreal.EditorActorSubsystem); V=unreal.Vector
props=[a for a in A.get_all_level_actors() if isinstance(a,unreal.StaticMeshActor) and "/Cave" not in str(a.get_folder_path())]
def hit(a,b,r): return unreal.SystemLibrary.sphere_trace_single(w,V(*a),V(*b),r,unreal.TraceTypeQuery.TRACE_TYPE_QUERY1,True,[],unreal.DrawDebugTrace.NONE,True)
for k,p in P.items():
    h=[i for i in range(0,len(p)-4,4) if hit(p[i],p[i+4],9.0)]
    a0,a1=[round(math.degrees(math.atan2(q[1],q[0]))) for q in (p[0],p[-1])]
    # tunnel really is rock around: a ray straight up from mid-tunnel must hit rock
    m=p[len(p)//2]; up=unreal.SystemLibrary.line_trace_single(w,V(*m),V(m[0],m[1],m[2]+60),unreal.TraceTypeQuery.TRACE_TYPE_QUERY1,True,[],unreal.DrawDebugTrace.NONE,True)
    unreal.log("RC %s holes at %d deg and %d deg: blocked steps %d of %d, roofed %s"%(k,a0,a1,len(h),len(p)//4,bool(up)))
    for q in (p[0],p[-1]):
        d=math.atan2(q[1],q[0]); bad=set()
        for r in range(200,300,6):
            x,y,z=r*math.cos(d),r*math.sin(d),q[2]-8
            for a in props:
                o,e=a.get_actor_bounds(False)
                if abs(x-o.x)<e.x+7 and abs(y-o.y)<e.y+7 and abs(z-o.z)<e.z+5: bad.add(a.get_actor_label())
        if bad: unreal.log("RC   in the way at %d deg: %s"%(round(math.degrees(d)),sorted(bad)))
unreal.log("RC done")
