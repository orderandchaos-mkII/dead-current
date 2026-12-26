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
function bake(directory,special=''){
  if(special===true)special='highcross'
  if(special&&!['highcross','blackpine'].includes(special))throw Error('Unknown district '+special)
  const dir=path.resolve(directory)
  fs.mkdirSync(dir,{recursive:true})
  execFileSync('cargo',['build','--release','--locked'],{cwd:studio,stdio:'inherit'})
  const target=path.resolve(studio,process.env.CARGO_TARGET_DIR||'target')
  execFileSync(path.join(target,'release','dead-current-studio'),[special?'--export-'+special:'--export-raids',dir],{cwd:studio,stdio:'inherit'})
  for(const file of special?[special]:packs){
    const raw=path.join(dir,file+'.bin')
    fs.writeFileSync(raw+'.gz',gzipSync(fs.readFileSync(raw),{level:6}))
    fs.unlinkSync(raw)
  }
  if(special==='blackpine'){
    // Use the same footprints as the survey and collision. Let explicit road
    // and boardwalk strokes take priority over these underlying surfaces.
    const {halls,aprons}=JSON.parse(fs.readFileSync(path.join(dir,'P.json'))).works
    const floor=(x,z,r,b,m)=>'    if(p.x>='+x+' && p.x<='+r+' && p.z>='+z+' && p.z<='+b+')return '+m+';'
    fs.writeFileSync(path.join(dir,'blackpine-ground.inc'),[
      'namespace dc { Floor worksSurface(Vec p) {',
      ...halls.map(([a,,x,z,w,d])=>floor(x-w/2,z-d/2,x+w/2,z+d/2,a==='A'?'Timber':'Metal')),
      ...aprons.map(([x,z,r,b])=>floor(x,z,r,b,'Road')),
      '    return Earth;','} }',''].join('\n'))
  }
  if(special)return
  const includes=packs.map(k=>'#include "'+k+'_layout.inc"')
  const extra=[['highcross','H',3],['blackpine','P',4]]
  const headers=height=>extra.flatMap(([name])=>['#ifdef DC_'+name.toUpperCase(),...(height?[',']:[]),
    '#include "'+name+'_layout.inc"','#endif'])
  const content=['#include "game.hpp"',
    '#ifdef DC_BLACKPINE','#include "blackpine-ground.inc"','#endif',
    'namespace dc::terrain {','int16_t samples[districtCount][side*side]={',
    '#define DC_K2_EMIT_HEIGHTS',includes.join('\n,\n'),...headers(true),'#undef DC_K2_EMIT_HEIGHTS','};','}',
    'namespace dc::trial {','#define DC_K2_EMIT_LAYOUT',...includes,...headers(false),'#undef DC_K2_EMIT_LAYOUT',
    'Layout &mutableLayout(int area){',
    ...extra.flatMap(([name,key,id])=>[
      '#ifdef DC_'+name.toUpperCase(),'if(area=='+id+'){static Layout district=[](){auto m=make'+key+'();',
      '#ifdef DC_DISTRICT_TRIAL','m.views={','#include "'+name+'-tour.inc"','};','#endif',
      'return m;}();return district;}','#endif']),
    'static Layout k=makeK(),s=makeS(),k2=makeK2();return area==2?k2:area==1?s:k;}',
    'const Layout &layout(int area){return mutableLayout(area);}','}']
  fs.writeFileSync(path.join(dir,'layout.cpp'),content.join('\n')+'\n')
}
if(require.main===module)bake(process.argv[2]||'build/raids/districts',(process.argv[3]||'').replace(/^--/,''))
module.exports={bake}
