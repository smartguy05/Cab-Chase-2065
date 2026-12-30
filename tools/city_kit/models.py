"""Build module libraries and six instanced district examples."""
import sys
from pathlib import Path
from random import Random
from math import sin,cos,pi,tau
import bpy
from mathutils import Vector

sys.path.insert(0,str(Path(__file__).resolve().parent))
from kit import here,write,brass,paint,edge,hoop,profile,lettering,basalt,plaque,motor,disc,hazard
from frontage import box,pipe,wire,mat,save,place,mesh,assets,steel,iron,ink,warm,cool,cream,wood,leaf,sage,brick,cotton,lamp,glass
from make import amber,mint,stop,ochre
from workshop import fan,panel,ring

rng=Random(563)
name=sys.argv[-1]
white=mat("Opal",(.85,.96,1),.31,2.4)
cyan=mat("Lift grid",(.019,.68,1),.28,3.6)
jade=mat("Acid",(.33,1,.06),.33,3.7)
red=mat("Neon red",(1,.026,.014),.29,4.5)
pink=mat("Fuchsia",(1,.02,.46),.25,3.8)
violet=mat("Ultraviolet",(.314,.022,1),.27,4)
stone=mat("Veined limestone",(.716,.684,.59),.29)
chrome=mat("Brushed aluminium",(.49,.545,.593),.19,0,.84)
mirror=mat("Silver glass",(.137,.267,.359),.097,0,.79)
carbon=mat("Black glazing",(.026,.059,.081),.121,0,.72)
wet=mat("Damp basalt",(.052,.058,.064),.235,0,.27)
wine=mat("Oxblood",(.227,.016,.029),.37)
names=[]
def part(key):
    names.append(key)
    save(key)

def home():
    box(0,.138,1.75,4,.29,3.5,brick)
    for x in [-.87,.87]:
        box(x,-.059,1.77,1.59,.175,2.72,wood)
        for d in [-1,1]:
            box(x+.36*d,-.16,1.77,.643,.051,2.53,warm if x<0 else glass)
        box(x,-.209,2.4,1.53,.091,.082,ink)
    part("Apartment")
    box(0,-.99,-.143,4,2.21,.24,iron)
    for j in range(11):box(0,-.123-j*.18,-.024,3.971,.161,.063,wood)
    for d in [-1,1]:
        pipe((d*1.64,.08,-1.28),(d*1.64,-1.963,-.19),.076,steel)
    part("Service deck")
    for j in range(9):pipe((j*.49-1.96,-1.966,0),(j*.49-1.96,-1.966,1.13),.026,steel)
    for z in [.53,1.12]:pipe((-2,-1.966,z),(2,-1.966,z),.041,brass)
    part("Balustrade")
    box(0,-1.63,.241,1.34,.473,.452,brick)
    box(0,-1.63,.466,1.365,.485,.065,iron)
    for j in range(24):
        a=rng.uniform(-.59,.59)
        b=rng.uniform(-.55,.55)
        pipe((a,-1.63,.47),(a+b*.32,-1.63+b*.27,rng.uniform(.65,1.184)),.081,leaf if j%2 else sage,7,.009)
    part("Herb trough")
    wire([(x*.25,-1.18,2.473+.006*x*x) for x in range(-8,9)],.014,wood)
    for i in range(5):
        x=(i-2)*.71
        for j in range(12):
            u=x+(j-5.5)*.051
            h=1.24+.24*cos(i)
            box(u,-1.17+.031*sin(j),2.493+.098*u*u-h/2,.064,.035,h,cotton if i%2 else wine,.071*cos(j))
    part("Washing")

