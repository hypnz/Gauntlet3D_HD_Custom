from pathlib import Path
import csv,json,hashlib,os,statistics as st,math,collections
base=Path(__file__).resolve().parents[2]
os.chdir(base)
v=Path('Verification/73')
def rows(p):
 with open(p,encoding='utf-8-sig') as f:return list(csv.DictReader(f))
def sha(p):
 with open(p,'rb') as f:return hashlib.file_digest(f,'sha256').hexdigest()
prior=Path('../backups/Phase73-pre-1')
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
 print(p,p.read_text().strip().splitlines()[-1])
if not (v/'BenchHigh').exists():quit()
with (v/'Summary.csv').open('w',newline='') as f,(v/'Spikes.csv').open('w',newline='') as g:
 w=csv.writer(f);sp=csv.writer(g)
 keys='cpuSubmitMs gpuMs geometryDraws visibleTriangles forwardMs shadowMs weatherMs temporalMs reflectionMs postMs screenMs'.split()
 w.writerow(['profile','width','test','samples','throughput','median','p95','p99','worst','over16.67','over33','peakLocalMiB','privateChangeMiB',*keys])
 sp.writerow(['profile','width','test','index','camera','mode','wallMs',*keys])
 for folder in ('BenchHigh','BenchUltra','Stress'):
    for path in sorted((v/folder).glob('*/Frames.csv')):
        groups=collections.defaultdict(list)
        for row in rows(path):groups[row['test']].append(row)
        for name,data in groups.items():
            n=len(data)
            if n!=(128 if folder=='Stress' else 1000):continue
            def values(k):return [float(x[k]) for x in data]
            t=sorted(values('wallMs'))
            stats=[1000/st.mean(t),st.median(t),t[math.ceil(n*.95)-1],t[math.ceil(n*.99)-1],t[-1],sum(x>16.67 for x in t),sum(x>33 for x in t),max(values('localBytes'))/2**20,(values('privateBytes')[-1]-values('privateBytes')[0])/2**20,*[st.mean(values(k)) for k in keys]]
            w.writerow([folder,path.parent.name,name,n,*[round(x,4) for x in stats]])
            for x in sorted(data,key=lambda a:float(a['wallMs']),reverse=True)[:5]:
                sp.writerow([folder,path.parent.name,name,x['index'],x['view'],x['animation'],x['wallMs'],*[x[k] for k in keys]])

