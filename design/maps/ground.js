// Landscape patches are inputs to the native district compiler. Draw the
// compiled world in the study, route planner and print sheets. Never
// reconstruct a second version of that world from the patch definitions.
'use strict'
const Ground=(()=>{
  const fields=marsh=>marsh?[
      [46,206,52,34,5],[106,211,58,28,6],[171,220,48,26,6],[29,341,54,29,5],[101,349,59,32,-2],[178,355,50,34,-9],[205,367,39,33,14],[261,253,40,35,8],[308,224,52,36,17],[217,239,39,27,-7]
    ]:[
      [35,461,37,32,14],[39,502,49,25,12],[108,495,35,46,-8],[162,524,58,36,-3],[233,510,51,39,16],[236,442,36,26,-7],[310,423,65,32,-11],[345,503,55,26,-3],[395,469,57,40,10],[390,419,47,26,12],[64,529,42,24,-7]
    ]
  const yards=marsh=>marsh?[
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
  const woods=marsh=>marsh?[
      [263,4,163,35],[381,38,62,28],[559,20,82,41],[283,158,61,24],[989,115,70,48],
      [672,198,86,30],[672,54,33,26],[711,196,26,36],[485,378,117,40],[317,255,58,40],
      [464,525,152,56],[290,508,27,52],[345,309,85,44],[200,378,49,20],[721,517,73,27],[83,25,88,25]
    ]:[
      [228,48,52,82],[382,-6,138,27],[478,45,49,51],[559,36,41,50],[650,34,113,42],
      [624,224,43,30],[509,389,33,29],[627,407,97,48],[708,446,38,56],[574,479,43,57],
      [687,537,91,22],[366,411,77,12],[264,529,28,51],[122,490,13,53],[9,453,18,65],[198,119,24,37]
    ]
  // Interpolate across the same diagonal as the two collision triangles.
  // Draw the 1 m isolines in one path per index class for fast redraw.
  function contours(t,field,major='#e4cf914c',minor='#e4cf9129'){
    const raw=atob(field.relief),m=381,paths=[new Path2D(),new Path2D()]
    function tri(x,z,a,b,c,dx,dz){
      const lo=Math.min(a,b,c),hi=Math.max(a,b,c)
      for(let h=(lo>>4)+1;h*16<=hi;h++){
        const u=h*16,line=paths[h%5?1:0]
        let first=true
        const mark=(i,j)=>{
          const p=i/Paper.s,q=j/Paper.s
          if(first)line.moveTo(p,q)
          else line.lineTo(p,q)
          first=false
        }
        if((a<u)!==(b<u))mark(x+dx*(u-a)/(b-a),z)
        if((a<u)!==(c<u))mark(x,z+dz*(u-a)/(c-a))
        if((b<u)!==(c<u))mark(x+dx*(c-u)/(c-b),z+dz*(u-b)/(c-b))
      }
    }
    for(let j=0;j<209+1;j++)for(let i=0;i<380;i++){
      const k=j*m+i,a=raw.charCodeAt(k),b=raw.charCodeAt(k+1),c=raw.charCodeAt(k+m),d=raw.charCodeAt(k+m+1)
      if((a>>4)===(b>>4)&&(a>>4)===(c>>4)&&(a>>4)===(d>>4))continue
      tri(i*2,j*2-1,a,b,c,2,2)
      tri(i*2+2,j*2+1,d,c,b,-2,-2)
    }
    t.save();t.setLineDash([])
    for(let j=0;j<2;j++){t.strokeStyle=j?minor:major;t.lineWidth=j?.54:1;t.stroke(paths[j])}
    t.restore()
  }
  const plates=new Map(),pending=new Map(),waiting=new WeakMap()
  function load(key){
    if(!pending.has(key)){
      const surface=document.createElement('canvas')
      surface.width=3040;surface.height=1672
      const context=surface.getContext('2d')
      const batch=[]
      for(let x=0;x<4;x++)for(let z=0;z<4;z++){
        const tile=new Image()
        tile.src='../../docs/atlas/tiles/'+key+'-plan-'+x+z+'.webp'
        batch.push(tile.decode().then(()=>context.drawImage(tile,x*760,z*418,760,418)))
      }
      pending.set(key,Promise.all(batch).then(()=>plates.set(key,surface)))
    }
    return pending.get(key)
  }
  function draw(canvas,g,b,quiet=false){
    const {key}=g.d
    if(!plates.has(key)){
      if(waiting.get(canvas)!==key){
        waiting.set(canvas,key)
        load(key).then(()=>{
          if(waiting.get(canvas)!==key)return
          draw(canvas,g,b,quiet)
          if(quiet)document.dispatchEvent(new Event('district-loaded'))
        })
      }
      return
    }
    waiting.delete(canvas)
    const t=canvas.getContext('2d')
    t.setTransform(canvas.width/1000,0,0,canvas.height/550,0,0)
    t.drawImage(plates.get(key),0,0,1000,550)
    t.lineJoin='round';t.lineCap='round'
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
    function print(x,y,text,angle,sz,colour){
      t.save()
      t.translate(x,y);t.rotate(angle*Math.PI/180);t.textAlign='center'
      t.font=sz+'px Led,monospace';t.fillStyle=colour;t.fillText(text,0,0)
      t.restore()
    }
    // 100 m survey squares. The timber drawing is wider than the walk.
    for(let i=0;i<=760;i+=25){
      if(i%100===0)line([[i/Paper.s,0],[i/Paper.s,550]],'#efeeef24',.65,[4,2])
      for(const y of [0,550])rect(i/Paper.s,y,.8,(y?-1:1)*(i%100===0?6:2.2),'#f9e5c4a8')
    }
    for(let i=0;i<=418;i+=25){
      if(i%100===0)line([[0,i/Paper.s],[1000,i/Paper.s]],'#efeeef24',.65,[4,2])
      for(const x of [0,1000])rect(x,i/Paper.s,(x?-1:1)*(i%100===0?6:2.2),.8,'#f9e5c4a8')
    }
    if(quiet){rect(0,0,1000,550,'#08071875');return}
    rect(0,0,1000,550,'#100f1826')
    // Compass and two alternating 50 m lengths.
    const span=100/Paper.s
    rect(15,492,span+33,43,'#11121ded')
    rect(27,520,span,3,'#f2e8cb')
    rect(27+span/2,520,span/2,2.2,'#342f3f')
    print(27,512,'0',0,8,'#fcf0dc')
    print(27+span/2,512,'50',0,8,'#fcf0dc')
    print(25+span,512,'100 m',0,8,'#fcf0dc')
    rect(954,12,31,51,'#11121ded')
    print(970,27,'N',0,11,'#fff2d8')
    polygon([[970,32],[978,55],[970,50],[962,55]],'#f9edd1')
    polygon([[970,32],[978,55],[970,50]],'#ff658e')
  }
  return {draw,fields,woods,yards,contours}
})()
if(typeof module!=='undefined')module.exports=Ground
