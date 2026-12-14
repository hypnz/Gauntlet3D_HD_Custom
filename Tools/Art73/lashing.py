"""Blender background authoring of the two supplied LevelA1 tied timbers."""
import bpy,sys,math
from pathlib import Path
sys.path.insert(0,str(Path(__file__).parent))
from canal import *
from mathutils import Vector
bpy.ops.wm.read_factory_settings(use_empty=True)
def obj(name,verts,faces,mat,bevel=0):
 mesh=bpy.data.meshes.new(name)
 mesh.from_pydata([(x,z,y) for x,y,z in verts],[],faces)
 mesh.update()
 ob=bpy.data.objects.new(name,mesh)
 bpy.context.collection.objects.link(ob)
 ob['surface']=mat
 if bevel:
  mod=ob.modifiers.new('Worn edges','BEVEL')
  mod.width=bevel;mod.segments=3
  mod=ob.modifiers.new('Face normals','WEIGHTED_NORMAL')
 return ob
for i,x,m,(X,Y,Z),s,pr in geo():
 if abs(X-60)>16+s[0]/2 or abs(Z+13)>14+s[2]/2 or not -23<Y<26:continue
 if m not in (2,30,11,111,15,73,82,79,10,14,38,103,25,26):continue
 pos=[tuple((a+b)*k for a,b,k in zip(coords(i),p,(-1,1,1))) for p in data(pr['attributes']['POSITION'])]
 ids=[a for a, in data(pr['indices'])]
 if m!=73:
  obj(x+str(i),pos,[ids[j:j+3] for j in range(0,len(ids),3)],2 if m in (111,79) else {10:0,14:3,25:10,26:8}.get(m,1))
  continue
 # Source top corners. Each binding follows the slight skew of its own beam pair.
 a,b,c,e=[Vector(pos[k]) for k in (5,1,3,4)]
 def at(u,v,h):
  return a.lerp(b,u).lerp(e.lerp(c,u),v)+Vector((0,h,0))
 for j in range(2):
  lo,hi=j*.5+.009,j*.5+.491
  vs=[at(u,v,h) for h in (-.46,0) for u,v in [(0,lo),(1,lo),(1,hi),(0,hi)]]
  obj('Weathered oak '+str(i)+'-'+str(j),vs,[(3,2,1,0),(4,5,6,7)]+[(r,(r+1)%4,(r+1)%4+4,r+4) for r in range(4)],2,.07)
 for side in (.17,.79):
  for turn in range(3):
   path=[]
   for v,h in [(-.013,-.40),(-.013,-.07),(.005,.028),(.10,.047),(.33,.053),(.67,.043),(.93,.05),(1,.028),(1.013,-.06),(1.013,-.4),(1,-.48),(.5,-.49),(0,-.48)]:
    path.append(at(side+(.011*turn)+.023*math.sin(v*3.7+side*7),v,h))
   # Rounded cord with a helically modulated profile.
   vs=[];fs=[]
   axis=(b-a).normalized()
   count=128
   for k in range(count):
    f=k*len(path)/count;r=int(f)
    p,q=path[r],path[(r+1)%len(path)]
    cross=axis.cross(q-p).normalized()
    for j in range(12):
     angle=j*math.tau/12
     radius=.079+.009*math.cos(3*angle-math.tau*19*k/count)
     vs.append(p.lerp(q,f-r)+radius*(math.cos(angle)*axis+math.sin(angle)*cross))
     l=(k+1)%count;h=(j+1)%12
     fs.append((k*12+j,k*12+h,l*12+h,l*12+j))
   ob=obj('Twisted fibre',vs,fs,4)
   for poly in ob.data.polygons:poly.use_smooth=True
graph=bpy.context.evaluated_depsgraph_get()
for ob in bpy.context.scene.objects:
 ev=ob.evaluated_get(graph);mesh=ev.to_mesh();mesh.calc_loop_triangles()
 for tri in mesh.loop_triangles:
  for loop in tri.loops:
   x,z,y=mesh.vertices[mesh.loops[loop].vertex_index].co
   a,c,b=mesh.corner_normals[loop].vector
   batches[ob['surface']].append((x,y,z,a,b,c,x*1.7,y+z,1,1))
 ev.to_mesh_clear()
with open('Scenes/Timber.mesh','w') as f:
 for m,vv in batches.items():
  print(m,len(vv),file=f)
  for v in vv:print(' '.join('%.7g'%a for a in v),file=f)
s=json.load(open('Scenes/Canal.json'))
s['district']='Timber.mesh'
s['foliage'][0]['slot']=8
lib=json.load(open('Scenes/CanalMaterials.json'))
lib['materials'][8]=dict(lib['materials'][4])
lib['materials'][4]=json.load(open('Scenes/Semantic.json'))['materials'][4]
Path('Scenes/TimberMaterials.json').write_text(json.dumps(lib,indent=2))
s['materials']='TimberMaterials.json'
s.pop('weather')
s['lighting']['sky']=[.008,.012,.02,1]
s['lighting'].update(shadowCenter=[-60,20,-13],shadowSpan=55)
Path('Scenes/Timber.json').write_text(json.dumps(s,indent=2))
folder=Path('data/Art731');folder.mkdir(exist_ok=True)
bpy.ops.wm.save_as_mainfile(filepath=str((folder/'Lashings.blend').resolve()))

