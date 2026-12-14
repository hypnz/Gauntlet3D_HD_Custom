"""Compare uncompressed native readbacks on a fixed pixel lattice."""
from pathlib import Path
import hashlib,csv,statistics as st,struct,shutil
root=Path(__file__).resolve().parents[2]/'Verification'
v=root/'731'
old=root/'73/Refined/1920'
dst=v/'Previous/1920'
dst.mkdir(exist_ok=True,parents=True)
def sample(p):
 data=p.read_bytes()
 w,h=struct.unpack_from('<ii',data,18)
 assert w==1920 and abs(h)==1080
 rows=range(0,1080,12)
 return [sum(data[k:k+3])/3 for j in rows for i in range(0,1920,12)
        for k in (54+4*((j if h<0 else 1079-j)*1920+i),)]
def distance(a,b):
 return st.fmean(abs(x-y) for x,y in zip(a,b))
with (v/'Comparison.csv').open('w',newline='') as f:
 out=csv.writer(f)
 out.writerow(['capture','meanRGB73','meanRGB731','meanAbsoluteChange','fractionChangedOver32'])
 for p in sorted((v/'Refined/1920').glob('*.bmp')):
  shutil.copyfile(old/(p.stem+'.jpg'),dst/(p.stem+'.jpg'))
  a,b=sample(old/p.name),sample(p)
  out.writerow([p.stem,st.fmean(a),st.fmean(b),distance(a,b),sum(abs(x-y)>32 for x,y in zip(a,b))/len(a)])
with (v/'WaterMotion.csv').open('w',newline='') as f:
 out=csv.writer(f)
 out.writerow(['frame','timeAfterCaptureStart','sha256','meanAbsoluteChange','changeFromInitial'])
 paths=sorted((v/'Sequences/1920').glob('Water_*.bmp'))
 assert len(paths)==96
 first=prior=sample(paths[0])
 hashes=set()
 for j,p in enumerate(paths):
  assert p.stem=='Water_'+str(1000+j)
  now=sample(p)
  h=hashlib.sha256(p.read_bytes()).hexdigest()
  hashes.add(h)
  out.writerow([j,j/24,h,distance(now,prior),distance(now,first)])
  prior=now
 assert len(hashes)==96

