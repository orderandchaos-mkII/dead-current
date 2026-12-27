// Lay out the title, covers and contact prints directly from approved frames.
'use strict'
const {chromium}=require('../../site/node_modules/playwright')
const fs=require('node:fs')
const path=require('node:path')
const {pathToFileURL}=require('node:url')
const root=path.resolve(__dirname,'../../..')
const work=path.join(root,'build/field-notes')
const pack=path.join(root,'captures/local/Dead-Current-Media-Pack')
const {movies,photos}=JSON.parse(fs.readFileSync(path.join(work,'catalog.json'),'utf8'))
const file=name=>pathToFileURL(path.join(pack,name)).href
const css=`
@font-face{font-family:Display;src:url("${file('Guide/Fonts/Anton-Regular.ttf')}")}
@font-face{font-family:Mono;src:url("${file('Guide/Fonts/OverpassMono-Bold.ttf')}")}
@font-face{font-family:Grotesk;src:url("${file('Guide/Fonts/space-grotesk-bold-latin.24928473.woff2')}")}
*{box-sizing:border-box}
body{position:relative;margin:0;width:100vw;height:100vh;overflow:hidden;color:#f4f5ea;font-family:Mono,monospace}
h1,h2,p,figure,figcaption{margin:0}
img{display:block}
.logo{display:block;width:100%;height:100%}
.cover{background-color:#050a15}
.full{position:absolute;inset:0;width:100%;height:100%;object-fit:cover}
.shade{position:absolute;inset:0;background:linear-gradient(85deg,#02061cf0 0%,#070d24a1 19%,transparent 45%),
  linear-gradient(6deg,#030520bb 0%,transparent 44%)}
.art{position:absolute;bottom:13%;width:34%;left:6%}
.art img{width:100%;filter:drop-shadow(3px 6px 8px #060119bd)}
.art span{display:flex;align-items:center;justify-content:center;gap:1.1vw;font:1.25vw/1 Mono;
    margin:1.5vw 0 0;letter-spacing:.16em;color:#f4f6ed;text-shadow:1px 2px 4px #030b1a}
.art span:before,.art span:after{content:'';width:2vw;height:.41vw;transform:skewX(-15deg);background:#ff275f}
.story .art{width:75%;left:12.5%;bottom:12%}
.story .art span{font-size:2.83vw;margin:3vw 0 0;gap:2.6vw}
.story .art span:before,.story .art span:after{width:4vw;height:.92vw}
.story .shade{background:linear-gradient(0deg,#030718e6 0%,#03091fb0 18%,transparent 42%)}
.board{background:#0a141c;padding:46px 54px 0}
header,footer,figcaption{display:flex;align-items:center;gap:24px}
header{height:100px;margin-bottom:37px}
header img{width:160px;margin-right:20px}
header h1{font:69px/1.16 Display;text-transform:uppercase;letter-spacing:.013em;transform:skewX(-6deg)}
header b{display:block;background:#ff3369;width:11px;height:67px;transform:skewX(-11deg);margin-right:4px}
header small{margin-left:auto;letter-spacing:.09em;text-transform:uppercase;font:25px/1.2 Mono;color:#73f1d6}
main{display:grid;gap:26px 20px}
figure{min-width:0}
.frame{background:#050b11;width:100%;aspect-ratio:16/9;object-fit:cover}
.vertical{background:#101f2b;object-fit:contain}
figcaption{gap:13px;padding-top:12px;font:23px/1.1 Grotesk;white-space:nowrap}
figcaption b{font:19px/1.1 Mono;color:#7cefd6}
figcaption i{font:17px/1.1 Mono;color:#c7dedf;margin-left:auto;white-space:nowrap}
footer{justify-content:space-between;padding-top:14px;border-top:2px solid #48636a;margin-top:38px;font:19px/1.1 Mono;
  text-transform:uppercase;letter-spacing:.08em;color:#a7c6cd}
footer span:first-child{color:#f7f4e6}
`
async function main(){
    const browser=await chromium.launch({headless:true})
    const stage=path.join(work,'print.html')
    try{
        const page=await browser.newPage({deviceScaleFactor:1})
        async function print(name,width,height,kind,html){
            const dest=path.join(pack,name)
            fs.mkdirSync(path.dirname(dest),{recursive:true})
            fs.writeFileSync(stage,`<!doctype html><meta charset="utf-8"><style>${css}</style><body class="${kind}">${html}</body>`)
            await page.setViewportSize({width,height})
            await page.goto(pathToFileURL(stage).href)
            const bad=await page.evaluate(async()=>{
                await document.fonts.ready
                await Promise.all([...document.images].map(image=>image.decode()))
                const all=document.querySelectorAll('figure,header,footer,figcaption,.art')
                return [...all].filter(i=>i.scrollWidth>i.clientWidth+1 || i.getBoundingClientRect().bottom>innerHeight)
                               .map(i=>i.textContent)
            })
            if(bad.length)throw Error('Overflow in '+name+' '+bad.join(', '))
            const options=name.endsWith('.png')?{omitBackground:true}:{quality:94}
            await page.screenshot({path:dest,...options})
            console.log(name,width,height)
        }
        const wordmark=`<img class="logo" src="${file('Brand/Dead-Current.svg')}" alt="">`
        await print('Brand/Dead-Current.png',2208,1024,'transparent',wordmark)
        for(const [name,width,height] of [['Key-Art',1920,1080],['Share',1200,630],['Story',1080,1920]]){
            const vertical=height>width
            const source=vertical?pathToFileURL(path.join(work,'checks/Cover/000594.png')).href:
                    file('Screenshots/Horrors/Arc-Light.png')
            await print('Brand/'+name+'.jpg',width,height,vertical?'cover story':'cover',`
                <img src="${source}" class="full" alt=""><div class="shade"></div>
                <section class="art">${wordmark}<span>AN EXTRACTION SHOOTER</span></section>`)
        }
        function select(...sections){return photos.filter(i=>sections.includes(i.section))}
        const boards=[
          ['Places','Highcross and Blackpine Works',select('Places'),6],
          ['Raids','Raids & skirmishes',select('Raids','Skirmishes'),3],
          ['Horrors','Horrors',select('Horrors'),4],
          ['Raider','Raider customisation',select('Raider'),3],
          ['Films','Films & clips',movies,5],
        ]
        for(const [index,[name,title,items,cols]] of boards.entries()){
            const kind=items===movies?'films':'screenshots', rows=Math.ceil(items.length/cols)
            const w=cols===3?608:cols===4?512:432, h=w*9/16
            const cells=items.map(i=>`<figure>
                <img src="${file(i.thumb)}" class="frame${i.section==='Vertical'?' vertical':''}" alt="">
                <figcaption><b>${i.id}</b>${i.title}<i>${kind==='films'?i.duration:i.area}</i></figcaption></figure>`)
            const content=`<header><img src="${file('Brand/Dead-Current.svg')}" alt="">
                  <b></b><h1>${title}</h1><small>${items.length} ${kind} &nbsp; / &nbsp; 0${index+1}</small></header>
                <main style="grid-template-columns:repeat(${cols},1fr)">${cells.join('')}</main>
                <footer><span>Dead Current &nbsp; / &nbsp; Kestrel, 1991</span>
                 <span>${kind==='films'?'MP4 &nbsp; / &nbsp; 30 FPS':'PNG &nbsp; / &nbsp; 2560 × 1440'} &nbsp; • &nbsp; Guide / Shot-List.csv</span></footer>`
            const height=Math.ceil(183+rows*(h+37.3)+(rows-1)*26+113)
            await print('Contact-Sheets/'+name+'.jpg',108+cols*w+20*(cols-1),height,'board',content)
        }
    }finally{
        fs.rmSync(stage,{force:true})
        await browser.close()
    }
}
main().catch(error=>{console.error(error);process.exitCode=1})
