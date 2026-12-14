"""Extract only the supplied lower canal district. No changes to the GLB or collision."""
import os,json,struct,math
from pathlib import Path
from collections import defaultdict
os.chdir(Path(__file__).resolve().parents[2])
d=Path(os.environ['ARCADE_PROJECT']+'/Assets/Arcade/LevelA1.glb').read_bytes();n=struct.unpack_from('<I',d,12)[0];g=json.loads(d[20:20+n])
nodes=g['nodes'];parent={k:i for i,x in enumerate(nodes) for k in x.get('children',[])}
def coords(i):
 t=nodes[i].get('translation',[0]*3)
 if i in parent:t=[a+b for a,b in zip(t,coords(parent[i]))]
 return t
def geo():
 for i,x in enumerate(nodes):
  if 'mesh' in x:
   for pr in g['meshes'][x['mesh']]['primitives']:
    m=pr['material'];a=g['accessors'][pr['attributes']['POSITION']]
    t=coords(i);c=[round(v+(l+h)/2,2) for v,l,h in zip(t,a['min'],a['max'])];s=[round(h-l,2) for l,h in zip(a['min'],a['max'])]
    yield i,nodes[parent.get(i,i)]['name'],m,c,s,pr

def data(idx):
 a=g['accessors'][idx]; v=g['bufferViews'][a['bufferView']]
 f='<'+{'SCALAR':1,'VEC2':2,'VEC3':3}[a['type']]*{5126:'f',5123:'H',5125:'I'}[a['componentType']]
 start=28+n+v.get('byteOffset',0)+a.get('byteOffset',0)
 return [struct.unpack_from(f,d,start+j*v.get('byteStride',struct.calcsize(f))) for j in range(a['count'])]
def sub(a,b):return [x-y for x,y in zip(a,b)]
def normal(a,b,c):
 u,v=sub(b,a),sub(c,a)
 r=[u[j-2]*v[j-1]-u[j-1]*v[j-2] for j in range(3)]
 return [x/max(1e-8,math.hypot(*r)) for x in r]