def billboard(key):
    m=bpy.data.materials.new(key)
    m.use_nodes=True
    node=m.node_tree.nodes.new("ShaderNodeTexImage")
    node.image=bpy.data.images.load(str(here.parents[1]/"art/billboards"/f"billboard_{key}.png"))
    node.image.pack()
    inputs=m.node_tree.nodes.get("Principled BSDF").inputs
    for field in ["Base Color","Emission Color"]:m.node_tree.links.new(node.outputs[0],inputs[field])
    inputs["Emission Strength"].default_value=1.14
    mesh([(-7,0,0),(7,0,0),(7,0,21),(-7,0,21)],[(0,1,2,3)],m)
    part(key)
    for uv,pt in zip(assets[key].uv_layers.active.data,[(0,0),(1,0),(1,1),(0,1)],strict=True):uv.uv=pt

def glassline():
    for key,m in [("Curtain",mirror),("Onyx",carbon),("Office",cool),("Overtime",warm),("Archive",basalt)]:
        box(0,.16,1.75,4,.26,3.5,ink)
        for d in [-1,1]:
            box(d*.984,-.009,1.93,1.927,.106,2.917,m)
            box(d*.984,-.078,.252,1.927,.126,.366,steel if m!=carbon else carbon)
        box(0,-.069,1.75,.047,.109,3.493,chrome)
        if key in ("Office","Overtime"):
            for i in range(7):box(0,-.142,3.31-i*.174,3.92,.103,.054,chrome,.27)
        part(key)
    for key,m,glow in [("Marble lobby",stone,white),("Grid lobby",carbon,cyan)]:
        box(0,.151,1.75,4,.3,3.5,m)
        for d in [-1,1]:
            box(.698*d,-.124,1.36,1.336,.149,2.72,glass)
            box(.21*d,-.253,1.33,.058,.117,1.15,brass)
            box(1.508*d,-.123,1.384,.04,.17,2.76,glow)
        box(0,-.14,2.839,3.04,.204,.084,glow)
        part(key)
    for key,m,glow in [("Silver rib",chrome,white),("Lift spine",carbon,cyan)]:
        box(0,-.282,1.75,.373,.69,3.5,m)
        for d in [-1,1]:
            box(.212*d,-.327,1.75,.087,.66,3.5,steel)
        box(0,-.64,1.75,.072,.043,3.42,glow)
        part(key)
    for key,m in [("Stone course",stone),("Black course",carbon)]:
        box(0,-.177,.138,4,.627,.273,m)
        box(0,-.496,.065,3.934,.031,.051,white if m==stone else cyan)
        part(key)
    for j in range(6):box(-1.635+j*.653,-.524,1.75,.122,1.12,3.5,chrome,.23,"Z")
    part("Sun fins")
    for s in [-1,1]:pipe((-1.88,-.27,1.75+s*1.618),(1.88,-.27,1.75-s*1.618),.113,chrome,8)
    part("Cross stay")
    box(0,-1.26,-.144,4,2.7,.29,stone)
    box(0,-2.657,-.139,3.98,.114,.091,white)
    part("Landing")
    for d in [-1,1]:
        box(.99*d,-2.478,.589,1.943,.065,1.173,mirror)
        box(1.98*d,-2.49,.589,.054,.129,1.189,chrome)
    box(0,-2.49,1.195,4,.135,.074,chrome)
    part("Glass guard")
    box(0,-1.47,3,4,3.16,.157,carbon)
    for d in [-1,1]:
        pipe((1.77*d,0,3.42),(1.77*d,-2.73,3.06),.039,steel)
        box(d*1.47,-1.46,2.907,.057,2.83,.039,white)
    part("Awning")
    for key,word,glow in [("Exchange","LEDGER   ROW",white),("Annex","ASCENDANT",cyan),("Staff","STAFF   ONLY",white)]:
        plaque(0,-.412,2.26,3.894,.79,word,.397,glow)
        part(key)
    pipe((0,0,2.93),(0,-.78,2.93),.062,steel)
    box(0,-.78,2.811,.45,.693,.283,carbon,-.14)
    disc(0,-1.101,2.751,.098,.124,chrome)
    disc(0,-1.231,2.751,.071,.045,cyan)
    part("Scanner")
    for i in range(9):box(0,-.181,.34+.344*i,3.84,.368,.104,steel,.42)
    box(0,.065,1.75,4,.16,3.5,ink)
    part("Air return")
    for d in [-1,1]:
        box(7.137*d,.09,10.5,.266,.742,21.44,steel)
        box(0,.09,10.5+d*10.603,14,.742,.212,steel)
        box(7.139*d,-.295,10.5,.127,.056,20.86,white)
    box(0,.22,10.5,14,.31,21,ink)
    part("Display case")
    for key in ["krill_v02","tolly_v02","soft-landing_v02"]:billboard(key)

