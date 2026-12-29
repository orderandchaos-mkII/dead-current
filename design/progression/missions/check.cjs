// Validate the proposals against game exports. Pass --browser to test local file use.
'use strict';
const path=require('node:path'),fs=require('node:fs'),assert=require('node:assert/strict');
const root=path.resolve(__dirname,'../../..');
const results=process.env.FIELDWORK_OUT||path.join(root,'captures/local/research');
global.window={};
for(const key of ['catalogue','atlas/data-H','atlas/data-P','atlas/contracts'])
  require(path.join(root,'docs',key+'.js'));
for(const key of ['briefs','census','model'])require('./'+key+'.js');
const {Fieldwork:b,Census:c,DCData:k}=window;
assert.equal(b.families.length,18);
assert.equal(b.jobs.length,72);
assert.equal(new Set(b.jobs.map(j=>j.name)).size,72);
assert.equal(new Set(b.jobs.map(j=>j.id)).size,72);
assert.equal(new Set(b.jobs.flatMap(j=>j.route)).size,81);
assert.equal(b.jobs.filter(j=>j.test).length,12);
// Best opening quotes per sample type, with two distinct species in D4.
assert.deepEqual(b.jobs.filter(j=>j.trade).map(j=>[j.id,j.trade.low,j.trade.high]),
  [['D1',156,182],['D2',357,401],['D3',714,802],['D4',266,604]]);