batches=defaultdict(list)
def board(poly,axis):
 # Keep each original triangle footprint. Cut at joint and bevel boundaries.
 def clip(src,t,sign):
  out=[]
  for a,b in zip(src,src[1:]+src[:1]):
   inside=(a[axis]-t)*sign>=0
   if inside:out.append(a)
   if inside!=((b[axis]-t)*sign>=0):
    k=(t-a[axis])/(b[axis]-a[axis])
    out.append(tuple(x+(y-x)*k for x,y in zip(a,b)))
  return out
 width=.69
 for j in range(math.floor(min(p[axis] for p in poly)/width),1+math.floor(max(p[axis] for p in poly)/width)):
  for l,h,y1,y2 in [(0,.012,-.064,-.037),(.012,.043,-.037,0),(.043,.647,0,0),(.647,.678,0,-.037),(.678,.69,-.037,-.064)]:
   lo=j*width+l
   q=clip(clip(poly,lo,1),j*width+h,-1)
   q=[(x,y+y1+(y2-y1)*((x,z)[axis//2]-lo)/(h-l),z) for x,y,z in q]
   for k in range(2,len(q)):
    face=[q[0],q[k-1],q[k]]
    N=normal(*face)
    if math.hypot(*N)>.5:
     for x,y,z in face:batches[2].append((x,y,z,*N,x,z,2 if axis==0 else 3,0))
import random
rng=random.Random(731)
def grass(face):
 a,b,c=face
 area=.5*math.sqrt(max(0,math.dist(a,b)**2*math.dist(a,c)**2-sum(x*y for x,y in zip(sub(b,a),sub(c,a)))**2))
 for k in range(round(24*area)):
  u,v=rng.random(),rng.random()
  if u+v>1:u,v=1-u,1-v
  x,y,z=[a[j]*(1-u-v)+b[j]*u+c[j]*v for j in range(3)]
  if not (32<x<93 and 25<z<74):continue
  t=rng.random()*math.tau
  dx,dz=.047*math.cos(t),.047*math.sin(t)
  h=rng.uniform(.09,.31)
  tri=[(x-dx,y-.025,z-dz),(x+dx,y-.025,z+dz),(x+1.6*dz,y+h,z-1.6*dx)]
  n=normal(*tri)
  for pt,(s,t) in zip(tri,[(0,0),(.07,0),(.035,.18)]):
   batches[10].append((*pt,*n,x+s,z+t,1,1))
banks=[]
water=[]
if __name__=="__main__":
 for i,x,m,(X,Y,Z),(u,v,w),pr in geo():
  if abs(-X-63)>34+u/2 or abs(Z-49)>24+w/2 or not -20<Y<10:continue
  if m not in (10,11,25,26,27,29,40,74,79,90,111,87,104,91,16,92,93,95):continue
  mat={10:0,40:9,111:2,79:2,25:10,26:4,27:4,87:5,104:5}.get(m,1)
  t=coords(i)
  pos=[tuple((a+b)*k for a,b,k in zip(t,p,(-1,1,1))) for p in data(pr['attributes']['POSITION'])]
  uv=data(pr['attributes']['TEXCOORD_0'])
  ids=[a for a, in data(pr['indices'])]
  for j in range(0,len(ids),3):
   idx=ids[j:j+3][::-1]
   p=[pos[h] for h in idx]
   N=normal(*p)
   if math.hypot(*N)<.5:continue
   if i in (1591,1592,1593,1670,1676) and m==111 and abs(N[1])>.65:
    board(p,0 if i>=1670 else 2)
    continue
   if m==25:grass(p)
   if mat==9:water.append(p);continue
   if min(a[1] for a in p)<-1.83<max(a[1] for a in p):
    pts=[]
    for a,b in zip(p,p[1:]+p[:1]):
     if (a[1]<-1.83)!=(b[1]<-1.83):
      pts.append(tuple(a[l]+(b[l]-a[l])*(-1.83-a[1])/(b[1]-a[1]) for l in (0,2)))
    if len(pts)==2:banks.append(pts)
   for h in idx:batches[mat].append((*pos[h],*N,*uv[h],float(i in (1670,1676)),float(m==79)))
 def shore(x,z):
  result=4
  for (a,b),(c,e) in banks:
   u,v=c-a,e-b
   k=min(1,max(0,((x-a)*u+(z-b)*v)/max(1e-8,u*u+v*v)))
   result=min(result,math.hypot(x-a-k*u,z-b-k*v))
  return result
 # Clip a common wave grid to each source triangle using dyadic edge splits.
 def split(a,b,c):
  a,b,c=max(((a,b,c),(b,c,a),(c,a,b)),key=lambda t:math.dist(t[0],t[1]))
  if math.dist(a,b)>.48:
   mid=tuple((u+v)/2 for u,v in zip(a,b))
   split(a,mid,c);split(mid,b,c)
  else:
   for x,y,z in (a,b,c):batches[9].append((x,y,z,0,1,0,x,z,depth(x,z),0))
 from functools import cache
 depth=cache(shore)
 for tri in water:split(*tri)
 with open('Scenes/Canal.mesh','w') as f:
  for m,vv in batches.items():
   print(m,len(vv)//3)
   print(m,len(vv),file=f)
   for v in vv:print(' '.join('%.7g'%a for a in v),file=f)
 s=json.load(open('Scenes/High.json'))
 s['instances']=[i for i in s['instances'] if i['material']>=12]
 s.pop('art');s.pop('fire')
 s['foliage']=[]
 for slot,layer,name in [(4,26,'GrassWallSide.png'),(10,25,'GrassWallTop.png')]:
  v=g['bufferViews'][g['images'][layer]['bufferView']]
  a=28+n+v.get('byteOffset',0)
  Path('Scenes',name).write_bytes(d[a:a+v['byteLength']])
  s['foliage'].append(dict(slot=slot,file=name))
 s['district']='Canal.mesh'
 s['lighting'].update(shadowCenter=[62,0,49],shadowSpan=90,lights=[],contact=[0,0,1,0])
 s['materials']='CanalMaterials.json'
 lib=json.load(open('Scenes/Semantic.json'))
 lib['materials'][4].update(name='grass wall sides',tint=[1.32,1.53,1.12,1])
 lib['materials'][10]=dict(lib['materials'][4],name='grass wall crowns',tint=[1.5,1.65,1.14,1])
 lib['materials'][9].update(name='canal',category='Water',tint=[.014,.092,.078,1])
 for name,obj in [('Canal',s),('CanalMaterials',lib)]:
  Path('Scenes/'+name+'.json').write_text(json.dumps(obj,indent=2))
 
