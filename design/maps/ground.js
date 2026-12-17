// Shared survey underlay. Metres, north up. Detail is drawn at the
// requested resolution so the contact sheets and planner share a scale.
'use strict'
const Ground=(()=>{
  const tau=Math.PI*2
  const tint={room:'#e49183',civic:'#c797a8',plant:'#c7977b',flats:'#ad9c90',shed:'#c2ac8d',store:'#b79985',house:'#c9ac98',farm:'#c3aa79'}
  function draw(canvas,g,b,quiet=false){
    const {d}=g,f=b.fabric,marsh=d.key==='S'
    const t=canvas.getContext('2d')
    const s=canvas.width/1000
    t.setTransform(s,0,0,s,0,0)
    t.lineJoin='round';t.lineCap='round'
    let seed=5951
    function rnd(){seed=(Math.imul(seed,1664525)+1013904223)>>>0;return seed/4294967296}
    function rect(x,y,w,h,col){
      t.fillStyle=col;t.fillRect(x,y,w,h)
    }
    function pen(col,w,dash=[]){
      t.setLineDash(dash)
      t.strokeStyle=col;t.lineWidth=w;t.stroke()
    }
    function line(points,col,w,dash=[]){
      t.beginPath();t.moveTo(...points[0])
      for(let i=1;i<points.length;i++)t.lineTo(...points[i])
      pen(col,w,dash)
    }
    function polygon(points,col,stroke,width){
      t.beginPath();t.moveTo(...points[0])
      for(let i=1;i<points.length;i++)t.lineTo(...points[i])
      t.closePath();t.fillStyle=col;t.fill()
      if(width)pen(stroke,width)
    }
    function dot(x,y,r,col,stroke,w){
      t.beginPath();t.arc(x,y,r,0,tau)
      t.fillStyle=col;t.fill()
      if(w)pen(stroke,w)
    }
    function rotate(x,y,angle,fn){
      t.save();t.translate(x,y);t.rotate(angle*Math.PI/180);fn();t.restore()
    }
    function print(x,y,text,angle=0,sz=8,colour='#dce5cdad'){
      rotate(x,y,angle,()=>{
        t.textAlign='center'
        t.font=sz+'px Led,monospace'
        t.fillStyle=colour;t.letterSpacing='1.5px'
        t.fillText(text,0,0)
      })
    }
    const turf=marsh?'#394d42':'#394842'
    rect(0,0,1000,550,turf)
    // Graphical contour groups. Hatched land indicates a terrace, not a
    // surveyed elevation value. Preserve the breaks between properties.
    const terraces=marsh?[[63,25,134,110],[206,76,139,108],[388,-49,155,124],[565,12,110,74],[729,212,138,54],[944,120,109,85],[269,479,113,45],[483,507,118,96],[789,535,161,67]]
      :[[392,8,220,124],[601,47,118,67],[677,21,104,48],[232,159,59,125],[426,488,84,71],[624,426,126,73],[604,454,130,96],[669,525,126,74],[0,499,91,79]]
    for(const [x,y,w,h] of terraces){
      const phase=rnd()*tau
      for(let i=10;i>0;i--){
        const pts=Array.from({length:70},(_,j)=>{
          const q=tau*j/70,r=(.08*i+.32)*(.91+.08*Math.sin(5*q+phase)+Math.cos(3*q-phase)*.08)
          return [x+w*Math.cos(q)*r,y+h*Math.sin(q)*r]
        })
        polygon(pts,'#192c2c12','#d4d59224',.66)
      }
    }
    // Fields on the raised western banks with separate hedge returns.
    function field(x,y,w,h,a,shade){
      rotate(x,y,a,()=>{
        rect(-w/2,-h/2,w,h,'#202f2b')
        rect(1-w/2,1-h/2,w-2,h-2,shade)
        for(let i=3;i<w-2;i+=3)rect(i-w/2,1-h/2,.65,h-2,'#e3ba713a')
        for(let i=1;i<h;i+=3)dot(w/2,i-h/2,1+rnd(),'#263f31')
      })
    }
    for(const [x,y,w,h,a,c] of marsh?[
      [46,206,52,34,5],[106,211,58,28,6],[171,220,48,26,6],[29,341,54,29,5],[101,349,59,32,-2],[178,355,50,34,-9],[205,367,39,33,14],[261,253,40,35,8],[308,224,52,36,17],[217,239,39,27,-7]
    ]:[
      [35,461,37,32,14],[39,502,49,25,12],[108,495,35,46,-8],[162,524,58,36,-3],[233,510,51,39,16],[236,442,36,26,-7],[310,423,65,32,-11],[345,503,55,26,-3],[395,469,57,40,10],[390,419,47,26,12],[64,529,42,24,-7]
    ])field(x,y,w,h,a,c||['#666047','#5c6247','#555945'][Math.floor(3*rnd())])
    // Make the working yards connected shapes. Hardstanding is open
    // space. A hatch at the centre of a sector is never a row of houses.
    const ground=marsh?[
      '25,68 98,63 181,107 201,161 178,178 115,183 32,154',
      '35,237 167,224 249,244 238,323 110,330 31,289',
      '14,381 153,402 233,432 223,500 26,512',
      '360,96 421,75 537,76 558,149 526,181 395,180 356,163',
      '702,47 909,19 973,85 927,150 714,168 683,139',
      '569,281 635,231 683,252 711,303 685,309 551,296',
      '741,232 881,164 981,186 992,323 936,346 802,315',
      '554,407 667,392 694,448 624,485 553,465',
      '728,425 839,389 979,388 986,482 761,491'
    ]:[
      '11,37 136,35 158,56 185,142 163,161 11,158',
      '13,158 171,157 213,190 222,289 204,324 16,311',
      '25,316 193,324 255,362 233,412 101,433 24,421',
      '273,56 298,17 406,18 442,37 437,100 298,111 269,87',
      '246,139 342,120 471,122 473,261 442,284 283,280 243,232',
      '260,311 438,309 433,378 329,391 278,358',
      '528,111 627,97 657,129 656,169 597,198 526,181',
      '739,27 965,14 971,128 740,106',
      '671,150 750,113 930,130 977,160 966,284 676,277 658,183',
      '588,279 900,260 981,294 944,331 815,341 656,321 548,321',
      '599,437 696,431 731,466 708,510 592,503',
      '764,358 966,337 976,475 942,512 804,515 778,461'
    ]
    for(const spec of ground){
      const p=spec.split(' ').map(q=>q.split(',').map(Number))
      polygon(p,marsh?'#514d49':'#49464c','#191f27',1.5)
      t.save();t.clip()
      for(let i=0;i<42;i++)rect(0,14*i,1000,.35,'#dfc19518')
      for(let i=0;i<71;i++)rect(17*i,0,.4,550,'#dfc19512')
      t.restore()
    }
    // Wooded margins. Leave the working floor of each yard clear.
    for(const [x,y,w,h] of marsh?[
      [263,4,163,35],[381,38,62,28],[559,20,82,41],[283,158,61,24],[989,115,70,48],
      [672,198,86,30],[672,54,33,26],[711,196,26,36],[485,378,117,40],[317,255,58,40],
      [464,525,152,56],[290,508,27,52],[345,309,85,44],[200,378,49,20],[721,517,73,27],[83,25,88,25]
    ]:[
      [228,48,52,82],[382,-6,138,27],[478,45,49,51],[559,36,41,50],[650,34,113,42],
      [624,224,43,30],[509,389,33,29],[627,407,97,48],[708,446,38,56],[574,479,43,57],
      [687,537,91,22],[366,411,77,12],[264,529,28,51],[122,490,13,53],[9,453,18,65],[198,119,24,37]
    ]){
      for(let j=0;j<w*h/18;j++){
        const q=rnd()*tau,r=Math.sqrt(rnd()),u=x+w*r*Math.cos(q),v=y+h*r*Math.sin(q),sz=2+3*rnd()
        dot(u+1.8,v+2,sz,'#11232370')
        dot(u,v,sz,['#253a32','#304536','#38503d','#213632'][Math.floor(4*rnd())],'#202e2b',.55)
        line([[u-1,v-sz*.58],[u-1.8,v-sz*.25]],'#b6cb853b',.86)
      }
    }
    const shore=[[],[]]
    for(let y=0;y<=550;y++){
      const [l,r]=Routes.banks(d,y)
      shore[0].push([l+(rnd()-.5)*(marsh?3:1),y])
      shore[1].push([r+(rnd()-.5)*(marsh?3:1),y])
    }
    const water='#142c3e',edge='#59878a'
    for(const bank of shore)line(bank,'#143034',5.6)
    polygon(shore[0].concat([...shore[1]].reverse()),water,edge,1.1)
    for(const [name,w,linePts] of d.water){
      if(name==='Steam main')continue
      line(linePts,edge,w+1.4);line(linePts,water,w)
    }
    for(let i=0;i<340;i++){
      const y=Math.floor(rnd()*550),x=shore[0][y][0]+rnd()*(shore[1][y][0]-shore[0][y][0]-5)
      rect(x,y,1+4*rnd(),.45,'#4db3c249')
    }
    if(marsh){
      for(let i=0;i<460;i++){
        const x=rnd()*590+368,y=rnd()*175+303
        if((x<594&&y<432)||(y<394&&x>696)||(y>469&&x<764)){
          if(x<shore[1][Math.floor(y)][0])continue
          const w=rnd()*8+1
          rect(x,y,w,.9,'#1d343780')
          if(rnd()<.33)line([[x,y-1],[x-1,y-4],[x+1,y-1],[x+2,y-5]],'#9b9d5e7a',.58)
        }
      }
    }
    // Keep the design collision envelope distinct from its presentation.
    // A stack of sheet, crib pier or spoil crown occupies that reservation.
    function abutment(p){
      const {x,y,r}=p
      const quarter=x%3, yard=ground.some(spec=>{
        const v=spec.split(' ').map(pair=>pair.split(',').map(Number))
        let hit=false
        for(let i=0;i<v.length;i++){
          const [a,b]=v[i],[c,d]=v[(i+1)%v.length]
          if((b>y)!==(d>y)&&x<(c-a)*(y-b)/(d-b)+a)hit=!hit
        }
        return hit
      })
      rotate(x,y,p.water?(marsh?-43:12)+quarter*8:quarter*4,()=>{
        if(p.water&&!marsh&&quarter!==1){
          // Old caissons and disconnected bridge abutments.
          rect(-.62*r,-.76*r,1.32*r,1.72*r,'#0b1826bb')
          rect(-.65*r,-.9*r,1.16*r,1.62*r,'#777069')
          rect(-.51*r,-.74*r,.88*r,1.37*r,'#4b464a')
          for(const side of [-1,1])line([[side*.64*r,-.78*r],[side*.64*r,.82*r]],'#baa57e',.7)
          line([[-.55*r,-.9*r],[.55*r,-.9*r]],'#99947b',1.3)
        }else if(!p.water&&yard&&quarter!==1){
          // Freight left in rows or a cluster of hot retorts.
          if(marsh&&x<160&&y<145||!marsh&&x>840&&y>350){
            dot(.7,1,r*.93,'#201d2877')
            dot(0,0,r*.9,'#8e7269','#2a2028',1)
            dot(0,0,r*.65,'#554854','#bea693',.6)
            dot(-.15*r,-.16*r,1.3,'#1d1727')
          }else for(let i=0;i<3;i++){
            const a=(-.72+.51*i)*r,q=(rnd()-.5)*r*.35
            rect(a+.6,q-r*.67,r*.42,r*1.51,'#1c2026cc')
            rect(a,q-r*.75,r*.42,r*1.48,['#9b6959','#746e6c','#877d6c'][i])
            rect(a,q-r*.75,.5,r*1.48,'#eac0a2')
            for(let j=1;j<9;j++)rect(a,q+(-.74+.157*j)*r,.43*r,.5,'#392b335e')
          }
        }else{
          // Windbreak or reed bank. Irregular crest follows the bank.
          const shape=Array.from({length:16},(_,i)=>{
            const a=i*tau/16,rim=r*(.86+.14*rnd())
            return [rim*Math.cos(a),rim*Math.sin(a)]
          })
          polygon(shape,p.water?'#2b433d':'#253328','#162426',.8)
          for(let i=0;i<12;i++){
            const a=i*tau/12,d=r*(.63+rnd()*.12),u=d*Math.cos(a),v=d*Math.sin(a)
            dot(u,v,r*(.15+.2*rnd()),i<7?'#1c2e28':'#40503b')
            if(i%3===0)line([[u-1,v],[u+.35,v-2],[u+.5,v]],'#a4ae7765',.5)
          }
          line(shape.slice(8,13),'#9b985c',.74)
        }
      })
    }
    for(const p of b.blocks)abutment(p)
    // Walkable access reservations include a door and a dropped kerb.
    for(const path of b.access.fronts){
      line(path,'#1819238a',2.8);line(path,'#a494827a',1.85)
      dot(...path[0],1.2,'#e2c389')
    }
    for(const {links} of Object.values(b.access.arrivals)){
      for(const path of links){
        line(path,'#131727ac',3.3);line(path,'#d5bd92',2.1)
      }
    }
    // Shore-side details. Water-facing slips go somewhere, and the
    // dashed line always runs on a raised structure at a crossing.
    if(marsh){
      // Ripples around the low stone path and the terminal landing.
      for(const [x,y,w,h] of [[314,394,53,18],[625,421,17,16],[451,166,38,14]]){
        for(let j=0;j<65;j++)rect(x+(rnd()-.5)*w,y+(rnd()-.5)*h,1+3*rnd(),.42,'#87d4de75')
      }
      rect(613,411,22,20,'#774f47')
      for(let i=614;i<634;i+=1.35)rect(i,411,.6,20,'#bd9a74')
      for(const x of [614,634])for(const y of [412,430])dot(x,y,1,'#dbb78b','#453734',.55)
      line([[623,392],[624,416]],'#211e24',4.5)
      line([[623,392],[624,416]],'#ad8c62',3.3,[.86,.32])
      // Logs accumulate in the dead water under the saw pit.
      for(let j=0;j<6;j++){
        const xx=659+5*j+(j%2)*6,yy=160+1.65*j
        line([[xx,yy],[xx+18,yy-.48]],'#7c6956',1.22)
      }
      line([[708,155],[710,168],[665,172]],'#ba9568',1.12,[3,1])
      for(const x of [423,457]){
        line([[x,151],[x,137],[442,134]],'#14202a',3.25)
        line([[x,151],[x,137],[442,134]],'#82a4a3',2)
        dot(x,151,3,'#1e3236','#92b6a5',.77)
      }
      // Open weir bays and a floating line of fish pens.
      for(let i=0;i<6;i++)line([[643+i*3,304],[642+i*3,311]],'#b2b79989',1.1)
      for(let i=0;i<4;i++)for(let j=0;j<2;j++){
        rect(752+i*7.5,355+j*7,6.5,6.1,'#6a8b85')
        rect(753+i*7.5,356+j*7,4.5,4.1,water)
      }
      line([[850,457],[855,486]],'#332531',6)
      line([[850,457],[855,486]],'#cfac77',4,[1.3,.5])
    }else{
      // Loading slip and fender piles on the basin.
      for(const x of [801,821])for(const y of [44,52,60,68])dot(x,y,1.2,'#b28e76','#261a27',.56)
      for(let i=0;i<4;i++)rect(823+i*5,75,2,7,'#c1b493a1')
      // Ship on blocks. Dock 2 is pumped down, Dock 3 still has water.
      rotate(900,457,-8,()=>{
        rect(-8,-23,16,45,'#6b6866')
        polygon([[-5,20],[-6,-11],[-4,-14],[0,-19],[4,-14],[6,-11],[5,20]],'#905b56','#211a27',1.1)
        for(let i=1;i<5;i++)rect(-4,-14+i*5,8,4,'#bf9971')
        rect(-5,10,10,5,'#e2c5a1');rect(-3,11,6,2,'#473847')
      })
      for(let i=0;i<8;i++)for(const x of [921,950])rect(x,401+i*11,2.5,3,'#b29879')
      line([[913,413],[960,414]],'#170f23',3.7)
      line([[913,413],[960,414]],'#c89257',2.6,[3,1])
      for(const y of [132,141])line([[493,y],[530,y]],'#789795',2.2)
      // Sidings converge under the crane, the diesel forecourt opens
      // onto the same road as the weighbridge.
      rect(354,343,26,11,'#2d2237')
      rect(355,343,24,9,'#aa6673')
      rect(355,350,24,1.5,'#ffc1a4')
      for(let i=0;i<4;i++)rect(353+i*7,354,3,.9,'#fff1c1')
    }
    const kinds=f.kind,widths=f.widths
    const ways=[...g.edges].sort((a,b)=>widths[kinds[a.id]]-widths[kinds[b.id]])
    // Paths remain legible where they cross service roads. Rail piers
    // pass over the vehicle lanes. The other five decks have a second line.
    const paths=ways.filter(e=>!['road','rail','service'].includes(kinds[e.id]))
    const bus=ways.filter(e=>!paths.includes(e)&&kinds[e.id]!=='rail')
    for(const e of paths){
      const k=kinds[e.id]
      if(k==='path'){
        line(e.path,'#17192bc0',2.2);line(e.path,'#d9bc878f',1.35,[2.6,2.4])
      }else if(k==='track'){
        line(e.path,'#272625',5.6);line(e.path,'#88775e',4.3)
        line(e.path,'#c4b490',2.4);line(e.path,'#746952',1.35)
      }else{
        line(e.path,'#141719',3.7);line(e.path,'#baa07b',2.7);line(e.path,'#3f3435',2.6,[.4,1.3])
      }
    }
    for(const e of bus)line(e.path,'#1f1c2f',widths[kinds[e.id]]+3)
    for(const e of bus)line(e.path,kinds[e.id]==='road'?'#dac694':'#9b968f',widths[kinds[e.id]]+1.3)
    for(const e of bus)line(e.path,kinds[e.id]==='road'?'#877467':'#706a70',widths[kinds[e.id]]-.9)
    for(const e of bus)if(kinds[e.id]==='road')line(e.path,'#f2da9d',.88,[4.5,4.5])
    function rail(pts){
      line(pts,'#221e28',6.7);line(pts,'#716766',5.4,[1,1.3])
      line(pts,'#bbb5aa',2.8);line(pts,'#322f36',1.6)
    }
    for(const e of ways)if(kinds[e.id]==='rail')rail(e.path)
    if(!marsh){
      // Non-walkable industrial details. The working line above is the
      // only running track. These stop short of the dock road.
      rail([[692,276],[715,287],[763,300],[803,304],[875,300],[901,291]])
      rail([[764,300],[799,312],[863,310],[895,297]])
      for(let j=0;j<4;j++)rotate(786+18*j,306+j%2*5,-1,()=>{
        rect(-8,-2,16,4,'#1f1b22');rect(-7.5,-1.6,15,3,'#a27565')
        rect(-6,-1.5,.65,3,'#5b5146');rect(6,-1.5,.65,3,'#5b5146')
      })
    }
    if(marsh){
      // Keep both ways onto the procession wall readable in shallow water.
      line([[277,393.9],[299,393.9]],'#c8bca5',3.4,[2,.55])
      line([[302,372],[302,390]],'#d1b985',1.9,[.87,.28])
      line([[302,398],[302,417]],'#b4946e',2.2,[.85,.25])
      line([[631,421],[653,421]],'#b89669',4.3,[.84,.2])
    }
    // Existing parcel, exit and arrival barriers. Do not put housing
    // around a working rail line, on a gate opening, or over the cut.
    for(const a of [...f.parcels,...d.exits,...f.yards]){
      for(const [x,y,u,v] of a.walls){
        const p=[[x,y],[u,v]]
        line(p,'#0f161d',2.2)
        line(p,Survey.profiles[a.material].colour,.95)
        line(p,'#1b1723',1.8,[.8,4.1])
      }
    }
    const houses=b.plan.houses
    for(const h of houses){
      rotate(h.x,h.y,h.angle,()=>{
        const {w,h:z}=h
        rect(1-w/2,2-z/2,w+1,z+1,'#1b162a9f')
        rect(-1-w/2,-1-z/2,w+2,z+2,'#161725')
      })
    }
    for(const h of houses){
      rotate(h.x,h.y,h.angle,()=>{
        const {w,h:z}=h,x=-w/2,y=-z/2
        rect(x,y,w,z,h.camera?'#ed9788':tint[h.kind])
        rect(x+.5,y+.5,w-1,1,'#fff1c681')
        rect(x+.35,y+.55,.7,z-1,'#fbeccf80')
        if(h.kind==='room'||h.kind==='shed'||h.kind==='plant'){
          for(let i=4;i<w-2;i+=5)rect(x+i,y+1.5,.7,z-2.5,'#1e1f2e60')
          if(w>14&&z>11){
            for(let i=2;i<z-3;i+=8){
              rect(x+2.5,y+i,w-5,2.4,'#302f3b85')
              rect(x+2.5,y+i+.35,w-6,1.1,'#e8dbbe')
            }
          }
        }else if(h.kind==='flats'||h.kind==='store'){
          for(let i=5;i<w-2;i+=9){
            rect(x+i,y+2,3,2.5,'#413945')
            rect(x+i,y+2,2,1.5,'#eedec9')
          }
          rect(x,y+z-3,w,3,'#2c203340')
        }else{
          const pitch=w>z
          if(pitch)rect(x,0,w,z/2,'#1917284d')
          else rect(0,y,w/2,z,'#1917284d')
          const a=Math.min(w,z)/2
          if(pitch)line([[x,y],[x+a,0],[-x-a,0],[-x,y]],'#402e315f',.85)
          else line([[x,y],[0,y+a],[0,-y-a],[x,-y]],'#402e315f',.85)
        }
      })
    }
    // Roof details belong to the same orientation as the entrance.
    for(const h of houses)if(h.camera){
      const {x,y,w,h:depth,camera}=h
      function pitched(col='#904e64'){
        const a=(w>depth?w:depth)/2,r=Math.min(w,depth)/2
        rotate(x,y,h.angle+(w>depth?0:90),()=>{
          rect(-a,-r,w>depth?w:depth,r*2,col)
          rect(-a,-r,2*a,r,'#fff6d444')
          rect(-a,-.5,2*a,1,'#2b1e34')
          for(let i=1-a;i<a;i+=2.3)rect(i,-r,.4,r*2,'#4b364c65')
        })
      }
      switch(camera){
        case 'S03':case 'S07':
          pitched('#a47980')
          rotate(x,y,h.angle,()=>{
            const q=camera==='S03'?[-1,-10]:[-5,0]
            rect(q[0]-3,q[1]-3,6,6,'#6f5a61')
            dot(...q,2,'#d3bfa2','#49374e',.8)
            rect(q[0]-.5,q[1]-3,1,6,'#f5ead2')
          })
          break
        case 'S04':case 'K05':case 'S02':pitched();break
        case 'K04':
          dot(x,y,6,'#715464','#221626',.7);dot(x-1,y-1,5,'#d4c1b2')
          line([[x-1,y-1],[x+5,y-6]],'#322439',1.1);break
        case 'K07':line([[529,342],[531,353]],'#ffceb6',1.55,[2,1]);break
        case 'K11':
          line([[610,427],[610,409],[618,403],[631,403],[638,414],[638,426]],'#2b292d',2.6)
          rect(x-6,y-1,12,3,'#8c5367')
          for(let j=-5;j<6;j+=2)rect(x+j,y-1,1,3,'#cda988')
          break
        case 'S08':dot(x-6.5,y-4,5.5,'#c4aca1','#3c2d3a',.8);dot(x-7,y-4,3,'#736566');break
        case 'S12':
          for(const dx of [10,17])dot(x+dx,y-5,3.25,'#c2a5a1','#392733',.8)
          break
        case 'S09':dot(x-3,y,4,'#a14855','#432f32',.67);dot(x-3,y,2,'#794146');break
      }
    }
    // 100 m survey squares with finer marginal divisions.
    for(let i=0;i<=1000;i+=25){
      if(i%100===0)line([[i,0],[i,550]],'#efeeef24',.65,[4,2])
      for(const y of [0,550])rect(i,y,.8,(y?-1:1)*(i%100===0?6:2.2),'#f9e5c4a8')
    }
    for(let i=0;i<=550;i+=25){
      if(i%100===0)line([[0,i],[1000,i]],'#efeeef24',.65,[4,2])
      for(const x of [0,1000])rect(x,i,(x?-1:1)*(i%100===0?6:2.2),.8,'#f9e5c4a8')
    }
    if(quiet){rect(0,0,1000,550,'#08071875');return}
    rect(0,0,1000,550,'#100f1826')
    // Dark ink labels of the main barriers and the line across.
    if(marsh){
      print(417,453,'SOUTH CAUSEWAY',-9,7)
      print(521,224,'RIVER SILT',-8,8,'#84d1e0')
      print(439,41,'FELL LANE',15,7)
      print(642,534,'REED REACH',-5,7,'#95bdba')
    }else{
      print(513,82,'CANAL',115,7,'#c3ebf0')
      print(267,339,'LORRY RD',26,7)
      print(708,316,'SIDINGS',6,7)
      print(557,466,'WARD DRIVE',43,7)
    }
    // Compass and two alternating 50 m lengths.
    rect(15,492,129,43,'#11121ded')
    rect(27,520,102,3,'#f2e8cb')
    rect(77,520,51,2.2,'#342f3f')
    print(30,512,'0',0,8,'#fcf0dc')
    print(77,512,'50',0,8,'#fcf0dc')
    print(116,512,'100 m',0,8,'#fcf0dc')
    rect(954,12,31,51,'#11121ded')
    print(970,27,'N',0,11,'#fff2d8')
    polygon([[970,32],[978,55],[970,50],[962,55]],'#f9edd1')
    polygon([[970,32],[978,55],[970,50]],'#ff658e')
  }
  return {draw}
})()
