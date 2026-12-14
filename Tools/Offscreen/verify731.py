from pathlib import Path
import csv,json,hashlib,os,statistics as st,math,collections
base=Path(__file__).resolve().parents[2]
os.chdir(base)
v=Path('Verification/731')
def rows(p):
 with open(p,encoding='utf-8-sig') as f:return list(csv.DictReader(f))
def sha(p):
 with open(p,'rb') as f:return hashlib.file_digest(f,'sha256').hexdigest()
prior=Path('../backups/Phase731-pre-1')
m=json.loads((prior/'manifest.json').read_text())
assert all(sha(prior/k)==h for k,h in m.items())
print('Verified backup',len(m))
with (v/'Hashes.csv').open('w',newline='') as f:
 w=csv.writer(f);w.writerow(['source','baseline','actual','equal'])
 for k,h in m.items():
    if k.startswith('data/') or k.endswith(('.blend','movement.v1.json','UnityBaseline.csv')):
        a=sha(k);w.writerow([k,h,a,a==h]);assert a==h
 for x in rows(prior/'Verification/Inventory.csv'):
    a=sha(Path(os.environ['ARCADE_PROJECT'])/'Assets'/x['source'])
    w.writerow([x['source'],x['sha256'],a,a==x['sha256']]);assert a==x['sha256']
move=rows('Verification/Movement.csv')
assert len(move)==208 and all(x['result'] in ('pass','expected block') for x in move)
print(collections.Counter(x['result'] for x in move))
for p in v.glob('Actors/*/Clips.csv'):
 data=rows(p)
 assert len(data)==136 and not any(float(x['invalid']) or float(x['staticAttachmentError']) for x in data)
 print('Clips',len(data),'samples',sum(int(x['samples']) for x in data))
for name in ['High','Low','Medium','Ultra']:
 scene=json.loads(Path('Scenes/'+name+'.json').read_text())
 specs=json.loads((Path('Scenes')/scene['materials']).read_text())
 assert all(specs['materials'][x['material']]['category'] in specs['categories'] for x in scene['instances'])
 print(name,len(scene['instances']),'material assignments valid')
for p in sorted(v.glob('**/device.log')):
 if p.parts[2] in ('First','Z','Trial','Detail'):continue
 assert p.read_text().strip().endswith('errors=0'),p
 print(p,p.read_text().strip().splitlines()[-1])
if not (v/'BenchHigh').exists():quit()
with (v/'Summary.csv').open('w',newline='') as f,(v/'Spikes.csv').open('w',newline='') as g:
 w=csv.writer(f);sp=csv.writer(g)
 keys='cpuSubmitMs gpuMs geometryDraws visibleTriangles forwardMs shadowMs weatherMs temporalMs reflectionMs postMs screenMs'.split()
 w.writerow(['profile','width','test','samples','throughput','median','p95','p99','worst','over16.67','over33','peakLocalMiB','privateChangeMiB',*keys])
 sp.writerow(['profile','width','test','index','camera','mode','wallMs',*keys])
 for folder in ('BenchHigh','BenchUltra','Stress','BenchCanal','Confirmation'):
    for path in sorted((v/folder).glob('*/Frames.csv')):
        groups=collections.defaultdict(list)
        for row in rows(path):groups[row['test']].append(row)
        for name,data in groups.items():
            n=len(data)
            assert n==(128 if folder=='Stress' else 1000)
            def values(k):return [float(x[k]) for x in data]
            t=sorted(values('wallMs'))
            stats=[1000/st.mean(t),st.median(t),t[math.ceil(n*.95)-1],t[math.ceil(n*.99)-1],t[-1],sum(x>16.67 for x in t),sum(x>33 for x in t),max(values('localBytes'))/2**20,(values('privateBytes')[-1]-values('privateBytes')[0])/2**20,*[st.mean(values(k)) for k in keys]]
            w.writerow([folder,path.parent.name,name,n,*[round(x,4) for x in stats]])
            for x in sorted(data,key=lambda a:float(a['wallMs']),reverse=True)[:5]:
                sp.writerow([folder,path.parent.name,name,x['index'],x['view'],x['animation'],x['wallMs'],*[x[k] for k in keys]])


with (v/'Primary.csv').open('w',newline='') as f:
 w=csv.writer(f)
 w.writerow(['group','width','samples','throughput','median','p95','p99','worst','over11.11','over16.67','over33','localPeakMiB',*keys])
 for folder in ('BenchHigh','Confirmation','BenchUltra','BenchCanal'):
  for path in sorted((v/folder).glob('*/Frames.csv')):
   data=rows(path)
   assert len(data)==3000
   if folder!='BenchCanal':
    old=rows(Path('Verification/73')/folder.replace('Confirmation','BenchHigh')/path.parent.name/'Frames.csv')
    for a,b in zip(data,old,strict=True):
     assert all(a[k]==b[k] for k in ('index','view','animation','visibleTriangles')), (folder,a,b)
   def values(k):return [float(x[k]) for x in data]
   t=sorted(values('wallMs'))
   stats=[1000/st.mean(t),st.median(t),t[2849],t[2969],t[-1],sum(x>1000/90 for x in t),sum(x>16.67 for x in t),sum(x>33 for x in t),max(values('localBytes'))/2**20,*[st.mean(values(k)) for k in keys]]
   print(folder,path.parent.name,'offscreen',round(stats[0],3),'p99',stats[3])
   w.writerow([folder,path.parent.name,len(t),*[round(x,4) for x in stats]])

# Independently verify the source textures and geometry roles after export.
import struct
scene=json.loads(Path('Scenes/Canal.json').read_text())
lib=json.loads((Path('Scenes')/scene['materials']).read_text())['materials']
source=(Path(os.environ['ARCADE_PROJECT'])/'Assets/Arcade/LevelA1.glb').read_bytes()
length=struct.unpack_from('<I',source,12)[0]
glb=json.loads(source[20:20+length])
with (v/'District.csv').open('w',newline='') as f:
 out=csv.writer(f)
 out.writerow(['slot','material','triangles','originalImage','imageSHA256'])
 with (Path('Scenes')/scene['district']).open() as stream:
  for header in stream:
   slot,count=map(int,header.split())
   assert count>0 and count%3==0
   for j in range(count):
    vertex=list(map(float,next(stream).split()))
    assert len(vertex)==10 and all(map(math.isfinite,vertex))
   layer={4:26,10:25}.get(slot)
   digest=''
   if layer:
    assert lib[slot]['category']=='Vegetation'
    tex=next(r for r in scene['foliage'] if r['slot']==slot)
    original=glb['bufferViews'][glb['images'][layer]['bufferView']]
    a=28+length+original.get('byteOffset',0)
    payload=source[a:a+original['byteLength']]
    assert (Path('Scenes')/tex['file']).read_bytes()==payload
    digest=hashlib.sha256(payload).hexdigest()
   if slot==9:assert lib[slot]['category']=='Water' and count//3==24974
   out.writerow([slot,lib[slot]['name'],count//3,layer,digest])
print('Checked grass-wall top and side against images 25 and 26 and validated district vertices.')
