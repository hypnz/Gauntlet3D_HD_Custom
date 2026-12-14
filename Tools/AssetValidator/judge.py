from pathlib import Path
import csv, json, collections
root=Path(__file__).resolve().parents[2]
v=root/'Verification'
inputs=root/'Tools/AssetValidator'
suite=json.loads((inputs/'movement.v1.json').read_text())
c=suite['criteria']
rows=list(csv.DictReader((v/'native.csv').open()))
baseline=list(csv.DictReader((inputs/'UnityBaseline.csv').open(encoding='utf-8-sig')))
assert len(rows)==len(baseline)==208
for r,b in zip(rows,baseline,strict=True):
    assert (r['id'],int(r['reverse']),r['hz'])==(b['ID'],int(b['Direction']=='B to A'),b['Simulated FPS'])
    dist=float(r['remaining'])
    block=b['result']=='expected block'
    slope=c['slope']*dist if r['id'][0] in 'SR' else 0
    checks={'ground':int(r['grounded'])==1,'air':int(r['air'])==0,'speed':float(r['peak'])<=c['speed'],'local':abs(float(r['localGap']))<=c['tolerance'],'support':abs(float(r['supportGap']))<c['support'],'gap':c['gapMin']<=float(r['localGap'])<=c['gapMax']}
    if block: checks['block']=dist>c['block']
    else:
        checks['arrival']=dist<=c['arrival']
        checks['height']=abs(float(r['y'])-float(b['targetCapsule']))<=c['tolerance']+slope
        checks['surface']=abs(float(r['targetHeight'])-float(b['To Y']))<=c['vertical']
    r['reason']=' '.join(k for k,val in checks.items() if not val)
    r['result']='fail' if r['reason'] else b['result']
with (v/'Movement.csv').open('w',newline='') as f:
    w=csv.DictWriter(f,fieldnames=list(rows[0]))
    w.writeheader()
    w.writerows(rows)
print(collections.Counter(r['result'] for r in rows))
for r in rows[:52]:
    if r['reason']:print(r['id'],r['reverse'],r['reason'],r['remaining'],r['y'],r['air'],r['peak'],r['localGap'],r['supportGap'])
if any(r['reason'] for r in rows):raise SystemExit(1)
