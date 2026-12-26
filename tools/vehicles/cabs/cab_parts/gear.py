name=item.split('/')[1]
view=(5,7,3)
def shoe(w=.32):
    box('Mount',0,0,.024,.22,w,.048,M)
    for s in sides:disc('Fastener',0,s*(w*.5-.03),.052,.019,.022,C,n=6)
def gauge(x,y,z):
    disc('Rim',x,y,z,.051,.027,C,'x')
    disc('Dial',x+.017,y,z,.044,.014,G,'x')
    rod('Needle',(x+.027,y,z),(x+.027,y+.022,z+.023),.004,L)
if name in ['smoke_pot','second_wind']:
    shoe(.393)
    r=.141 if name=='smoke_pot' else .086
    col=M if name=='smoke_pot' else S
    can=disc('Cylinder',0,0,.254,r,.423,col,b=.034)
    if name=='smoke_pot':
        for v in can.data.vertices:
            v.co.x-=.036*max(0,1-(v.co-Vector((r,0,.251))).length/.145)**2
        for i in range(8):
            a=i*pi/4
            disc('Outlet',.082*cos(a),.082*sin(a),.467,.019,.005,K)
    else:
        ball('Shoulder',0,0,.446,r,r,.059,S)
        rod('Valve',(-.066,0,.528),(.099,0,.528),.021,A)
    disc('Neck',0,0,.492,.041,.108,C)
    disc('Cap',0,0,.55,.055,.031,P)
    for z in (.137,.357):disc('Band',0,0,z,r+.006,.046,A)
    gauge(r,0,.254)
elif name=='long_burn_tank':
    shoe(.63)
    disc('Reservoir',0,0,.186,.154,.629,S,'y')
    for s in sides:
        ball('Dome',0,s*.31,.186,.154,.094,.154,S)
        disc('Strap',0,s*.204,.186,.162,.069,C,'y')
        box('Buckle',.161,s*.204,.186,.043,.095,.066,K)
    gauge(.155,0,.186)
    rod('Feed',(-.079,-.246,.326),(-.079,.246,.326),.021,A)
elif name=='pulse_horn':
    shoe()
    disc('Driver',-.083,0,.211,.132,.211,S,'x')
    rod('Stand',(0,0,.03),(0,0,.176),.061,K)
    for x,r in [(.005,.125),(.034,.108)]:disc('Collar',x,0,.211,r,.03,C,'x')
    def rings(levels):return [[(x,r*cos(i*pi/32),.211+r*sin(i*pi/32)) for i in range(64)] for x,r in levels]
    shell('Flare',rings([(.02,.088),(.16,.109),(.262,.164),(.348,.229),(.366,.225),(.36,.21),(.269,.146),(.168,.093),(.04,.067)]),A,0,True)
    disc('Throat',.073,0,.211,.073,.024,K,'x')
elif name=='grapple_line':
    shoe(.452)
    disc('Line spool',0,0,.175,.122,.232,K,'y')
    for j in range(11):disc('Cable turn',0,(j-5)*.021,.175,.129,.016,C,'y')
    for s in sides:
        disc('Flange',0,.133*s,.175,.154,.042,P,'y')
        disc('Bearing',0,.168*s,.175,.061,.048,M,'y')
        box('Yoke',0,.171*s,.104,.092,.028,.126,S)
    rod('Cable',(0,0,.298),(.36,0,.298),.012,K)
    rod('Hook stem',(.341,0,.298),(.548,0,.298),.025,M)
    for s in sides:
        rod('Fluke',(.544,0,.298),(.464,s*.129,.298),.022,A)
        rod('Barb',(.464,s*.129,.298),(.389,s*.081,.298),.019,C)
elif name=='plate_flipper':
    shoe(.542)
    for s in sides:
        box('Pillar',0,.242*s,.136,.074,.056,.231,M)
        box('Plate',s*.019,0,.176,.022,.402,.176,P if s==1 else S)
        box('Blank',s*.032,0,.176,.011,.374,.141,C)
    disc('Spindle',0,0,.176,.029,.59,K,'y')
elif name in ('decoy_sign','ghost_lights'):
    if name=='decoy_sign':
        sign(0,.057,.741,.241)
        for s in sides:
            disc('Propulsor',0,.289*s,.017,.1,.057,M)
            disc('Lift',0,.289*s,-.02,.088,.031,J)
    else:
        shoe(.473)
        for i in range(3):
            box('Hood',0,(i-1)*.146,.103,.17,.139,.132,K,.036)
            box('Lens',.086,(i-1)*.146,.105,.029,.119,.086,[H,L,T][i])
