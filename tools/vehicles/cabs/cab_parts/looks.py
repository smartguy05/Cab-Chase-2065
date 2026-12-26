name=item.split('/')[1]
if name.startswith('cover'):
    mat={'cover_velvet':material('velvet','822340'),'cover_check':S,'cover_sport':K}[name]
    box('Slip seat',0,0,.014,.582,.624,.028,mat)
    box('Slip back',-.159,0,.294,.038,.624,.626,mat,.017,-.08)
    for j in range(7):
        y=(j-3)*.083
        if name=='cover_check':
            for i in range(7):
                col=C if (i+j)%2==0 else S
                box('Square',-.121-i*.0064,y,.055+.079*i,.027,.081,.077,col,.004,-.08)
                box('Check',-.205+.071*i,y,.031,.069,.081,.012,col,.003)
        else:
            col=P if name=='cover_sport' and abs(j)==2 else mat
            box('Rib',-.136,y,.304,.048,.078,.543,col,.023,-.08)
            box('Pleat',.014,y,.031,.451,.078,.029,col)
    for s in sides:box('Braid',-.131,s*.304,.288,.019,.014,.603,A,.005,-.08)
else:
    disc('Base',0,0,.009,.062,.018,K)
    disc('Ring',0,0,.019,.052,.011,A)
    if name=='dog':
        ball('Body',.018,0,.054,.046,.034,.035,P)
        rod('Spring',(-.021,0,.049),(-.038,0,.104),.008,C)
        ball('Head',-.038,0,.105,.037,.042,.036,P)
        ball('Muzzle',-.065,0,.094,.025,.028,.018,A)
        ball('Nose',-.086,0,.099,.009,.011,.008,K)
        for s in sides:
            ball('Ear',-.034,s*.042,.093,.018,.011,.036,K)
            ball('Eye',-.067,s*.017,.114,.006,.005,.006,G)
            ball('Paw',-.018,s*.023,.036,.026,.013,.012,P)
    elif name=='soup':
        disc('Cup',0,0,.057,.044,.072,S,b=.014)
        disc('Lip',0,0,.093,.046,.006,C)
        disc('Soup',0,0,.096,.041,.003,P)
        for j in range(3):ball('Pea',.012*j-.02,.008*j,.098,.007,.006,.004,S)
        rod('Spoon',(.018,-.017,.092),(.038,-.041,.161),.004,C)
        ball('Tip',.038,-.041,.161,.009,.007,.016,C)
        for z in [.044,.078]:rod('Handle',(0,.038,z),(0,.063,z),.006,S)
        rod('Handle',(0,.063,.044),(0,.063,.078),.006,S)
    elif name=='tram':
        box('Miniature',0,0,.055,.084,.136,.061,P,.014)
        box('Windows',0,0,.095,.079,.131,.033,G,.009)
        box('Roof',0,0,.115,.091,.141,.015,C)
        for i in range(5):box('Post',0,.026*(i-2),.095,.082,.005,.036,P)
        disc('Lamp',-.042,0,.057,.012,.01,H,'x')
finish('looks/'+name,(5,6,3) if name.startswith('cover') else (-6,5,3))
