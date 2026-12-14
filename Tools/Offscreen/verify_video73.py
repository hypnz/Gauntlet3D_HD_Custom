import bpy,json,hashlib
from pathlib import Path
src=Path(__file__).resolve().parents[2]/'Verification/73/Movies'
records=[]
for n in ['Off', 'FXAA', 'TAA', 'Flame', 'Rain', 'Snow', 'Transition', 'Puddle', 'Day', 'Shadow']:
    p=src/(n+'.mp4')
    bpy.ops.wm.read_factory_settings(use_empty=True)
    s=bpy.context.scene
    s.render.resolution_x=1280
    s.render.resolution_y=720
    s.render.resolution_percentage=100
    s.render.fps=24
    s.view_settings.view_transform='Standard'
    strip=s.sequence_editor_create().strips.new_movie(n,str(p),channel=1,frame_start=1)
    item=strip.elements[0]
    assert strip.frame_duration==96 and abs(strip.fps-24)<.01 and item.orig_width==1280 and item.orig_height==720
    rec=dict(movie=n,frames=strip.frame_duration,fps=strip.fps,sha256=hashlib.sha256(p.read_bytes()).hexdigest())
    hashes=[]
    for frame in (1,48,96):
        s.frame_set(frame)
        s.render.filepath=str(src/(n+str(frame)+'.png'))
        bpy.ops.render.render(write_still=True)
        hashes.append(hashlib.sha256(Path(s.render.filepath).read_bytes()).hexdigest())
    assert len(set(hashes))==3
    records.append(rec)
(src/'Validation.json').write_text(json.dumps(records,indent=2))
