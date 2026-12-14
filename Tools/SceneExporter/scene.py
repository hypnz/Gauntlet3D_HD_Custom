"""Generate external mesh bindings for supplied triangle primitives."""
import argparse, json, os, struct
from pathlib import Path
root=Path(__file__).resolve().parents[2]
def bind(path):
    if path.suffix=='.glb':
        with path.open('rb') as f:
            magic,version,size,length,chunk=struct.unpack('<4sIIII',f.read(20))
            if magic!=b'glTF' or version!=2 or chunk!=0x4e4f534a or size!=path.stat().st_size:
                raise ValueError('bad GLB header')
            doc=json.loads(f.read(length))
    else:
        doc=json.loads(path.read_text(encoding="utf-8-sig"))
    nodes=doc['nodes']
    visible=set()
    active=doc.get('scene',0)
    stack=doc['scenes'][active]['nodes'].copy() if doc.get('scenes') else list(range(len(nodes)))
    while stack:
        node=stack.pop()
        if node in visible: continue
        visible.add(node)
        stack.extend(nodes[node].get('children',[]))
    return [dict(node=n,primitive=i,visible=True) for n,node in enumerate(nodes)
            if n in visible and 'mesh' in node
            for i,_ in enumerate(doc['meshes'][node['mesh']]['primitives'])]
def generate(source,output,template):
    scene=json.loads(template.read_text())
    scene.update(format='gltf',geometry=os.path.relpath(source,output.parent),
                 collision=os.path.relpath(template.parent/scene['collision'],output.parent),
                 instances=bind(source),layout=dict(size=256,mips=5,layers=1),
                 states={},clips=[])
    scene.pop('surfaces',None)
    with output.open('x') as out: json.dump(scene,out,indent=2)
if __name__=='__main__':
    a=argparse.ArgumentParser()
    a.add_argument('source',type=Path)
    a.add_argument('output',type=Path)
    a.add_argument('--template',type=Path,default=root/'Scenes/Courtyard.json')
    args=a.parse_args()
    generate(args.source.resolve(),args.output.resolve(),args.template.resolve())
