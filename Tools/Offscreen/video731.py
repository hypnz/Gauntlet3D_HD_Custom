"""Encode consecutive GPU readbacks without overlays. Run inside Blender."""
import bpy,sys,struct
from pathlib import Path
base=Path(__file__).resolve().parents[2]
src=base/'Verification/731/Sequences/1920'
out=base/'Verification/731/Movies'
out.mkdir(exist_ok=True)
for i,name in enumerate(['Water']):
    paths=sorted(src.glob(f'{name}_*.bmp'))
    assert len(paths)==96
    bpy.ops.wm.read_factory_settings(use_empty=True)
    s=bpy.context.scene
    s.frame_start=1
    s.frame_end=96
    s.render.resolution_x=1920
    s.render.resolution_y=1080
    s.render.resolution_percentage=100
    s.render.fps=24
    s.render.fps_base=1
    s.render.use_sequencer=True
    s.view_settings.view_transform='Standard'
    s.render.image_settings.media_type='VIDEO'
    s.render.image_settings.file_format='FFMPEG'
    s.render.ffmpeg.format='MPEG4'
    s.render.ffmpeg.codec='H264'
    s.render.ffmpeg.constant_rate_factor='HIGH'
    s.render.filepath=str(out/(name+'.mp4'))
    for p in paths:
        b=bytearray(p.read_bytes())
        assert len(b)==54+1920*1080*4
        if struct.unpack_from('<i',b,22)[0]<0:
            struct.pack_into('<i',b,22,1080)
            b[54:]=b''.join(b[j:j+7680] for j in range(len(b)-7680,53,-7680))
            b[57::4]=b'\xff'*(1920*1080)
            p.write_bytes(b)
    strip=s.sequence_editor_create().strips.new_image('Readback',str(paths[0]),channel=1,frame_start=1)
    for p in paths[1:]:strip.elements.append(p.name)
    strip.frame_final_duration=96
    bpy.ops.render.render(animation=True)
    assert (out/(name+'.mp4')).stat().st_size>10000
