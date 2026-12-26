# A mechanical fare register with a green phosphor face. The driver looks forward (+X).
ink=material('phosphor','81FFBB',0,.2,3)
box('Foot',0,0,.014,.148,.24,.028,K)
disc('Swivel',0,0,.045,.051,.053,C)
box('Housing',0,0,.143,.131,.295,.169,S,.036)
box('Brass bezel',-.056,0,.153,.048,.269,.133,A,.023)
box('CRT',-.079,.021,.156,.026,.196,.104,G,.012)
for s in sides:
    disc('Knob',-.082,-.104,.156+s*.029,.024,.029,K,'x')
    disc('Cap',-.099,-.104,.156+s*.029,.016,.009,P if s==1 else C,'x')
    box('Eye',-.094,.021+s*.042,.17,.007,.014,.029,ink)
    box('Brow',-.094,.021+s*.042,.192,.007,.038,.005,ink)
for i in range(9):box('Voice',-.094,.021+(i-4)*.011,.132,.007,.008,.006,ink)
for i in range(6):box('Key',-.064,.082-.032*i,.077,.033,.024,.017,P if i==0 else K)
disc('Bell base',0,-.084,.228,.048,.012,A)
ball('Bell',0,-.084,.235,.042,.042,.025,C)
disc('Button',0,-.084,.266,.011,.018,K)
box('Ticket slot',0,.052,.226,.037,.128,.012,K)
box('Receipt',0,.052,.248,.003,.108,.043,H,.001,.12)
for i in range(5):box('Speaker',.024+i*.012-.04,.147,.142,.005,.006,.058,K)
for ob in sc.objects:
    if ob.name.startswith(('Eye','Brow','Voice')):
        ob.shape_key_add(name='Basis')
        centre=Vector(map(lambda x:sum(x)/len(x),zip(*(v.co for v in ob.data.vertices))))
        for mood in ('Blink','Disapproval','Alarm','Speak'):
            key=ob.shape_key_add(name=mood)
            for v in key.data:
                dy=centre.y-.021
                if ob.name.startswith('Eye'):
                    if mood=='Blink':v.co.z=centre.z+.13*(v.co.z-centre.z)
                    if mood=='Alarm':v.co.y+=.8*(v.co.y-centre.y)
                if ob.name.startswith('Brow'):
                    if mood=='Disapproval':v.co.z+=10*dy*(v.co.y-centre.y)-.004
                    if mood=='Alarm':v.co.z+=.009
                if ob.name.startswith('Voice'):
                    if mood=='Disapproval':v.co.z-=4*dy**2
                    if mood in ('Speak','Alarm'):v.co.z+=(v.co.z-centre.z)*max(0,4-82*abs(dy))
            for frame,val in {'Blink':[(1,0),(13,0),(15,1),(17,0)],'Speak':[(1,0),(5,1),(9,.25),(13,.8),(17,0)],'Disapproval':[(1,0),(21,1),(32,1),(40,0)],'Alarm':[(32,0),(40,1),(51,1),(60,0)]}[mood]:
                key.value=val
                key.keyframe_insert('value',frame=frame)
for frame,val in [(1,2),(5,7),(9,3),(13,7),(17,2)]:
    glow=ink.node_tree.nodes.get('Principled BSDF').inputs['Emission Strength']
    glow.default_value=val
    glow.keyframe_insert('default_value',frame=frame)
sc.frame_end=60
sc.frame_set(1)
finish('cabin/tick',(-8,3,2),.46)
