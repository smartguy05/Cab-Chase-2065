style=item.split('/')[1]
box('Foot',0,0,.021,.288,.81,.058,K)
box('Surround',0,0,.141,.251,.769,.221,S,.057)
for s in sides:
    box('Blank',s*.126,0,.141,.031,.674,.164,L)
    if style=='deco':
        for i in range(3):
            box('Wing',0,s*(.419-i*.021),.081+.057*i,.192,.24-i*.045,.043,A)
    if style=='beacon':
        disc('Guard',0,s*.414,.103,.073,.142,M)
        ball('Marker',0,s*.414,.186,.068,.068,.071,J)
    if style=='crown':
        for i in range(3):box('Step',0,s*(.32-.098*i),.231+i*.028,.192,.137,.079,P)
if style=='crown':box('Crest',0,0,.319,.192,.151,.068,A)
finish('signs/'+style,(7,4,2))
