// Only native game captures enter the gallery. Quality is set in stills.hpp.
// Reject old rolls and accidental thumbnail exports before replacing any files.
'use strict'
const fs=require('node:fs'),assert=require('node:assert/strict')
function dimensions(w,h,file){
  assert.deepEqual([w,h],[1920,1080],file+' needs a 1920 × 1080 native Ultra capture')
}
function source(file,opaque=false) {
  const head=Buffer.alloc(26),end=Buffer.alloc(12),fd=fs.openSync(file,'r')
  try {
    assert.equal(fs.readSync(fd,head,0,head.length,0),head.length,file)
    const size=fs.fstatSync(fd).size
    assert.equal(fs.readSync(fd,end,0,12,size-12),12,file)
    assert.equal(end.toString('hex'),'0000000049454e44ae426082',file+' is incomplete')
  } finally {fs.closeSync(fd)}
  assert.equal(head.toString('hex',0,8),'89504e470d0a1a0a',file)
  assert.equal(head.toString('ascii',12,16),'IHDR',file)
  if(opaque)assert.equal(head[25],2,file+' must be an opaque RGB screenshot')
  dimensions(head.readUInt32BE(16),head.readUInt32BE(20),file)
  return file
}
function published(data,file) {
  assert.equal(data.toString('ascii',8,12),'WEBP',file)
  // An alpha channel would composite the already blended HUD a second time.
  switch(data.toString('ascii',12,16)) {
    case 'VP8 ': return dimensions(data.readUInt16LE(26)&0x3fff,data.readUInt16LE(28)&0x3fff,file)
    case 'VP8X':
      assert.equal(data[20]&0x10,0,file+' must be opaque')
      return dimensions(data.readUIntLE(24,3)+1,data.readUIntLE(27,3)+1,file)
    default: assert.fail('Expected a native still encoded with cwebp at '+file)
  }
}
module.exports={source,published}
