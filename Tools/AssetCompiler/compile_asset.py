"""Wrap one supplied payload without rewriting it."""
from pathlib import Path
import argparse, hashlib, struct, zlib
KINDS={'.glb':1,'.gltf':2,'scene.bin':3,'surfaces.bin':4,'collision71.bin':5}
def compile_asset(source,dest):
    kind=KINDS.get(source.name,KINDS.get(source.suffix.lower()))
    if not kind or dest.suffix!='.g71': raise ValueError('unsupported file name')
    data=source.read_bytes()
    if not 0<len(data)<=2**31-48: raise ValueError('size')
    h=struct.pack('<4sIIIQ16sI',b'G71A',1,kind,48,len(data),hashlib.sha256(data).digest()[:16],zlib.crc32(data))
    with dest.open('xb') as f:
        f.write(h+struct.pack('<I',zlib.crc32(h))+data)
if __name__=='__main__':
    a=argparse.ArgumentParser()
    a.add_argument('source',type=Path)
    a.add_argument('destination',type=Path)
    args=a.parse_args()
    compile_asset(args.source,args.destination)
