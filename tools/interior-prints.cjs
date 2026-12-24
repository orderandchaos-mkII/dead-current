#!/usr/bin/env node
// Original district print shop. Twelve sheets with four 192x192 designs
// apiece. Draw at three times the resolution, then screen and reduce.
// No external fonts, stock art or image dependencies.
'use strict'
const fs = require('node:fs'), zlib = require('node:zlib'), path = require('node:path')
const sheets = 12, edge = 384, tile = edge / 2, supersample = 3, n = tile * supersample
const output = path.resolve(__dirname, '../assets/interiors.bin.gz')
const result = Buffer.alloc(sheets * edge * edge * 3)
const preview = Buffer.alloc(sheets * edge * edge * 3)
const alphabet = 'ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-+./:!'
const font = [
    '0e11111f111111','1e11111e11111e','0f10101010100f','1e11111111111e','1f10101e10101f',
    '1f10101e101010','0f10101311110f','1111111f111111','0e04040404040e','0101010111110e',
    '11121418141211','1010101010101f','111b1515111111','11191915131311','0e11111111110e',
    '1e11111e101010','0e11111115120d','1e11111e141211','0f10100e01011e','1f040404040404',
    '1111111111110e','11111111110a04','1111111515150a','11110a040a1111','11110a04040404',
    '1f01020408101f','0e11131519110e','040c040404040e','0e11010204081f','1e01010601011e',
    '02060a121f0202','1f10101e01011e','0e10101e11110e','1f010204040808','0e11110e11110e',
    '0e11110f01010e','0000001f000000','0004041f040400','00000000000606','01010204081010',
    '00060600060600','04040404040004',
].map(hex => Array.from(Buffer.from(hex, 'hex')))
const ink = 0x171930, black = 0x101221, paper = 0xf8eacf, bone = 0xfff5db, grey = 0x8b898c
const scarlet = 0xe34443, cerise = 0xfa426d, teal = 0x2b777b, slate = 0x334054, green = 0x5bd9b8
const peach = 0xf6b390, sun = 0xffc45a, blue = 0x34458a, sky = 0x76cbe4, rust = 0xa94032
const palettes = [
    [ink,cerise,peach,0x6f406b,sky], [0x172836,0x21a7b2,0xe4e0bd,0x33616e,sun],
    [0x241a2e,0xde563d,0xffce76,0x75405c,bone], [0x241f41,0x9965ba,0xff997c,0x474886,green],
]
function print(id) {
    const v=id%4
    let seed=1479+id*8345
    const random=()=>((seed=(Math.imul(1664525,seed)+1013904223)>>>0)/4294967296)
    const pick=(a,b)=>a+(b-a)*random()
    const range=(k,draw)=>{for(let i=0;i<k;i++)draw(i)}
    const pix=new Uint32Array(n*n)
    const [dark,accent,light,shadow,ice]=palettes[v]
    const rect=(x,y,w,h,c)=>{
        const x0=Math.max(0,Math.round(x*3)),y0=Math.max(0,Math.round(y*3))
        const x1=Math.min(n,Math.round((x+w)*3)),y1=Math.min(n,Math.round((y+h)*3))
        if(x1<=x0)return
        for(let j=y0;j<y1;j++)pix.fill(c,j*n+x0,j*n+x1)
    }
    const oval=(x,y,rx,ry,c)=>{
        for(let j=Math.max(0,Math.ceil((y-ry)*3));j<Math.min(n,(y+ry)*3);j++){
            const r=rx*Math.sqrt(Math.max(0,1-((j/3-y)/ry)**2))
            pix.fill(c,j*n+Math.max(0,Math.floor((x-r)*3)),j*n+Math.min(n,Math.ceil((x+r)*3)))
        }
    }
    const circle=(x,y,r,c)=>oval(x,y,r,r,c)
    const poly=(c,...pts)=>{
        const y0=Math.max(0,Math.floor(3*Math.min(...pts.map(a=>a[1]))))
        const y1=Math.min(n,Math.ceil(3*Math.max(...pts.map(a=>a[1]))))
        for(let j=y0;j<y1;j++){
            const cuts=[],y=(j+.5)/3
            for(let k=0;k<pts.length;k++){
                const [x0,a]=pts[k], [x1,b]=pts[(k+1)%pts.length]
                if((y<a)!=(y<b))cuts.push(Math.round(3*(x0+(x1-x0)*(y-a)/(b-a))))
            }
            cuts.sort((a,b)=>a-b)
            for(let k=0;k+1<cuts.length;k+=2){
                const left=Math.max(0,cuts[k]),right=Math.min(n,cuts[k+1])
                if(right>left)pix.fill(c,j*n+left,j*n+right)
            }
        }
    }
    const line=(x,y,u,t,w,c)=>{
        const s=.5*w/(Math.hypot(t-y,u-x)||1),a=(y-t)*s,b=(u-x)*s
        poly(c,[x+a,y+b],[u+a,t+b],[u-a,t-b],[x-a,y-b])
    }
    const words=(str,x,y,width,height,c,slant=0)=>{
        const w=width/(str.length*6-1),h=height/7
        for(let i=0;i<str.length;i++){
            const glyph=font[alphabet.indexOf(str[i])]
            if(!glyph)continue
            for(let row=0;row<7;row++)for(let col=0;col<5;col++)
                if(glyph[row]&(16>>col))
                    rect(x+(col+i*6)*w+slant*(1-row/6),y+h*row,w+.09,h+.08,c)
        }
    }
    const rule=(x,y,len,c)=>{
        for(let i=x;i<x+len;){
            const w=pick(1,12)
            rect(i,y,Math.min(w,x+len-i),1.38,c)
            i+=w+1.6
        }
    }
    const outline=(x,y,w,h,stroke,c)=>{
        rect(x,y,w,stroke,c);rect(x,y+h-stroke,w,stroke,c)
        rect(x,y,stroke,h,c);rect(x+w-stroke,y,stroke,h,c)
    }
    const rings=(x,y,r,c,bg)=>{
        circle(x,y,r,c);circle(x,y,r*.87,bg);circle(x,y,r*.73,c);circle(x,y,r*.61,bg)
    }
    const splines=(x,y,w,h,c)=>{
        range(6,i=>rule(x,y+i*h/6,w*(i===5?.59:1),c))
    }
    const harbour=(x,y,w,h)=>{
        rect(x,y,w,h,shadow)
        const horizon=y+h*.71
        const cx=x+w*[.68,.36,.41,.64][v],cy=horizon-h*.183
        circle(cx,cy,w*.208,light)
        range(9,i=>rect(x,cy+i*h/41,w,.65+i*.28,shadow))
        range(26,()=>{
            const y1=y+h*pick(.12,.67)
            rect(x+w*pick(.08,.71),y1,w*pick(.06,.16),pick(.48,1.21),accent)
        })
        for(let j=0;j<2;j++){
            let edge=x
            while(edge<x+w){
                const span=Math.min(w*pick(.027,.117),x+w-edge)
                const top=horizon-h*pick(.067,j?.18:.392)
                rect(edge,top,span,horizon-top,j?dark:ink)
                if(random()<.35)rect(edge+span*.4,top-6,.55,7,dark)
                for(let l=top+3;l<horizon;l+=3)
                    if(random()<.4)rect(edge+span*.22,l,span*.41,1,j?accent:light)
                edge+=span
            }
        }
        rect(x,horizon,w,h*.29,dark)
        range(70,()=>{
            const q=pick(-.17,.17),t=pick(.01,.267)
            rect(cx+w*q*(.63+t),horizon+t*h,pick(1,w*.10),pick(.38,1.4),Math.abs(q)<.07?light:accent)
        })
        const pole=x+w*(v%2?.8:.184)
        line(pole,y+h*.15,pole,horizon+h*.11,w*.024,dark)
        range(3,i=>{
            const k=y+h*(.24+i*.06)
            rect(pole-.084*w,k,.168*w,.016*h,dark)
            line(x,k-4,pole,k,.78,ink)
            line(pole,k,x+.5*w,k+8,.78,ink)
            line(x+.5*w,k+8,x+w,k+.27,.78,ink)
        })
        rect(pole-2.5,y+h*.153,5,2,scarlet)
    }
    const barcode=(x,y,w,h,c)=>{
        for(let i=0;i<w;i+=2)rect(x+i,y,pick(.5,1.49),h,c)
    }
    const portrait=()=>{
        // Ink-cut profile with a ceramic ear cup, asymmetric fringe,
        // hinged visor, pressure collar and embroidery on the shoulder.
        pix.fill(accent)
        circle(106,91,76,light)
        range(12,i=>line(0,147+i*5,155,0+i*5,1.3,dark))
        poly(ink,[0,112],[19,91],[27,36],[54,15],[107,11],[147,39],[140,52],[158,76],
            [143,77],[149,87],[141,104],[137,116],[111,122],[120,137],[179,154],[193,193],[0,193])
        poly(light,[86,40],[131,41],[139,55],[135,65],[152,74],[138,78],[143,87],[134,89],
            [137,94],[131,111],[110,114],[83,99],[79,74])
        poly(shadow,[83,58],[112,48],[96,78],[121,95],[112,112],[89,98],[76,66])
        poly(ink,[46,63],[48,29],[119,19],[145,42],[133,38],[143,54],[120,38],
            [126,61],[106,43],[109,69],[92,47],[79,86])
        poly(ice,[60,23],[101,19],[122,25],[100,24],[114,30],[95,27],[78,38],[85,26],[62,38])
        poly(dark,[42,53],[128,52],[140,56],[128,72],[59,84])
        poly(ice,[83,61],[134,55],[125,67],[86,78])
        line(101,61,97,73,3,bone);line(107,60,103,71,1,paper)
        line(125,87,139,85,2,ink);line(129,91,134,90,1,rust)
        circle(61,75,23,shadow);rings(61,75,19,light,dark)
        circle(61,75,9,accent)
        range(4,i=>rect(56,70+i*3,10,1,ink))
        poly(shadow,[1,151],[34,103],[77,93],[124,141],[104,143],[43,116],[41,129])
        poly(ice,[13,133],[34,101],[75,91],[100,111],[74,97],[35,111])
        line(126,107,149,133,5,dark)
        line(126,107,149,133,1,accent)
        rect(16,151,160,25,dark)
    }
    const roads=(c,d)=>{
        rect(0,0,192,192,paper)
        for(let j=0;j<9;j++)for(let i=0;i<9;i++){
            rect(i*23-4,j*23-4,pick(14,20),pick(15,20),random()<.37?0xbac2b4:0xd7ccb2)
        }
        line(-7,76,65,82,18,sky);line(63,82,118,125,18,sky);line(113,123,207,107,18,sky)
        for(const m of [9,1]){
            const col=m===9?bone:grey
            line(10,0,141,192,m,col);line(120,0,117,193,m,col);line(0,162,198,56,m,col)
        }
        const pts=[[12,130],[48,130],[48,65],[92,65],[118,42],[160,42],[160,73]]
        for(let i=1;i<pts.length;i++)line(...pts[i-1],...pts[i],4,c)
        pts.forEach(([x,y],i)=>{
            circle(x,y,i==6?7:4.4,d);circle(x,y,2.6,bone)
        })
    }
    const fish=(x,y,r)=>{
        const p=(c,...pts)=>poly(c,...pts.map(([x1,y1])=>[x+x1*r,y+y1*r]))
        p(dark,[-73,-23],[-46,-6],[-21,-20],[-15,-29],[8,-21],[35,-19],[64,-6],
            [71,2],[56,18],[1,23],[-26,15],[-46,5],[-72,24],[-66,0])
        p(ice,[-45,-3],[-9,-14],[24,-13],[33,-6],[23,13],[1,16],[-5,10],[-12,14])
        p(bone,[-35,3],[23,2],[20,14],[0,16])
        circle(x+49*r,y-4*r,r*5,paper);circle(x+50*r,y-4*r,r*3,black)
        line(x+49*r,y+9*r,x+68*r,y+4*r,r*2.7,paper)
        for(let i=0;i<5;i++)line(x+(i*8-14)*r,y-10*r,x+(i*8-6)*r,y+1*r,2*r,dark)
    }
    const blocks=(x,y,sx,sy,col)=>{
        // A chunky rounded casing with shallow cooling fins.
        rect(x+sx*.06,y+sy*.08,sx,sy,dark)
        rect(x,y,sx,sy,col)
        rect(x+.08*sx,y+sy*.08,sx*.84,sy*.7,dark)
        rect(x+.1*sx,y+sy*.1,sx*.8,sy*.65,teal)
        rect(x+.2*sx,y+sy*.21,sx*.52,sy*.42,black)
        range(4,i=>rect(x+.28*sx,y+(.27+i*.078)*sy,pick(.11,.35)*sx,.021*sy,green))
        range(6,i=>rect(x+(.12+i*.057)*sx,y+sy*.829,sx*.02,sy*.072,ink))
        rect(x+.68*sx,y+sy*.857,sx*.181,sy*.049,scarlet)
    }
    if(id<4){
        harbour(0,0,192,192)
        rect(11,10,94,14,dark)
        words(['SWITCHYARD','FERRY NORTH','WARD LINE','BREAKWATER'][v],15,13,84,8,bone)
        line(13,173,117,173,.9,light)
        words(['LAST TRAIN','TIDELINE','NIGHT POST','COASTAL'][v],14,159,78,11,bone)
        barcode(136,163,39,14,paper)
    } else if(id<8){
        // Two colour gallery screenprints.
        pix.fill(paper)
        if(v===0 || v===3) {
            circle(110,84,66,accent)
            range(7,j=>rect(32,96+j*7,150,1.4+j*.48,paper))
            poly(shadow,[0,153],[44,86],[57,103],[98,54],[180,151],[192,170],[0,178])
            poly(paper,[69,93],[98,53],[135,98],[107,82],[103,88],[95,75],[84,87])
            poly(dark,[0,171],[61,143],[119,153],[191,111],[192,192],[0,192])
            for(let i=0;i<27;i++){
                const x=pick(0,191),y=177-Math.max(0,(x-100)*.42),h=pick(10,62)
                poly(dark,[x-4,y],[x,y-h],[x+5,y])
            }
            words(v?'NORTH FACE':'BLACK PINE',12,16,72,7,dark)
        }else if(v===1){
            circle(99,98,72,accent)
            fish(97,84,.99)
            fish(84,120,.76)
            range(7,j=>line(0,181-j*6,192,146-j*6,1.3,j%3?light:dark))
            words('TWIN TIDES',30,23,81,8,dark)
        }else{
            // Prowling ink silhouette and bent tail.
            circle(89,88,68,sun)
            poly(ink,[64,62],[57,20],[85,44],[111,44],[136,21],[128,70],
                [120,91],[146,151],[140,169],[50,169],[43,126],[70,87])
            for(const x of [78,111]){
                oval(x,64,10,4.9,green);oval(x,64,1.9,4.9,black)
            }
            circle(153,138,25,ink);circle(159,135,18,paper)
            range(3,i=>line(85,75,29,70+i*7,1,paper))
            range(3,i=>line(106,75,154,70+i*7,1,paper))
            line(35,170,171,170,3,accent)
        }
        outline(4,4,184,184,6,bone)
    }else if(id<12){
        if(v%2===0)portrait()
        else{
            pix.fill(dark)
            circle(96,91,69,accent)
            range(13,i=>rect(10,77+7*i,171,.5+.26*i,shadow))
            // High speed courier, foreshortened bike and street lamps.
            for(let i=0;i<40;i++)line(0,152+i*5,192,8+i*5,pick(.34,1.43),shadow)
            for(const x of [40,142]){circle(x,122,29,ink);rings(x,122,21,ice,black)}
            poly(ink,[22,114],[57,78],[90,82],[115,70],[142,53],[169,83],[89,141])
            poly(light,[20,84],[83,87],[120,68],[106,90],[36,93])
            poly(accent,[61,108],[125,80],[95,121],[71,133])
            line(135,76,147,118,6,dark)
            poly(ink,[43,88],[77,48],[103,32],[120,51],[95,68],[92,89])
            circle(117,39,18,dark)
            poly(ice,[110,40],[133,32],[137,37],[110,45])
            line(107,46,136,41,2,paper)
            rect(0,152,192,40,dark)
        }
        words(['RED SHIFT','LAST RUN','ORBIT 5','DEAD HEAT'][v],14,155,157,19,light,6)
        rect(9,8,47,11,bone);words(v>1?'PLAY':'VIDEO',12,10,40,7,ink)
        barcode(142,10,32,9,light)
        range(3,i=>rule(39,179+i*2,119-i*7,paper))
    }else if(id<16){
        pix.fill(v===3?blue:accent)
        circle(87,99,65,light)
        range(7,i=>line(7+i*6,142,144+i*6,18,1.25,bone))
        if(v===0 || v===3) {
            // Cold can, keyline, pull tab and lightning stripe.
            rect(58,41,81,112,dark);oval(98.5,153,40.5,8,dark)
            rect(60,45,75,107,v?green:scarlet);oval(97.5,152,37.5,6,paper)
            oval(97.5,45,38.5,8,dark);oval(97.5,45,36.5,6,grey);oval(89,45,9,2,ink)
            rect(63,52,4,97,light)
            poly(bone,[114,51],[68,108],[94,102],[81,145],[127,85],[99,87])
            rect(62,87,71,17,dark);words(v?'ION':'VOLT',69,90,52,11,light,3)
            range(26,()=>circle(pick(68,130),pick(57,146),pick(.47,1.6),bone))
        }else if(v===1){
            oval(111,83,53,29,ink);oval(114,82,44,21,paper)
            poly(bone,[38,80],[142,80],[124,133],[64,133])
            oval(90,80,52,18,paper);oval(90,79,47,12,ink)
            range(5,j=>oval(89,103+j*3,42-j*1.45,1.7,teal))
            range(3,i=>line(73+i*14,67,92+i*15,43,3,bone))
            oval(92,139,67,7,ink)
        }else{
            range(6,i=>oval(97,126-11*i,56,13,[ink,paper,teal,sun,scarlet,ink][i]))
            oval(97,72,55,27,sun)
            rect(42,71,110,6,peach)
            range(32,()=>oval(pick(68,123),pick(50,72),1.7,.85,bone))
        }
        words(['VOLT','BREW','HOT BUN','ION'][v],16,12,133,20,bone,5)
        rect(9,160,174,23,dark)
        words(['CITRUS 330','OPEN 24 H','FAST LUNCH','ICE COLD'][v],19,165,152,12,bone)
    }else if(id<20){
        // Workshop safety and utility labels.
        pix.fill(v===0?sun:bone)
        outline(6,5,180,182,4,ink)
        rect(7,7,178,36,v===0?ink:scarlet)
        words(['DANGER','KEEP OUT','CAUTION','ISOLATE'][v],15,16,158,18,bone)
        poly(ink,[97,50],[154,141],[40,141])
        poly(sun,[97,60],[145,136],[49,136])
        if(v===0)poly(ink,[96,77],[115,77],[99,98],[112,98],[81,131],[92,106],[79,106])
        if(v===1){circle(96,102,19,black);circle(96,102,14,sun);line(80,103,111,103,6,black)}
        if(v===2){
            range(3,i=>poly(ink,[68+i*18,127],[86+i*10,96],[93+i*12,127]))
            range(3,i=>circle(88+8*i,87+random()*9,3,ink))
        }
        if(v===3){rect(78,104,37,23,ink);rings(97,99,13,ink,sun);circle(97,114,3,sun)}
        words(['440 V','NO ENTRY','SHARP','POWER'][v],23,151,147,17,ink)
        rule(41,174,108,ink)
    }else if(id<24){
        roads(v===0?teal:scarlet,ink)
        rect(0,0,192,25,dark);words(['FERRY LINE','BUS ROUTES','EVACUATE','NIGHT MAIL'][v],9,6,169,13,paper)
        rect(78,145,106,39,bone)
        for(let i=0;i<3;i++){
            rect(82,151+i*10,10,5,[teal,scarlet,blue][i])
            rule(99,152+i*10,75,dark)
        }
        outline(4,4,184,184,2,ink)
    }else if(id<28){
        pix.fill(paper)
        rect(0,0,192,34,v%2?ink:rust)
        words(['DUTY ROTA','DEPARTURES','BAY CHECK','WORK LIST'][v],11,9,166,16,bone)
        const lines=v===1?8:11
        for(let i=0;i<lines;i++){
            const y=42+i*(138/lines)
            if(i%2)rect(8,y,176,138/lines,0xcbc2ac)
            if(v===1) {
                words((i+10)+'.30',11,y+4,39,9,ink)
                words(['NORTH','WHARF','POST','YARD','PRESS','FERRY','DEPOT','NORTH'][i],57,y+4,74,9,ink)
                words('0'+(i%3+1),154,y+4,20,9,i%4?ink:scarlet)
            }else{
                rule(13,y+3,36,ink);rule(13,y+6,26,grey)
                for(let j=0;j<6;j++){
                    const x=58+j*21
                    if(random()>.67)line(x+1,y+3,x+8,y+8,2,rust)
                    else rule(x,y+5,13,teal)
                    rect(x-4,y,.8,14,grey)
                }
            }
            line(8,y,184,y,.62,slate)
        }
        circle(139,146,19,scarlet);circle(139,146,17,paper);circle(139,146,15,scarlet)
        words('OK',129,140,19,10,bone)
    }else if(id<32){
        pix.fill(v===3?bone:dark)
        if(v<2){
            // Blue-black film, vertebrae and exposure marks.
            outline(5,5,182,181,2,teal)
            words(v?'R':'L',14,16,14,20,paper)
            range(18,i=>rect(92+5*Math.sin(i*.34),16+i*8,10,6,sky))
            for(const k of [-1,1]){
                oval(96+k*33,87,21,52,black)
                for(let j=0;j<10;j++){
                    const y=45+j*10,w=27+Math.sin(j*.39)*17
                    line(96+k*6,y,96+k*w,y-12,3,ice)
                    line(96+k*w,y-12,96+k*(w+14),y-6,3,teal)
                    line(96+k*(w+13),y-6,96+k*(w+9),y+7,3,ice)
                }
                line(96,48,96+k*41,26,5,bone);line(96+k*41,26,96+k*56,29,4,sky)
            }
            barcode(13,160,75,12,ice);words('31.5',126,161,43,11,ice)
        }else{
            circle(96,79,62,v===3?teal:scarlet)
            rect(54,66,84,26,bone);rect(83,37,26,84,bone)
            rect(9,153,174,28,ink)
            words(v===3?'PHARMACY':'FIRST AID',16,158,159,16,bone)
        }
    }else if(id<36){
        // Distinct analogue camera snaps in a wide paper mount.
        pix.fill(bone)
        harbour(11,11,170,144)
        range(1+v,i=>{
            const x=96+(i-v*.5)*32,y=68+pick(0,29)
            circle(x,y,14,dark);oval(x+2,y+2,10,12,peach)
            poly(ink,[x-13,y+5],[x-12,y-10],[x-3,y-18],[x+12,y-13],[x+14,y-1],[x-1,y-6])
            line(x-7,y+2,x-3,y+2,1,ink);line(x+3,y+2,x+7,y+2,1,ink)
            poly(i%2?ink:accent,[x-20,155],[x-17,y+24],[x-8,y+13],[x+8,y+12],[x+19,y+24],[x+21,155])
            line(x-8,y+16,x,y+27,3,bone);line(x+8,y+16,x,y+27,3,bone)
        })
        words(['87.11','88.05','86.03','90.10'][v],106,166,64,12,rust)
        line(20,176,70,168,1,ink)
    }else if(id<40){
        pix.fill(v%2?slate:paper)
        const t=v%2?paper:ink
        words(['LOGIC 86','SYNTH FM','MICRO 8','HI FI'][v],11,11,146,21,t,6)
        range(13,j=>line(8,62+j*6,187,42+j*6,1.9,accent))
        if(v%2){
            rect(22,64,149,72,black)
            for(const x of [57,139]){rings(x,101,25,grey,dark);circle(x,101,11,accent)}
            rect(87,92,18,16,teal);rect(85,78,24,5,sun)
            range(11,j=>line(46+j*10,60,51+j*10,55,1,bone))
        }else{
            blocks(37,46,102,83,light)
            poly(grey,[30,134],[140,134],[157,149],[17,149])
            range(11,i=>rect(33+i*10,137,8,6,ink))
        }
        splines(12,160,126,22,t);barcode(143,161,35,19,t)
    }else if(id<44){
        pix.fill(v%2?paper:0xc7dbcb)
        circle(96,83,60,v%2?sun:bone)
        fish(96,87,1.08)
        for(let j=0;j<6;j++)range(8,i=>line(15+20*i,120+4*j,36+20*i,117+4*j,1.8,j%2?blue:teal))
        words(['WHARF','NORTH SEA','ICE HOUSE','DOCK 7'][v],14,13,159,22,dark,5)
        rect(10,148,172,32,dark)
        words(['MACKEREL','FRESH FISH','COLD STORE','NET WORKS'][v],16,155,161,17,bone)
    }else{
        pix.fill(v%2?paper:light)
        range(7,i=>rect(i*30-2,43,18,119,accent))
        rect(13,39,166,136,bone)
        words(['MENU','WASH','PRICES','RENTALS'][v],17,10,154,22,dark)
        const rows=[
            ['RICE','TOAST','NOODLES','TEA','COFFEE','SOUP'],['WASH','RINSE','SPIN','DRY','FOLD','PRESS'],
            ['BREAD','MILK','COFFEE','FRUIT','SOAP','CANS'],['VIDEO','TAPE','DISC','LATE','RETURN','DEPOSIT']
        ][v]
        rows.forEach((word,i)=>{
            const y=47+i*21
            words(word,21,y,word.length*11,11,ink)
            words(String(1+((i+v)%5))+'.50',128,y,39,11,rust)
            line(20,y+15,169,y+15,.77,grey)
        })
    }
    // Light print wear. Blue key ink has a tiny registration error. Maintain
    // a narrow gutter on the outside so adjacent images are safe at distance.
    const ox=id%2*tile,oy=(id>>1)%2*tile,base=Math.floor(id/4)*edge*edge
    for(let y=0;y<tile;y++)for(let x=0;x<tile;x++){
        let red=0,g=0,b=0
        for(let a=0;a<3;a++)for(let j=0;j<3;j++){
            const k=(y*3+j)*n+x*3+a,c=pix[k]
            red+=c>>16
            g+=c>>8&255
            b+=pix[k+(x>0?-1:0)]&255
        }
        const hatch=((x+y*2+id)%5===0?-6:0)+(y%71===0?7:0)
        const noise=random()<.006?32:random()<.01?-26:0
        const address=(base+(oy+y)*edge+ox+x)*3,p=(Math.floor(id/8)*tile*tile*8+y*tile*8+(id%8)*tile+x)*3
        for(const [k,c] of [red,g,b].entries()){
            result[address+k]=preview[p+k]=Math.max(0,Math.min(255,Math.round(c/9+hatch+noise)))
        }
    }
}
for(let i=0;i<sheets*4;i++)print(i)
const data=zlib.gzipSync(result,{level:9})
if(process.argv.includes('--check')){
    if(!zlib.gunzipSync(fs.readFileSync(output)).equals(result))throw Error('Stale interior prints')
}else fs.writeFileSync(output,data)
const thumb=process.argv.indexOf('--proof')
if(thumb>0)fs.writeFileSync(process.argv[thumb+1],Buffer.concat([Buffer.from('P6\n1536 1152\n255\n'),preview]))
console.log('48 original prints, '+data.length+' packed bytes')