def assemble(kind):
    # Common 32 x 24 m envelope with an open datum at the boarding level.
    for face,(width,x,y) in enumerate([(8,0,0),(6,16,12),(8,0,24),(6,-16,12)]):
        angle=face*pi/2
        def put(key,u,z,depth=0,angle=angle,x=x,y=y):
            return place(key,x+u*cos(angle)-depth*sin(angle),y+u*sin(angle)+depth*cos(angle),z,angle)
        for floor in range(-7,11):
            z=floor*3.5
            for j in range(width):
                u=(j-(width-1)/2)*4
                if upper:
                    if kind=="gorge" and face==2:
                        put("Apartment" if (j+floor)%5 else "Air return",u,z)
                        put("Service deck",u,z)
                        put("Balustrade",u,z)
                        if j%3==1:put("Herb trough",u,z)
                        if (j+floor)%4==1:put("Washing",u,z)
                        continue
                    plaza=kind=="plaza"
                    lobby=face==0 and floor==0
                    skin="Onyx" if plaza else "Curtain"
                    if lobby:skin="Grid lobby" if plaza else "Marble lobby"
                    elif rng.random()<.28:skin=rng.choice(["Office","Overtime","Archive"])
                    if kind=="gorge" and face==0:skin="Archive"
                    put(skin,u,z)
                    if lobby:
                        put("Landing",u,z)
                        put("Awning",u,z)
                        if j in [0,1,6,7]:put("Glass guard",u,z)
                        if j in (1,6):put("Scanner",u,z)
                    if kind=="gorge" and face==0:continue
                    if floor%4==0 and not lobby:put("Black course" if plaza else "Stone course",u,z)
                    if j in (0,width-1) and floor%6!=0:put("Sun fins" if plaza else "Cross stay",u,z)
                    if j%2==0:put("Lift spine" if plaza else "Silver rib",u-2,z)
                    if face==0 and floor==1 and j in (3,4):
                        put(("Annex" if plaza else "Exchange") if j==3 else "Staff",u,z)
                else:industrial(put,kind,face,j,u,z,floor)
        if kind=="gorge" and face==0:
            for col,u in enumerate([-7.68,7.68]):
                for k in range(3):
                    z=-24.5+k*21
                    put("Display case",u,z,-.68)
                    put(["tolly_v02","soft-landing_v02","krill_v02"][(k+col)%3],u,z,-.72)
    box(0,12,38.52,32.05,24.05,.065,basalt)
    box(0,12,-24.53,32.05,24.05,.061,iron)
    for d in [-1,1]:
        box(d*6,12,39.73,6,10,2.41,steel if upper else paint)
        for i in range(7):box(d*6,8+i*1.286,40.94,5.83,.61,.17,iron)
    part("Roof")
    place("Roof")
    if kind=="slant":
        from mathutils import Matrix
        for obj in list(bpy.context.scene.objects):
            obj.matrix_world=Matrix.Rotation(.32,4,"Y")@obj.matrix_world
upper=name in ("ledger","plaza","gorge","glass_parts")
home()
if upper:glassline()
else:shade()
if name.endswith("_parts"):
    for i,key in enumerate(names):
        place(key, (i%5)*16,0,(i//5)*25)
else:assemble(name)
write(name)
