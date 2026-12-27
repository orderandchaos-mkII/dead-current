// Reproduce the cast sheet from the inspected frames without loading a video.
const fs = require('node:fs');
const {execFileSync} = require('node:child_process');
const path = require('node:path');
const {pathToFileURL} = require('node:url');
const {chromium} = require('../../site/node_modules/playwright');

const root = path.resolve(__dirname, '../../..');
const notes = path.resolve(root, process.argv[2] || 'captures/local/turntables/final', 'notes');
const tsv = name => fs.readFileSync(path.join(notes, name + '.tsv'), 'utf8')
    .trim().split('\n').map(row => row.split('\t'));
const url = name => pathToFileURL(path.join(notes, name)).href;
const use = {
    rasp:'Challenge', venin:'Walk', halo:'Listen', canker:'Chase', choir:'Hunt',
    undertide:'Stalk', caller:'Signal lock', listener:'Investigate', hart:'Walk',
    porter:'Threat', bell:'Walk', moth:'Threat', toll:'Walk', negative:'Threat', kiln:'Pursuit',
    warden:'Sprint', constable:'Creep', 'marsh-patrol':'Search', courier:'Walk',
    lamplighter:'Creep', 'mire-runner':'Sprint', switchback:'Idle', linekeeper:'Walk'
};
const cast = tsv('roster').map(([slug,name,group,tint,count], i) => {
    const cues = tsv(slug).slice(1);
    const j = cues.findIndex(([,title]) => title === use[slug]);
    if (j < 0) throw Error('Unknown pose for ' + slug);
    const f = Math.floor((Number(cues[j][0])+Number(cues[j+1]?.[0] ?? count))/2);
    const image = url('checks/' + slug + '/' + String(f).padStart(4,'0') + '.jpg');
    return {name, image, group, id: String(i+1).padStart(2,'0')};
});

(async()=>{
    const browser = await chromium.launch(process.env.CHROME ? {channel:'chrome'} : {});
    try {
        const page = await browser.newPage({viewport:{width:2400,height:1700}});
        await page.goto(url('../index.html')+'#rasp');
        const groups = ['Horrors','Militia','Raiders'];
        const escape = text => text.replaceAll('&','&amp;').replaceAll('<','&lt;');
        const html = `<!DOCTYPE html><meta charset="utf-8"><style>
        @font-face{font-family:Cast;src:url('${url('assets/bold.woff2')}')}
        body{background:#10121b;color:#faf4e9;margin:0;padding:50px 54px 16px;font:30px Cast,sans-serif}
        header,section,aside,figcaption{display:flex;align-items:center}
        header{gap:23px;border-bottom:3px solid #343544;padding-bottom:36px;margin-bottom:26px}
        header img{height:68px}
        header img+img{height:51px}
        header b{font:57px Cast;letter-spacing:-2px;margin-left:26px}
        aside{font:700 25px monospace;color:#979cae;gap:23px;margin-left:auto}
        i{display:block;width:18px;height:18px;border-radius:50%;background:#ff436a}
        section{gap:10px;margin-bottom:5px;align-items:stretch}
        .group{display:flex;align-items:center;justify-content:center;writing-mode:vertical-rl;transform:rotate(180deg);
          font:700 27px monospace;text-transform:uppercase;letter-spacing:6px;width:63px}
        .group span{color:#f5f3e7}
        .grid{display:grid;flex:1;grid-template-columns:repeat(5,1fr);gap:0 12px}
        .Militia{grid-template-columns:repeat(3,1fr)}
        figure{margin:0;min-width:0}
        .pic{width:100%;height:425px;position:relative;overflow:hidden}
        .pic img{height:126%;position:absolute;top:-12%;left:50%;transform:translateX(-75%)}
        .Militia img{transform:translateX(-50%)}
        figcaption{height:72px;gap:20px;letter-spacing:-.6px;padding-bottom:11px}
        figcaption b{font:700 22px monospace;color:#9da4b8}
        </style>
        <header><img src="${url('assets/mark.svg')}"><img src="${url('assets/wordmark.svg')}"><b>Cast studies</b>
          <aside><i></i> FIELD ARCHIVE &nbsp; / &nbsp; 23 MODELS &nbsp; / &nbsp; 07:42</aside></header>
        ${groups.map((group, i) => `<section>
        <div class="group" style="border-right:6px solid ${['#ff436a','#68e1c8','#b6ee48'][i]}"><span>${group}</span></div>
        <div class="grid ${group}">${cast.filter(c=>c.group===group).map(c=>`
          <figure><div class="pic"><img src="${c.image}"></div>
          <figcaption><b>${c.id}</b>${escape(c.name)}</figcaption></figure>`).join('')}</div></section>`).join('')}`;
        await page.setContent(html);
        await page.evaluate(async () => {
            await Promise.all([...document.images].map(p=>p.decode()));
            await document.fonts.ready;
            for(const el of document.querySelectorAll('figcaption,header'))
                if(el.scrollWidth>el.clientWidth)throw Error('Caption overflow');
        });
        const frame=await page.screenshot({type:'png',fullPage:true});
        execFileSync('cwebp',['-quiet','-q','93','-sharp_yuv','-o',path.join(root,'captures/Cast-Studies.webp'),'-'],{input:frame});
    } finally {await browser.close()}
})().catch(err=>{console.error(err);process.exitCode=1});
