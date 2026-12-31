// Run with node tests/wasm.cjs after the optional browser build. GL calls
// are recorded here. The browser test exercises the actual WebGL 2 context.
'use strict';
const fs=require('node:fs');
const path=require('node:path');
const {createHash}=require('node:crypto');
const assert=require('node:assert/strict');
const range=process.argv.includes('--range');
const root=range?path.resolve(__dirname,'../build/weapon-range/stage'):
  process.env.DC_WEB_DEST?path.resolve(process.env.DC_WEB_DEST):path.resolve(__dirname,'../docs/play');
const runtime=require('../docs/play/runtime.js');
const reads=new Set();
class Resources extends Map {
  get(name) { reads.add(name);return super.get(name); }
}
const data=new Resources(), saves=new Map(), frames=[], shaders=[];
const storage={getItem:k=>saves.get(k),setItem:(k,v)=>saves.set(k,v)};
for (const asset of require(root+'/manifest.json')) {
  const b=fs.readFileSync(path.join(root,asset.path));
  assert.equal(asset.bytes,b.byteLength);
  assert.equal(createHash('sha256').update(b).digest('hex'),asset.sha256);
  data.set(asset.path.replace('data/','assets/'),b);
}
let draws=0,bytes=0,floorUploads=0,deleted=0,filterLimit=12,textureLimit=4096;
let detailTier=0, activeDetail=0;
let sceneDepth;
let portraitColours=0,portraitDepths=0;
const filters=[];
const weatherUniforms={};
const shadowMaps=[];
const compactStrips=[];
let mapUploads=0,wallSheets=0,expectedSheets=0;
let shadowDraws=0,depthPasses=0,filterEdges=false,passEdges=false,portraitPasses=0;
let apertureBlend=false;
const apertureDraws=[];
const gl=new Proxy({
  MAX_TEXTURE_SIZE:0x0d33,
  getExtension:name=>name==='EXT_texture_filter_anisotropic' && filterLimit ? {MAX_TEXTURE_MAX_ANISOTROPY_EXT:0x84ff} : null,
  getParameter:id=>{if(id===0x0d33)return textureLimit;assert.equal(id,0x84ff);return filterLimit;},
  texParameteri:(target,id,value)=>{if(id===0x84fe)filters.push(value);},
  renderbufferStorage:(target,format,w,h)=>{
    if(format===0x81a6 && w===144 && h===144)portraitDepths++;
  },
  texImage2D:(target,level,format,w,h,border,layout,type,data)=>{
    if(format===0x8058 && w===144 && h===144)portraitColours++;
    assert.ok(w<=textureLimit && h<=textureLimit,`Oversize ${w}x${h} texture`);
    if(format===0x81a6)sceneDepth=[w,h]; // DEPTH_COMPONENT24, not the HUD viewport.
    if(w===1600 && h===1664){
      assert.equal(data.byteLength,w*h*4);
      mapUploads++;
    }
    if(format===0x81a5){ // Street and live shadow depth atlases.
      assert.equal(w,h);
      shadowMaps.push(w);
    }
    if(layout===0x8227)assert.equal(data.byteLength,w*h*2,'water and shelter channels');
  },
  texSubImage2D:(target,level,x,y,w,h,layout,type,data)=>{
    assert.ok(x+w<=textureLimit && y+h<=textureLimit,'Texture subregion out of range');
    if(textureLimit===2048 && w===1024) {
      assert.equal(data.byteLength,w*h*4);
      compactStrips.push([x,y,w,h]);
    }
  },
  texImage3D:(target,level,format,w,h,layers)=>{
    assert.ok(w<=textureLimit && h<=textureLimit,'Oversize array texture');
    if(w===768 && h===768 && layers===2)floorUploads++;
    if(w===384 && h===384){expectedSheets=layers;wallSheets=0;}
  },
  texSubImage3D:(target,level,x,y,z,w,h,d,format,type,data)=>{
    assert.equal(z,wallSheets);
    assert.equal(data.byteLength,w*h*d*3);
    wallSheets+=d;
    assert.ok(wallSheets<=expectedSheets);
  },
  deleteTexture:()=>deleted++,
  viewport:(x,y,w,h)=>frames.push([x,y,w,h]),
  getUniformLocation:(_,name)=>name,
  drawBuffers:attachments=>assert.deepEqual([...attachments],[0]),
  readBuffer:src=>assert.equal(src,0),
  uniform1i:(name,v)=>{
    if(name==='detailTier')detailTier=v;
    if(name==='mode' && v===6)depthPasses++;
    if(name==='smoothEdges')passEdges=!!v;
  },
  uniform4f:(name,a,b,c,d)=>{
    // The live character portrait uses a separate supersampled pass
    // after the main scene, with its own edge filter setting.
    if(name==='printStyle'){
      if(b) { assert.ok(!passEdges);portraitPasses++; }
      else {filterEdges=passEdges;activeDetail=detailTier;}
    }
    if(name==='squall')weatherUniforms.sky=[a,b,c,d];
    if(name==='skyTile' && c>0)shadowDraws++;
  },
  uniform2f:(name,x,y)=>{if(name==='rainfall')weatherUniforms.water=[x,y];},
  shaderSource:(_,code)=>shaders.push(code),
  getShaderParameter:()=>true, getProgramParameter:()=>true,
  checkFramebufferStatus:()=>0x8cd5,
  blendFuncSeparate:(src,dst,alphaSrc,alphaDst)=>{
    apertureBlend=src===0x302 && dst===0x303 && alphaSrc===1 && alphaDst===0x303;
  },
  blendFunc:()=>{apertureBlend=false;},
  drawArrays:(_,first,count)=>{
    if(apertureBlend)apertureDraws.push(count);
    draws++;
  },
  drawArraysInstanced:(mode,first,count,copies)=>{
    assert.ok(copies>0 && count>0 && count%3===0 && first%3===0);
    draws++;
  },
  bufferData:(target,data)=>{bytes+=data.byteLength||0;}
},{get:(o,key)=>o[key]||(()=>({}))});

