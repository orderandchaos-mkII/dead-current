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
let tested=0;
for(const f of b.db.frames){
  run('rig/'+f.pack+'.js');
  const {raw,parts}=context.window.DCRigs[f.id];
  const length=Buffer.from(raw,'base64').length;
  let tris=0;
  for(const [k,[start,n]] of Object.entries(parts)){
    assert.deepEqual(start,tris);tris+=n;
    const [x,y,w,h,shared]=b.db.plates[k];assert.ok(w>0&&h>0&&x>=0&&y>=0,k);
    const stem=k.toLowerCase().replaceAll('.','--');
    assert.ok(fs.statSync(path.join(here,shared?'../media/items':'plates',stem+'.webp')).size>0,k);
  }
  assert.equal(length,tris*22);
  let count=0,hash=2166136261;
  const a=[],ids=[];
  function add(t){hash=Math.imul(hash^t,16777619)>>>0;}
  const unlocked=b.space(f.id);
  function visit(n){
    if(n===0)return;
    if(n<0){
      assert.equal(ids.length,11);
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
assert.equal(b.edit(b.stock(39),3,19).parts[1],16);
assert.equal(b.edit(b.stock(39),3,20).parts[0],13);
assert.equal(b.edit(b.stock(39),3,20,{0:78}),undefined);
assert.equal(b.edit(b.stock(39),2,83,{1:16}),undefined);
assert.equal(b.space(41,{1:80}).size,0);
assert.equal(b.space(39,{1:16,2:17}).size,0);
assert.equal(b.space(41,{0:14}).size,0);
const key=b.code(b.stock(39));
assert.equal(b.parse(key+'.0'),undefined);
assert.equal(b.parse(key.replace('.50.','.99.0.')),undefined);
assert.equal(b.parse(key.replace('.50.','.77.')),undefined);
assert.equal(b.parse('xss'),undefined);
assert.equal(b.parse(key+'?name=%00A%20B').title,'A B');
console.log(tested.toLocaleString('en-GB')+' verified against native values');
