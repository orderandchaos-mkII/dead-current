// Build the shot list from the same legality graph, geometry and share links as the 3D Armoury.
'use strict';
const fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict');
process.chdir(path.resolve(__dirname,'../../..'));
global.window=global;
require('../../../docs/armoury/database.js');
global.DCRigs={};
const D=require('../../../docs/armoury/solver.js')(DCArchive);
const root='build/overdrive/',out='captures/local/overdrive/';
fs.mkdirSync(root,{recursive:true});fs.mkdirSync(out,{recursive:true});
const website='https://orderandchaos-mkii.github.io/dead-current/';
const play=website+'play/';
const table=[
 // The filmed builds use ten fittings and standard coils. Ammo comes last.
 // Frame, build, ink, secondary, four loadouts. A is the named build.
 [39,'High Beam','ff265c','51fbd4',[
  [14,15,18,84,86,88,90,91,93,104,50],
  [78,16,0,19,27,87,89,92,94,103,99],
  [13,80,17,20,86,88,90,0,93,0,53],
  [79,81,83,84,27,87,0,92,0,104,95]]],
 [41,'Loose Change','ffb217','fc3160',[
  [78,0,17,84,86,88,0,0,0,106,101],
  [0,0,18,85,27,87,0,0,0,103,55],
  [78,0,83,0,0,88,0,0,0,0,52],
  [0,0,0,84,86,87,0,0,0,106,97]]],
 [72,'Hot Wire','bded1f','f4346f',[
  [78,16,18,19,86,87,89,92,94,105,100],
  [13,15,17,20,27,88,90,91,93,103,51],
  [0,81,83,85,86,87,0,0,0,105,54],
  [13,80,0,84,0,88,89,91,93,0,96]]],
 [71,'Dead Air','37d7ff','f744aa',[
  [79,80,83,84,27,87,90,91,93,104,53],
  [13,16,18,19,86,88,89,92,94,103,50],
  [14,15,17,20,27,87,90,91,0,0,99],
  [78,81,0,85,86,88,0,0,94,104,95]]],
 [74,'Door Prize','ff5229','ffe831',[
  [13,0,82,84,27,88,90,91,93,0,102],
  [78,0,17,85,86,87,89,92,94,0,76],
  [0,0,18,84,27,88,0,0,93,0,77],
  [13,0,83,20,86,87,89,91,0,0,98]]],
 [40,'Night Shift','be6eff','46ffdc',[
  [13,81,18,85,86,87,89,92,94,105,54],
  [78,15,17,84,27,88,90,91,93,103,51],
  [0,16,0,19,86,87,89,0,94,0,100],
  [13,80,83,84,27,88,0,92,93,105,96]]],
 [73,'Last Call','ff509c','64f7fc',[
  [78,0,18,85,27,87,0,0,0,106,55],
  [0,0,17,84,86,88,0,0,0,103,101],
  [78,0,0,0,0,87,0,0,0,0,52],
  [0,0,83,85,86,88,0,0,0,106,97]]],
 [75,'Double Take','03e6b3','ff335f',[
  [78,0,18,84,86,88,89,92,94,0,77],
  [13,0,82,20,27,87,90,91,93,0,76],
  [0,0,17,85,86,88,0,0,0,0,102],
  [13,0,83,84,27,87,89,92,93,0,98]]],
];
const classes=['Pulse rifle','Pulse pistol','Compact SMG','Precision rifle','Pump shotgun','Ribbon carbine','Longslide pistol','Twin shotgun'];
const beats=[36,72,102,126,144,156,166,174,180,185];
// Adopt the final ammunition at the outset. Every intermediate fit must be legal.
// Seat Lance before the muzzle so the latter always arrives on an exposed end.
const sockets=[0,1,8,7,4,6,9,5,2,3];
const builds=[],pieces=new Map(),sections=new Map(),data=[];
let byte=0;
for(const [index,[frame,title,ink,accent,configs]] of table.entries()){
 const host=D.host(frame),name=D.name(frame);
 require('../../../docs/armoury/rig/'+host.pack+'.js');
 const rig=DCRigs[frame],body=Buffer.from(rig.raw,'base64');
 // Store every face once. The film reads the same separations and travel
 // ranges as the live Armoury. Slot 10 moves the factory feed independently
 // from the optional magazine base in slot 9.
 function unpack(layer){
   const {k}=layer;
   if(sections.has(k))return;
   const [offset,count]=rig.parts[k],records=[];
   assert.ok((offset+count)*22<=body.length,k);
   const used=new Uint8Array(count);
   for(const p of D.sections(rig.mount,layer)){
     const key=k+':'+p.section;
     const first=byte;
     for(let i=0;i<count;i++){
       const at=(offset+i)*22;
       if(p.include&&!p.include(i,body.readInt16LE(at+2)))continue;
       assert.equal(used[i]++,0,key);
       data.push(body.subarray(at,at+22));byte+=22;
     }
     assert.ok(byte>first,key);
     pieces.set(key,[first,(byte-first)/22,...p.travel,p.release,p.opening]);
     const row=[p.section==='feed'?10:p.s,key];
     // The reticle follows the shoe, not the leading jaw.
     if(p.section==='seat')records.unshift(row);
     else records.push(row);
   }
   assert.ok(used.every(Boolean),k);
   sections.set(k,records);
 }
 function equipment(b,id){
   const {parts}=b;
   if(!D.valid(b))throw Error(name+' '+id+' invalid '+parts+' -> '+D.space(frame).best(b).parts);
   const stats=D.read(b),code=D.code(b,id===0?title:'');
   assert.deepEqual(D.parse(code).build,b);
   const layers=D.layers(b);
   for(const layer of layers)unpack(layer);
   const mods=parts.slice(0,D.ammoSlot).filter(Boolean).length;
   const list=parts.map((x,i)=>({socket:D.sockets[i],part:D.name(x),id:x})).filter(p=>p.id);
   return {id,frame,parts,mods,list,layers,stats,code,url:website+'armoury/#'+code};
 }
 const looks=configs.map((row,n)=>{
   const parts=row.slice();
   parts.splice(D.coilSlot,0,0);
   return equipment({frame,parts},n);
 });
 const stock=equipment(D.stock(frame),-1);
 const mounting=[];
 if(index===0){
   let b=D.stock(frame);
   for(const [i,s] of sockets.entries()){
    const part=configs[0][s];b.parts[s]=part;
    const build=equipment(structuredClone(b),i+4);
    assert.equal(build.mods,i+1);
    mounting.push({...build,frameAt:beats[i],socket:s,socketName:D.sockets[s],part:D.name(part)});
   }
   assert.deepEqual(mounting.at(-1).parts,looks[0].parts);
 }
 const count=D.space(frame,{[D.coilSlot]:0}).size; // Match the standard-coil film.
 console.log(name,title,count,looks.map(v=>v.stats.capacity).join('/'),looks[0].url);
 builds.push({frame,name,title,ink,accent,count,kind:classes[index],looks,stock,mounting});
}
const total=builds.reduce((n,t)=>n+t.count,0);
assert.equal(total,3030048);
fs.writeFileSync(root+'lineup.json',JSON.stringify({website,play,builds,total},null,2));
fs.writeFileSync(root+'weapons.bin',Buffer.concat(data));
// Text index is consumed by the small standalone C++ renderer.
const q=s=>JSON.stringify(s),records=[];
for(const [k,row] of pieces)records.push(['mesh',k,...row]);
function look(b){
 const featured=[0,2,8,1,4,7,9,6,5,3].filter(s=>b.parts[s]).slice(0,2);
 const pair=featured.map(i=>D.name(b.parts[i])).join(' + ');
 const parts=b.layers.flatMap(({k})=>sections.get(k));
 records.push(['look',b.id,b.mods,b.stats.capacity,b.stats.rpm,q(pair),parts.length,...parts.flat()]);
}
for(const b of builds){
 records.push(['card',b.name,q(b.title),q(b.kind),b.ink,b.accent,b.count]);
 look(b.stock); for(const v of b.looks)look(v);
 for(const v of b.mounting){
  records.push(['tick',v.frameAt,v.socket,q(v.socketName),q(v.part),D.item(v.parts[v.socket]).key.toLowerCase()]);
  look(v);
 }
}
fs.writeFileSync(root+'lineup.txt',records.map(a=>a.join(' ')).join('\n')+'\n');
// The printed code opens the hero build on a phone. The separate, typed
// address leads to the keyboard-and-mouse demo on a computer.
function qrTarget(){
 const vendor='qrcode-terminal/vendor/QRCode';
 const places=[vendor,path.join(path.dirname(process.execPath),'../lib/node_modules/npm/node_modules/',vendor)];
 for(const name of places){
   try{return require.resolve(name);}catch(err){if(err.code!=='MODULE_NOT_FOUND')throw err;}
 }
 throw Error('Install qrcode-terminal or run using an npm distribution that includes it.');
}
const library=qrTarget();
const QRCode=require(library);
const level=require(path.join(path.dirname(library),'QRErrorCorrectLevel')).M;
const qr=new QRCode(-1,level);
qr.addData(builds[0].looks[0].url);
qr.make();
fs.writeFileSync(root+'armoury.qr',[play.slice(8),...qr.modules.map(row=>row.map(v=>v?'1':'0').join(''))].join('\n')+'\n');
