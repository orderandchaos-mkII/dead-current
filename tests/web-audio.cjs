// Drive the same rendering clock as the browser with a deterministic
// 48 kHz stereo source. No browser device or user's audio settings needed.
'use strict';
const assert=require('node:assert/strict');
const {stereoOutput}=require('../docs/play/runtime.js');

function exercise(hz) {
  const pump=stereoOutput();
  const memory={buffer:new ArrayBuffer(32768)};
  let written=0, played=0, end=0, gap=0;
  const api={memory,dcMix(n){
    const pcm=new Float32Array(memory.buffer,4,2*n);
    for(let i=0;i<n;i++) {
      pcm[i*2]=++written;
      pcm[i*2+1]=-written;
    }
    return 4;
  }};
  const audio={
    state:'suspended',currentTime:0,sampleRate:44100,destination:{},
    createBuffer(ch,n,rate){
      assert.equal(ch,2); assert.equal(rate,48000);
      const tracks=[new Float32Array(n),new Float32Array(n)];
      return {getChannelData:i=>tracks[i],duration:n/rate};
    },
    createBufferSource(){
      return {
        connect(dest){assert.equal(dest,audio.destination);},
        start(at){
          assert.ok(at>=audio.currentTime);
          if(end && Math.abs(at-end)>1e-8)gap++;
          end=at+this.buffer.duration;
          const l=this.buffer.getChannelData(0),r=this.buffer.getChannelData(1);
          for(let i=0;i<l.length;i++) {
            assert.equal(l[i],++played);
            assert.equal(r[i],-played);
          }
        }
      };
    }
  };
  pump(audio,api);
  assert.equal(written,0);
  audio.state='running';
  function advance(dt) {
    audio.currentTime+=dt;
    pump(audio,api);
    assert.equal(written,played);
    return end-audio.currentTime;
  }
  for(let i=0;i<hz*2;i++)advance(1/hz);
  let max=0;
  for(let i=0;i<hz*2;i++)max=Math.max(max,advance(1/hz));
  assert.equal(gap,0);
  assert.ok(max<(hz>=60?.060:hz>=30?.080:.110));
  // A stall beyond the reserve should cause one restart, then recover
  // gracefully without replaying old samples or piling up queued audio.
  const reserve=advance(.18);
  assert.ok(reserve>=.10 && reserve<.15);
  for(let i=0;i<300;i++)advance(1/60);
  assert.equal(gap,1);
  assert.ok(advance(1/60)<.060);
  console.log(hz+' Hz, peak steady queue '+(max*1000).toFixed(1)+' ms');
}
for(const fps of [20,30,60,120])exercise(fps);
