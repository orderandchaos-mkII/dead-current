/* Prepare static, same-origin media. Run after the native build. No site
   visitor downloads video or game data until they choose it. */
const fs=require('node:fs'), path=require('node:path'), {execFileSync:exec}=require('node:child_process');
process.chdir(path.join(__dirname,'../..'));
const root='docs/media/';
for(const d of ['heads','figures','audio','items','models','stills']) fs.mkdirSync(root+d,{recursive:true});
const stale=(src,out)=>!fs.existsSync(out)||fs.statSync(src).mtimeMs>fs.statSync(out).mtimeMs;
function webp(src,dest,width,q=85){
  const out=root+dest+'.webp';
  if (!stale(src,out)) return;
  const args=['-quiet','-q',String(q),'-m','5'];
  if (width) args.push('-resize',String(width),'0');
  exec('cwebp',[...args,src,'-o',out]);
}
// The atlas publishes the full-resolution district images for both pages.
if(process.argv.includes('--districts')){
  exec(process.execPath,['tools/site/check-atlas.cjs'],{stdio:'inherit'});
  process.exit(0);
}
const build=process.env.DC_BUILD_DIR||'build',exporter=path.join(build,'web/site-export');
fs.mkdirSync(path.dirname(exporter),{recursive:true});
function exportVoices(data) {
  // Export only the three player cues for each playable raider. No vendor
  // identifiers, tags, staging paths or other casting metadata on the site.
  const cast=JSON.parse(fs.readFileSync('art/audio/dialogue/cast.json'));
  const speech=fs.readFileSync('assets/dialogue.dcv');
  if (speech.subarray(0,4).toString()!=='DVC1' || speech.readUInt16LE(4)!==cast.length ||
      speech.readUInt16LE(6)!==3 || speech.readUInt32LE(8)!==24000) throw Error('Unexpected cast layout');
  exec(process.env.CXX||'c++',['-std=c++17','-O2','-Isrc','tools/voice-monitor.cpp','-o',path.join(build,'web/voice-monitor')]);
  data.say={};
  let cursor=12;
  for(const role of cast.slice(0,5)) {
    const gear=['Open','Cloth','Helmet','Respirator','Pressure mask'].indexOf(role.filter);
    data.say[role.art]=role.lines.map(({cue,text},slot)=>{
      const frames=speech.readUInt32LE(cursor);
      cursor+=4;
      const input=speech.subarray(cursor,cursor+frames*2);
      cursor+=frames*2;
      const take=exec(path.join(build,'web/voice-monitor'),[String(gear)],{input,maxBuffer:4194304});
      exec('lame',['--silent','-r','--little-endian','-m','m','-s','48','-b','112','-',root+'audio/'+role.art+'-'+slot+'.mp3'],{input:take});
      return [cue,text.replace(/\[.*?\] */g,'').trim()];
    });
  }
}
if(process.argv.includes('--voices-only')){
  const script='docs/catalogue.js';
  const previous=JSON.parse(fs.readFileSync(script,'utf8').split('window.DCData=')[1].trim().replace(/;$/,''));
  exportVoices(previous);
  fs.writeFileSync(script,'// Exported by tools/site/media.cjs\nwindow.DCData='+JSON.stringify(previous)+';\n');
  console.log(Object.keys(previous.say).length,'raider voice sets');
  process.exit(0);
}
const lines=cmd=>exec(cmd[0],cmd.slice(1),{encoding:'utf8'}).trim();
const deps=lines(['pkg-config','--cflags','--libs','sdl3','libenet','opus','zlib']).split(/\s+/);
exec(process.env.CXX||'c++',['-std=c++17','-O2','-Isrc','-DDC_FULL_DISTRICTS','-DDC_HIGHCROSS','-DDC_BLACKPINE','tools/site/export.cpp',path.join(build,'libsim.a'),...deps,'-o',exporter]);
let data=JSON.parse(lines([exporter]));
const [programs,takeCount,calls,forms,sob,chorus,tide,breach]=data.audio;
delete data.audio;
// Intern identical traces. A lamp or a new sight never needs its own curve.
data.traces=[];
const traces=new Map();
for(const row of data.fits) {
  const trace=row.pop(), key=JSON.stringify(trace);
  if(!traces.has(key)) {
    traces.set(key,data.traces.length);
    data.traces.push(trace);
  }
  row.push(traces.get(key));
}
const cat=JSON.parse(fs.readFileSync('art/icons/catalogue.json'));
const index=JSON.parse(fs.readFileSync('art/icons/plates/index.json'));
if(cat.length!==data.catalogue.length)throw Error('Rebuild the icon catalogue for '+data.catalogue.length+' items');
data.items=cat.map((it,i)=>{
  const [name,kg,description,stack,shop,recipe]=data.catalogue[i];
  if(i!==it.id||it.name!==name) throw Error('Rebuild the icon catalogue for '+name);
  return {...it,kg,description,stack,shop:shop||undefined,recipe,bench:data.benchOnly.includes(i)||undefined};
});
delete data.catalogue;
delete data.benchOnly;
data.sprites={};
// Only export mounted plates the preview can display. All loose items are
// available in the catalogue. The 3D page manages its own independent data.
const preview=new Set(cat.map(v=>v.key));
for(const [frame,...fields] of data.fits){
  const parts=fields.slice(0,data.partCount).map(id=>cat[id]?.key),host=cat[frame].key;
  if(parts[0])preview.add(host+'.body');
  parts.forEach((m,i)=>{
    if(!m||m==='Glass')return;
    const suffix=i===0&&parts[3]==='Glass'?'.Glass':i===2&&parts[8]==='Lance'?'.Lance':'';
    preview.add(host+'.'+m+suffix);
  });
}
const detail=process.argv.includes('--press'),studio=path.join(build,'web/preview');
const fitted=new Set([...preview].filter(k=>k.includes('.')||data.fits.some(row=>k===cat[row[0]].key)));
if(detail){
  const app='/Applications/Blender.app/Contents/MacOS/Blender';
  const blender=process.env.BLENDER||(fs.existsSync(app)?app:'blender');
  const render=(...keys)=>exec(blender,['--background','--factory-startup','--disable-autoexec','--python-exit-code','1',
      '--python','tools/stash/press.py','--',studio,...keys],{stdio:'inherit'});
  render('--preview',...fitted);
  // The catalogue magnifies the lettering on this one-cell stack.
  render('Credits');
}
for(const [key,meta] of Object.entries(index)){
  if(!preview.has(key))continue;
  const stem=key.toLowerCase().replaceAll('.','--');
  const source='art/icons/plates/'+stem+'.png';
  const bytes=fs.readFileSync(source);
  data.sprites[key]=[...meta.offset,bytes.readUInt32BE(16),bytes.readUInt32BE(20)];
  const hero=fitted.has(key)||key==='Credits';
  // Keep the large press renders when rebuilding the standard-size item grid.
  if(detail||!hero||!fs.existsSync(root+'items/'+stem+'.webp'))
    webp(detail&&hero?path.join(studio,stem+'.png'):source,'items/'+stem,0,93);
}
if(preview.size!==Object.keys(data.sprites).length)throw Error('Missing preview plate');
if(process.argv.includes('--gear')){
  // Rebuild equipment without re-encoding unrelated audio, video or stills.
  const script='docs/catalogue.js';
  const previous=JSON.parse(fs.readFileSync(script,'utf8').split('window.DCData=')[1].trim().replace(/;$/,''));
  const {partCount,fits,traces,items,sprites,harvest,production,materials,keys}=data;
  fs.writeFileSync(script,'// Exported by tools/site/media.cjs\nwindow.DCData='+JSON.stringify({...previous,partCount,fits,traces,items,sprites,harvest,production,materials,keys})+';\n');
  console.log(items.length,'items,',fits.length,'preview builds,',preview.size,'plates');
  process.exit(0);
}
exportVoices(data);
data.models=[];
const aftershock=fs.readdirSync('art/aftershock/heads').filter(f=>f.endsWith('.png')).map(f=>path.parse(f).name);
data.coming=aftershock.filter(stem=>stem!=='caller');
const visitors=data.reports.filter(row=>row[8]>=0).sort((a,b)=>a[8]-b[8]).map(row=>row[7]);
for(const stem of [...fs.readdirSync('art/headshots').filter(f=>f.endsWith('.png')).map(f=>path.parse(f).name),...aftershock]){
  const preview=aftershock.includes(stem);
  const find=folder=>'art/'+folder+'/'+stem+'.png';
  const full=preview?'aftershock/figures':['ink-traders','characters','authority','horrors'].find(f=>fs.existsSync(find(f)));
  webp(find(preview?'aftershock/heads':'headshots'),'heads/'+stem,320,88);
  const variant=['venin','halo','canker'].includes(stem);
  webp(find(full),'figures/'+stem,variant ? 768:640,variant ? 91:89);
  const active=visitors.includes(stem);
  const mesh='art/models/'+(active?'throughborn':'native')+'/'+stem+'-lod0.glb';
  if(active && !fs.existsSync(mesh)) throw Error('Run build/export-figures --throughborn');
  if (fs.existsSync(mesh)){
    // A per-model classic script also works from a local file preview.
    const bin=fs.readFileSync(mesh);
    if(bin.subarray(0,4).toString()!=='glTF') throw Error('Invalid '+mesh);
    fs.writeFileSync(root+'models/'+stem+'.js','window.DCMeshes["'+stem+'"]="'+bin.toString('base64')+'";\n');
    data.models.push(stem);
  }
}
// Never write trailer frames or private scenario captures over published stills.
require('./stills.cjs').check()
for(const art of ['floodline','airwaves']) webp('art/campaign/'+art+'.png',art,0,87);
// Retain the public cover URL for the new Tide Chapel painting.
webp('art/districts/after-dark/carillon.png','vespers',0,87);
require('./trailer.cjs').publish();
const bank=fs.readFileSync('build/assets/soundbank.dcb');
const takes=bank.readUInt32LE(4);
if(bank.subarray(0,4).toString()!=='DCB3'||takes!==programs*takeCount) throw Error('Unknown sound bank');
let pos=8;
data.peaks={};
for (let take=0;take<takes;take++){
  const frames=bank.readUInt32LE(pos); pos+=4;
  const clip=bank.subarray(pos,pos+frames*2); pos+=frames*2;
  if(take%takeCount) continue;
  const program=take/takeCount, form=program-calls;
  const key=({[sob]:'choir-presence',[chorus]:'choir-warning',[tide]:'undertide-presence',[breach]:'undertide-warning'})[program];
  if(key) writeCue(key,clip);
  else if(form>=0 && form<2*forms)
    writeCue(['rasp','venin','halo','canker'][form%forms]+(form<forms?'-presence':'-warning'),clip);
}
// The mechanical stop track follows all of the ordinary dry cues.
pos+=4+2*bank.readUInt32LE(pos);
if (pos+4!==bank.length) throw Error('Truncated sound bank');
const raw=exec(exporter,['--calls'],{maxBuffer:8*1024*1024});
let offset=0;
for(const stem of visitors)for(const cue of ['presence','warning']) {
  const n=raw.readUInt32LE(offset); offset+=4;
  writeCue(stem+'-'+cue,raw.subarray(offset,offset+2*n));offset+=2*n;
}
if(offset!==raw.length || Object.keys(data.peaks).length!==data.reports.length*2)
  throw Error('Incomplete field recordings');
