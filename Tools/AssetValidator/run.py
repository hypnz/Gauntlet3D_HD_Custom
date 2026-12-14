"""Run CPU checks only from an x64 Python interpreter."""
import csv, ctypes as ct, hashlib, json, os, struct, subprocess, sys, tempfile
from pathlib import Path
here=Path(__file__).resolve().parent
os.chdir(here.parents[1])
sys.path.insert(0,str(here.parent/'AssetCompiler'))
from compile_asset import compile_asset
root=Path(os.environ['ARCADE_PROJECT']).resolve()/'Assets'
reports=Path('Verification')
reports.mkdir(exist_ok=True)
dll=ct.CDLL(str(Path('.phase71/Test71.dll').resolve()))
dll.validate.argtypes=[ct.c_wchar_p]
dll.extras.argtypes=[ct.c_wchar_p,ct.c_wchar_p]
def check(cond,label):
    if not cond: raise RuntimeError(label)
def decode(path):
    data=path.read_bytes()
    size=struct.unpack_from('<I',data,12)[0]
    return json.loads(data[20:20+size]),data[28+size:]
with (reports/'Inventory.csv').open('w',newline='',encoding='utf-8-sig') as file,(reports/'Animation.csv').open('w',newline='',encoding='utf-8-sig') as anim:
    w=csv.writer(file)
    a=csv.writer(anim)
    w.writerow(['source','bytes','sha256','nodes','meshes','materials','images','skins','clips'])
    a.writerow(['source','clip','channels','duration','posesChecked'])
    total=0
    for f in sorted(root.rglob('*.glb')):
        count=dll.validate(str(f))
        j,data=decode(f)
        check(count==len(j.get('animations',[])),str(f))
        name=f.relative_to(root).as_posix()
        total+=count
        w.writerow([name,f.stat().st_size,hashlib.sha256(f.read_bytes()).hexdigest(),*[len(j.get(k,[])) for k in ('nodes','meshes','materials','images','skins')],count])
        for clip in j.get('animations',[]):
            last=0
            for sampler in clip['samplers']:
                acc=j['accessors'][sampler['input']]
                view=j['bufferViews'][acc['bufferView']]
                offset=view.get('byteOffset',0)+acc.get('byteOffset',0)+(acc['count']-1)*view.get('byteStride',4)
                last=max(last,struct.unpack_from('<f',data,offset)[0])
            a.writerow([name,clip['name'],len(clip['channels']),last,9])
    check(total>=136,'Missing clips')
with tempfile.TemporaryDirectory(dir='.phase71') as tmp:
    tmp=Path(tmp).resolve()
    src=root/'Arcade/Archer.glb'
    good=tmp/'archer.g71'
    bad=tmp/'corrupt.g71'
    compile_asset(src,good)
    b=bytearray(good.read_bytes())
    b[-1]^=1
    bad.write_bytes(b)
    doc,data=decode(src)
    doc['buffers'][0]['uri']='archer.bin'
    (tmp/'archer.bin').write_bytes(data)
    text=tmp/'archer.gltf'
    text.write_text(json.dumps(doc))
    check(dll.validate(str(text))==115,'Text glTF')
    scene=json.loads(Path('Scenes/Courtyard.json').read_text())
    scene.update(format='gltf',geometry=os.path.relpath(text,reports),instances=[dict(node=n,primitive=i) for n,node in enumerate(doc['nodes']) if 'mesh' in node for i,_ in enumerate(doc['meshes'][node['mesh']]['primitives'])])
    scene['layout']=dict(size=64,mips=4,layers=1)
    target=reports/'Imported.json'
    with target.open('x') as out: json.dump(scene,out)
    try: check(dll.extras(str(good),str(bad))==0,'Native feature checks')
    finally: target.unlink()
check(dll.routes()==0,'Movement smoke')
check(dll.regression()==208,'Incomplete route suite')
for script in ('shaders.py','judge.py'):
    subprocess.run([sys.executable,'-B',str(here/script)],check=True)
print('CPU validation completed')
