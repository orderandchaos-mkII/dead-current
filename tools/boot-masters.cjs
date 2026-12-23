// Keep the editable 24-bit walks available to the native fallback and the
// offline bank baker. Web clients only download the finished mono bank.
'use strict'
const fs=require('node:fs')
const path=require('node:path')
const {deflateSync}=require('node:zlib')
const assert=require('node:assert/strict')
const root=path.join(__dirname,'../art/audio/Live')
const frames=365*48

function pcm(file){
  const bytes=fs.readFileSync(file)
  const str=i=>bytes.toString('ascii',i,i+4)
  assert(str(0)==='RIFF' && str(8)==='WAVE',file)
  let format=false,data
  for(let i=12;i+8<=bytes.length;){
    const size=bytes.readUInt32LE(i+4),start=i+8
    assert(start+size<=bytes.length,file)
    if(str(i)==='fmt '){
      format=size>=16 && bytes.readUInt16LE(start)===1 && bytes.readUInt16LE(start+2)===1 &&
             bytes.readUInt32LE(start+4)===48000 && bytes.readUInt16LE(start+14)===24
    }
    if(str(i)==='data')data=bytes.subarray(start,start+size)
    i=start+size+(size%2)
  }
  assert(format && data?.length===frames*3,'Expected mono 48 kHz, 24-bit, 365 ms in '+file)
  return data
}

const lines=['#include <string_view>','namespace dc::foley {',
  'std::string_view packedWalk(unsigned index) {','    static constexpr std::string_view walk[] = {']
for(const floor of ['road','metal','water','earth','timber']){
  for(let take=1;take<=4;take++){
    const tracks=['1-boot','2-ground','3-fabric'].map(stem=>
      pcm(path.join(root,'boots-'+floor+'-walk',String(take),stem+'.wav')))
    const data=deflateSync(Buffer.concat(tracks),{level:9})
    lines.push('        {')
    for(let at=0;at<data.length;at+=64){
      const hex=data.subarray(at,at+64).toString('hex')
      lines.push('            "'+hex.replace(/../g,'\\x$&')+'"')
    }
    lines.push('        ,'+data.length+'},')
  }
}
lines.push('    };','    return walk[index];','}','}')
fs.writeFileSync(process.argv[2],lines.join('\n')+'\n')