async function boot() {
  portraitColours=portraitDepths=0;
  const api=await runtime.create(data.get('dead-current.wasm'),data,storage,gl);
  api.dcInit(1986,1280,720,1);
  return api;
}
// Run with --range after tools/weapon-range/make.py. These are the actual
// Highcross lanes, magazine counts and target health, read from the game.
async function checkRange() {
  const api=await runtime.create(data.get('dead-current.wasm'),data,null,gl);
  api.dcInit(1986,960,540,1);
  const step=(dt=1/60,side=false)=>{
    const state=api.dcRangeStep(dt,0,0,1,side);
    return new Float32Array(api.memory.buffer,state,8).slice();
  };
  const press=()=>api.dcPointer(.5,.5,0,0,1,1,0,1);
  const release=()=>api.dcPointer(.5,.5,0,0,1,0,0,1);
  const lanes=[1,0,2,6,7,3,4,5];
  for(let i=0;i<8;++i) {
    for(let load=0;load<4;++load) {
      assert.equal(api.dcRange(i,lanes[i],load,load%2,0),1,`frame ${i}, load ${load}`);
      const before=step(1/60,load===2);
      assert.equal(before[0],before[1]);
      press();
      const after=step(1/60,load===2);
      release();
      assert.equal(after[0],before[0]-1,`shot ${i}, load ${load}`);
      if(load===1 && i===7)assert.ok(after[7]<before[7],'Venin target took damage');
      if(load===1 && i===6)assert.ok(after[5]>0,'Armoured operator was hit');
      assert.equal(api.dcPage(),1);
    }
  }
  // A new lane simulates a new pre-raid fitting. U must never change
  // the cost of a live shot or swap an installed part.
  for(const [i,energy] of [[0,12],[1,18],[3,6],[4,24]]) {
    for(const [coil,shots] of [[108,energy*3/2],[109,energy*2/3]]) {
      assert.equal(api.dcRange(i,lanes[i],1,0,coil),1);
      assert.deepEqual([...step().slice(0,3)],[shots,shots,energy]);
      api.dcKey(24,1,0,0);
      api.dcKey(24,0,0,0);
      press();
      const fired=step();
      release();
      assert.deepEqual([...fired.slice(0,3)],[shots-1,shots,energy]);
    }
  }
  for(const muzzle of [2,3,4]){
    assert.equal(api.dcRange(0,1,1,muzzle,0),muzzle===4?0:1);
    assert.equal(api.dcRange(6,4,1,muzzle,0),1);
  }
  for(const i of [2,5,6,7])assert.equal(api.dcRange(i,lanes[i],1,0,108),0);
  assert.equal(api.dcRange(1,0,1,0,0),1);
  const start=step()[0];
  press();
  for (let i=0;i<6;++i)step(.1);
  release();
  assert.ok(step()[0]<start-1);
  api.dcKey(21,1,0,0);
  api.dcKey(21,0,0,0);
  for(let i=0;i<19;++i)step(.1);
  assert.equal(step()[0],start);
  console.log('Range verified all eight lanes, four loads per gun, live damage, burst and reload.');
}
async function run() {
  if(range)return checkRange();
  const game=await boot();
  const highcross=data.has('assets/highcross.bin.gz');
  const works=data.has('assets/blackpine.bin.gz');
  const districtCount=2;
  assert.ok(highcross&&works);
  const canopyFile='assets/blackpine-canopy.bin.gz';
  assert.ok(!reads.has(canopyFile),'The menu should not allocate the Blackpine sunlight texture');
  for(const file of data.keys())assert.doesNotMatch(file,/\/(switchyard|breakwater|meridian)(?:-map)?\.bin\.gz$/);
  if(works){
    for(const id of [-1,0,1,2,5])assert.equal(game.dcChooseMap(id),0);
    assert.equal(game.dcChooseMap(4),1);
    assert.equal(game.dcChooseMap(3),1);
    assert.ok(highcross && reads.has('assets/blackpine-art.bin.gz'));
    assert.ok(wallSheets<=256,'WebGL 2 minimum texture layer budget exceeded');
  }
  if(highcross) {
    const district=shaders.find(s=>s.includes('#define HIGHCROSS 1'));
    assert.ok(district);
    assert.match(district.slice(0,district.indexOf('vec3 hcUpper(')),/precision highp sampler2DArray;/);
    assert.ok(reads.has('assets/highcross-art.bin.gz'));
    assert.equal(wallSheets,expectedSheets);
    assert.ok(wallSheets>20);
  }
  // Record the sky and the waterline delivered to WebGL at deployment.
  // The fixed test seed must exercise more than one opening across raids.
  const openings=new Set();
  function opening() {
    const [from,to,glass,aurora]=weatherUniforms.sky;
    const [threshold,rain]=weatherUniforms.water;
    assert.equal(from,to);
    assert.ok([from,glass,aurora,threshold,rain].every(x=>x>=0 && x<=1));
    assert.equal(rain>0,threshold<.8,'wet starts already have standing water');
    openings.add([from,glass,aurora].join('/'));
  }
  const frame=()=>game.dcStep(1/60);
  function check(page) { frame(); assert.equal(game.dcPage(),page); }
  function key(n) { game.dcKey(n,1,0,0); game.dcKey(n,0,0,0); }
  function click(x,y) {
    game.dcPointer(x/1280,y/720,0,0,1,1,0);
    game.dcPointer(x/1280,y/720,0,0,1,0,0);
  }
  check(0);
  // A cold first tear used to compile the entire scene for a new blend
  // variant, even behind a wall. It must already be ready at the menu.
  assert.ok(shaders.some(code=>code.includes('#define DC_APERTURE')));
  assert.deepEqual(apertureDraws,[3]);
  assert.ok(!apertureBlend);
  const preferences='dead-current:solo:preferences.ini';
  const scene=(w,h)=>{
    assert.deepEqual(sceneDepth,[w,h]);
    assert.deepEqual([portraitColours,portraitDepths],[1,1],'the portrait target is reused across presets');
    assert.ok(frames.some(f=>f[2]===w && f[3]===h),'scene '+w+' x '+h);
  };
  const apply=(keys,w,h)=>{
    key(18);check(9);
    for(const code of keys)key(code);
    frames.length=0;
    key(40);check(0);
    scene(w,h);
  };
  scene(1280,720); // Medium keeps smaller canvases at their native resolution.
  assert.equal(floorUploads,0);
  assert.deepEqual(filters,[]);
  assert.deepEqual(shadowMaps,[1,2],'only complete placeholder samplers at base');
  assert.ok(filterEdges);
  assert.ok(portraitPasses>0,'live character preview at base');
  game.dcResize(1920,1080);
  frames.length=0;
  check(0);
  assert.deepEqual(apertureDraws,[3],'resizing must not warm the same pipeline again');
  scene(1600,900);
  apply([80],960,540);
  assert.ok(!filterEdges);
  apply([79],1600,900);
  assert.ok(filterEdges);
  assert.equal(floorUploads,0);
  apply([79],1920,1080);
  assert.equal(floorUploads,1);
  assert.equal(activeDetail,1);
  assert.deepEqual(filters,[4,4,4,4,4]);
  assert.match(atob(saves.get(preferences)),/^quality=3$/m);
  apply([79],2133,1199);
  assert.equal(activeDetail,2);
  assert.deepEqual(filters.slice(5),[8,8,8,8,8]);
  assert.match(atob(saves.get(preferences)),/^quality=4$/m);
  apply([81,44],1920,1080);
  assert.match(atob(saves.get(preferences)),/^supersampling=0$/m);
  assert.equal(activeDetail,2);
  assert.equal(filters.length,10);
  apply([79],1920,1080); // Keep 1x while changing from Ultra to Cinematic.
  assert.equal(activeDetail,3);
  assert.match(atob(saves.get(preferences)),/^supersampling=0$/m);
  apply([81,44],2880,1620);
  assert.match(atob(saves.get(preferences)),/^supersampling=1$/m);
  assert.equal(activeDetail,3);
  assert.deepEqual(filters.slice(10),[12,12,12,12,12],'respect the device AF limit');
  assert.match(atob(saves.get(preferences)),/^quality=5$/m);
  assert.equal(floorUploads,1,'upper presets share their finish textures');
  apply([79],768,432);
  assert.equal(activeDetail,0);
  assert.equal(deleted,1);
  assert.deepEqual(filters.slice(15),[1,1,1,1]);
  apply([80],2880,1620);
  assert.equal(floorUploads,2);
  apply([81,44],1920,1080);
  apply([21],1600,900); // Browser reset returns to Medium.
  assert.match(atob(saves.get(preferences)),/^quality=2$/m);
  assert.match(atob(saves.get(preferences)),/^supersampling=1$/m);
  assert.equal(deleted,2);
  apply([80],960,540); // The next boot must honour an explicit Low choice.
  game.dcResize(1280,720);
  assert.ok(shaders.length>=6 && shaders.every(s=>s.startsWith('#version 300 es')));
  assert.ok(draws>0 && bytes>100000);
  assert.ok(saves.get('dead-current:solo:profile.bin').length>100);
  assert.ok(data.get('assets/ambience.dca').length>1000000);
  const windowBreak=data.get('assets/window.dca');
  assert.equal(windowBreak.toString('ascii',0,4),'DCA1');
  assert.equal(windowBreak.readUInt16LE(4),48000);
  assert.equal(windowBreak.readUInt16LE(6),1);
  assert.equal(windowBreak.length,12+2*windowBreak.readUInt32LE(8));
  const prints=data.get('assets/interiors.bin.gz');
  assert.equal(require('node:zlib').gunzipSync(prints).length,12*384*384*3);
  assert.equal(require('node:zlib').gunzipSync(data.get('assets/litter.bin.gz')).length,40*128*128*4);
  const tin=data.get('assets/tin.dca');
  assert.equal(tin.toString('ascii',0,4),'DCA1');
  assert.equal(tin.readUInt16LE(4),48000);
  assert.equal(tin.readUInt16LE(6),2);
  const contact=tin.readUInt32LE(8), roll=tin.readUInt32LE(12+2*contact);
  assert.equal(tin.length,16+2*(contact+roll));
  assert.ok(contact>0 && roll>contact);
  assert.ok(reads.has('assets/retch.dca'),'The game never opened the rejection sound bank');
  const retch=data.get('assets/retch.dca');
  assert.equal(retch.toString('ascii',0,4),'DCA1');
  assert.equal(retch.readUInt16LE(4),48000);
  assert.equal(retch.readUInt16LE(6),14);
  let nextClip=8;
  for(let i=0;i<14;++i) {
    const frames=retch.readUInt32LE(nextClip);
    assert.ok(frames>=4800 && frames<=3*48000);
    nextClip+=4+frames*2;
  }
  assert.equal(retch.length,nextClip);
  assert.ok(reads.has('assets/foliage.dca'),'The game never opened the foliage bank');
  const foliage=data.get('assets/foliage.dca');
  assert.equal(foliage.toString('ascii',0,4),'DCA1');
  assert.equal(foliage.readUInt16LE(4),48000);
  assert.equal(foliage.readUInt16LE(6),16);
  let stroke=8;
  for(let i=0;i<16;++i) {
    const n=foliage.readUInt32LE(stroke);
    assert.ok(n>=4800 && n<=48000);
    stroke+=4+2*n;
  }
  assert.equal(foliage.length,stroke);
  for(const file of ['window.dca','tin.dca','retch.dca','foliage.dca','interiors.bin.gz','litter.bin.gz'])
    assert.ok(data.get('assets/'+file).equals(fs.readFileSync(path.resolve(__dirname,'../assets',file))));
  const weather=data.get('assets/weather.dca');
  assert.equal(weather.toString('ascii',0,4),'DCW1');
  assert.equal(weather.readUInt16LE(4),24000);
  assert.equal(weather.readUInt16LE(6),11);
  assert.ok(weather.equals(fs.readFileSync(path.resolve(__dirname,'../assets/weather.dca'))));
  for(const file of ['dialogue.dcv','patrol.dcv','telephone.dcl']){
    const bank=data.get('assets/'+file);
    assert.ok(bank.length>1000000 && bank.equals(fs.readFileSync(path.resolve(__dirname,'../assets',file))));
  }
  assert.equal(data.get('assets/patrol.dcv').toString('ascii',0,4),'DCO2');
  assert.equal(data.get('assets/patrol.dcv').readUInt32LE(4),378);
  // Move the starter CR from the first stash square to the Courier and
  // back. The saved inventory must reflect both real pointer transfers.
  const starter=saves.get(runtime.profileKey);
  key(43);check(7);
  // Room is on the clickable stash header. Insufficient CR cannot buy a shelf.
  click(812,99);check(18);
  click(1106,181);check(18);
  click(1106,181);check(18);
  key(41);check(7);
  game.dcSave();
  assert.equal(saves.get(runtime.profileKey),starter,'a 200 CR starter cannot purchase a 600 CR shelf');
  const movePile=(x,y,toX,toY)=>{
    game.dcPointer(x/1280,y/720,0,0,1,1,0,1);
    game.dcPointer(toX/1280,toY/720,toX-x,toY-y,0,0,0,0);
    game.dcPointer(toX/1280,toY/720,0,0,1,0,0,1);
    check(7);
    game.dcSave();
    return saves.get(runtime.profileKey);
  };
  assert.notEqual(movePile(792,142,432,306),starter,'carrying the starter pile changes the save');
  assert.equal(movePile(432,306,792,142),starter,'returning the pile restores the original stash');
  key(41);check(0);
  // The same game workbench runs in WebGL. Check that the preview
  // actually grows and uploads glove geometry, then Escape returns to
  // the compact editor before leaving. Browsing must not edit the save.
  const original=saves.get(runtime.profileKey);
  click(260,533);check(4);
  click(1010,40); check(19); // Facilities
  click(800,39); check(19); // Trader tools
  click(1110,195); check(5); // Medical tray links to Triage.
  click(155,571); check(5); // Follow the story prerequisite.
  key(41); check(0);
  game.dcSave();
  assert.equal(saves.get(runtime.profileKey),original,'viewing locked recipes or jobs has no cost');
  click(260,533);check(4);
  const cost=()=>{const start=bytes;check(4);return bytes-start;};
  const closed=cost();
  click(483,39);check(4);
  assert.ok(cost()>closed,'Missing hands');
  frames.length=0;
  click(691,39);check(4);
  assert.ok(frames.some(([x,y,w,h])=>x>0&&y>0&&w>540&&h>290),'Missing enlarged preview');
  click(590,604);check(4);
  click(588,39);check(4);
  game.dcPointer(.2,.4,0,0,1,1,0);
  game.dcPointer(.3,.2,64,-150,0,0,0);
  game.dcPointer(.3,.2,0,0,1,0,0);
  for(let i=0;i<20;i++)frame();
  key(74);check(4); // Home
  key(41);check(4);
  key(41);check(0);
  game.dcSave();
  assert.equal(saves.get(runtime.profileKey),original);
  // The named recipe must survive the same browser save path as inventory.
  click(260,533);check(4);
  // A fresh profile can inspect both trader coils. Clicking a missing
  // part, even in the price column, cannot buy or fit it.
  click(404,582);check(4);
  click(966,570);check(4);
  const standardCost=cost();
  click(1180,149);check(4);
  const duskCost=cost();
  assert.notEqual(duskCost,standardCost,'the preview should show the blue winding');
  click(1180,191);check(4);
  assert.notEqual(cost(),duskCost,'the red winding should have its own geometry');
  game.dcSave();
  assert.equal(saves.get(runtime.profileKey),original,'browsing missing parts must leave gear and cash intact');
  click(966,570);check(4);
  click(1148,570);check(4);
  for(const scancode of [9,18,10,44,30,40])key(scancode); // FOG 1, Enter
  check(4);
  game.dcSave();
  const packedBook=atob(saves.get(runtime.profileKey));
  assert.ok(packedBook.includes('WB01')&&packedBook.includes('FOG 1'),'named build persisted');
  click(1202,227);check(4);
  click(1125,227);check(4);
  game.dcSave();
  assert.equal(saves.get(runtime.profileKey),original,'removing the recipe leaves inventory intact');
  key(41);check(4);
  key(41);check(0);
  key(21); check(17); // Voice row in the character editor
  key(79); key(31); check(17);
  key(40); check(0);
  click(422,666); check(10); // Field Archive
  click(1150,36); check(10);
  key(31); check(10);
  click(787,36);check(10);
  click(162,595);check(13); // Horror guide and its lifetime counter
  for(let n=0;n<15;n++){key(79);check(13);}
  key(41);check(10);
  key(41); check(0);
  click(590,666); check(12); // Relay Log
  key(79); check(12);
  key(41); check(0);
  key(23); check(5); // contact
  click(127,576); check(5);
  game.dcSave();
  assert.ok(atob(saves.get(runtime.profileKey)).includes('JB02'),'new contract persisted');
  key(41); check(0);
  key(43); check(7);
  key(41); check(0);
  key(18); check(9);
  key(41); check(0);
  assert.equal(mapUploads,0,'no map texture until requested');
  key(16); check(16); // M from the safehouse
  key(16); check(0);
  key(40); check(2);
  key(16); check(16);
  key(41); check(2);
  assert.equal(mapUploads,1,'reuse the district texture');
  key(79); check(2); // Blackpine Works
  key(40); check(1);
  assert.ok(!reads.has(canopyFile),'Low should not load the Blackpine sunlight texture');
  opening();
  key(16); check(16);
  key(9); check(16); // Find the runner
  game.dcPointer(.3,.5,0,0,0,0,0);
  game.dcWheel(1); check(16);
  key(74); check(16); // Full district
  key(16); check(1);
  assert.equal(mapUploads,2,'only one new texture upload on changing district');
  key(18); check(1);
  key(18); check(1);
  game.dcKey(23,1,0,0); key(31); check(1); // T, second line
  game.dcKey(23,0,0,0); check(1);
  // Holster, punch, draw again, and try each quick melee binding. The
  // default frame has an optic and the WASM bridge uses SDL button IDs.
  key(13);
  for(let i=0;i<16;i++) check(1);
  click(640,360);
  for(let i=0;i<31;i++) check(1);
  key(13);
  for(let i=0;i<16;i++) check(1);
  game.dcPointer(.5,.5,0,0,2,1,0);
  game.dcPointer(.5,.5,0,0,2,0,0);
  for(let i=0;i<50;i++) check(1);
  key(28);
  for(let i=0;i<50;i++) check(1);
  game.dcKey(26,1,0,0);
  for (let t=0;t<90;t++) frame();
  game.dcKey(26,0,0,0);
  const audio=game.dcMix(2048);
  const samples=new Float32Array(game.memory.buffer,audio,4096);
  assert.ok(audio && samples.every(Number.isFinite) && samples.some(v=>v!==0));
  assert.ok(!game.dcMix(2049));
  for (const [w,h,dpr] of [[900,600,1],[1440,540,1],[512,892,3],[2560,1440,2],[1024,576,1]]) {
    const size=runtime.fit(w,h,dpr);
    assert.ok(size.cssW<=w+.01 && size.cssH<=h+.01 && size.width<=1922 && size.height<=1080);
    frames.length=0;
    game.dcResize(size.width,size.height);
    check(1);
    assert.deepEqual(frames.at(-1),[0,0,size.width,size.height]);
  }
  game.dcFocus(0); check(3);
  assert.deepEqual([portraitColours,portraitDepths],[1,1],'resizing keeps the portrait target');
  game.dcFocus(1); key(41); check(1);
  game.dcSave();
  assert.ok(saves.has('dead-current:solo:preferences.ini'));
  const before=saves.get('dead-current:solo:profile.bin');
  filterLimit=0; // A fresh context without anisotropic filtering.
  textureLimit=2048;
  const filterCalls=filters.length;
  const again=await boot();
  assert.deepEqual(compactStrips,[[0,0,1024,512],[1024,0,1024,2048],[0,512,1024,704]]);
  frames.length=0;
  again.dcStep(1/60);
  scene(960,540);
  again.dcSave();
  assert.equal(saves.get('dead-current:solo:profile.bin')===before,true,'saved profile should round-trip');
  for (const n of [18,79,79,79,40]) {
    again.dcKey(n,1,0,0);again.dcKey(n,0,0,0);
  }
  again.dcStep(1/30);
  assert.equal(floorUploads,3);
  assert.equal(filters.length,filterCalls);
  assert.match(atob(saves.get(preferences)),/^quality=4$/m);
  // The default district is Highcross. Go straight into a blackout on the second boot.
  again.dcKey(40,1,0,0); again.dcKey(40,0,0,0);
  again.dcStep(1/30);
  assert.equal(again.dcPage(),2);
  again.dcKey(17,1,0,0); again.dcKey(17,0,0,0);
  again.dcKey(40,1,0,0); again.dcKey(40,0,0,0);
  again.dcStep(1/30);
  assert.equal(again.dcPage(),1);
  if(works)assert.equal(again.dcChooseMap(3),0);
  opening();
  assert.deepEqual(shadowMaps.slice(-2),[768,2016],
    'Ultra uses 16 street tiles and whole 24-texel groups for the live atlas under the GPU limit');
  assert.ok(shadowDraws && depthPasses && filterEdges,'Ultra raid rendering');
  assert.ok(!reads.has(canopyFile),'Highcross should not load the Blackpine sunlight texture');
  // Keep running past deployment. The time on the report is the first
  // zero-padded integer pair the freestanding HUD formatter encounters.
  for (let i=0; i<6010 && again.dcPage()===1; ++i) again.dcStep(.2);
  assert.equal(again.dcPage(),15,'death or time limit must display the raid report');
  again.dcStep(1/30);
  again.dcKey(40,1,0,0); again.dcKey(40,0,0,0);
  again.dcStep(1/30);
  assert.equal(again.dcPage(),0,'return from the report to the safehouse');
  // Resume the first instance with the capabilities it saw at boot.
  textureLimit=4096;
  filterLimit=12;
  // Check the same screen through a player action, including a time below 10s.
  game.dcResize(1280,720);
  key(11); check(3); // H opens help in raid
  click(145,605); check(8);
  click(145,309); frame(); check(15);
  game.dcResize(900,600); check(15);
  key(40); check(0);
  key(40); check(2);
  key(40); check(1);
  // Repeatedly replace every full-size mesh in the same 512 MiB instance.
  for (let turn=0;turn<districtCount;turn++) {
    game.dcResize(1280,720);
    key(11); check(3);
    click(145,605); check(8);
    click(145,309); frame(); check(15);
    key(40); check(0);
    key(40); check(2);
    key(79); check(2);
    key(40); check(1);
    opening();
    key(16); check(16);
    key(41); check(1);
    assert.ok(game.memory.buffer.byteLength<=512*1048576);
  }
  if(highcross) {
    assert.ok(reads.has('assets/highcross.bin.gz'),'Highcross was never loaded');
    assert.ok(reads.has('assets/highcross-map.bin.gz'),'Highcross map was never opened');
    assert.ok(reads.has('assets/highcross-paths.bin.gz'),'Highcross navigation was never loaded');
  }
  if(works) {
    assert.ok(reads.has('assets/blackpine.bin.gz'),'Blackpine Works was never loaded');
    assert.ok(reads.has('assets/blackpine-map.bin.gz'),'Blackpine map was never opened');
    assert.ok(reads.has('assets/blackpine-paths.bin.gz'),'Blackpine navigation was never loaded');
    const canopy=require('node:zlib').gunzipSync(data.get(canopyFile));
    assert.equal(canopy.length,2048*2048);
    assert.ok(canopy.includes(0) && canopy.includes(127) && canopy.includes(191),
              'Blackpine must include open sky, individual boughs and overlapping crowns');
  }
  assert.ok(openings.size>1,'all deployments used the same opening weather');
  // Reset in a second tab, then simulate the first two tabs closing.
  // Neither pagehide save may recreate the deleted runner.
  assert.equal(saves.delete(runtime.profileKey),true);
  game.dcSave();
  again.dcSave();
  assert.equal(saves.has(runtime.profileKey),false);
  assert.ok(saves.has('dead-current:solo:preferences.ini'));
  // A new runner can make bandages, close the browser and collect them
  // once at the real three-minute deadline. No debug game commands.
  const realNow=Date.now;
  let when=1790000000000;
  Date.now=()=>when;
  try{
    const fresh=await boot();
    const press=(api,n)=>{api.dcKey(n,1,0,0);api.dcKey(n,0,0,0);api.dcStep(1/60);};
    const use=(api,x,y)=>{
      for(const down of [1,0])api.dcPointer(x/1280,y/720,0,0,1,down,0);
      api.dcStep(1/60);api.dcSave();
      return saves.get(runtime.profileKey);
    };
    fresh.dcStep(1/60);
    press(fresh,43);assert.equal(fresh.dcPage(),7);
    press(fresh,41);assert.equal(fresh.dcPage(),0);
    press(fresh,9);assert.equal(fresh.dcPage(),19);
    fresh.dcSave();
    const first=saves.get(runtime.profileKey);
    const running=use(fresh,1060,568);
    assert.notEqual(first,running,'starting the bandage order consumes the sailcloth');
    when+=179000;
    const next=await boot();
    next.dcStep(1/60);
    press(next,9);assert.equal(next.dcPage(),19);
    use(next,480,36);
    assert.equal(use(next,1133,172),running,'the order is still in progress');
    press(next,41);assert.equal(next.dcPage(),0);
    when+=1000;
    press(next,9);assert.equal(next.dcPage(),19);
    const ready=use(next,1133,172);
    assert.notEqual(ready,running,'ready order can be collected after reopening');
    assert.notEqual(ready,first,'finished batch changed the original inventory');
    assert.equal(use(next,1133,172),ready,'a second click cannot duplicate a batch');
  }finally{Date.now=realNow;}
  console.log('Verified workbench, offline production,',districtCount,'district maps, archive, hunt guide, stash extensions, audio, profile, raid reports, redeployment, reset and five resizes.',draws,'draws,',game.memory.buffer.byteLength/1048576,'MiB heap');
}
run().catch(error=>{console.error(error);process.exitCode=1;});
