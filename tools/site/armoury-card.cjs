// Print with the same Lumen geometry, shader and typefaces as the workbench.
// Run after tools/site/armoury.cjs. For a proof, pass --out build/test.jpg
// and optionally a share code, rotation or scale with --build, --roll, --zoom.
'use strict'
const path=require('node:path')
const {pathToFileURL}=require('node:url')
const {parseArgs}=require('node:util')
const {chromium}=require('@playwright/test')
const folder=path.resolve(__dirname,'../../docs/armoury')
const defaults={
  out:path.join(folder,'counter.jpg'),
  build:'v1.39.53.14.15.18.20.86.88.90.91.93.0.0',
  turn:'4',roll:'24',zoom:'1.03',x:'813',y:'274'
}
const {values}=parseArgs({options:Object.fromEntries(
  Object.entries(defaults).map(([key,value])=>[key,{type:'string',default:value}]))})
for(const k of ['turn','roll','zoom','x','y']){
  values[k]=Number(values[k])
  if(!Number.isFinite(values[k]))throw Error('Expected a number for --'+k)
}

async function compose({build,turn,roll,zoom,x,y}){
  const design=window.bench.parse(build)
  if(!design||design.build.frame!==39)throw Error('Use a valid Lumen share code to match the social description.')
  document.body.innerHTML=`<style>
    body{width:1200px;height:630px;position:relative;overflow:hidden;isolation:isolate;background:#080e15}
    #stage{position:absolute;inset:0;height:630px;background-position:center}
    #stage:after{content:'';position:absolute;inset:0;background:linear-gradient(117deg,#02081b88,#26485900 86%),linear-gradient(0deg,#060f2177,transparent 37%)}
    #stage .grid{position:absolute;inset:0;background-image:radial-gradient(#c8ffea52 1px,transparent 1px);background-size:60px 60px;background-position:6px 0}
    .disc{position:absolute;top:46px;left:587px;width:502px;height:502px;border-radius:50%;border:2px solid #d8fcf765;
      background:repeating-linear-gradient(transparent 0px 4px,#05152743 4px 6px),linear-gradient(135deg,#4bccc05e,#fa337377 72%);
      box-shadow:0 0 100px #ff427536,inset 0 0 80px #9deffb16}
    .disc:before,.disc:after{position:absolute;content:'';inset:-13px;border-radius:50%;border:1px dashed #f9edf561}
    .disc:after{inset:71px;border-style:solid;border-color:#e2faf63d}
    .split{position:absolute;inset:0;clip-path:polygon(0 0,54% 0,38% 100%,0 100%);
      background:linear-gradient(102deg,#040b10ef 3%,#091217f5 37%,#0e272fca)}
    .stripe{position:absolute;left:546px;top:0;bottom:0;width:6px;background:#ff3369;transform:skewX(-17deg)}
    .mark{display:flex;position:absolute;left:58px;top:72px;align-items:center;gap:17px}
    .mark img{width:290px}.mark img:first-child{width:58px}
    .headline{position:absolute;left:53px;top:173px;font:400 142px/.99 Anton;letter-spacing:-1.2px}
    .headline span{display:block;font-size:122px;letter-spacing:-2.4px;margin-top:12px}
    .caption{position:absolute;left:60px;top:508px;font-size:23px;letter-spacing:.07em}
    .caption b{color:var(--hot);margin:0 7px}
    #object{position:absolute;left:0;top:0;width:832px;height:492px;transform-origin:center;
      transform:translate(${x-416}px,${y-246}px) rotate(${roll}deg)}
    #object canvas{width:100%;height:100%;filter:drop-shadow(0 1px 0 #baedd4af) drop-shadow(1px 16px 9px #03041691)}
    .registration{position:absolute;inset:31px 30px 31px 590px}
    .registration .cross{width:22px;height:22px;border-color:#cdf1eb94}
    .code{position:absolute;right:81px;bottom:39px;display:flex;align-items:center;gap:13px;font-size:18px;color:var(--paper)}
    .code i{display:block;width:44px;height:12px;background:repeating-linear-gradient(109deg,var(--hot) 0 5px,transparent 5px 9px)}
    </style>
    <div id="stage"><div class="grid"></div><div class="disc"></div></div>
    <div class="split"></div><div class="stripe"></div>
    <div class="mark"><img src="../media/mark.svg"><img src="../media/wordmark.svg"></div>
    <div class="headline">3D<span>ARMOURY</span></div>
    <div class="term caption">Build <b>/</b> Test <b>/</b> Share</div>
    <div class="registration"><i class="cross tr"></i><i class="cross br"></i></div>
    <div class="term code"><i></i>039 &nbsp; / &nbsp; LUMEN</div>
    <div id="object" class="clean"><div class="still"></div><canvas></canvas><svg class="leads"></svg></div>`
  const panel=document.getElementById('object')
  const rig=window.DCModel(panel,()=>{})
  await rig.display(design.build,-2)
  if(panel.dataset.source!=='mesh')throw Error('Build the armoury data and enable WebGL to print this card.')
  rig.turn(turn)
  rig.scale(zoom)
  await Promise.all([...document.images].map(i=>i.decode()))
  await document.fonts.ready
  await new Promise(resolve=>requestAnimationFrame(()=>requestAnimationFrame(resolve)))
}

async function print(){
  const browser=await chromium.launch({args:['--enable-unsafe-swiftshader','--use-angle=swiftshader']})
  try{
    const page=await browser.newPage({viewport:{width:1200,height:630},deviceScaleFactor:2,reducedMotion:'reduce'})
    // Load the real styles and viewer without the interactive page controller.
    await page.route('**/bench.js*',route=>route.fulfill({contentType:'text/javascript',body:''}))
    await page.goto(pathToFileURL(path.join(folder,'index.html')).href)
    await page.evaluate(compose,values)
    await page.screenshot({type:'jpeg',path:values.out,quality:95,scale:'css'})
    console.log(values.out)
  }finally{await browser.close()}
}
print().catch(e=>{console.error(e);process.exitCode=1})
