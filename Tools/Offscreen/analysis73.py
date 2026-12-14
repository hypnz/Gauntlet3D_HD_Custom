"""Aggregate completed diagnostic runs with all scheduled frames retained."""
from pathlib import Path
import math,csv,statistics as st,collections
v=Path(__file__).resolve().parents[2]/'Verification/73'
table=[]
with (v/'Primary.csv').open('w',newline='') as f:
 w=csv.writer(f)
 fields='cpuSubmitMs gpuMs geometryDraws visibleTriangles forwardMs shadowMs weatherMs temporalMs reflectionMs postMs screenMs'.split()
 w.writerow(['profile','width','samples','throughput','median','p95','p99','worst','over16.67','over33','peakLocalMiB',*fields])
 for profile,width,target,base in [('High',1920,120,149.04),('High',2560,90,105.43),('Ultra',2560,60,105.43),('High',3840,60,58.02)]:
    path=v/('Bench'+profile)/str(width)/'Frames.csv'
    rows=list(csv.DictReader(path.open()))
    assert len(rows)==3000
    assert len({(r['test'],r['index']) for r in rows})==3000
    def vals(key):return [float(x[key]) for x in rows]
    a=sorted(vals('wallMs'))
    rate=1000/st.mean(a)
    for r in rows:
        t=sum(float(r[k]) for k in fields[4:])
        assert abs(t-float(r['gpuMs']))<.002 and t>0
    w.writerow([profile,width,3000,rate,st.median(a),a[2849],a[2969],a[-1],sum(t>16.67 for t in a),sum(t>33 for t in a),max(vals('localBytes'))/1048576,*[st.mean(vals(k)) for k in fields]])
    table.append(f'| {profile} | {width}×{width*9//16} | {base:.2f} | {target} | {rate:.2f} | {st.median(a):.2f} | {a[2849]:.2f} | {a[2969]:.2f} | {a[-1]:.2f} | {sum(t>16.67 for t in a)} |')
stress=collections.defaultdict(dict)
for r in csv.DictReader((v/'Summary.csv').open()):
 if r['profile']=='Stress':
    name,count=r['test'].split('-')
    stress[name][int(count)]=float(r['gpuMs'])
assert sum(map(len,stress.values()))==20
table+=['','### Stress tests at 1920×1080','','Mean GPU milliseconds across 128 samples after 16 warmups. Each column gives the number of active light and flame sources. Above five sources the diagnostic uses a repeatable grid of emitters on the existing courtyard. It does not duplicate physical lantern bodies. Only the first five sources receive atlas slots.','','| Weather | 1 | 5 | 10 | 25 | 50 |','|---|---:|---:|---:|---:|---:|']
for name,row in stress.items():
 table.append('| '+name+' | '+' | '.join(f'{row[x]:.2f}' for x in [1,5,10,25,50])+' |')
print('\n'.join(table))
(v/'Tables.md').write_text('\n'.join(table)+'\n',encoding='utf-8')
