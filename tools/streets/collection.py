"""Street-cleaning round. The older municipal split-lid bin stays in service."""
from math import sin, cos, tau
from form import Form
from kerb import disk, sack


def can_body(m,frame):
    n=14
    m.sleeve([(0,.239,None),(.046,.255,'steel'),(.057,.235,'lip'),(.663,.279,'zinc'),
              (.691,.294,'steel'),(.732,.294,'lip'),(.732,.269,'zinc'),(.061,.221,'tread')],
             n,frame)
    m.face([frame(.061,.221*cos(j*tau/n),.221*sin(j*tau/n)) for j in range(n)],'ink')
    for j in range(n):
        a=tau*(j+.5)/n
        u,v=cos(a),sin(a)
        m.rail(frame(.109,.229*u,.229*v),frame(.593,.268*u,.268*v),.021,'lip' if j%3 else 'steel')
    for s in (-1,1):
        m.chain([frame(.61,.259*s,-.087),frame(.657,.346*s,-.089),
                 frame(.654,.342*s,.085),frame(.609,.259*s,.088)],.021,'steel',5)


def lid(m,x,y,z):
    m.sleeve([(0,.309,None),(.041,.309,'steel'),(.086,.232,'lip'),(.09,.066,'zinc')],
             14,lambda h,u,v:(x+u,y+h,z-v))
    disk(m,x,z,y+.09,.067,'steel',14)
    m.chain([(x-.081,y+.088,z),(x-.072,y+.158,z),(x+.072,y+.158,z),
             (x+.083,y+.087,z)],.017,'tyre',5)


def dustbins():
    m=Form('dustbin','Galvanised dustbin','kerb',
           'Pressed ribs, two bent handles and a loose galvanised lid.',34,21)
    m.info['cover']=True
    can_body(m,lambda y,u,v:(u,y,-v))
    lid(m,0,.719,0)
    m.hull(0,0,.487,.483,.785,0,1)

    m=Form('tipped-bin','Spilled collection','kerb',
           'The lid rolled into the gutter. A torn bag and a tyre mark lead back to the bin.',46,27)
    m.info['cover']=True
    can_body(m,lambda y,u,v:(-.88+.995*y+.084*u,.268+.084*y-.995*u,-.07-v))
    lid(m,.37,.01,.406)
    sack(m,.078,-.206,.01,.289,.491,.07)
    sack(m,.636,-.127,.01,.316,.724,-.086)
    for j in range(6):
        x=.398+.308*sin(j*7)
        z=.187+.234*cos(j*2)
        m.face([(x,.041,z),(x+.139,.05,z+.047),(x+.097,.048,z+.206),
                (x-.064,.031,z+.083)],'tyrechalk' if j%2 else 'rust')
    m.hull(-.483,-.07,.669,.521,.538,0,1)
    m.hull(.375,-.137,1.061,.476,.456,0,1)


def bulk():
    m=Form('bulk-bin','Builders’ trade bin','kerb',
           'A low four-wheel steel bin with a folded lid, axle brakes and load-limit chevrons.',-31,16)
    m.info['cover']=True
    for s in (-1,1):
        for t in (-1,1):
            x,z=.938*s,.477*t
            m.rod((x-.074,.139,z),(x+.074,.139,z),.148,'tyre',9)
            m.rod((x-.086,.139,z),(x+.086,.139,z),.074,'lip',8)
            m.box(x,.134,z,.037,.23,.162,'steel')
            m.box(x,.239,z,.224,.084,.261,'rust')
            m.box(x,.173,z-.159,.098,.045,.157,'yellow')
    m.cut([(-1.037,.304),(1.037,.304),(1.259,1.267),(-1.259,1.267)],
          -.626,.626,'fuel',edge='teal')
    for s in (-1,1):
        m.box(0,1.196,s*.638,2.606,.126,.105,'tide')
        m.box(0,.442,s*.638,2.179,.076,.063,'teal')
        for x in (-.91,-.375,.375,.91):
            m.box(x,.496,s*.633,.061,.71,.101,'tide')
        m.plate(0,.743,s*.656,.537,.28,'enamel')
        for j in range(5):m.plate(-.183+j*.096,.862,s*.673,.047,.106,'red')
        for t in (-1,1):
            x=.988*t
            m.flat([(x,.957),(x+.093,.957),(x+.174,1.113),(x+.084,1.113)],s*.697,'orange')
        m.box(1.247*s,1.185,0,.107,.15,1.354,'tide')
        m.rail((1.176*s,.917,-.247),(1.347*s,.917,-.239),.063,'steel')
        m.rail((1.176*s,.917,.247),(1.347*s,.917,.239),.063,'steel')
        m.rail((1.347*s,.917,-.239),(1.347*s,.917,.239),.064,'yellow')
        m.box(s*.647,1.318,-.324,1.27,.081,.68,'tyre')
        for j in range(5):
            m.box(s*.648+(j-2)*.241,1.389,-.347,.059,.057,.64,'steel')
        m.box(s*.688,1.296,.568,.282,.117,.151,'tyre')
    sack(m,-.592,.306,1.16,.387,.584,.128)
    sack(m,.564,.228,1.207,.368,.449,.051)
    m.hull(0,0,2.279,1.237,.989,.302)
    m.hull(0,-.319,2.464,.655,.137,1.291,1)


def collection():
    dustbins()
    bulk()
