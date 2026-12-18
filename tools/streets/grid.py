"""Maintenance gear at the service end of a line. Entry side faces +Z."""
from form import Form


def danger(m,x,y,z,s):
    m.flat([(x-.5*s,y),(x+.5*s,y),(x,y+.911*s)],z,'amber')
    m.flat([(x-.049*s,y+.188*s),(x+.089*s,y+.443*s),
            (x,y+.443*s),(x+.046*s,y+.666*s),(x-.122*s,y+.34*s),
            (x-.021*s,y+.34*s)],z+.018,'ink')


def pot(m,x,z,y,s=1):
    m.rod((x,y,z),(x,y+.584*s,z),.085*s,'zinc',6)
    for j in range(3):
        base=y+(.05+j*.132)*s
        m.rod((x,base,z),(x,base+.113*s,z),.174*s,'bleached',7,.091*s)
    m.rod((x,y+.489*s,z),(x,y+.571*s,z),.098*s,'bronze',6)


def grid():
    m=Form('switch-hut','Feeder house','grid',
        'The line ends at this pressure door. A porcelain lamp stays lit over the dry step.',-31,14)
    m.box(0,0,0,3.66,.213,3.33,'base')
    m.box(0,.212,0,3.52,2.813,3.202,'fuel')
    m.box(0,1.593,0,3.531,1.432,3.216,'cast')
    m.box(0,1.611,0,3.547,.376,3.236,'enamel')
    m.cut([(-1.615,3),(-1.615,3.49),(1.615,3.08),(1.615,3)],-1.781,1.781,'teal',axis=0)
    m.cut([(-1.858,3.495),(-1.858,3.668),(1.983,3.181),(1.983,3.01)],-1.958,1.958,'zinc',axis=0,edge='red')
    for x in (-1.703,1.703):
        m.box(x,.238,1.628,.169,2.829,.125,'teal')
    m.box(-.448,.209,1.644,1.607,2.346,.167,'shadow')
    m.box(-.448,.235,1.713,1.42,2.217,.11,'steel')
    m.box(-.447,.212,1.803,1.579,.083,.356,'lip')
    m.box(-.447,0,1.997,1.95,.15,.764,'cast')
    for y in (.525,.64,.755,.87,1.954,2.066,2.178):
        m.plate(-.434,y,1.793,1.072,.064,'shadow')
    danger(m,-.456,1.223,1.808,.552)
    m.box(.085,1.048,1.825,.071,.372,.131,'lip')
    m.rod((-.45,2.757,1.581),(-.45,2.757,1.888),.228,'shadow',8)
    m.rod((-.45,2.757,1.88),(-.45,2.757,1.93),.168,'led',8)
    for x in (-1.817,1.817):
        for j in range(8):
            m.box(x,2.061+j*.099,.205,.107,.055,1.623,'zinc')
        m.box(x,.282,-1.236,.092,3.178,.106,'shadow')
        m.chain([(x,3.415,-1.44),(x,.3,-1.44),(x,0,-1.74)],.081,'zinc',6)
    m.info['light']=[-.45,2.747,2.019,1]
    m.hull(0,0,3.587,3.261,3.242)
    m.port('feed',(0,3.54,-1.472),(0,1,0))

    m=Form('distribution','Pole yard transformer','grid',
        'Steel fins shed heat into the yard. Three ceramic bushings pick up the overhead phases.',-35,16)
    m.box(0,0,0,2.927,.248,2.038,'stone')
    for x in (-.725,.725):
        m.box(x,.248,0,.243,.198,1.752,'shadow')
    m.box(0,.446,0,2.13,1.862,1.166,'marine')
    m.box(0,2.271,0,2.357,.132,1.419,'zinc')
    for s in (-1,1):
        for n in range(15):
            x=(n-7)*.134
            m.box(x,.59,.69*s,.071,1.466,.379,'steel' if n%4 else 'zinc')
        for y in (.721,1.853):
            m.box(0,y,.868*s,2.281,.067,.086,'zinc')
        m.chain([(s*1.022,.576,.372),(s*1.283,.601,.374),
            (s*1.283,2.021,.374),(s*1.021,2.156,.374)],.083,'rust',6)
    for j in range(3):
        x=(j-1)*.694
        pot(m,x,.329,2.392,1.19)
        m.port('phase-'+str(j),(x,3.072,.329),(0,1,0))
    for x in (-.66,.66):
        m.box(x,2.355,-.457,.112,.538,.22,'teal')
    m.rod((-1.141,2.875,-.457),(1.242,2.875,-.457),.284,'tide',10)
    for x in (-1.08,-.222,1.143):
        m.rod((x,2.875,-.457),(x+.069,2.875,-.457),.306,'zinc',10)
    m.box(-.486,1.19,.915,.543,.506,.086,'shadow')
    danger(m,-.486,1.245,.968,.428)
    m.hull(0,0,2.593,1.747,2.398)
    m.hull(0,-.446,2.244,.564,.641,2.528)

    m=Form('street-fuse','Street fuse bank','grid',
        'A sealed pair of switchboards on a raised pad. The viewing slot is just above crouching height.',-22,12)
    m.box(0,0,0,1.837,.226,.774,'stone')
    m.box(0,.226,0,1.68,1.569,.623,'teal')
    for x in (-.409,.409):
        m.box(x,.304,.339,.779,1.423,.072,'tide',edge='fuel')
        for j in range(4):
            m.box(x,.399+j*.082,.387,.504,.036,.038,'shadow')
        m.box(x*.226,.914,.416,.041,.19,.099,'ink')
        for j in (0,1):
            m.box(x*1.847,.572+j*.887,.388,.059,.15,.069,'zinc')
    m.box(0,1.796,0,1.789,.098,.768,'zinc')
    m.box(-.404,1.276,.404,.458,.226,.061,'teal')
    m.plate(-.404,1.325,.453,.343,.1,'glow')
    danger(m,.419,1.021,.408,.491)
    m.port('buried',(0,.095,-.388),(0,0,-1))
    m.hull(0,0,1.725,.712,1.88)

    m=Form('pillar','Cable pillar','grid',
        'A split iron cap and a numbered inspection foot. Pairs mark the buried cable at changes of direction.',-26,13)
    m.box(0,0,0,.566,.143,.483,'stone')
    m.cut([(-.236,.14),(.236,.14),(.236,.956),(.158,1.069),(-.158,1.069),(-.236,.956)],-.175,.175,'fuel')
    m.cut([(-.253,.925),(.253,.925),(.253,1.054),(.138,1.154),(-.138,1.154),(-.253,1.054)],-.207,.207,'bleached')
    m.plate(0,.254,.191,.345,.568,'teal')
    for j in range(3):
        m.plate(-.089+.085*j,.353,.216,.056,.104,'zinc')
    m.box(0,.592,.206,.223,.112,.054,'red')
    m.hull(0,0,.476,.372,1.12)

    m=Form('cable-duct','Cable trench','grid',
        'Red and green feeds pass below the loose lids. The end profiles join along the same centre line.',-24,29)
    m.drain(-1,1,0)
    m.box(0,0,0,1.025,.076,2,'cavity')
    for s in (-1,1):
        m.box(s*.431,.061,0,.163,.232,2,'cast')
        m.rod((s*.147,.178,-1),(s*.147,.178,1),.102,'red' if s==1 else 'tide',7)
    for z in (-.729,.594):
        m.box(0,.243,z,.547,.041,.081,'steel')
    m.box(0,.293,-.609,1.024,.073,.739,'stone')
    m.box(.043,.293,.886,1.024,.075,.215,'stone')
    for x in (-.278,.278):
        m.box(x,.367,-.65,.064,.011,.149,'cavity')

    m=Form('porcelain','Spare insulators','grid',
        'Three dry porcelain bells on delivery battens, kept clear of flood water in the feeder yard.',-19,17)
    for x in (-.433,.433):
        m.box(x,0,0,.118,.091,.514,'raw')
    for z in (-.115,.115):
        m.box(0,.09,z,1.239,.055,.217,'cut')
    for x in (-.397,0,.397):
        pot(m,x,0,.147,.989)
    m.hull(0,0,1.189,.419,.69)

    m=Form('knife-box','Breaker lever','grid',
        'An old lift disconnect with a red Bakelite handle. Its pilot lens sits above the pivot.',-18,18)
    m.box(0,0,0,.528,.774,.164,'red')
    m.box(0,.041,.089,.426,.424,.101,'enamel')
    m.box(0,.498,.147,.24,.137,.053,'shadow')
    m.plate(0,.529,.183,.167,.076,'glow')
    m.rod((-.15,.213,.199),(.15,.213,.199),.083,'shadow',8)
    for s in (-1,1):
        m.rail((s*.109,.211,.199),(s*.109,.418,.441),.032,'zinc')
    m.rod((-.184,.418,.443),(.184,.418,.443),.047,'red',7)