function writeCue(key,clip){
  const frames=clip.length/2;
  let wav=Buffer.alloc(44);
  wav.write('RIFF');wav.writeUInt32LE(36+clip.length,4);wav.write('WAVEfmt ',8);wav.writeUInt32LE(16,16);
  wav.writeUInt16LE(1,20);wav.writeUInt16LE(1,22);wav.writeUInt32LE(48000,24);
  wav.writeUInt32LE(96000,28);wav.writeUInt16LE(2,32);wav.writeUInt16LE(16,34);
  wav.write('data',36);wav.writeUInt32LE(clip.length,40);
  fs.writeFileSync(root+'audio/'+key+'.wav',Buffer.concat([wav,clip]));
  const peaks=Array.from({length:62},(_,i)=>{
    let s=0;
    for(let j=Math.floor(frames*i/62);j<Math.floor(frames*(i+1)/62);j++)
      s+=clip.readInt16LE(j*2)**2;
    return Math.sqrt(s);
  });
  data.peaks[key]=peaks.map(x=>Math.round(100*x/Math.max(...peaks)));
}
exec(process.env.FFMPEG||'ffmpeg',['-nostdin','-v','error','-xerror','-y','-i','captures/audio/The-Last-Broadcast.m4a',
  '-c:a','libmp3lame','-b:a','160k',root+'audio/last-broadcast.mp3']);
fs.writeFileSync('docs/catalogue.js','// Exported by tools/site/media.cjs\nwindow.DCData='+JSON.stringify(data)+';\n');
console.log(data.items.length,'items,',data.fits.length,'valid builds,',data.models.length,'models,',data.reports.length,'field entries');
