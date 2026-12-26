// Original overlays for the film edits. Rasterise the game's own lettering
// and type on a transparent stage. Everything required is in the repository.
'use strict'
const { chromium }=require('../../site/node_modules/playwright')
const fs=require('node:fs')
const path=require('node:path')
const root=path.resolve(__dirname,'../../..'), scratch=path.join(root,'build/field-notes/cards')
const data=(file,mime)=>'data:'+mime+';base64,'+fs.readFileSync(file).toString('base64')
const font=file=>data(path.join(root,'docs/fonts/'+file+'.ttf'),'font/ttf')
const brand=data(path.join(root,'docs/media/title.svg'),'image/svg+xml')
const places=['Switchyard','Breakwater','Meridian Ward','Highcross','Blackpine Works']
const slug=name=>name.replaceAll(' ','-')
const css=`
    @font-face{font-family:Headline;src:url(${font('Anton-Regular')})}
    @font-face{font-family:Signal;src:url(${font('OverpassMono-Bold')})}
    *{box-sizing:border-box}
    html,body{margin:0;width:100%;height:100%;overflow:hidden}
    body{position:relative;color:#faf6e5;font-family:Signal,sans-serif}
    h1,h2,p{padding:0;margin:0;font-weight:400}
    .gloom{position:absolute;inset:0;background:radial-gradient(ellipse 78% 55% at left bottom,#02090ee0,transparent)}
    h1{display:inline-block;font:400 120px/1.16 Headline;letter-spacing:.006em;text-transform:uppercase;
       transform:skewX(-7deg);text-shadow:-2px 1px #18a89f,2.5px 1.5px #df1247,0 3px 13px #02091480}
    aside{display:flex;align-items:center;gap:18px;letter-spacing:.115em;font-size:25px;color:#82f6d8;margin-bottom:13px}
    aside i{display:block;background:#ff215b;width:58px;height:23px;transform:skewX(-16deg);
      clip-path:polygon(0 0,24% 0,24% 100%,38% 100%,38% 0,62% 0,62% 100%,76% 100%,76% 0,100% 0,100% 100%,0 100%)}
    section{position:absolute;bottom:94px;left:111px}
    aside span{color:#f7f2e3;opacity:.86}
    .end{position:absolute;inset:0;display:grid;place-content:center;text-align:center}
    .end img{width:845px;filter:drop-shadow(0 6px 21px #0109179e)}
    .end p{letter-spacing:.17em;font:400 32px/1.2 Signal;color:#f7f3df;margin-top:38px}
    .end p::before,.end p::after{content:"";background:#ff255d;display:inline-block;width:38px;height:7px;vertical-align:middle;margin:0 19px}
    .label {position:absolute;inset:0;background:radial-gradient(ellipse 55% 31% at 6% 92%,#01080dda,transparent)}
    .label section{bottom:106px;left:94px}
    .label h1{font-size:91px}
    .label aside{margin-bottom:9px;font-size:24px;letter-spacing:.07em}
    .label aside i{width:45px;height:19px}
    .titleTall{position:absolute;inset:0;background:linear-gradient(180deg,#020810b3 0%,transparent 31%)}
    .titleTall section{inset:209px auto auto 76px;}
    .titleTall h1{font-size:102px}
    .titleTall aside{font-size:28px}
    .fitting-top,.fitting-bottom{position:absolute;left:0;right:0;background:#071014;color:#ece9d8;display:flex;
        align-items:center;justify-content:center}
    .fitting-top{top:0;height:224px;box-shadow:0 3px #366868}
    .fitting-top img{width:274px}
    .fitting-bottom{bottom:0;height:374px;box-shadow:0 -3px #366868;align-items:flex-start;padding-top:57px}
    .fitting-bottom aside{font-size:36px;color:#85eed7}
    .placard{position:absolute;inset:0;display:grid;place-content:center;
        background:radial-gradient(ellipse 60% 65% at center,#02050ca8,transparent)}
    .placard h1{line-height:1.03;text-align:center;font-size:155px}
    .placard aside{margin:22px auto 0;font-size:34px;letter-spacing:.19em;text-shadow:1px 1px 7px #000}
    .placard b{color:#ff255d;margin:0 6px 0 2px}
    .v9 h1{font-size:146px}
    .v9 aside{font-size:32px}
    .weather{position:absolute;bottom:64px;display:flex;gap:14px;align-items:center;
      background:#081017ea;padding:11px 20px 12px;font-size:28px;letter-spacing:.1em}
    .weather svg{width:34px;height:34px;stroke:currentColor;stroke-width:3.4;fill:none}
    .wet{left:64px;color:#79ffe3;border-left:6px solid currentColor}
    .dry{right:64px;color:#ffcd8a;border-right:6px solid currentColor}
    .black{position:absolute;inset:0;background:radial-gradient(ellipse closest-side,#02070ec7,#04070c75)}
`
async function make(){
    fs.mkdirSync(scratch,{recursive:true})
    const browser=await chromium.launch({headless:true})
    const page=await browser.newPage()
    async function draw(name,html,w=1920,h=1080){
        await page.setViewportSize({width:w,height:h})
        await page.setContent('<!doctype html><meta charset="utf-8"><style>'+css+'</style>'+html)
        await page.evaluate(async()=>{await document.fonts.ready;await Promise.all([...document.images].map(i=>i.decode()))})
        if(name.startsWith('layer-') && !await page.evaluate(()=>[...document.querySelectorAll('canvas')].every(
            c=>c.getContext('2d').getImageData(1,1,1,1).data[3]===255)))throw new Error("Blank film plate")
        await page.screenshot({omitBackground:true,path:path.join(scratch,name+'.png')})
    }
    try{
        await require('./layers.cjs')(draw,root)
        if(process.argv.includes('--layers'))return
        for(const [i,place] of places.entries()){
            await draw(slug(place),`<div class="gloom"></div><section>
              <aside><i></i><span>DEAD CURRENT</span> / DISTRICT 0${i+1}</aside>
              <h1>${place}</h1></section>`)
        }
        await draw('Rain','<div class="weather wet"><svg viewBox="0 0 36 36"><path d="M10 4L3 18 M22 4L8 32 M34 4L20 32 M35 20L29 32"/></svg>RAIN</div>')
        await draw('Dry','<div class="weather dry">DRY<svg viewBox="0 0 36 36"><circle cx="18" cy="18" r="9"/><path d="M1 18H5 M31 18H35 M18 1V5 M18 31V35 M6 6L9 9 M27 27L30 30 M6 30L9 27 M27 9L30 6"/></svg></div>')
        await draw('wardrobe','<div class="fitting-top"><img alt="" src="'+brand+
            '"></div><div class="fitting-bottom"><aside><i></i>RAIDER CUSTOMISATION</aside></div>',1080,1920)
        const labels=[
            ['listener','FIELD ARCHIVE','The Listener'],
            ['bell','FIELD ARCHIVE','Night Bell'],
            ['ox','FIELD ARCHIVE','Kiln Ox'],
            ['tide','FIELD ARCHIVE','The Undertide'],
            ['raider','CHARACTER EDITOR','Field Kit'],
            ['look','PERSONAL STYLE','Relay Mantle'],
            ['load','RAID EQUIPMENT','Loadout'],
            ['start','KESTREL','Five districts'],
        ]
        for(const [id,top,headline] of labels)for(const portrait of [false,true]){
            const stem=portrait?'v-'+id:id
            await draw(stem,'<div class="'+(portrait?'titleTall':'label')+'"><section><aside><i></i>'+top+
                '</aside><h1>'+headline+'</h1></section></div>',portrait?1080:1920,portrait?1920:1080)
        }
        for(const tall of [false,true]){
            await draw(tall?'v-four':'four','<div class="placard '+(tall?'v9':'')+'"><h1>FOUR'+
                (tall?'<br>':' ')+'SECONDS</h1><aside>UNTIL IT OPENS</aside></div>',tall?1080:1920,tall?1920:1080)
        }
        for(const [id,w,h] of [['end',1920,1080],['short',1080,1920]]){
            await draw(id,`<div class="black"></div><div class="end"><img src="${brand}">
                <p>EXTRACTION SHOOTER</p></div>`,w,h)
        }
    } finally {await browser.close()}
}
make().catch(error=>{console.error(error);process.exitCode=1})
