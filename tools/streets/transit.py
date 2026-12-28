"""Public works contract 07. Folded enamel, phenolic seats and warm concrete."""
from form import Form


def seats(m,n,paint,dz=0):
    width=.565*n
    m.box(0,.332,dz,width-.08,.087,.135,'shadow')
    for s in (-1,1):
        x=s*(width/2-.22)
        m.box(x,0,dz,.218,.05,.34,'teal')
        m.box(x,.05,dz,.106,.31,.113,'steel')
    for j in range(n):
        x=(j-(n-1)*.5)*.565
        # Cutaway side profile with a rolled front lip and a reclined back.
        m.cut([(dz+u,y) for u,y in [(-.306,.929),(-.248,.935),(-.144,.502),(.179,.485),
            (.217,.469),(.22,.415),(.153,.425),(-.178,.429),(-.231,.491)]],x-.256,x+.256,paint,0)
        with m.part('trim'):
            for s in (-1,1):
                m.rod((x+.186*s,.582,dz-.191),(x+.186*s,.582,dz-.143),.017,'metal',5)
            m.plate(x-.134,.435,dz+.225,.108,.023,'enamel')
    m.hull(0,dz-.024,width-.04,.5,.48)
    m.hull(0,dz-.219,width-.04,.16,.47,.46)


