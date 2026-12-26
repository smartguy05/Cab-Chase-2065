cab=item.split('/')[1]
# Dash station, aft seat station, clear interior width, ceiling, upholstery and piping.
x,a,w,h,colour,welt={
'hackney':(.83,-.82,1.69,1.54,'6A392A','FFC548'),
'wasp':(1.16,-1.44,1.01,1.32,'272639','FF9824'),
'brick':(1.95,-1.91,2.16,1.94,'235152','CF8532'),
'longboat':(1.91,-2.21,1.84,1.67,'532039','ECCE90'),
'comet':(.86,-.89,1.33,1.35,'291539','EC2359'),
'plumbers_special':(1,-1.18,1.74,1.5,'142343','EC9B32'),
'niner':(2.34,-2.19,2.06,1.86,'954332','F8DB98')}[cab]
U=material('upholstery',colour,.08,.53)
W=material('piping',welt,.25,.37)
z=.81 if h>1.55 else .686
box('Floor',(a+x)/2,0,.323,x-a+.87,w,.084,K)
for s in sides:
    box('Sill',(a+x)/2,s*w/2,.473,x-a+.87,.067,.309,U)
    box('Belt trim',(a+x)/2,s*w/2,.631,x-a+.87,.073,.032,W)
box('Dash',x,0,z,.474,w,.297,U,.082)
box('Crash pad',x,0,z+.141,.493,w+.018,.078,K,.037)
box('Dash rail',x-.241,0,z-.061,.024,w,.031,W)
box('Console',x-.021,0,(z+.31)/2,.338,.375,z-.304,K,.041)
for s in sides:
    box('Vent',x-.239,s*w*.399,z+.03,.035,w*.126,.091,K)
    for j in range(3):box('Slat',x-.258,s*w*.399,z+.01+j*.021,.014,w*.107,.007,M)
pilot=0 if cab=='wasp' else w*.228
for j in (-1,0,1):
    y=pilot+j*.123
    disc('Dial',x-.249,y,z+.037,.059,.027,A,'x')
    disc('Glass',x-.267,y,z+.037,.051,.015,G,'x')
    rod('Needle',(x-.28,y,z+.037),(x-.28,y+.023*j,z+.071),.004,J)
disc('Steering column',x-.339,pilot,z-.036,.038,.243,M,'x')
box('Flight yoke',x-.469,pilot,z-.046,.084,.386,.059,C,.025)
for s in sides:box('Grip',x-.47,pilot+s*.177,z-.009,.068,.065,.179,K,.028,0,-s*.164)
box('Mirror',x-.173,0,h-.154,.044,.372,.118,M)
box('Silvering',x-.199,0,h-.154,.014,.345,.094,C)
rod('Mirror post',(x-.173,0,h-.122),(x-.08,0,h-.023),.016,M)
box('Mirror foot',x-.08,0,h-.024,.117,.154,.04,K)
def seat(x0,y0,width,face):
    top=min(h-.08,1.382)
    box('Plinth',x0,y0,.442,.442,width*.86,.173,M,.053)
    box('Seat piping',x0,y0,.543,.584,width,.055,W)
    box('Seat pad',x0,y0,.596,.587,width,.118,U,.054)
    bx=x0-face*.249
    box('Back',bx,y0,(top+.48)/2,.164,width,top-.48,U,.069,-face*.08)
    for i in range(6):
        box('Fluted inset',bx+face*.089,y0+(i-2.5)*width*.123,(top+.54)/2,.057,width*.116,top-.78,U,.028,-face*.08)
    for s in sides:
        box('Welt',bx+face*.073,y0+s*width*.421,(top+.54)/2,.031,.019,top-.704,W,.009,-face*.08)
        box('Catch',x0,y0+s*width*.459,.679,.087,.044,.102,K)
        box('Release',x0,y0+s*width*.459,.731,.058,.033,.015,T)
    box('Headrest',bx-face*.03,y0,top-.049,.193,min(width*.59,.411),.177,U,.07)
seat(x-.955,pilot,min(.622,w*.57),1)
n=1 if w<1.5 else 2
for j in range(n):
    y=(j-(n-1)*.5)*w*.458
    seat(a,y,w*.9/n,1)
    if cab=='longboat':seat(.106,y,w*.9/n,-1)
if cab=='wasp':box('Pod partition',-.405,0,.754,.052,w,.8,G)
if cab=='brick':box('Security divider',.513,0,1.02,.072,w,1.27,G)
if cab=='niner':
    for s in sides:disc('Brass pole',.497,s*.821,1.111,.03,1.511,A)
if cab=='plumbers_special':
    for i in range(5):box('Radio key',x-.264,-.326+i*.072,z+.041,.049,.052,.045,J if i==1 else K)
(out/'cabin').mkdir(exist_ok=True)
(out/'cabin'/(cab+'.json')).write_text(json.dumps({'tick_m':[x-.046,-.294 if cab=='wasp' else 0,z+.18],'ornament_m':[x,w*.321,z+.18],'rear_seat_m':[a,0,.655],'width_m':w},indent=2))
finish('cabin/'+cab,(-3,6,4), (x-a+1.12)*1.23)
