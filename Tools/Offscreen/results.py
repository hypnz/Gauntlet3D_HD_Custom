"""Aggregate actual diagnostic samples. No trimming or interpolation."""
from pathlib import Path
import math,csv,statistics as st,hashlib
base=Path(__file__).resolve().parents[2]
root=base/'Verification/72'
def process(kind):
 with (root/(kind+'Summary.csv')).open('w',newline='') as f:
    w=csv.writer(f)
    w.writerow(['width','mode','count','wallFps','wallMedianMs','wallP95','wallP99','wallMax','meanGpuMs','gpuDeltaVsRef','gpuMedian','gpuP95','gpuP99','gpuMax','submit','shadow','screen','post','meanDraws','visibleTriangles','culled','peakLocalMiB','privateDeltaMiB','texturesMiB'])
    for file in sorted((root/kind).glob('*/Frames.csv')):
        groups={}
        for row in csv.DictReader(file.open()):groups.setdefault(row['test'],[]).append(row)
        def mean(key):return st.mean(float(r[key]) for r in rows)
        ref=None
        for name,rows in groups.items():
            if name in ('Reference','01_Clear'):ref=mean('gpuMs')
            def pct(key):
                a=sorted(float(r[key]) for r in rows)
                return [st.median(a),*[a[math.ceil(p*len(a))-1] for p in (.95,.99,1)]]
            data=[1000/mean('wallMs'),*pct('wallMs'),mean('gpuMs'),mean('gpuMs')-(ref or mean('gpuMs')),*pct('gpuMs'),*[mean(k) for k in ('cpuSubmitMs','shadowMs','screenMs','postMs','geometryDraws','visibleTriangles','culled')],max(int(r['localBytes']) for r in rows)/2**20,(int(rows[-1]['privateBytes'])-int(rows[0]['privateBytes']))/2**20,mean('textureBytes')/2**20]
            w.writerow([file.parent.name,name,len(rows),*[round(a,4) for a in data]])
for k in ('Bench','Weather','Integrated'):
 if (root/k).exists():process(k)
def pixels(f):
 a=f.read_bytes()
 assert a[:2]==b'BM' and a[28:30]==b' \x00'
 return a[int.from_bytes(a[10:14],'little'):]
a=pixels(base/'courtyard.bmp')
b=pixels(root/'Baseline/2560/Gameplay.bmp')
assert len(a)==len(b)
print('Prototype gameplay RGB MAE',sum(abs(x-y) for j in range(3) for x,y in zip(a[j::4],b[j::4]))/(len(a)*.75))

