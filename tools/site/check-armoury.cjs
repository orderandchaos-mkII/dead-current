// Walk every legal combination, independently comparing the C++ rolling
// signature of the socket path and *all* metric terminals, including zeros.
'use strict';
const fs=require('node:fs'),path=require('node:path'),vm=require('node:vm');
const assert=require('node:assert/strict');
const here=path.resolve(__dirname,'../../docs/armoury');
const context={window:{DCRigs:{}}};
function run(file){vm.runInNewContext(fs.readFileSync(path.join(here,file),'utf8'),context);}
run('database.js');
const b=require('../../docs/armoury/solver.js')(context.window.DCArchive);
const index=require('../../art/icons/catalogue.json');
const mods=b.db.items.filter(k=>k.slot>=0);
assert.equal(mods.length,32);
assert.equal(mods.filter(k=>k.bench).length,20);
for(const mod of mods)assert.equal(mod.bench,!!index[mod.id].bench,mod.key);
const reports=new Set(),flash={Hush:.23,Veil:.075,Surge:1.28,Choke:.79};
let tested=0,pairings=0;
const metrics={power:1,range:1,capacity:1,zoom:1,rpm:1,
               radius:-1,arc:-1,reload:-1,kick:-1,sound:-1,aim:-1,sway:-1,hip:-1,bloom:-1,reset:-1,flash:-1};
