import bpy,bmesh,struct,math,random,json
from pathlib import Path
from mathutils import Vector
root=Path(__file__).resolve().parents[2]
src=(root/'data/scene.bin').read_bytes()
scene=json.loads((root/'Scenes/Fire.json').read_text())
dest=root/'data/Art73'
dest.mkdir(exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
rng=random.Random(736)
out=(dest/'Refined.mesh').open('w')
for a in scene['instances']:
 name=a['name']
 hay=name=='A1NODE#249'
 stone=name.startswith('paver_Mosaic')
 fallen=name=='fallen_Collapse'
 wood=name.startswith(('plank_Post','plank_Treads','plank_Bridge'))
 if not any([hay,stone,fallen,wood]):continue
 verts=[]
 for i in range(a['first'],a['first']+a['count']):
    x,y,z=struct.unpack_from('<3f',src,8+56*i)
    verts.append((x,-z,y))
 mesh=bpy.data.meshes.new(name)
 mesh.from_pydata(verts,[],[(i,i+2,i+1) for i in range(0,len(verts),3)])
 bm=bmesh.new();bm.from_mesh(mesh)
 bmesh.ops.remove_doubles(bm,verts=bm.verts[:],dist=.0003)
 if hay:
    bmesh.ops.subdivide_edges(bm,edges=bm.edges[:],cuts=10,use_grid_fill=True)
    bmesh.ops.smooth_vert(bm,verts=bm.verts[:],factor=.46,use_axis_x=True,use_axis_y=True,use_axis_z=True)
    for v in bm.verts:
        x,y,z=v.co
        v.co.z=z*.82+.07*math.sin(4*x+y)+rng.uniform(-.046,.046)
    for face in list(bm.faces)[::2]:
        c=face.calc_center_median()
        if c.z<-.15:continue
        for j in range(3):
            p=c+Vector((rng.uniform(-.07,.07),rng.uniform(-.07,.07),0))
            slope=Vector((rng.uniform(-.13,.13),rng.uniform(-.18,.18),rng.uniform(.09,.24)))
            bm.faces.new([bm.verts.new(p),bm.verts.new(p+Vector((.03,.013,0))),bm.verts.new(p+slope)])
 else:
    bm.normal_update()
    for v in bm.verts:
        x,y,z=v.co
        if stone:
            v.co.x+=.028*math.sin(4*y+x)
            v.co.y+=.023*math.sin(6*x-y)
        elif fallen:v.co+=v.normal*(.064*math.sin(x*5+y*3+z)+.022*math.cos(9*z))
        else:v.co.z+=.013*math.sin(x*.6+y*4)
    if wood:
        edges=[e for e in bm.edges if e.is_manifold and e.calc_face_angle()>.79]
        if edges:bmesh.ops.bevel(bm,geom=edges,offset=.018,segments=2,affect='EDGES',clamp_overlap=True)
 bm.normal_update();bm.to_mesh(mesh);bm.free()
 o=bpy.data.objects.new(name,mesh);bpy.context.collection.objects.link(o)
 for poly in mesh.polygons:poly.use_smooth=True
 o.modifiers.new('Face area weighting','WEIGHTED_NORMAL').keep_sharp=True
 bpy.context.view_layer.update()
 ev=o.evaluated_get(bpy.context.evaluated_depsgraph_get());m=ev.to_mesh();m.calc_loop_triangles()
 print(name,len(m.loop_triangles)*3,file=out)
 for tri in m.loop_triangles:
    for l in reversed(tri.loops):
        p=m.vertices[m.loops[l].vertex_index].co;n=m.corner_normals[l].vector
        print(*(round(k,6) for k in (p.x,p.z,-p.y,n.x,n.z,-n.y)),file=out)
 ev.to_mesh_clear()
out.close()
bpy.ops.wm.save_as_mainfile(filepath=str(dest/'Refined.blend'))
