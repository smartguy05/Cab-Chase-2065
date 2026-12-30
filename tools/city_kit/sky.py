"""Twelve background silhouettes. Window patterns are baked into five shared maps."""
import sys
from pathlib import Path
from random import Random

import bpy
import numpy as np

sys.path.insert(0,str(Path(__file__).resolve().parent))
from kit import write
from frontage import box,pipe,mat,save,place,assets

rng=Random(2165)
layers=["Sump","Shade","Middles","Glassline","Halo"]
tints=[(.47,.32,.16),(.14,.66,.45),(1,.46,.115),(.38,.78,1),(1,.86,.48)]
def windows(layer):
    c=tints[layer]
    m=bpy.data.materials.new(layers[layer]+" windows")
    m.use_nodes=True
    pixels=np.zeros((512,256,4),dtype=np.float32)
    pixels[:,:,:3]=(.031,.046,.063)
    pixels[:,:,3]=1
    for j in range(64):
        shared=rng.random()
        for i in range(32):
            y,x=j*8+2,i*8+1
            lit=rng.random()<[.12,.26,.49,.55,.35][layer]
            if layer==3 and shared>.68:lit=True
            if i%8==7 or j%16==15:lit=False
            color=rng.choice([c,c,c,(.68,.72,.81),(1,.64,.27)]) if lit else (.071,.104,.129)
            pixels[y:y+4,x:x+6,:3]=np.array(color)*rng.uniform(.46,1)
            if layer<3:pixels[y:y+4,x+3,:3]=(.04,.05,.06)
    img=bpy.data.images.new(m.name,width=256,height=512,alpha=False)
    img.pixels.foreach_set(pixels.ravel())
    img.update()
    img.pack()
    tex=m.node_tree.nodes.new("ShaderNodeTexImage")
    tex.image=img
    shader=m.node_tree.nodes.get("Principled BSDF").inputs
    shader["Roughness"].default_value=.46
    shader["Emission Strength"].default_value=1.58
    for key in ["Base Color","Emission Color"]:m.node_tree.links.new(tex.outputs[0],shader[key])
    return m

facades=[windows(i) for i in range(5)]
rim=[mat(k+" beacon",c,.33,3.1) for k,c in zip(layers,tints,strict=True)]
dark=bpy.data.materials.new("Roof")
dark.use_nodes=True
dark.node_tree.nodes.get("Principled BSDF").inputs["Base Color"].default_value=(.027,.037,.05,1)
for i,(layer,w,d,floors) in enumerate([(0,37,31,19),(0,52,28,26),(1,34,42,48),(1,48,51,62),(2,44,35,54),(2,36,39,72),(2,54,43,46),(3,35,31,81),(3,48,37,66),(3,39,42,78),(4,42,33,64),(4,56,35,47)]):
    h=floors*3.5
    def block(x,y,z,a,b,height,layer=layer):
        box(x,y,z+height/2,a,b,height,facades[layer])
        box(x,y,z+height-.52,a+.76,b+.76,1.05,dark)
    if i in (1,4,8,11):
        block(0,0,0,w,d,h*.62)
        block(-w*.11,0,h*.62,w*.71,d*.84,h*.38)
        box(0,0,h*.62-1.62,w+.39,d+.39,.82,rim[layer])
    elif i in (3,6,9):
        for s in [-1,1]:block(s*w*.253,0,0,w*.462,d,h*(.81 if s<0 else 1))
        for j in range(3):box(0,0,h*(.19+.245*j),w*.23,d*.76,8,dark)
    else:block(0,0,0,w,d,h)
    if layer==1:
        for j in range(3):
            x=(j-1)*w*.31
            top=h*(.79+.08*j)
            pipe((x,-d/2,0),(x,-d/2,top),2.52,dark,8)
            pipe((x,-d/2,top),(x,-d/2,top+1.93),2.68,rim[layer],8)
    if layer==3:
        for s in [-1,1]:
            for j in range(3):
                x=w*(.48-j*.06)*s
                box(x,-d/2,h*.39,.63,.87,h*.78,rim[layer] if j==1 else dark)
    x=w*.21 if i in (3,6,9) else 0
    box(x,0,h+2,w*.32,d*.38,4.2,dark)
    if layer==4:
        box(x,0,h+4.5,w*.643,d*.633,1.1,rim[layer])
        box(x,0,h+5.4,w*.652,d*.641,1,dark)
    else:
        box(x,0,h+10,.54,.54,16,dark)
        box(x,0,h+18,.96,.96,1.27,rim[layer])
    name=f"{layers[layer]} {i+1:02}"
    save(name)
    data=assets[name]
    for face in data.polygons:
        if data.materials[face.material_index]!=facades[layer]:continue
        if abs(face.normal.z)>.5:
            face.material_index=data.materials.find(dark.name)
            continue
        for k in face.loop_indices:
            a,b,z=data.vertices[data.loops[k].vertex_index].co
            data.uv_layers.active.data[k].uv=((a if abs(face.normal.y)>.5 else b)/64,z/224)
    place(name,(i%6-2.5)*80,(i//6)*102)
write("skyline")
