"""Staged city-kit review cameras. Props, lighting and distant scenery stay local."""
import sys,os
from pathlib import Path
from math import pi,sin
from random import Random
import bpy
from mathutils import Matrix,Vector
here=Path(__file__).resolve().parent
shot=sys.argv[-1]
draft=os.getenv("DRAFT")
clay=os.getenv("CLAY")
name={"dusk":"skyline","row":"ledger","night":"lantern","home":"gorge","pump":"works"}.get(shot,shot)
bpy.ops.wm.open_mainfile(filepath=str(here/f"{name}.blend"))
sc=bpy.context.scene
sc.render.engine="CYCLES"
sc.cycles.samples=3 if draft or clay else 6
sc.cycles.max_bounces=4
sc.cycles.use_denoising=True
sc.render.resolution_x,sc.render.resolution_y=3200,2000
sc.render.resolution_percentage=25 if draft or clay else 75
sc.render.image_settings.file_format="JPEG"
sc.render.image_settings.quality=96
sc.view_settings.look="AgX - Medium High Contrast"
sc.world=bpy.data.worlds.new("Twilight")
sc.world.use_nodes=True
bg=next(n for n in sc.world.node_tree.nodes if n.type=="BACKGROUND")
bg.inputs[0].default_value=(.113,.228,.392,1)
bg.inputs[1].default_value=.61
power=2.06
rng=Random(730)
original=list(sc.objects)
def light(pos,watts,radius=2,c=(1,.56,.27)):
    bpy.ops.object.light_add(type="POINT",location=pos)
    data=bpy.context.object.data
    data.energy=watts
    data.color=c
    data.shadow_soft_size=radius
def cab(loc,angle,model="hackney"):
    if clay:return
    path=here.parent/"vehicles/cabs"/model/f"cab_{model}_body_v01.glb"
    bpy.ops.import_scene.gltf(filepath=str(path))
    for ob in bpy.context.selected_objects:
        if not ob.parent:ob.matrix_world=Matrix.Translation(loc)@Matrix.Rotation(angle,4,"Z")@ob.matrix_world
def background():
    if clay:return
    if name=="skyline":models=original
    else:
        with bpy.data.libraries.load(str(here/"skyline.blend")) as (src,dst):dst.objects=src.objects
        models=dst.objects
    for j in range(5):
        for i in range(20):
            ob=rng.choice(models).copy()
            ob.location=((i-10)*77+rng.uniform(-13,13),203+j*112+rng.uniform(-24,24),rng.uniform(-139,-56))
            ob.rotation_euler.z=rng.uniform(-.46,.45)
            sc.collection.objects.link(ob)
    sc.world.mist_settings.start=60
    sc.world.mist_settings.depth=790
    sc.world.mist_settings.falloff="LINEAR"
    sc.view_layers[0].use_pass_mist=True
    tree=bpy.data.node_groups.new("Distance haze","CompositorNodeTree")
    sc.compositing_node_group=tree
    tree.interface.new_socket(name="Image",in_out="OUTPUT",socket_type="NodeSocketColor")
    render=tree.nodes.new("CompositorNodeRLayers")
    out=tree.nodes.new("NodeGroupOutput")
    mix=tree.nodes.new("ShaderNodeMix")
    mix.data_type="RGBA"
    mix.inputs[7].default_value=(.136,.217,.304,1)
    tree.links.new(render.outputs["Mist"],mix.inputs[0])
    tree.links.new(render.outputs["Image"],mix.inputs[6])
    tree.links.new(mix.outputs[2],out.inputs[0])
if name=="skyline":
    pos,target,lens=(128,-856,279),(0,35,125),56
    bg.inputs[0].default_value=(.055,.101,.156,1)
    power=.76
    if shot=="dusk":
        for i,ob in enumerate(original):ob.location.z-=115
        background()
        pos,target,lens=(132,-187,113),(0,161,37),38
else:
    background()
    if shot=="ledger":
        pos,target,lens=(40,-57,18),(0,10,7),41
        cab((6,-5,1.23),-.13)
    elif shot in ("row","plaza"):
        pos,target,lens=(-13,-17.4,3.06),(1.69,-.37,2.96),35
        cab((-.3,-4.94,.37),-.11)
        light((0,-3.1,2.49),315,2,(.62,.84,1))
    elif shot=="gorge":
        pos,target,lens=(24,-39,10.8),(-1,0,4.74),38
        cab((1,-5,2.1),.31)
    elif shot=="home":
        pos,target,lens=(-11,38.7,5.67),(1.1,24,.77),34
        cab((-1,28.4,-.24),3.18)
        light((-3.61,26.4,4.7),467)
        light((4,26.4,1.89),315)
bpy.ops.object.camera_add(location=pos)
cam=sc.camera=bpy.context.object
cam.data.lens=lens
cam.data.clip_end=3600
cam.rotation_euler=(Vector(target)-cam.location).to_track_quat("-Z","Y").to_euler()
bpy.ops.object.light_add(type="SUN")
sun=bpy.context.object
sun.data.energy=power
sun.data.color=(1,.754,.552)
sun.data.angle=.22
sun.rotation_euler=Vector((.77,.66,-.41)).to_track_quat("-Z","Y").to_euler()
if clay:sc.view_layers[0].material_override=bpy.data.materials.new("Clay")
sc.render.filepath=str((Path("/tmp") if draft or clay else here)/("city_"+shot+("_clay" if clay else "")+".jpg"))
bpy.ops.render.render(write_still=True)
