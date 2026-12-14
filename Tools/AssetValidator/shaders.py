"""Compile to memory only. No window, device or on-disk shader blobs."""
from pathlib import Path
import ctypes as c
compile_shader=c.WinDLL('d3dcompiler_47.dll').D3DCompileFromFile
root=Path(__file__).resolve().parents[2]
def blob(p,index,restype):
    table=c.cast(p,c.POINTER(c.POINTER(c.c_void_p))).contents
    return c.WINFUNCTYPE(restype,c.c_void_p)(table[index])(p)
for entry in ('mainVS','shadowVS','mainPS','maskPS'):
    code,err=c.c_void_p(),c.c_void_p()
    status=compile_shader(str(root/'Shaders/World.hlsl'),None,c.c_void_p(1),entry.encode(),(entry[-2:].lower()+'_5_1').encode(),1<<15,0,c.byref(code),c.byref(err))
    if err:
        print(c.string_at(blob(err,3,c.c_void_p)).decode(errors='replace'))
        blob(err,2,c.c_ulong)
    if status<0: raise RuntimeError(entry)
    print(entry,blob(code,4,c.c_size_t),'bytes')
    blob(code,2,c.c_ulong)
