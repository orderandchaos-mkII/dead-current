// Compose the social card from the published plan and the Highcross concourse photograph.
'use strict'
const path=require('node:path')
const {chromium}=require('@playwright/test')
const folder=path.resolve(__dirname,'../../docs/atlas')
;(async()=>{
  const browser=await chromium.launch()
  try{
    const page=await browser.newPage({viewport:{width:1200,height:630}})
    await page.goto(require('node:url').pathToFileURL(path.join(folder,'index.html')).href)
    await page.waitForSelector('#stage canvas')
    await page.evaluate(()=>{
      document.body.innerHTML=`<style>
      body{display:block;position:relative;background:#060e14;color:#f9f6e7}
      #behind,#picture{position:absolute;inset:0;width:100%;height:100%;object-fit:cover}
      #behind{opacity:.45;filter:saturate(1.25)}
      #picture{left:245px;width:1120px;max-width:none;clip-path:polygon(38% 0,100% 0,100% 100%,22% 100%)}
      #line{position:absolute;inset:0;background:#fe326c;clip-path:polygon(55.4% 0,56.1% 0,41.2% 100%,40.5% 100%)}
      #shade{position:absolute;inset:0;background:linear-gradient(100deg,#040d13c2,transparent 57%)}
      section{position:absolute;left:58px;top:86px} header,footer{display:flex;align-items:center;gap:17px}
      header img{width:290px} header img:first-child{width:58px}
      h1{font:400 163px/.98 Anton;margin:38px 0 36px;letter-spacing:-2px}
      footer{font:700 23px Mono;letter-spacing:1px;color:#8cffe0} footer b{color:#ff4275}
      </style>
      <img id="behind" src="tiles/H-plan.webp"><img id="picture" src="views/H-feature27.webp">
      <div id="shade"></div><div id="line"></div>
      <section><header><img src="../media/mark.svg"><img src="../media/wordmark.svg"></header>
      <h1>FIELD<br>ATLAS</h1><footer>TWO DISTRICTS <b>/</b> 1991</footer></section>`
    })
    await page.evaluate(async()=>{await Promise.all([...document.images].map(img=>img.decode()));await document.fonts.ready})
    await page.screenshot({type:'jpeg',path:path.join(folder,'atlas.jpg'),quality:94})
  }finally{await browser.close()}
})().catch(e=>{console.error(e);process.exitCode=1})