for(const f of b.db.frames){
  run('rig/'+f.pack+'.js');
  const {raw,parts,mount}=context.window.DCRigs[f.id];
  assert.equal(mount.pins.length,11);
  assert.equal(mount.travel.length,11);
  assert.equal(f.seats.length,11);
  assert.equal(b.db.standard.length,11);
  assert.equal(Boolean(mount.coil),b.supported(f.id,b.coilSlot));
  assert.ok(mount.release>0&&mount.release<1&&mount.opening>0);
  for(const p of [...mount.pins,...mount.travel])assert.ok(p.length===3&&p.every(Number.isFinite));
  assert.ok(mount.travel[0][2]>0&&mount.travel[6][2]<0);
  assert.equal(Boolean(mount.feed),b.supported(f.id,9));
  const key=b.item(f.id).key;
  const base=b.read(b.stock(f.id));
  for(const stat of ['hip','aim','sway','bloom','reset','red','green','blue'])
    assert.ok(Number.isFinite(base[stat])&&base[stat]>0,key+' '+stat);
  // Compare every frame/mod pairing with an otherwise identical gun.
  // Retain prerequisites (e.g. Flux for Echo). Carry weight alone is not
  // enough to justify a straight upgrade.
  for(const id of f.slots.slice(0,b.ammoSlot).flat().filter(Boolean)){
    const mod=b.item(id);
    const fitted=b.edit(b.stock(f.id),mod.slot,id);
    const control={frame:f.id,parts:fitted.parts.slice()};
    control.parts[mod.slot]=0;
    const next=b.read(fitted),prior=b.read(control);
    const desc=key+' / '+mod.key;
    assert.ok(next&&prior,desc);
    const deltas=Object.entries(metrics).map(([stat,direction])=>(next[stat]-prior[stat])*direction);
    assert.ok(deltas.some(d=>d<0),desc+' has no cost');
    assert.ok(mod.key==='Torch'||deltas.some(d=>d>0),desc+' has no benefit');
    pairings++;
  }
  for(const coil of f.slots[b.coilSlot])for(const muzzle of f.slots[2]){
    const parts=b.stock(f.id);
    parts.parts[b.coilSlot]=coil;
    parts.parts[2]=muzzle;
    const stats=b.read(parts);
    const clip=[f.id,coil,muzzle].filter(Boolean).map(x=>b.item(x).key.toLowerCase()).join('-')+'.mp3';
    assert.ok(stats&&fs.statSync(path.join(here,'audio',clip)).size>2000,clip);
    assert.ok(!reports.has(clip),clip);
    reports.add(clip);
    const light=(flash[b.item(muzzle)?.key]||1)*(coil===108?.62:coil===109?1.23:1);
    assert.ok(Math.abs(light-stats.flash)<.0001,clip+' flash');
    if(coil===108)assert.ok(stats.blue>stats.red,clip);
    if(coil===109)assert.ok(stats.red>stats.blue,clip);
  }
  const bytes=Buffer.from(raw,'base64');
  // Every sight and foregrip carries the same clamp. Check the range and
  // the parting plane used by the WebGL exploded view, including Glass.
  for(const s of [0,6]){
    const [offset,count]=mount.jaw;
    const keys=f.slots[s].filter(Boolean).map(id=>key+'.'+b.item(id).key);
    if(s===0)keys.push(...keys.filter(k=>parts[k+'.Glass']).map(k=>k+'.Glass'));
    let template;
    for(const k of keys){
      const [start,n]=parts[k];
      assert.ok(offset>0&&count>0&&offset+count<n,k);
      const jaws=bytes.subarray((start+offset)*22,(start+offset+count)*22);
      if(template)assert.deepEqual(template,jaws,k);
      else template=jaws;
      let left=0;
      for(let i=0;i<count;i++){
        const sides=[2,8,14].map(d=>Math.sign(jaws.readInt16LE(22*i+d)));
        assert.ok(sides[0]&&sides.every(side=>side===sides[0]),k);
        if(sides[0]<0)left++;
      }
      assert.equal(left*2,count,k);
    }
  }
  if(mount.feed){
    const [first,n,x,y,z]=mount.feed;
    assert.ok(first>0&&n>0&&first+n===parts[key+'.body'][1]);
    assert.ok(z<-.1&&x>=0&&y===0);
    const feed=k=>bytes.subarray((parts[k][0]+first)*22,(parts[k][0]+first+n)*22);
    assert.deepEqual(feed(key),feed(key+'.body'));
  }
  const length=bytes.length;
  let tris=0;
  for(const [k,[start,n]] of Object.entries(parts)){
    assert.deepEqual(start,tris);tris+=n;
    // A separated mesh must partition the original exactly. Test every
    // variant, including both iron/scoped bodies and every paired face.
    const mod=k.split('.')[1];
    const s=mod&&mod!=='body'?f.slots.findIndex(ids=>ids.some(id=>id&&b.item(id).key===mod)):-1;
    assert.ok(s>=0||k===key||k===key+'.body',k);
    const pieces=b.sections(mount,{s,k});
    const counts=new Uint8Array(n);
    for(const p of pieces){
      assert.ok(p.travel.every(Number.isFinite));
      assert.equal(p.release,s===0||s===6?mount.release:0);
      assert.equal(p.opening,p.section==='jawL'?-mount.opening:p.section==='jawR'?mount.opening:0);
      let used=0;
      for(let i=0;i<n;i++){
        const y=bytes.readInt16LE((start+i)*22+2);
        if(p.include&&!p.include(i,y))continue;
        if(p.section==='left'||p.section==='right')assert.ok(p.travel[1]*y>0,k);
        if(p.opening)assert.ok(p.opening*y>0,k);
        counts[i]++;used++;
      }
      assert.ok(used,k);
      if(p.section==='feed'){
        assert.equal(p.s,9);assert.equal(used,mount.feed[1]);
        assert.deepEqual(p.travel,mount.feed.slice(2));
      }
    }
    assert.ok(counts.every(c=>c===1),k);
    const [x,y,w,h,shared]=b.db.plates[k];assert.ok(w>0&&h>0&&x>=0&&y>=0,k);
    const stem=k.toLowerCase().replaceAll('.','--');
    assert.ok(fs.statSync(path.join(here,shared?'../media/items':'plates',stem+'.webp')).size>0,k);
  }
  // The only hand that changes at rest is the support hand. Check the
  // exact range of every pose and that each wraps its own grip.
  assert.deepEqual(Object.keys(mount.hands).sort(),['trigger',...f.slots[6].map(String)].sort());
  for(const grip of ['trigger',...f.slots[6]]){
    const [first,n]=mount.hands[grip];
    assert.equal(first,tris);assert.ok(n>0);tris+=n;
    const fore=grip!=='trigger'&&b.supported(f.id,6);
    const anchor=mount.pins[fore?6:5];
    const xs=[],zs=[];
    for(let i=first;i<tris;i++){
      xs.push(bytes.readInt16LE(22*i)/25000);
      zs.push(bytes.readInt16LE(22*i+4)/25000);
    }
    assert.ok(Math.min(...xs)<anchor[0]&&anchor[0]<Math.max(...xs),key+' hand '+grip);
    assert.ok(Math.min(...zs)<anchor[2],key+' wrist '+grip);
  }
  assert.equal(length,tris*22);
  let count=0,hash=2166136261;
  const a=[],ids=[];
  function add(t){hash=Math.imul(hash^t,16777619)>>>0;}
  const unlocked=b.space(f.id);
  function visit(n){
    if(n===0)return;
    if(n<0){
      assert.equal(ids.length,12);
      for(const x of ids)add(x);
      for(const r of f.root)add(b.walk(r,a));
      if(count%131===0||count===f.count-1){
        const build={frame:f.id,parts:ids.slice()};
        for(const {k} of b.layers(build))assert.ok(parts[k],k);
        assert.deepEqual(unlocked.get(count),build);
        assert.deepEqual(b.parse(b.code(build)).build,build);
      }
      count++;
      return;
    }
    const row=b.db.nodes[n],s=row[0];assert.equal(s,ids.length);
    assert.equal(f.slots[s].length+1,row.length);
    for(let j=1;j<row.length;j++){
      a.push(j);ids.push(f.slots[s][j-1]);visit(row[j]);ids.pop();a.pop();
    }
  }
  visit(f.root[0]);
  assert.equal(hash,f.signature);assert.equal(count,f.count);assert.equal(unlocked.size,count);
  tested+=count;
  const stock=b.stock(f.id);
  for(const field of ['quiet','reach','power','burst','sustained','control']){
    assert.ok(b.valid(unlocked.best(stock,field)));
  }
  for(const [s,choices] of f.slots.entries()){
    let sum=0;
    for(const id of choices){
      const locked=b.space(f.id,{[s]:id});
      sum+=locked.size;
      const changed=locked.best(stock);assert.ok(b.valid(changed));assert.equal(changed.parts[s],id);
      for(const {k} of b.layers(changed))assert.ok(parts[k],k);
    }
    assert.equal(sum,count);
  }
  console.log(b.name(f.id),count,hash.toString(16));
}
assert.equal(reports.size,66);
console.log(pairings+' frame/mod comparisons, '+reports.size+' reports');
assert.equal(b.edit(b.stock(39),3,19).parts[1],16);
assert.equal(b.edit(b.stock(39),3,20).parts[0],13);
assert.equal(b.edit(b.stock(39),3,20,{0:78}),undefined);
assert.equal(b.edit(b.stock(39),2,83,{1:16}),undefined);
assert.equal(b.space(41,{1:80}).size,0);
assert.equal(b.space(39,{1:16,2:17}).size,0);
assert.equal(b.space(41,{0:14}).size,0);
const key=b.code(b.stock(39));
for(const trim of [1,2])assert.equal(b.code(b.parse(key.split('.').slice(0,-trim).join('.')).build),key);
for(const [coil,shots,expanded] of [[0,12,18],[108,18,27],[109,8,12]]) {
  const standard=b.edit(b.stock(39),b.coilSlot,coil);
  const well=b.edit(standard,9,104);
  assert.equal(b.read(standard).capacity,shots);
  assert.equal(b.read(standard).units,12);
  assert.equal(b.read(well).units,18);
  assert.equal(b.read(well).capacity,expanded);
  assert.equal(b.read(well).kg-b.read(standard).kg>0,true);
  assert.equal(b.parse(b.code(well)).build.parts[b.coilSlot],coil);
}
assert.equal(b.parse(key+'.0'),undefined);
assert.equal(b.parse(key.replace('.50.','.99.0.')),undefined);
assert.equal(b.parse(key.replace('.50.','.77.')),undefined);
assert.equal(b.parse('xss'),undefined);
assert.equal(b.parse(key+'?name=%00A%20B').title,'A B');
console.log(tested.toLocaleString('en-GB')+' verified against native values');
