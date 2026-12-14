from pathlib import Path
import sys,os,json,csv
if "--phase73" not in sys.argv:
    from run import render
sys.path.insert(0,'Tools/SceneExporter')
from scene import generate
assets=Path(os.environ['ARCADE_PROJECT'])/'Assets'
target=Path('.phase71').resolve()
base=Path('Scenes/Courtyard.json').resolve()
scene=json.loads(base.read_text())
for k in ('geometry','surfaces','collision'):
    scene[k]=os.path.relpath(base.parent/scene[k],target)
scene['documents']=[]
scene['objects']=json.loads(Path('Scenes/Actors.json').read_text())
for row in csv.DictReader(open('Verification/Inventory.csv',encoding='utf-8-sig')):
    if int(row['clips']):
        asset=assets/row['source']
        key=row['sha256']
        file=target/(key+'.json')
        if not file.exists():generate(asset,file,base)
        spec=json.loads(file.read_text())
        spec['layout']=scene['layout']
        file.write_text(json.dumps(spec))
        scene['documents'].append(dict(id=key,scene=file.name))
out=target/'multi.json'
out.write_text(json.dumps(scene))
if '--phase73' in sys.argv:
    from phase73 import render as new_render
    new_render('../731/Actors' if '--731' in sys.argv else 'Actors',1920,False,2,str(out.relative_to(Path.cwd())))
else:render('Actors',1920,True,2,str(out.relative_to(Path.cwd())))
