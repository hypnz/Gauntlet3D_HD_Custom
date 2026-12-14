from pathlib import Path
import math,json,struct,csv,os,bisect
def dot(a,b):return sum(x*y for x,y in zip(a,b))
def angle(a,b):return math.degrees(2*math.acos(min(1,abs(dot(a,b)))))
def norm(v):return [x/math.sqrt(dot(v,v)) for x in v]
def sample(t):
 k=max(0,bisect.bisect_right(times,t)-1)
 if k==len(times)-1 or interpolation=='STEP':return values[k]
 a,b=values[k:k+2];u=max(0,(t-times[k])/(times[k+1]-times[k]))
 if dot(a,b)<0:b=[-x for x in b]
 rad=math.acos(min(1,dot(a,b)))
 if rad<1e-6:return a
 return norm([math.sin(rad*(1-u))*x+math.sin(rad*u)*y for x,y in zip(a,b)])
def unpack(index,n):
 a=doc['accessors'][index];v=doc['bufferViews'][a['bufferView']]
 return [struct.unpack_from('<'+'f'*n,data,v.get('byteOffset',0)+a.get('byteOffset',0)+i*v.get('byteStride',4*n)) for i in range(a['count'])]
out=csv.writer(open('Verification/73/Rotation.csv','w',newline=''))
out.writerow('clip,node,interpolation,keyFrom,keyTo,sourceDegrees,sampleIndex,resampledDegrees,nativeMax'.split(','))
for row in csv.DictReader(open('Verification/Inventory.csv',encoding='utf-8-sig')):
 if int(row['clips'])==0:continue
 b=(Path(os.environ['ARCADE_PROJECT'])/'Assets'/row['source']).read_bytes()
 size=struct.unpack_from('<I',b,12)[0];doc=json.loads(b[20:20+size]);data=b[28+size:]
 for clip in doc['animations']:
    name=clip['name']
    if name not in ('ATTPWRC','COMBOWIZ','HIT2'):continue
    report=next(x for x in csv.DictReader(open('Verification/72/Actors/1920/Clips.csv')) if x['asset']==row['sha256'] and x['clip']==name)
    steps=int(report['samples'])-1
    duration=max(unpack(a['input'],1)[-1][0] for a in clip['samplers'])
    for c in clip['channels']:
        if c['target']['path']!='rotation':continue
        a=clip['samplers'][c['sampler']];interpolation=a.get('interpolation','LINEAR')
        assert interpolation in ('LINEAR','STEP')
        times=[x[0] for x in unpack(a['input'],1)]
        values=list(map(norm,unpack(a['output'],4)))
        if len(values)<2:continue
        poses=[sample(i*duration/steps) for i in range(steps+1)]
        deg,k=max((angle(x,y),j) for j,(x,y) in enumerate(zip(values,values[1:])))
        value,i=max((angle(x,y),j) for j,(x,y) in enumerate(zip(poses,poses[1:])))
        line=[name,doc['nodes'][c['target']['node']]['name'],interpolation,times[k],times[k+1],deg,i,value,report['maxDegrees']]
        out.writerow(line)
        if value>80:print(line)
