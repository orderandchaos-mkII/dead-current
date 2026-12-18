// Offline only. Survey each straight segment of the rendered sag. A
// plan-view intersection misses near-parallel spans, service drops at a
// bank and cables cutting through the back of their own pole.
'use strict'
const {sub}=require('./mesh.cjs')
const dot=(a,b)=>a[0]*b[0]+a[1]*b[1]+a[2]*b[2]
const clamp=t=>Math.max(0,Math.min(1,t))
const norm2=v=>dot(v,v)
function segment(a,b,c,d){
  // Closest points of two finite segments, including a parallel pair.
  const p=sub(b,a),q=sub(d,c),w=sub(a,c)
  const x=norm2(p),y=norm2(q),z=dot(p,q),h=dot(p,w),k=dot(q,w)
  const determinant=x*y-z*z
  let t=determinant>1e-9?clamp((z*k-y*h)/determinant):0
  let u=(z*t+k)/y
  if(u<0||u>1){
    u=clamp(u)
    t=clamp((z*u-h)/x)
  }
  return norm2(w.map((v,i)=>v+t*p[i]-u*q[i]))
}
function sample(p,q,sag,t){
  return p.map((x,j)=>x+(q[j]-x)*t-(j===1?sag*4*t*(1-t):0))
}
function pieces({p,q,sag,n=6}){
  return Array.from({length:n+1},(_,i)=>sample(p,q,sag,i/n))
}
function separated(a,b,extra=.061){
  const r=a.r+b.r+extra
  for(const i of [0,2]){
    if(Math.max(a.p[i],a.q[i])+r<Math.min(b.p[i],b.q[i])||
       Math.max(b.p[i],b.q[i])+r<Math.min(a.p[i],a.q[i]))return true
  }
  let s=pieces(a),t=pieces(b)
  // A pin can carry the continuation of a run. Clip only the short
  // section inside the shared clamp, never exempt an entire pair.
  for(const i of [0,s.length-1])for(const j of [0,t.length-1]){
    if(norm2(sub(s[i],t[j]))>1e-8)continue
    const trim=(l,k)=>{
      const delta=sub(l[k? k-1:1],l[k])
      const f=Math.min(.6,.17/Math.sqrt(norm2(delta)))
      l[k]=l[k].map((x,m)=>x+f*delta[m])
    }
    trim(s,i)
    trim(t,j)
  }
  for(let i=1;i<s.length;i++)for(let j=1;j<t.length;j++)
    if(segment(s[i-1],s[i],t[j-1],t[j])<r*r)return false
  return true
}
function audit(spans,poles){
  const at=s=>s.p.map(t=>t.toFixed(2))+' to '+s.q.map(t=>t.toFixed(2))
  for(const [i,a] of spans.entries()){
    for(let j=0;j<i;j++)if(!separated(a,spans[j]))
      throw Error('Cable contact '+at(a)+' / '+at(spans[j]))
    for(const p of poles)if(!separated(a,p,.031))
      throw Error('Cable through post '+at(a)+' / '+at(p))
  }
}
module.exports={sample,separated,audit}
