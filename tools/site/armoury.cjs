// Run after the native icon pass. Each frame is an independent lazy chunk.
// The shipped data is also readable by opening index.html from the offline zip.
'use strict';
const fs=require('node:fs'),path=require('node:path'),zlib=require('node:zlib');
const {execFileSync:run}=require('node:child_process');
process.chdir(path.resolve(__dirname,'../..'));
const build=process.env.DC_ARMOURY_BUILD||'build';
const target='docs/armoury';
const check=process.argv.includes('--check');
const json=p=>JSON.parse(fs.readFileSync(p));
run(build+'/armoury-catalogue',[build+'/armoury.json'],{stdio:'inherit'});
const data=json(build+'/armoury.json'), items=json('art/icons/catalogue.json');
const shape=JSON.parse(zlib.gunzipSync(fs.readFileSync('art/icons/devices.json.gz')));
const hands=JSON.parse(zlib.gunzipSync(fs.readFileSync('art/icons/hands.json.gz')));
const plates=json('art/icons/plates/index.json');
const mounts=json('art/icons/mounts.json');
const preview=JSON.parse(fs.readFileSync('docs/catalogue.js','utf8').split('window.DCData=')[1].trim().replace(/;$/,''));
const wanted=new Set();
function need(ok,m){if(!ok)throw new Error(m)}
function publish(file,contents){
  const full=path.join(target,file);
  wanted.add(full);
  if(check)need(fs.existsSync(full)&&fs.readFileSync(full,'utf8')===contents,'Rebuild '+file);
  else {
    fs.mkdirSync(path.dirname(full),{recursive:true});
    fs.writeFileSync(full,contents);
  }
}
function convert(src,file,width){
  const full=target+'/'+file;
  wanted.add(full);
  if(check)need(fs.existsSync(full)&&fs.statSync(full).size>20,'Missing '+file);
  else if(!fs.existsSync(full)||fs.statSync(src).mtimeMs>fs.statSync(full).mtimeMs){
    fs.mkdirSync(path.dirname(full),{recursive:true});
    if(width){
      const input=run('dwebp',[src,'-quiet','-o','-'],{maxBuffer:40*1024*1024});
      run('cwebp',['-quiet','-q','92','-resize',String(width),'0','-o',full,'--','-'],{input});
    }
    else run('cwebp',['-quiet','-q','93',src,'-o',full]);
  }
}
for(const item of data.items){
  need(items[item.id].name===item.name,item.name);
  item.key=items[item.id].key;
  need(fs.existsSync('docs/media/items/'+item.key.toLowerCase()+'.webp'),item.key);
}
data.plates={};
let total=0,bytes=0;
for(const f of data.frames){
  const k=items[f.id].key;
  const pieces={};
  const chunks=[];
  let t=0;
  function append(key,triangles){
    need(triangles?.length,'Missing mesh '+key);
    // Little-endian 40 micrometre coordinates, then 8-bit RGB and emission.
    const buf=Buffer.alloc(22*triangles.length);
    let i=0;
    for(const tri of triangles){
      need(tri.length===13&&tri.every(Number.isFinite),key);
      for(let j=0;j<9;j++)i=buf.writeInt16LE(Math.round(tri[j]/4),i);
      for(let j=9;j<13;j++)i=buf.writeUInt8(tri[j],i);
    }
    const range=[t,triangles.length];
    t+=triangles.length;chunks.push(buf);
    return range;
  }
  for(const [key,triangles] of Object.entries(shape)){
    if(key!==k&&!key.startsWith(k+'.'))continue;
    const stem=key.toLowerCase().replaceAll('.','--');
    const src='art/icons/plates/'+stem+'.png';
    const bytes=fs.readFileSync(src);
    const rect=[...plates[key].offset,bytes.readUInt32BE(16),bytes.readUInt32BE(20)];
    const shared=preview.sprites[key];
    if(!shared)convert(src,'plates/'+stem+'.webp');
    else need(String(rect)===String(shared),key+' sprite alignment');
    data.plates[key]=[...rect,shared?1:0];
    pieces[key]=append(key,triangles);
  }
  need(pieces[k]&&pieces[k+'.body'],k+' receiver');
  const {seats,standard,...mount}=mounts[k];
  need(mount.pins.length===11&&mount.travel.length===11&&seats.length===11,k+' socket pins');
  f.seats=seats;
  // Put labels in physical order for the front wells, sidearms and
  // rear-feed Shrike. The menu on small screens retains socket order.
  f.lower=[2,6,1,9,5].sort((a,b)=>mount.pins[a][0]-mount.pins[b][0]);
  data.standard??=standard;
  need(String(data.standard)===String(standard),k+' factory fittings');
  mount.hands={};
  for(const grip of ['trigger',...f.slots[6]]){
    const key=k+'.'+grip;
    mount.hands[grip]=append(key,hands[key]);
  }
  need(Boolean(mount.coil)===(f.slots[10].length>1),k+' coil socket');
  if(mount.coil){
    const [offset,n]=mount.coil;
    need(offset>0&&n>0&&offset+n===mount.feed[0],k+' winding range');
  }
  if(mount.feed){
    const [offset,n]=mount.feed;
    need(offset>0&&n>0&&offset+n===pieces[k+'.body'][1],k+' magazine range');
  }
  const pack=Buffer.concat(chunks);
  const digest=require('node:crypto').createHash('sha256').update(JSON.stringify([pieces,mount])).update(pack).digest('hex').slice(0,10);
  f.pack=k.toLowerCase()+'-'+digest;
  publish('rig/'+f.pack+'.js',`window.DCRigs[${f.id}]={parts:${JSON.stringify(pieces)},mount:${JSON.stringify(mount)},raw:'${pack.toString('base64')}'};\n`);
  total+=t;bytes+=pack.length;
  convert('art/armoury/'+k.toLowerCase()+'.webp','sheets/'+k.toLowerCase()+'.webp',1600);
}
convert('art/armoury/modules.webp','sheets/modules.webp',1600);
publish('database.js','window.DCArchive='+JSON.stringify(data)+';\n');
for(const name of ['rig','plates','sheets'])for(const f of fs.readdirSync(target+'/'+name)){
  const p=target+'/'+name+'/'+f;
  if(!wanted.has(p)&&/^[a-z0-9-]+\.(webp|js)$/.test(f)){
    if(check)throw new Error('Stale asset '+p);
    fs.unlinkSync(p);
  }
}
console.log(total+' triangles, '+bytes+' raw bytes, '+Object.keys(data.plates).length+' registered parts');
