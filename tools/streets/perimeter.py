"""Wall bays terminate exactly on a post face. Local X runs along the fence."""
from form import Form


def precast(cracked):
    m=Form('breach' if cracked else 'precast','Broken bay' if cracked else 'Diamond precast',
      'boundaries','A blown-out centre leaves a low firing position between the piers.' if cracked
      else 'Blind concrete between the road and bonded yards. Relief casts a different shadow from each direction.',-32,12)
    m.bay(3.33,'cast-post')
    m.box(0,0,0,3.33,.223,.299,'stone')
    for j in range(5):
        x=(j-2)*.666
        if cracked:
            top=[1.58,.977,.631,.745,1.14][j]
            pts=[(x-.333,.186),(x+.333,.186),(x+.333,top-.083),(x+.129,top+.099),
                 (x-.07,top-.026),(x-.213,top+.128),(x-.333,top)]
            m.cut(pts,-.089,.089,'cast',edge='stone')
            m.hull(x,0,.666,.229,top)
        else:
            top=1.932
        for y in (.639,1.473):
            if y+.22>top:continue
            for s in (-1,1):
                corners=[(x+a,y+b,s*.097) for a,b in [(-.326,-.404),(.326,-.404),(.326,.404),(-.326,.404)]]
                for i in range(4):
                    m.face([corners[i-1],corners[i],(x,y,s*.181)],['cast','stone','cast','dust'][i],(0,0,s))
    if not cracked:
        m.box(0,.155,0,3.33,1.781,.178,'cast')
        m.box(0,1.88,0,3.33,.092,.278,'dust')
        m.hull(0,0,3.33,.229,1.97)
        with m.part('trim'):
            for x,y in [(1.15,1.729),(1.39,1.729),(1.39,1.495),(1.15,1.495)]:
                m.plate(x,y,.191,.123,.076,'pink')
            m.plate(1.27,1.607,.208,.092,.073,'pink')
    else:
        for x,y,s in [(-1.21,1.36,1),(-.72,.93,1),(-.45,.79,-1),(.257,.418,1),(.912,.696,-1),(1.19,1.013,1)]:
            m.chain([(x,y,0),(x+s*.029,y+.402,.059),(x+s*.132,y+.536,.09),
                     (x+s*.241,y+.554,.092)],.024,'rust',4)


def wire(gate):
    m=Form('yard-gate' if gate else 'weldmesh','Rolling grid gate' if gate else 'Folded weldmesh','boundaries',
       'Shunted aside on a low runner. Park the leaf parallel to the fence, clear of the opening.' if gate
       else 'Clear view across the yard. The thin lattice lets shots through gaps between the structural rails.',-28,14)
    m.bay(3.48,'steel-post')
    # A static grid is open between the rails. Thin strips are seen on
    # both sides, without a discard shader or the cost of tubes per strand.
    for i in range(20):
        x=-1.624+i*3.248/19
        m.plate(x,.189,0,.023,1.665,'teal')
        if not gate:
            m.face([(x-.014,1.84,0),(x+.014,1.84,0),(x+.014,2,-.126),(x-.014,2,-.126)],'teal',(0,.8,.6))
    for j in range(1,10):
        m.plate(0,.171+j*.163,.016,3.48,.023,'teal')
    for y in (.149,1.808):
        m.box(0,y,0,3.48,.066,.094,'fuel')
        m.hull(0,0,3.48,.094,.067,y)
    # A low sill blocks passage at the foot without filling the sight line.
    m.hull(0,0,3.48,.096,.215)
    if not gate:
        m.box(0,0,0,3.48,.149,.104,'steel')
        m.box(0,1.983,-.13,3.48,.06,.057,'fuel')
        m.hull(0,-.13,3.48,.057,.06,1.983)
    else:
        m.rail((-1.651,.175,.062),(1.651,1.85,.062),.071,'fuel')
        m.box(0,0,0,3.48,.043,.146,'zinc')
        for x in (-1.618,1.618):
            m.box(x,.151,0,.084,1.689,.119,'fuel')
            m.rod((x,.123,-.088),(x,.123,.088),.096,'shadow',8)
            m.rod((x,.123,.088),(x,.123,.111),.044,'zinc',6)
        m.box(1.557,1.034,.137,.27,.109,.112,'steel')
        m.chain([(1.459,.954,.203),(1.459,1.122,.203),(1.585,1.122,.203),(1.585,.954,.203)],.025,'lip',5)
        m.box(1.528,.879,.201,.229,.169,.081,'pink')
        m.plate(1.528,.931,.255,.033,.069,'teal')


def metal():
    m=Form('tin','Corrugated iron','boundaries',
      'Patches of bare zinc in a blue run mark a service repair. The sheet can be penetrated.',-28,13)
    m.info['cover']=True
    m.bay(3.604,'wood-post')
    for y in (.28,1.47):
        m.box(0,y,-.103,3.604,.137,.101,'wood')
    n=24
    for i in range(n):
        x=-1.802+i*3.604/n
        lo=.018+.018*(i%4)
        high=1.92+.024*(i%3)-(.14 if 6<=i<14 else .045)
        left=.029+(.058 if i%2 else 0)
        right=.029+(.058 if (i+1)%2 else 0)
        k='blue' if i%2 else 'marine'
        if 6<=i<14:k='lip' if i%2 else 'zinc'
        for y,h,c in [(lo,.193+(i%3)*.05,'rust'),(.193+(i%3)*.05,.926,k),
                      (.926,1.079,'salmon' if i%2 else 'cab'),(1.079,high,k)]:
            m.face([(x,y,left),(x+3.604/n,y,right),(x+3.604/n,h,right),(x,h,left)],c)
        if i%4==1:
            m.plate(x,1.504,.111,.039,.044,'raw')
    m.hull(0,.052,3.604,.091,1.869,0,1)


def divider():
    m=Form('divider','Cast road block','boundaries',
      'Knee-high foot, high shoulder. Offset pairs turn a straight approach into a crossing.',-37,13)
    m.bay(3.086)
    for x in (-1.146,0,1.146):m.box(x,0,0,.718,.131,.67,'stone')
    m.cut([(-.328,.098),(-.328,.291),(-.166,.846),(-.135,1.056),(.135,1.056),(.166,.846),
           (.328,.291),(.328,.098)],-1.543,1.543,'cast',0,'dust')
    for s in (-1,1):
        m.face([(x,y,s*v) for x,y,v in [(-1.53,.347,.339),(1.53,.347,.339),
            (1.53,.792,.208),(-1.53,.792,.208)]],'shadow',(0,.27,s))
        for j in range(6):
            x=-1.52+j*.51
            m.face([(x+u,y,s*v) for u,y,v in [(0,.347,.355),(.254,.347,.355),(.467,.792,.224),
                (.214,.792,.224)]],'amber',(0,.28,s))
        for x in (-1.206,1.206):
            m.box(x,.859,s*.157,.227,.121,.048,'steel')
            m.plate(x,.891,s*.196,.161,.065,'led')
    m.hull(0,0,3.086,.581,.47)
    m.hull(0,0,3.086,.366,.563,.47)


def perimeter():
    precast(False)
    precast(True)
    wire(False)
    metal()
    wire(True)
    divider()
