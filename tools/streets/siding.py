"""Equipment from the quay spur. Wheel centres match the running rails."""
from math import tau,cos,sin
from form import Form


def trucks(m,drive):
    half=4.33 if drive else 5.264
    m.box(0,.794,0,2.821,.39,half*2,'tyre')
    m.box(0,1.183,0,2.954,.14,half*2+.084,'zinc')
    m.hull(0,0,2.792,half*2,1.273)
    for s in [-1,1]:
        m.box(0,.624,s*half,2.824,.628,.242,'cab' if drive else 'marine')
        for x in [-.907,.907]:
            m.rod((x,.963,s*half),(x,.963,s*(half+.49)),.163,'steel',7)
            m.rod((x,.963,s*(half+.48)),(x,.963,s*(half+.59)),.279,'tyre',10)
        for z in ([-2.43,0,2.43] if drive else [-3.62,3.62]):
            m.rod((s*.615,.533,z),(s*.946,.533,z),.546,'tread',12)
            m.rod((s*.948,.533,z),(s*.987,.533,z),.443,'shadow',10)
            m.box(s*1.047,.388,z,.153,.319,.361,'zinc')
        if drive:
            m.box(s*1.127,.493,0,.105,.173,4.931,'metal')
            for z in (-3.946,3.946):
                for h in (.303,.628,.953):
                    m.box(s*1.273,h,z,.389,.066,.632,'steel')


def shunter():
    m=Form('shunter','Dock shunter','siding','Diesel number plates stripped for scrap. The end lamp still lights every time the signal changes.',-41,12)
    trucks(m,True)
    m.box(0,1.322,.938,2.023,1.026,4.944,'marine')
    m.box(0,2.34,.938,2.023,.693,4.944,'enamel')
    m.cut([(-1.012,3.02),(-.843,3.237),(.843,3.237),(1.012,3.02)],-1.53,3.41,'marine',edge='bleached')
    m.box(0,1.319,-2.59,2.52,1.021,2.314,'marine')
    m.box(0,2.34,-2.59,2.52,1.688,2.314,'enamel')
    m.cut([(-1.389,3.958),(-.93,4.258),(0,4.432),(.93,4.258),(1.389,3.958)],-3.889,-1.29,'steel',edge='bleached')
    m.hull(0,.941,2.012,4.95,1.892,1.27)
    m.hull(0,-2.59,2.516,2.354,3.018,1.27)
    for s in [-1,1]:
        for y in [1.51,2.264]:
            m.flat([(0,y+.721),(s*.978,y+.099),(s*.978,y+.481),(0,y+1.092)],3.433,'yellow')
        m.box(s*.551,3.054,-2.591,.993,.82,2.367,'pane')
        for z in [-3.087,-2.078]:
            m.box(s*1.269,2.988,z,.062,.861,.796,'glass')
        for z in [.021,1.97]:
            m.box(s*1.029,1.716,z,.091,1.048,1.252,'glass')
            for j in range(6):m.box(s*1.087,1.766+j*.169,z,.106,.078,1.141,'zinc')
        for z in [-4.284,4.284]:
            m.rail((s*1.337,1.3,z),(s*1.337,2.572,z),.075,'metal')
            m.rail((s*1.337,2.572,z),(s*.442,2.572,z),.072,'metal')
            m.rail((s*.442,2.572,z),(s*.442,1.861,z),.068,'metal')
        m.rail((-1.32,1.864,4.284*s),(1.32,1.864,4.284*s),.061,'metal')
    m.box(0,1.382,3.45,.872,1.102,.105,'shadow')
    for j in range(7):m.box(0,1.412+j*.153,3.52,.807,.067,.086,'zinc')
    m.rod((0,3.04,3.35),(0,3.04,3.857),.341,'steel',10)
    m.rod((0,3.04,3.856),(0,3.04,3.905),.264,'led',10)
    m.rod((0,3.169,.158),(0,3.942,.158),.143,'steel',7)
    m.rod((0,3.923,.158),(0,4.086,.158),.197,'tyre',7)
    m.info['light']=[0,3.039,4.146,1]


