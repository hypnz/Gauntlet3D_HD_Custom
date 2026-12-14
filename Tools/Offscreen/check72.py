"""Verify retained data and evidence using the original local Phase 7.2 backup."""
from pathlib import Path
import hashlib,csv,json,statistics,collections
base=Path(__file__).resolve().parents[2]
prev=base.parent/'backups/Phase72-pre-1'
v=base/'Verification'
r=v/'72'
def rows(f):
    with f.open(encoding='utf-8-sig') as file:return list(csv.DictReader(file))
def sha(f):return hashlib.sha256(f.read_bytes()).hexdigest()
original=json.loads((prev/'manifest.json').read_text())
assert all(sha(prev/f)==h for f,h in original.items())
print('Backup verified',len(original))
checks={k:(h,sha(base/k)) for k,h in original.items() if k.startswith('data/')}
before={x['source']:x['sha256'] for x in rows(prev/'Verification/Inventory.csv')}
for x in rows(v/'Inventory.csv'):checks[x['source']]=(before.pop(x['source']),x['sha256'])
assert not before
with (r/'Preservation.csv').open('w',newline='') as f:
    w=csv.writer(f);w.writerow(['source','baseline','actual','equal'])
    for k,(a,b) in checks.items():
        w.writerow([k,a,b,a==b])
        assert a==b
print('SHA256 matches',len(checks))
for d in ['Baseline','Final','Bench','Integrated','Weather','Actors','StormValidation','Fire','Original','FireValidation']:
    logs=list((r/d).glob('*/device.log'))
    assert logs
    for log in logs:
        text=log.read_text()
        assert text.strip().endswith('errors=0'),log
        if d in ['StormValidation','FireValidation','Actors']:assert 'GPU validation enabled' in text
        if d in ['Baseline','Final']:assert len(list(log.parent.glob('*.png')))==8
        if d in ('Bench','Integrated'):
            group=[x for x in rows(log.parent/'Frames.csv') if x['test']=='Primary']
            assert len(group)==1000 and all(float(x['gpuMs'])>0 for x in group)
    print(d,len(logs),'logs passed')
clips=rows(r/'Actors/1920/Clips.csv')
assert len(clips)==136 and not any(int(x['invalid']) or float(x['staticAttachmentError']) for x in clips)
print('clip samples',sum(int(x['samples']) for x in clips))
assert len(rows(v/'Movement.csv'))==208
conditions=rows(r/'Weather/1920/Conditions.csv')
assert len(conditions)==18 and all((r/'Weather/1920'/(x['preset']+'.png')).exists() for x in conditions)
with (r/'FireSummary.csv').open('w',newline='') as f:
    w=csv.writer(f);w.writerow(['flames','frames','meanGpuMs','medianGpuMs','p95GpuMs','draws','particleSlots','peakExtraBytes'])
    data=rows(r/'Fire/1920/Fire.csv')
    for count in (0,1,5,10,25,50):
        batch=[x for x in data if int(x['flames'])==count]
        assert len(batch)==128
        gpu=sorted(float(x['gpuMs']) for x in batch)
        w.writerow([count,len(batch),statistics.mean(gpu),statistics.median(gpu),gpu[121],batch[0]['draws'],batch[0]['particleSlots'],max(int(x['extraBytes']) for x in batch)])
print('Fire stress sweep complete')

