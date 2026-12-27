// Keep the short, same-origin trailer playable offline. The full master
// remains an on-demand Field Notes download.
'use strict'
const fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict')
const {execFileSync}=require('node:child_process')
const root=path.resolve(__dirname,'../..')
const src=path.join(root,'captures/local/Dead-Current-Media-Pack/Promos/Four-Seconds.mp4')
const web=path.join(root,'docs/media/four-seconds.mp4')
function publish(force=false){
  if(!force&&fs.existsSync(web)&&(!fs.existsSync(src)||fs.statSync(src).mtimeMs<=fs.statSync(web).mtimeMs))return
  const ffmpeg=process.env.FFMPEG||'ffmpeg'
  const run=args=>execFileSync(ffmpeg,['-nostdin','-v','error','-xerror','-y',...args],{encoding:'utf8'})
  const tmp=web+'.part.mp4'
  try{
    run(['-i',src,'-map','0:v:0','-map','0:a:0','-map_metadata','-1',
         '-c:v','libx264','-profile:v','high','-preset','slow','-crf','22','-g','60',
         '-pix_fmt','yuv420p','-maxrate','6000k','-bufsize','9000k','-c:a','copy','-movflags','+faststart',tmp])
    const stats=run(['-i',tmp,'-progress','pipe:1','-f','null','-'])
    const frames=Number([...stats.matchAll(/^frame=(\d+)/gm)].at(-1)?.[1])
    assert.equal(frames,1632,'Review the homepage timing and captions for a different cut')
    fs.renameSync(tmp,web)
  }finally{fs.rmSync(tmp,{force:true})}
}
if(require.main===module)publish(true)
module.exports={publish}
