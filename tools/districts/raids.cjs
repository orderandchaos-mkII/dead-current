// Bake the original districts together. Map order is shared with the native
// protocol, browser client, contracts and atlas. No files in a player's live
// Studio bundle or saved scenes are used for this build.
'use strict'
const fs=require('node:fs')
const path=require('node:path')
const {execFileSync}=require('node:child_process')
const {gzipSync}=require('node:zlib')

const studio=path.resolve(__dirname,'../studio-rs')
const packs=['switchyard','breakwater','meridian']
function bake(directory,highcross=false){
  const dir=path.resolve(directory)
  fs.mkdirSync(dir,{recursive:true})
  execFileSync('cargo',['build','--release','--locked'],{cwd:studio,stdio:'inherit'})
  const target=path.resolve(studio,process.env.CARGO_TARGET_DIR||'target')
  execFileSync(path.join(target,'release','dead-current-studio'),[highcross?'--export-highcross':'--export-raids',dir],{cwd:studio,stdio:'inherit'})
  for(const file of highcross?['highcross']:packs){
    const raw=path.join(dir,file+'.bin')
    fs.writeFileSync(raw+'.gz',gzipSync(fs.readFileSync(raw),{level:6}))
    fs.unlinkSync(raw)
  }
  if(highcross)return
  const includes=packs.map(k=>'#include "'+k+'_layout.inc"')
  const include=['#ifdef DC_HIGHCROSS','#include "highcross_layout.inc"','#endif']
  const content=['#include "game.hpp"',
    'namespace dc::terrain {','int16_t samples[districtCount][side*side]={',
    '#define DC_K2_EMIT_HEIGHTS',includes.join('\n,\n'),include[0],',',...include.slice(1),'#undef DC_K2_EMIT_HEIGHTS','};','}',
    'namespace dc::trial {','#define DC_K2_EMIT_LAYOUT',...includes,...include,'#undef DC_K2_EMIT_LAYOUT',
    'Layout &mutableLayout(int area){',
    '#ifdef DC_HIGHCROSS','if(area==3){static Layout h=[](){auto m=makeH();',
    '#ifdef DC_DISTRICT_TRIAL','m.views={','#include "highcross-tour.inc"','};','#endif',
    'return m;}();return h;}','#endif',
    'static Layout k=makeK(),s=makeS(),k2=makeK2();return area==2?k2:area==1?s:k;}',
    'const Layout &layout(int area){return mutableLayout(area);}','}']
  fs.writeFileSync(path.join(dir,'layout.cpp'),content.join('\n')+'\n')
}
if(require.main===module)bake(process.argv[2]||'build/raids/districts',process.argv[3]==='--highcross')
module.exports={bake}
