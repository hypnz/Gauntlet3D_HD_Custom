"""Reproduce the 7.2 side of the paired captures from the verified pre-edit backup."""
from pathlib import Path
import shutil,subprocess,sys,hashlib,json,tempfile
base=Path(__file__).resolve().parents[2]
previous=base.parent/'backups/Phase73-pre-1'
for k,h in json.loads((previous/'manifest.json').read_text()).items():
    assert hashlib.sha256((previous/k).read_bytes()).hexdigest()==h
with tempfile.TemporaryDirectory(dir=base/'.phase73') as temp:
    root=Path(temp)
    for k in ('Engine','Shaders','Tools','Scenes','data'):
        shutil.copytree(previous/k,root/k)
    p=root/'Tools/Offscreen/Probe.cpp'
    s=p.read_text().replace('{"Pool",{6,10,-7},{12,-2,-1}}','{"Pool",{6,10,-7},{12,-2,-1}},\n {"Bridge",{0,12,-55},{0,-2,-43}}')
    s=s.replace('#include "Measure.hpp"','#include "Measure.hpp"\n#include "Visual73.hpp"').replace('if(count<=-3)', 'if(count==-13)visuals(scene,gpu,dir,false);\n if(count<=-3&&count>=-6)')
    p.write_text(s)
    t=(base/'Tools/Offscreen/Visual73.hpp').read_text().split(' int seq=0;')[0]+'}\n'
    (root/'Tools/Offscreen/Visual73.hpp').write_text(t)
    subprocess.run([str(root/'Tools/Offscreen/compile.cmd')],cwd=root,check=True)
    subprocess.run([sys.executable,'-B','Tools/Offscreen/run.py',str(base/'Verification/73/Previous'),'1920','0','-13','Scenes/Fire.json'],cwd=root,check=True)
