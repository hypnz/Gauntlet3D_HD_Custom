"""Rebuild the oil insert around the supplied mesh. Blender units match the engine."""
import bpy,struct,json
from pathlib import Path
root=Path(__file__).resolve().parents[2]
dest=root/'data/Fire'
dest.mkdir(exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
data=(root/'data/scene.bin').read_bytes()
scene=json.loads((root/'Scenes/Lighting.json').read_text())
objects={}
def finish(o,name,color,metal):
    o.name=name
    m=bpy.data.materials.new(name)
    m.diffuse_color=color
    m.metallic=metal
    m.roughness=.43
    o.data.materials.append(m)
    return o
for name,label in [('hardware_Lantern3','Forged frame'),('A1NCNSNODE#3','Glass')]:
    a=next(x for x in scene['instances'] if x['name']==name)
    verts=[]
    for i in range(a['first'],a['first']+a['count']):
        x,y,z=struct.unpack_from('<3f',data,8+56*i)
        verts.append((x+15.61,.53-z,y-8.78))
    mesh=bpy.data.meshes.new(label)
    mesh.from_pydata(verts,[],[(i,i+2,i+1) for i in range(0,len(verts),3)])
    o=bpy.data.objects.new(label,mesh)
    bpy.context.collection.objects.link(o)
    finish(o,label,(.2,.15,.09,1) if label!='Glass' else (.7,.8,.9,.09),.8 if label!='Glass' else 0)
parts=[]
for name,r,z,h,color,metal in [
('Fluted oil cup',.255,.084,.144,(.18,.075,.025,1),.68),
('Burnished lip',.27,.146,.039,(.44,.205,.048,1),.79),
('Shoulder',.204,.18,.06,(.29,.132,.047,1),.7),
('Wick collar',.078,.226,.06,(.58,.29,.075,1),.78),
('Carbon wick',.028,.273,.072,(.017,.009,.005,1),0)]:
    bpy.ops.mesh.primitive_cylinder_add(vertices=40,radius=r,depth=h,location=(0,0,z))
    o=finish(bpy.context.object,name,color,metal)
    b=o.modifiers.new('Rolled rim','BEVEL')
    b.width=min(h*.24,.017)
    b.segments=3
    bpy.ops.object.modifier_apply(modifier=b.name)
    bpy.context.view_layer.update()
    mesh=o.data
    mesh.calc_loop_triangles()
    vertices=[]
    for tri in mesh.loop_triangles:
        for i in reversed(tri.vertices):
            p=o.matrix_world@mesh.vertices[i].co
            n=tri.normal
            vertices.append([round(v,6) for v in (p.x,p.z,-p.y,n.x,n.z,-n.y)])
    parts.append(dict(name=name,color=color,metal=metal,vertices=vertices))
for name,z in [('Flame origin',.305),('Smoke vent',1.14)]:
    bpy.ops.object.empty_add(location=(0,0,z))
    bpy.context.object.name=name
    bpy.context.object.empty_display_size=.06
bpy.ops.object.light_add(type='POINT',location=(0,0,.49))
bpy.context.object.data.color=(1,.47,.12)
bpy.context.object.data.energy=4
bpy.context.preferences.filepaths.save_version=0
bpy.ops.wm.save_as_mainfile(filepath=str(dest/'Lantern.blend'))
(dest/'Insert.json').write_text(json.dumps({'parts':parts},separators=(',',':')))