elif name in ('kickstart_coil','shock_cradle','lift_stabiliser','quick_charge_cell'):
    shoe(.433)
    if name=='kickstart_coil':
        disc('Core',0,0,.169,.082,.346,J,'y')
        for j in range(9):disc('Winding',0,(j-4)*.039,.169,.118,.024,A,'y')
        for s in sides:box('Support',0,s*.189,.124,.192,.054,.227,M)
    elif name=='shock_cradle':
        for s in sides:
            rod('Piston',(0,s*.167,.039),(0,s*.067,.279),.033,C)
            for j in range(6):disc('Damper',0,s*(.15-j*.012),.085+j*.029,.061,.015,P)
        box('Saddle',0,0,.27,.241,.36,.069,K)
    elif name=='lift_stabiliser':
        for z,r,m in [(.082,.172,S),(.133,.142,J),(.17,.166,M),(.202,.108,A),(.233,.072,K)]:disc('Rotor',0,0,z,r,.046,m)
        for s in sides:box('Vane',0,s*.208,.147,.198,.159,.039,P,.018,0,.435*s)
    else:
        for j in range(4):
            y=(j-1.5)*.098
            disc('Cell',0,y,.157,.046,.221,J)
            for z in (.072,.243):disc('Terminal',0,y,z,.049,.052,M)
        box('Bus bar',0,0,.271,.07,.353,.026,A)
elif name in ('echo_map','scanner_lead','police_radio'):
    shoe(.364)
    box('Case',0,0,.123,.192,.279,.169,S,.034)
    for j in range(6):box('Grille',.097,.016+j*.017,.122,.013,.008,.091,K)
    gauge(.096,-.058,.123)
    if name=='echo_map':
        for j in range(4):disc('Scope',0,0,.207+j*.008,.09-j*.023,.011,[J,G,J,G][j])
    else:
        disc('Socket',0,0,.218,.056,.044,A)
        rod('Aerial',(0,0,.234),(-.078,0,.503),.011,C)
        if name=='scanner_lead':
            for j in range(4):rod('Receiver',(-.046-j*.01,-.121,.389+j*.035),(-.046-j*.01,.121,.389+j*.035),.009,M)
        else:
            rod('Bent tip',(-.078,0,.503),(-.259,.016,.614),.009,C)
            ball('Cap',-.259,.016,.614,.021,.021,.021,T)
elif name=='wall_clamp':
    shoe(.412)
    for s in sides:
        disc('Hinge',0,.15*s,.096,.066,.156,A,'x')
        rod('Arm',(0,.15*s,.091),(0,.241*s,.268),.042,M)
        rod('Claw',(0,.241*s,.268),(0,.151*s,.358),.036,P)
        box('Grip',0,.149*s,.353,.138,.067,.095,K)
elif name=='grip_fins':
    shoe(.23)
    for s in sides:
        hull('Drift vane',[(.031,-.183,.098,.029,.022),(.115,-.218,.029,.026,.021),(.407,-.323,-.256,.017,.015)],S,.076*s)
        rod('Leading edge',(.091,.076*s,.049),(-.26,.076*s,.405),.014,P)
elif name=='ejector_cushion':
    box('Cassette',0,0,.054,.663,.214,.108,K,.047)
    for i in range(3):
        bag=ball('Airbag',(i-1)*.186,0,.109,.144,.111,.049,P)
        bag.shape_key_add(name='Basis')
        key=bag.shape_key_add(name='Deploy')
        for v in key.data:
            v.co.z=.109+(v.co.z-.06)*4.7
            v.co.y*=1.89
    for s in sides:box('Retainer',s*.315,0,.082,.056,.222,.112,M)
else:raise ValueError(name)
if name=='grapple_line':
    for o in sc.objects:
        if o.name.startswith(('Cable.','Cable turn')):continue
        if o.name.startswith(('Hook stem','Fluke','Barb')) or o.name=='Cable':
            o.shape_key_add(name='Basis')
            k=o.shape_key_add(name='Extend60m')
            for v in k.data:
                if o.name!='Cable' or v.co.x>.18:v.co.x+=59.64
if name=='plate_flipper':
    ob=join([o for o in sc.objects if o.name.startswith(('Plate','Blank','Spindle'))],'Revolving plates')
    ob.data.transform(Matrix.Translation((0,0,-.176)))
    ob.location.z=.176
    for frame,angle in [(1,0),(12,pi)]:
        ob.rotation_euler.y=angle
        ob.keyframe_insert('rotation_euler',frame=frame)
    sc.frame_end=12
    sc.frame_set(1)
if name=='wall_clamp':
    for o in sc.objects:
        if o.name.startswith(('Arm','Claw','Grip')):
            s=1 if sum(v.co.y for v in o.data.vertices)>0 else -1
            pivot=Vector((0,.15*s,.096))
            o.shape_key_add(name='Basis')
            k=o.shape_key_add(name='Fold')
            for v in k.data:v.co=pivot+Matrix.Rotation(s*1.22,3,'X')@(v.co-pivot)
def preview():
    if name=='ejector_cushion':
        for ob in sc.objects:
            if ob.data.shape_keys:ob.data.shape_keys.key_blocks['Deploy'].value=1
finish('gear/'+name,view,preview=preview)