def siding():
    shunter()
    m=Form('boxcar','Bonded wagon','siding','A blind side for the freight road. Three lifting rings have been hammered flat against the sliding door.',-47,15)
    trucks(m,False)
    m.box(0,1.318,0,2.713,2.439,10.518,'teal')
    m.hull(0,0,2.859,10.55,2.618,1.27)
    roof=[(1.573*cos(tau*j/20),3.742+.661*sin(tau*j/20)) for j in range(11)]
    m.cut(roof,-5.352,5.352,'tide',edge='enamel')
    for z in (-5.216,0,5.216):
        for j in range(10):
            x,y=roof[j]
            u,v=roof[j+1]
            m.rail((x,y,z),(u,v,z),.044,'base')
    for s in [-1,1]:
        for i in [-1,1]:
            for j in range(9):
                m.box(s*1.37,1.356,i*(1.864+j*.406),.107,2.359,.083,'marine')
            m.rail((s*1.442,1.41,i*1.881),(s*1.442,3.704,i*5.124),.127,'zinc')
        m.box(s*1.402,1.313,0,.14,2.379,3.481,'tide')
        for h in [1.366,3.629]:m.box(s*1.502,h,0,.122,.139,3.762,'zinc')
        for j in range(7):m.box((j-3)*.393,1.36,s*5.258,.174,2.325,.092,'spruce')
        for i in [-1,1]:m.box(s*1.366,1.234,i*5.254,.136,2.587,.165,'metal')
        m.box(s*1.514,1.934,.984,.139,.505,.101,'amber')
    m=Form('home-signal','Home signal','siding','A hooded green aspect above a permanent stop. The ladder is bent towards the disused track.',-38,11)
    m.box(0,0,0,1.17,.465,1.18,'stone')
    for x in [-.26,.26]:
        for z in [.263,-.263]:
            m.rail((x,.46,z),(x*.724,3.656,z*.694),.115,'steel')
        for i in range(3):
            t=i*.934+.458
            m.rail((x,t,.202),(x,t+.934,-.23),.098,'metal')
            m.rail((x,t,-.213),(x,t+.934,.23),.082,'teal')
        m.box(x,.558,-.562,.059,4.87,.055,'zinc')
    for i in range(14):m.box(0,.692+i*.333,-.562,.579,.055,.047,'zinc')
    m.box(0,3.474,0,1.063,2.071,.35,'tyre')
    for y,c in [(3.994,'led'),(5.011,'glow')]:
        m.rod((0,y,.165),(0,y,.435),.461,'steel',12)
        m.rod((0,y,.434),(0,y,.486),.327,c,12)
        for j in range(6):
            def q(i,v):return (.46*cos(i*tau/12),y+.46*sin(i*tau/12),v)
            m.face([q(j,.422),q(j,.824),q(j+1,.824),q(j+1,.422)],'teal',(0,1,0))
    m.hull(0,0,.599,.721,3.49)
    m.hull(0,.169,1.034,.784,2.06,3.447)
    m.info['light']=[0,3.919,.871,1]
    m=Form('sleepers','Sleeper stack','siding','Three sleepers with the steel clips still attached. The top one is missing a corner.',31,19)
    for i in range(3):
        y=i*.393
        m.cut([(-.362,y),(-.299,y+.298),(.287,y+.298),(.362,y)],-1.427,1.427,'cast',0,'dust')
        for x in [-.788,.788]:
            m.box(x,y+.294,0,.355,.049,.484,'rust')
            for v in [-.108,.108]:m.box(x+v,y+.339,0,.065,.063,.184,'bark')
    m.hull(0,0,2.84,.658,1.09)
    m=Form('rail-stop','End of line','siding','The last visual warning at the end of a spur. The steel feet fit over the rails.',-22,19)
    for x in [-.779,.779]:
        m.box(x,0,0,.275,.248,2.591,'steel')
        for s in [-1,1]:
            m.rail((x,.101,s*1.119),(x,1.425,0),.222,'marine')
        m.hull(x,0,.241,2.557,1.34)
    m.box(0,1.159,0,2.139,.539,.347,'cab')
    for s in [-1,1]:
        for x in [-.814,-.251,.323]:
            m.flat([(x,1.197),(x+.274,1.197),(x+.548,1.663),(x+.272,1.663)],s*.189,'enamel')
    m.hull(0,0,2.168,.36,.492,1.177)
    m=Form('skip','Demolition skip','siding','A bent lifting lug and a load of broken wall. Rust shows through the yellow at all four corners.',-39,22)
    m.cut([(-1.306,0),(-2.029,1.427),(2.029,1.427),(1.306,0)],-1.011,1.011,'yellow',0,'amber')
    for s in [-1,1]:
        m.box(s*1.031,1.296,0,.109,.141,4.125,'metal')
        for x in [-1,1]:
            m.box(s*1.022,.016,x*.844,.091,1.377,.088,'orange')
            m.rod((s*.597,1.518,x*1.12),(s*.829,2.191,x*1.604),.045,'rust')
    for i in range(13):
        x=.429*(i%4-1.5)
        y=1.372+(i*11%5)*.069
        z=(i//4)*.771-1.22
        m.rod((x,1.402,z),(x+.14,y+.214,z+.124),.322,'dust' if i%3 else 'cast',5,.221)
    m.hull(0,0,1.987,3.616,1.412)