def transit():
    m=Form('shelter','Night shift shelter','transit',
      'The folded tip always points down the line. A lit shelter throws a shadow across three faded seats.',-32,6)
    m.info['cover']=True
    # The apron is level with the kerb, with the front open to the road.
    m.box(0,-.14,.034,4.46,.175,2.028,'stone')
    m.box(0,.035,-.81,3.93,.81,.106,'fuel')
    for i in range(3):
        x=(i-1)*1.307
        m.box(x,.843,-.815,1.29,1.377,.061,'pane' if i!=2 else 'glass')
        with m.part('trim'):
            m.flat([(x-.61,1.77),(x-.27,2.207),(x+.05,2.207),(x-.61,1.37)],-.773,'light')
            m.flat([(x-.61,1.16),(x+.13,2.207),(x+.21,2.207),(x-.61,1.042)],-.772,'light')
    for x in (-.654,.654):
        m.box(x,.84,-.812,.052,1.38,.108,'teal')
    for s in (-1,1):
        # Leave 1.066 m between the seat lip and front columns. A diagonal
        # stop must also fit the player hull while sliding past a column.
        for v in (-.81,.915):
            m.box(1.995*s,.035,v,.25,.082,.256,'steel')
            m.box(1.995*s,.115,v,.119,2.21,.13,'fuel')
            m.rail((1.995*s,1.95,v),(1.995*s,2.234,.56*v),.072,'teal')
            m.hull(s*1.995,v,.138,.138,2.36)
        m.box(0,2.18,.915 if s>0 else -.81,4.18,.11,.132,'teal')
    m.box(0,.769,-.81,3.95,.08,.17,'teal')
    m.box(0,2.243,0,4.32,.106,2,'shadow')
    m.cut([(-2.238,2.29),(-2.092,2.678),(1.955,2.678),(2.415,2.859),
        (2.199,2.29)],-1.07,1.07,'bleached',edge='enamel')
    for s in (-1,1):
        m.flat([(-2.172,2.387),(2.235,2.387),(2.265,2.477),(-2.151,2.477)],s*1.09,'pink')
        for x in (-1.882,1.759):
            m.rail((x,2.302,s*1.087),(x-.09,2.665,s*1.087),.022,'metal')
        m.face([(s*x,y,z) for x,y,z in [(2.239 if s==1 else 2.241,2.33,-1.07),
          (2.22,2.33,1.07),(2.255 if s==1 else 2.17,2.443,1.07),
          (2.255 if s==1 else 2.17,2.443,-1.07)]],'pink',(s,0,0))
    for x in (-1.64,-.88,0,.88,1.64):
        m.box(x,2.184,0,.059,.068,1.82,'teal')
    m.box(0,2.106,.43,1.58,.096,.197,'steel')
    m.box(0,2.055,.43,1.414,.092,.231,'glow')
    # Torn paper ferry works bill, no external artwork.
    m.flat([(.951,1.265),(1.084,1.208),(1.203,1.3),(1.278,1.202),(1.662,1.297),
        (1.666,2.056),(.993,2.082)],-.753,'enamel')
    m.flat([(1.026,1.38),(1.062,1.584),(1.194,1.73),(1.189,1.61),(1.339,1.765),
            (1.44,1.635),(1.441,1.892),(1.524,1.892),(1.584,1.4)],-.727,'red')
    m.hull(0,-.81,3.94,.12,.85)
    m.hull(0,-.81,3.94,.068,1.39,.85,1)
    m.hull(0,0,4.39,2.12,.41,2.26)
    m.info['light']=[0,2.035,.46,2]
    seats(m,3,'salmon',-.446)

    m=Form('stop-07','Route 07 flag','transit',
      'The mint bus pictogram catches the light. Only the first departure is still legible on the board.',-21,9)
    m.info['cover']=True
    m.box(0,0,0,.31,.068,.31,'steel')
    m.rod((0,.038,0),(0,3,0),.054,'teal',8)
    m.rod((0,2.998,0),(0,3.052,0),.068,'enamel',6,.015)
    for y in (1.14,1.65,2.029,2.35,2.779):
        m.box(.09,y,0,.314,.067,.071,'teal')
        m.box(0,y,0,.13,.079,.137,'fuel')
    m.cut([(.14,2.274),(.705,2.274),(.79,2.36),(.79,2.79),(.706,2.875),(.14,2.875)],-.051,.051,'jade',edge='teal')
    m.box(.34,1.93,0,.397,.258,.077,'pink')
    m.box(.32,1.032,0,.38,.701,.129,'teal')
    for s in (-1,1):
        # Draw both faces in local reading order.
        def pl(x,y,w,h,c,z):
            m.plate(x,y,s*z,w,h,c)
        pl(.455,2.426,.349,.34,'teal',.073)
        pl(.455,2.591,.285,.106,'jade',.096)
        for x in (.334,.576):
            pl(x,2.381,.059,.077,'teal',.073)
            pl(x,2.481,.052,.047,'jade',.096)
        for j,segments in enumerate(('abcedf','abc')):
            x=.34+(j-.5)*.151*s
            for k,(dx,y,w,h) in enumerate([(0,.157,.113,.026),(.043,.074,.024,.101),(.043,.016,.024,.071),
                    (0,.014,.1,.026),(-.043,.016,.024,.08),(-.043,.073,.024,.102)]):
                if 'abcdef'[k] in segments:pl(x+s*dx,1.963+y,w,h,'bleached',.059)
        pl(.32,1.07,.31,.618,'enamel',.081)
        pl(.32,1.568,.252,.069,'cab',.101)
        with m.part('trim'):
            for j in range(6):
                pl(.32,1.472-.064*j,.226 if j%2 else .164,.023,'steel',.102)
    m.hull(0,0,.121,.121,3)

    m=Form('park-seat','Cast end bench','transit',
      'Precast feet and worn timber slats. Place on the walk to the ferry, canteen or parish gate.',-27,19)
    for x in (-.914,.914):
        m.cut([(-.359,0),(-.237,.718),(-.126,.808),(.19,.711),(.344,0),(.173,0),(.116,.119),
               (-.121,.119),(-.18,0)],x-.109,x+.109,'dust',0,'cast')
        m.rail((x*.82,.316,-.176),(x*.82,.952,-.323),.067,'shadow')
        m.hull(x,0,.199,.606,.723)
    for v in (-.151,.003,.157):
        m.box(0,.411,v,1.709,.085,.133,'wood')
    for j in range(2):
        m.box(0,.643+j*.192,-.197-j*.056,1.686,.167,.079,'wood' if j else 'brick')
        for x in (-.746,.746):
            m.rod((x,.72+j*.192,-.158-j*.056),(x,.72+j*.192,-.132-j*.056),.023,'metal',6)
    m.hull(0,0,1.78,.423,.487)
    m.hull(0,-.218,1.73,.112,.427,.558)
    m=Form('twin-seat','Twin shell seats','transit',
      'Washable seats salvaged from the old platforms. Bolt through slabs or sheltered waiting-room floors.',-26,19)
    seats(m,2,'jade')

    m=Form('fingerpost','Enamel fingerpost','transit',
      'A double chevron marks a fork in the works road. Its blades face opposite ways.',-26,12)
    m.box(0,0,0,.312,.067,.312,'steel')
    m.rod((0,.029,0),(0,2.633,0),.061,'teal',7)
    m.rod((0,2.632,0),(0,2.706,0),.078,'enamel',7,.015)
    for s in (-1,1):
        y=2.063+s*.204
        m.cut([(s*x,y+v) for x,v in ((-.088,-.173),(.979,-.173),(1.156,0),(.979,.173),(-.088,.173))],
             -.041,.041,'fuel',edge='enamel')
        for side in (-1,1):
            for i in range(2):
                m.flat([(s*(x+.676+.151*i),y+v) for x,v in [(0,-.112),(.092,0),(0,.112),(.105,.112),
                    (.2,0),(.105,-.112)]],.061*side,'bleached')
        m.box(0,y-.058,0,.193,.112,.18,'steel')
    m.hull(0,0,.136,.136,2.66)
    m.hull(0,0,2.23,.078,.762,1.687)

    m=Form('swan-lamp','Knee lamp','transit',
      'The offset head clears the kerb. The same service tube fits the lamp and the night shelter.',-34,5)
    m.box(0,0,0,.384,.121,.384,'steel')
    m.box(0,.12,0,.241,.656,.241,'fuel')
    m.cut([(-.098,.734),(-.088,4.454),(.551,5.079),(1.122,5.079),(1.122,4.866),
        (.652,4.866),(.097,4.332),(.097,.734)],-.099,.099,'teal',0)
    for y in (.826,3.861):
        m.box(0,y,0,.221,.079,.222,'metal')
    m.cut([(.753,4.773),(1.009,5.122),(2.139,5.122),(2.443,4.81),(2.217,4.742)],
        -.236,.236,'bleached',0,'metal')
    m.box(0,4.701,1.572,.414,.086,1.337,'teal')
    m.box(0,4.658,1.568,.414,.089,1.169,'glow')
    m.info['light']=[0,4.515,1.574,2]
    m.hull(0,0,.197,.197,4.414)
