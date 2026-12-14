from pathlib import Path
import ctypes as c,os,sys
os.chdir(Path(__file__).resolve().parents[2])
dll=c.CDLL(str(Path('.phase71/Probe.dll').resolve()))
def render(label,w,debug=False,n=8,scene='Scenes/Courtyard.json'):
    dest=Path('Verification/72')/label/str(w)
    result=dll.probe(w,w*9//16,int(debug),str(dest).encode(),scene.encode(),n)
    print((dest/'device.log').read_text()[-1400:],flush=True)
    if result:raise RuntimeError(result)
if __name__=='__main__':
    label,w,dbg,n,*scene=sys.argv[1:]
    render(label,int(w),int(dbg),int(n),*scene)