const pilot=b.shortlist.map(id=>b.jobs.find(j=>j.id===id));
assert.equal(new Set(pilot.map(j=>j.family)).size,12);
assert.equal(pilot.reduce((total,j)=>total+j.pay,0),2810);
for(const t of Object.keys(b.traders)){
  assert.equal(b.jobs.filter(j=>j.trader===t).length,24);
  assert.equal(pilot.filter(j=>j.trader===t).length,4);
}
for(const t of ['H','P'])assert.equal(pilot.filter(j=>j.maps.length===1&&j.maps[0]===t).length,3);
for(const f of b.families){
  const group=b.jobs.filter(j=>j.family===f.code);
  assert.equal(group.length,4);
  assert.equal(new Set(group.map(j=>j.trader)).size,3);
  assert(b.notes[f.work]);
}
for(const job of b.jobs){
  assert(job.task&&job.why&&job.retry&&job.giver&&b.labels[job.proof]&&b.gates[job.gate],job.id);
  assert(!b.gates[job.gate].optional&&b.gates[job.gate].trader!==job.giver,job.id);
  assert(!/headshot/i.test(job.search));
  assert(Number.isInteger(job.pay)&&job.pay>=100&&job.pay<=700);
  const gate=b.gates[job.gate];
  assert(b.districts[gate.id[0]].markers.some(p=>p.id===gate.id),job.id);
  for(const site of job.stops){
    assert(site.name&&site.id&&Number.isFinite(site.x)&&Number.isFinite(site.z));
    const map=b.districts[site.d];
    if(site.addr)assert(map.footprints.some(p=>p.id===site.id&&p.access==='interior'&&p.address===site.addr));
    else assert(map.markers.some(p=>p.id===site.id));
  }
}
assert.equal(c.runs,1024);
for(const t of [c.H,c.P]){
  assert.equal(t.unique,c.runs);assert.equal(t.full,c.runs);assert.equal(t.three,c.runs);
  assert.deepEqual(t.population.slice(0,4).map(r=>r.min),[7,6,6,6]);
  assert.equal(t.population.slice(6).reduce((n,r)=>n+r.present,0),3*c.runs);
}
assert.equal(b.forms.length,14);
const ids=new Set();
for(const f of b.forms){
  assert.equal(k.reports[f.report][0],f.name);
  assert(fs.existsSync(path.join(root,'docs/media/heads',f.plate+'.webp')),f.plate);
  assert(f.empty>.13&&f.empty<.34);
  assert(Math.abs(f.empty+f.unique+(1-f.unique)*f.chance[2]/100-1)<1e-9);
  for(const [n,id] of f.parts.entries()){
    const part=k.items[id];
    assert.equal(k.harvest.parts[id].report,n===2?-1:f.report);
    assert(fs.existsSync(path.join(root,'docs/media/items',part.key.toLowerCase()+'.webp')));
    if(n<2){assert(!ids.has(id));ids.add(id);}
  }
}
assert.equal(ids.size,28);
assert.equal(Object.keys(k.harvest.parts).length,29);
assert.equal(b.risk(0),25);assert.equal(b.risk(65),4);assert.equal(b.risk(66),3);assert.equal(b.risk(999),3);
assert.equal(b.chance(0,50),0);assert.equal(b.chance(1,1),1);
assert.equal(b.chance(1,1,2),0);assert.equal(b.chance(1,1,2,1),1);
// One kill can yield two organs. With P(0,1,2)=(.5,.4,.1),
// two rolls reach two unless both fail or exactly one yields a single.
assert(Math.abs(b.chance(.5,2,2,.1)-(1-.25-.4))<1e-12);
assert.equal(b.chance(.5,2,5,.1),0);
assert.equal(b.median(0,2),null);
assert.equal(b.median(1,5,1),3);
assert.equal(b.median(.5,1),1);
const moth=b.forms[10],unit=moth.pH.present/c.runs*.6*.65;
assert.equal(b.median(unit*.28),17);
assert.equal(b.median(unit*.28,2),41);
assert.equal(b.median(unit*moth.unique,2,unit*moth.both),13);
assert.equal(b.median(unit*moth.unique,1),6);
console.log('72 briefs, 18 families, 81 locations, 14 records, 29 parts and 2,048 starts verified.');
async function preview(){
  const {chromium}=require('node:module').createRequire(path.join(root,'tools/site/package.json'))('playwright');
  const browser=await chromium.launch({headless:true});
  try{
    fs.mkdirSync(results,{recursive:true});
    const p=await browser.newPage({viewport:{width:1440,height:1000}});
    p.setDefaultTimeout(6000);
    const issues=[];
    p.on('pageerror',err=>issues.push(err.message));
    p.on('requestfailed',req=>{if(req.failure()?.errorText!=='net::ERR_ABORTED')issues.push(req.url());});
    await p.goto(require('node:url').pathToFileURL(path.join(__dirname,'index.html')).href);
    await p.evaluate(()=>document.fonts.ready);
    const at=s=>p.locator(s), click=s=>at(s).click(), press=(key)=>click('[data-page="'+key+'"]');
    const checkSize=async()=>{
      const [w,doc,buttons]=await p.evaluate(()=>[innerWidth,document.documentElement.scrollWidth,
        [...document.querySelectorAll('.row,article,.part')].filter(el=>el.offsetWidth&&el.scrollWidth>el.clientWidth+2).map(el=>el.textContent.slice(0,22))]);
      assert.equal(doc,w);assert.deepEqual(buttons,[]);
    };
    const save=async stem=>{
      await p.evaluate(()=>Promise.all([...document.images].filter(i=>i.width).map(i=>i.decode())));
      await p.screenshot({path:path.join(results,stem+'.png'),fullPage:true});
    };
    assert.equal(await at('#jobs button').count(),72);
    await save('fieldwork');
    await click('[data-key="D2"]');
    assert.match(await at('#brief').textContent(),/652–696 CR/);
    await click('[data-key="D3"]');
    assert.equal(await at('#brief .note a').last().getAttribute('href'),'#D2');
    await click('#first');
    assert.equal(await at('#jobs button').count(),12);
    await click('#filters [type=reset]');
    await at('#district').selectOption('both');
    assert.equal(await at('#jobs button').count(),4);
    await click('#filters [type=reset]');
    await at('#query').fill('venin');
    assert.match(await at('#brief').textContent(),/Venin/i);
    await at('#query').fill('zzzzz');
    assert.match(await at('#brief').textContent(),/No match/i);
    await click('#filters [type=reset]');
    await at('#trader').selectOption('V');
    assert.equal(await at('#jobs button').count(),24);
    await click('#filters [type=reset]');
    await click('[data-key="P2"]');
    assert.match(await at('.links a').first().getAttribute('href'),/pin=HF01$/);
    await press('hunts');
    await at('#forms button').nth(10).click();
    assert.match(await at('#target').textContent(),/Moth wing/);
    await save('records');
    await click('#target button');
    assert.match(await at('#probability').textContent(),/Transformer Moth/);
    await at('#needed').fill('2');
    assert.match(await at('#probability').textContent(),/41 raids.*13 raids/);
    await at('#species').selectOption('4');
    await at('#hunt').fill('0');
    assert.match(await at('#probability').textContent(),/nobody/);
    await at('#attempts').fill('66');
    assert.equal(await at('#riskLabel').textContent(),'3% rejection');
    await click('#assumptions [type=reset]');
    assert.equal(await at('#needed').inputValue(),'1');
    assert.match(await at('#probability').textContent(),/17 raids.*6 raids/);
    await save('odds');
    for(const width of [320,360,430,760,780,960,1120,1440]){
      await p.setViewportSize({width,height:840});
      for(const section of ['briefs','hunts','lab']){
        await press(section);
        if(section==='briefs'){
          await click('[data-key="D3"]');await checkSize();
          await click('[data-key="G3"]');
        }
        await checkSize();
        if(width===360)await save('fieldwork-mobile-'+section);
      }
    }
    await press('briefs');
    for(const id of ['T3','C2','P2']){
      await click('[data-key="'+id+'"]');
      const links=await at('#brief .links a').evaluateAll(els=>els.map(a=>a.href));
      const sites=b.jobs.find(j=>j.id===id).stops;
      assert.equal(links.length,sites.length);
      const map=await browser.newPage();
      map.setDefaultTimeout(5000);
      for(const [i,url] of links.entries()){
        await map.goto(url);
        await map.waitForFunction(name=>document.querySelector('#readout h2')?.textContent.includes(name),sites[i].name);
      }
      await map.close();
    }
    const baseURL=p.url().split('#')[0];
    await p.goto(baseURL+'#pilot');
    await p.waitForSelector('#first[aria-pressed=true]');
    assert.equal(await at('#jobs button').count(),12);
    assert.equal(await at('#jobs [aria-pressed=true]').getAttribute('data-key'),'K1');
    await click('[data-key="S2"]');
    await p.reload();
    assert.match(await at('#brief').textContent(),/Ticket inspection/);
    await p.goto(baseURL+'#odds');
    await p.waitForSelector('#probability:visible');
    await p.goto(baseURL+'#book');
    await p.waitForSelector('#target:visible');
    assert.deepEqual(issues,[]);
    console.log('Mission board verified at eight widths. Desktop and mobile proofs in '+results);
  } finally {await browser.close();}
}
if(process.argv.includes('--browser'))preview().catch(e=>{console.error(e);process.exitCode=1;});
