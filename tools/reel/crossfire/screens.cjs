// Print the actual Pages atlas & workbench offline. The in-memory hooks expose
// their camera positions for a continuous move without recording network stalls.
const fs=require('node:fs'),path=require('node:path');
const {chromium}=require('../../site/node_modules/playwright');
const root=path.resolve(__dirname,'../../../docs');
const base='https://preview.test/dead-current/';
const dir=path.resolve(root,'../captures/local/crossfire/negative');
const which=process.argv[2]||'both',step=Number(process.argv[3]||1);
if(!['both','atlas','bench'].includes(which)||!Number.isInteger(step)||step<1)
  throw new Error("Expected both, atlas or bench and a positive frame step");
const ramp=(t,a,b)=>Math.min(1,Math.max(0,(t-a)/(b-a)));
const ease=(t,a,b)=>{const q=ramp(t,a,b);return q*q*(3-2*q)};
const lerp=(a,b,q)=>a+(b-a)*q;
async function serve(r){
  const u=new URL(r.request().url());
  if(!u.href.startsWith(base))return r.abort();
  const p=path.resolve(root,u.pathname.slice('/dead-current/'.length));
  if(!p.startsWith(root+path.sep)||!fs.existsSync(p))return r.fulfill({status:404,body:''});
  const contentType={'.webp':'image/webp','.bin':'application/octet-stream','.woff2':'font/woff2'}[path.extname(p)];
  if(p.endsWith('/atlas/map.js')){
    const code=fs.readFileSync(p,'utf8').replace('observer.observe(clip)',[
      'window.camera=(x,y,z,pin)=>{',
      ' if(pin && last?.id!==pin) choose(points[pin],[],false)',
      ' cx=x;cz=y;zoom=z;constrain();motion=false;render()',
      '};window.ready=async()=>Promise.all([...imageStore.values()].map(i=>i.decode()));',
      'observer.observe(clip)'].join('\n'));
    return r.fulfill({body:code,contentType:'application/javascript'});
  }
  if(p.endsWith('/armoury/model.js')){
    const code=fs.readFileSync(p,'utf8').replace('function draw(now){',[
      'window.isRig=id=>loaded===id&&assembly.length>0;',
      'window.rigCamera=(s,t,z,d)=>{spin=s;tilt=t;zoom=z;split=open=d;request()};',
      'function draw(now){'].join('\n'));
    return r.fulfill({body:code,contentType:'application/javascript'});
  }
  return r.fulfill({path:p,contentType});
}
const tick=p=>p.evaluate(()=>new Promise(ok=>requestAnimationFrame(()=>requestAnimationFrame(()=>ok()))));
async function print(p,s,i){
  const folder=path.join(dir,s);
  fs.mkdirSync(folder,{recursive:true});
  const target=path.join(folder,String(i).padStart(4,'0')+'.png');
  await p.screenshot({path:target,timeout:30000});
  if(!(i%12))console.log(s,i);
}
async function shoot(browser,atlas){
  const p=await browser.newPage({viewport:atlas?{width:1536,height:864}:{width:1920,height:1080},deviceScaleFactor:atlas?1.25:1});
  const errors=[];
  p.on('pageerror',e=>{errors.push(e);console.error(e)});
  await p.route('**/*',serve);
  await p.goto(base+(atlas?'atlas/index.html?district=K&layers=place,camera,patrol,start,exit':'armoury/index.html'),{waitUntil:'networkidle'});
  await p.addStyleTag({content:'*{animation:none!important;transition:none!important;scroll-behavior:auto!important;caret-color:transparent!important}'});
  await p.evaluate(()=>document.fonts.ready);
  if(atlas){
    await p.waitForFunction(()=>window.camera!==undefined);
    const deck=async(i,x,y,z,pin)=>{
      await p.evaluate(args=>window.camera(...args),[x,y,z,pin]);
      await tick(p);await p.evaluate(()=>window.ready());await tick(p);
      if(i>=0)await print(p,'atlas',i);
    };
    // Bring the tiles into memory before the dolly.
    await deck(-1,206,172,3.5);
    for(let i=0;i<120;i+=step){
      const e=ease(i,8,83);
      await deck(i,lerp(500,209,e),lerp(275,159,e),1+2.58*e+.37*ease(i,83,123),i>=66?'K01-front':null);
    }
  }else{
    await p.locator('#frames [data-frame="72"]').click();
    await p.waitForFunction(()=>window.isRig?.(72));
    await p.locator('#reset').click();
    await p.waitForFunction(()=>document.querySelector('#notice')?.hidden!==false);
    await tick(p);
    const op=async(s,id)=>{
      await p.evaluate(([slot,k])=>{
        const select=s=>{let el=document.querySelector(s);if(!el||el.disabled)throw new Error(s);el.click()};
        select('#sockets [data-slot="'+slot+'"]');select('#parts [data-part="'+k+'"]');
      },[s,id]);
      await tick(p);
    };
    console.log('start',p.url());
    let done=0;
    const change=[[12,9,105],[24,6,89],[36,3,85],[48,4,86],[60,0,13]];
    for(let i=0;i<144;i+=step){
      while(done<change.length && i>=change[done][0]){
        const [at,s,k]=change[done++];await op(s,k);console.log(at,p.url());
      }
      if(i>=72&&await p.locator('#solo').getAttribute('aria-pressed')!=='true')await p.locator('#solo').click();
      const phase=ease(i,65,143);
      const spin=i<72 ? 6+21*ease(i,0,70) : -38+96*phase;
      const parts=ease(i,72,93)*(1-ease(i,108,132));
      await p.evaluate(args=>window.rigCamera(...args),[spin,11-17*ease(i,69,113)+12*ease(i,113,143),i<72?1.07:.91-.12*parts+.112*ease(i,125,143),parts]);
      await tick(p);
      await print(p,'bench',i);
    }
  }
  if(errors.length)throw errors[0];
  await p.close();
}
(async()=>{
  const browser=await chromium.launch({headless:true,args:['--enable-unsafe-swiftshader']});
  try{
    if(which!=='bench')await shoot(browser,true);
    if(which!=='atlas')await shoot(browser,false);
  }finally{await browser.close()}
})().catch(e=>{console.error(e);process.exitCode=1});
