// On-demand orthographic inspection of Dead Current device geometry.
// No animation loop at rest. All registered plate layers remain usable
// when WebGL is unavailable or a frame pack fails to arrive.
(function(){
'use strict';
const D=window.bench;
window.DCRigs={};
const fetches=new Map();
function rig(id){
  if(!fetches.has(id))fetches.set(id,new Promise((resolve,reject)=>{
    const tag=document.createElement('script');
    tag.src='rig/'+D.host(id).pack+'.js?v=2';
    tag.onload=()=>{
      try{
        const {parts,mount,raw}=window.DCRigs[id];
        const bytes=Uint8Array.from(atob(raw),c=>c.charCodeAt(0));
        delete window.DCRigs[id];
        resolve({parts,mount,bytes:new DataView(bytes.buffer)});
      }catch(e){reject(e);}
    };
    tag.onerror=()=>reject(new Error('Model unavailable'));
    document.head.appendChild(tag);
  }));
  return fetches.get(id);
}
const vsource=`
  attribute vec3 pos;
  attribute vec3 face;
  attribute vec4 ink;
  uniform mat3 spin;
  uniform vec2 fit;
  uniform vec3 pivot;
  uniform vec3 lift;
  uniform float line;
  uniform float select;
  uniform vec3 flash;
  varying vec3 colour;
  varying vec3 stone;
  void main(){
    vec3 p=spin*(pos+lift-pivot);
    gl_Position=vec4(p.xy*fit,p.z*.64-line*.0003,1.);
    vec3 n=spin*face;
    if(n.z>0.)n=-n;
    float diff=dot(n,vec3(-.31,.75,-.58));
    float lum=.67+.22*max(diff,0.)+.26*smoothstep(.12,.18,diff)+.08*max(-n.z,0.);
    vec3 blue=vec3(.17,.37,.39)*max(0.,dot(n,vec3(-.6,.75,-.08)));
    vec3 red=vec3(.6,.056,.23)*pow(max(0.,dot(n,vec3(.94,.31,-.03))),2.);
    float spec=pow(max(dot(n,vec3(-.31,.56,-.767)),0.),14.);
    vec3 enamel=ink.rgb*lum+blue+red+spec*vec3(.28,.22,.15)+vec3(.011,.005,.027);
    enamel=mix(enamel,ink.rgb*1.08+vec3(.03,.025,.035),ink.a);
    enamel+=flash*max(-n.x,0.);
    enamel+=select*vec3(.028,.125,.104);
    colour=mix(enamel,mix(vec3(.045,.021,.079),vec3(.17,.6,.5),select*.34),line);
    stone=pos*920.;
  }`;
const fsource=`
  precision mediump float;
  varying vec3 colour;
  varying vec3 stone;
  void main(){
    vec3 g=fract(floor(stone)*vec3(.1031,.11369,.13787));
    g+=dot(g,g.yxz+19.19);
    float noise=fract((g.x+g.y)*g.z)-.5;
    gl_FragColor=vec4(colour*(1.+.12*noise),1.);
  }`;
function pipeline(gl){
  const program=gl.createProgram();
  for(const [type,code] of [[gl.VERTEX_SHADER,vsource],[gl.FRAGMENT_SHADER,fsource]]){
    const shader=gl.createShader(type);
    gl.shaderSource(shader,code);gl.compileShader(shader);
    if(!gl.getShaderParameter(shader,gl.COMPILE_STATUS))throw Error(gl.getShaderInfoLog(shader));
    gl.attachShader(program,shader);gl.deleteShader(shader);
  }
  gl.linkProgram(program);
  if(!gl.getProgramParameter(program,gl.LINK_STATUS))throw Error(gl.getProgramInfoLog(program));
  gl.useProgram(program);
  gl.enable(gl.DEPTH_TEST);gl.depthFunc(gl.LEQUAL);
  const p={};
  for(const name of ['spin','fit','pivot','line','select','lift','flash'])p[name]=gl.getUniformLocation(program,name);
  for(const name of ['pos','face','ink']){
    p[name]=gl.getAttribLocation(program,name);gl.enableVertexAttribArray(p[name]);
  }
  return p;
}
const plus=(a,b)=>a.map((v,i)=>v+b[i]);
const minus=(a,b)=>a.map((v,i)=>v-b[i]);
const dot=(a,b)=>a[0]*b[0]+a[1]*b[1]+a[2]*b[2];
const times=(a,k)=>a.map(x=>x*k);
const cross=(a,b)=>[a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0]];
const clamp=(x,l,h)=>Math.max(l,Math.min(h,x));
function cube(){
  const min=[Infinity,Infinity,Infinity],max=times(min,-1);
  const add=p=>p.forEach((x,i)=>{min[i]=Math.min(min[i],x);max[i]=Math.max(max[i],x);});
  return {min,max,add,centre:()=>times(plus(min,max),.5),size:()=>minus(max,min)};
}
function piece(gl,pack,key,include){
  const {bytes,parts,mount}=pack,[start,count]=parts[key]||mount.hands[key];
  const bounds=cube(),array=[],edges=new Map();
  const point=i=>[0,2,4].map(d=>bytes.getInt16(i+d,true)/25000);
  for(let j=start;j<start+count;j++){
    const t=j*22;
    if(include&&!include(j-start,bytes.getInt16(t+2,true)))continue;
    const pts=[point(t),point(t+6),point(t+12)];
    const normal=cross(minus(pts[1],pts[0]),minus(pts[2],pts[0]));
    const len=Math.hypot(...normal);
    if(len<1e-9)continue;
    const n=times(normal,1/len);
    const c=[18,19,20].map(d=>bytes.getUint8(t+d)/255);
    c.push(bytes.getUint8(t+21));
    for(let i=0;i<3;i++){
      const p=pts[i],q=pts[(i+1)%3];bounds.add(p);
      array.push(...p,...n,...c);
      const a=String(p),b=String(q),k=a<b?a+'|'+b:b+'|'+a;
      const e=edges.get(k);
      if(!e)edges.set(k,{p,q,n,sharp:true});
      else e.sharp=Math.abs(dot(n,e.n))<.82;
    }
  }
  const faces=array.length/10;
  for(const {p,q,n,sharp} of edges.values()){
    if(sharp)for(const v of [p,q])array.push(...v,...n,0,0,0,0);
  }
  const lines=array.length/10-faces;
  const buf=gl.createBuffer();
  gl.bindBuffer(gl.ARRAY_BUFFER,buf);
  gl.bufferData(gl.ARRAY_BUFFER,new Float32Array(array),gl.STATIC_DRAW);
  return {buf,faces,lines,bounds};
}
const rad=Math.PI/180;
function basis(yaw,pitch,roll){
  const a=Math.cos(yaw*rad),b=Math.sin(yaw*rad),c=Math.cos(pitch*rad),d=Math.sin(pitch*rad);
  const r=Math.cos(roll*rad),s=Math.sin(roll*rad);
  const right=[a,-b,0],up=[d*b,d*a,c];
  return [plus(times(right,r),times(up,-s)),plus(times(up,r),times(right,s)),[b*c,a*c,-d]];
}
function corners(bounds){
  const out=[];
  for(let b=0;b<8;b++)out.push(bounds.min.map((v,i)=>b&(1<<i)?bounds.max[i]:v));
  return out;
}
// A plate is also used on saved cards, comparison and the no-GPU path.
function plate(build){
  const parts=D.layers(build);
  const box=cube();
  for(const {k} of parts){
    const [x,y,w,h]=D.db.plates[k];box.add([x,y,0]);box.add([x+w,y+h,0]);
  }
  const [width,height]=box.size();
  const svg=document.createElementNS('http://www.w3.org/2000/svg','svg');
  svg.setAttribute('viewBox',`${box.min[0]-2} ${box.min[1]-2} ${width+4} ${height+4}`);
  svg.setAttribute('aria-hidden','true');
  for(const {k} of parts){
    const [x,y,w,h,shared]=D.db.plates[k];
    const node=document.createElementNS(svg.namespaceURI,'image');
    const stem=k.toLowerCase().replaceAll('.','--');
    for(const [attr,v] of Object.entries({x,y,width:w,height:h,href:(shared?'../media/items/':'plates/')+stem+'.webp'}))node.setAttribute(attr,v);
    svg.append(node);
  }
  return svg;
}
window.DCPlate=plate;

window.DCModel=function(panel,onSocket){
  const canvas=panel.querySelector('canvas');
  const still=panel.querySelector('.still');
  const lines=panel.querySelector('.leads');
  const reduced=window.matchMedia('(prefers-reduced-motion: reduce)');
  let gl,shader,cache=new Map(),loaded=0,frame=0;
  let spin=15,tilt=12,zoom=1,pan=[0,0],drag=false,socket=0;
  let split=false,hands=false,open=0,from=0,changed=0;
  let shown,mount,shot=-Infinity,recoil=0,paint=0,light=[0,0,0];
  let token=0,assembly=[],gloves=[],width=0,height=0,centres=[],pivot,hub;
  function init(){
    try{
      gl=canvas.getContext('webgl',{alpha:true,antialias:true,powerPreference:'low-power'});
      if(gl)shader=pipeline(gl);
    }catch(e){gl=null;console.warn(e);}
    panel.classList.toggle('drawing',!gl);
  }
  function fallback(b){
    still.replaceChildren(plate(b));
    still.hidden=false;canvas.hidden=true;lines.replaceChildren();
    panel.dataset.source='plates';panel.classList.add('drawing');
  }
  function clear(){
    if(gl)for(const mesh of cache.values())gl.deleteBuffer(mesh.buf);
    assembly=[];gloves=[];cache.clear();loaded=0;
  }
  function home(){
    spin=15;tilt=12;zoom=1;pan=[0,0];request();
  }
  async function display(b,s=socket){
    socket=s;
    if(shown&&D.code(shown)===D.code(b)){
      request();return;
    }
    const run=++token;shown=b;
    if(frame!==b.frame){
      home();frame=b.frame;clear();
    }
    if(!gl||!loaded)fallback(b);
    if(!gl)return;
    try{
      const pack=await rig(b.frame);
      if(run!==token||!gl)return;
      loaded=frame;
      mount=pack.mount;
      assembly=[];
      function add(layer){
        for(const part of D.sections(mount,layer)){
          const {s,k,section,include}=part,key=k+':'+section;
          if(!cache.has(key))cache.set(key,piece(gl,pack,k,include));
          (s===-2?gloves:assembly).push({...part,...cache.get(key)});
        }
      }
      for(const layer of D.layers(b))add(layer);
      // Gloves are excluded from the equipment layers, pins and pick targets.
      gloves=[];
      add({s:-2,k:'trigger'});add({s:-2,k:String(b.parts[6])});
      panel.dataset.source='mesh';
      panel.classList.remove('drawing');
      still.hidden=true;canvas.hidden=false;
      request();
    }catch(e){
      if(run!==token)return;
      clear();fallback(b);panel.classList.add('drawing');
      console.warn('Using registered artwork',e);
    }
  }
  function request(){if(!paint)paint=requestAnimationFrame(draw);}
  function pose(value,visible,axes){
    const homeAxes=basis(15,12,0),all=cube(),clip=cube();
    for(const part of visible){
      // Clear both undercuts before lifting the key out of the rail.
      const {travel,release,opening}=part;
      part.lift=times(travel,Math.max(0,value-release)/(1-release));
      if(opening)part.lift[1]+=opening*Math.min(1,value/release);
      all.add(plus(part.bounds.min,part.lift));all.add(plus(part.bounds.max,part.lift));
    }
    pivot=all.centre();
    for(const part of visible){
      for(const p of corners(part.bounds)){
        const v=minus(plus(p,part.lift),pivot);
        // The home framing is a size limit. Also protect the live
        // silhouette against the label rows when looking underneath.
        for(const basis of [homeAxes,axes])clip.add(basis.map(n=>Math.abs(dot(v,n))));
      }
    }
    hub=mount.pins.slice();
    for(const part of assembly){
      if(part.s<0)continue;
      const point=plus(part.bounds.centre(),part.lift);
      // A paired tank or grip has one label. Keep it on the visible half.
      if(part.section==='left'&&dot(point,axes[2])>dot(hub[part.s],axes[2]))continue;
      hub[part.s]=point;
    }
    if(shown.parts[8]===93&&!shown.parts[2])hub[2]=plus(hub[2],[-mount.extension,0,0]);
    if(shown.parts[3]===20)hub[3]=plus(hub[0],[.08,0,0]);
    const fit=times(clip.max,2);
    const labels=panel.querySelector('.sockets')?.offsetWidth>0;
    const room=labels&&width>645?Math.max(140,height-137):height-34;
    return zoom*Math.min(width*.92/fit[0],room/fit[1]);
  }
  function draw(now){
    paint=0;
    if(!loaded||!gl||!assembly.length||panel.hidden)return;
    width=panel.clientWidth;height=panel.clientHeight;
    if(!width||!height)return;
    const r=Math.min(2,devicePixelRatio,2560/width);
    const w=Math.round(width*r),h=Math.round(height*r);
    if(canvas.width!==w||canvas.height!==h){canvas.width=w;canvas.height=h;}
    gl.viewport(0,0,w,h);
    gl.clearColor(0,0,0,0);gl.clear(gl.COLOR_BUFFER_BIT|gl.DEPTH_BUFFER_BIT);
    let dt=Math.max(0,now-shot)/1000;
    const pulse=dt<.5&&!reduced.matches?Math.exp(-10*dt)*Math.sin(23*dt):0;
    const fade=clamp((dt-.002)/.076,0,1);
    const bright=reduced.matches?0:1-fade*fade*(3-2*fade);
    const axes=basis(spin,tilt,-recoil*pulse);
    // Base travel on elapsed time. Slow frames and an interrupted opening
    // must not leave the Hands view waiting for dozens of renders.
    const target=Number(split),duration=300*Math.abs(target-from);
    const t=reduced.matches||!duration?1:clamp((now-changed)/duration,0,1);
    open=t===1?target:from+(target-from)*t*t*(3-2*t);
    const held=hands&&open===0;
    const visible=held?assembly.concat(gloves):assembly;
    panel.dataset.view=held?'hands':open>0?'exploded':'assembled';
    const scale=pose(open,visible,axes);
    const centre=[width*(.5+pan[0])+pulse*recoil*scale*.007,height*(.5+pan[1])];
    const focus=minus(pivot,plus(times(axes[0],(centre[0]-width*.5)/scale),times(axes[1],(height*.5-centre[1])/scale)));
    const project=p=>[width*.5+dot(minus(p,focus),axes[0])*scale,height*.5-dot(minus(p,focus),axes[1])*scale];
    gl.uniformMatrix3fv(shader.spin,false,[0,1,2].flatMap(i=>axes.map(v=>v[i])));
    gl.uniform3fv(shader.pivot,focus);gl.uniform2f(shader.fit,2*scale/width,2*scale/height);
    gl.uniform3f(shader.flash,bright*light[0],bright*light[1],bright*light[2]);
    for(const edge of [0,1]){
      gl.uniform1f(shader.line,edge);
      for(const part of visible){
        gl.bindBuffer(gl.ARRAY_BUFFER,part.buf);
        gl.vertexAttribPointer(shader.pos,3,gl.FLOAT,false,40,0);
        gl.vertexAttribPointer(shader.face,3,gl.FLOAT,false,40,12);
        gl.vertexAttribPointer(shader.ink,4,gl.FLOAT,false,40,24);
        gl.uniform3fv(shader.lift,part.lift);
        gl.uniform1f(shader.select,Number(socket===part.s||socket===3&&shown.parts[3]===20&&part.s===0));
        if(!edge)gl.drawArrays(gl.TRIANGLES,0,part.faces);
        else gl.drawArrays(gl.LINES,part.faces,part.lines);
      }
    }
    centres=hub.map(project);
    // Select the closest visible component on a tap without costly colour readback.
    for(const part of assembly){
      const bounds=cube();
      for(const p of corners(part.bounds)){
        const v=plus(p,part.lift);bounds.add([...project(v),dot(v,axes[2])]);
      }
      part.pick=bounds;
    }
    connectors();
    if(open!==Number(split)||dt<.55)request();
  }
  function connectors(){
    const anchors=panel.querySelectorAll('.sockets button[data-slot]');
    if(!anchors.length||width<=645||panel.classList.contains('clean')){
      if(lines.childNodes.length)lines.replaceChildren();
      return;
    }
    const box=panel.getBoundingClientRect();
    if(anchors.length!==lines.childNodes.length){
      lines.innerHTML=Array.from(anchors,()=>'<g><path/><circle r="3.4"/></g>').join('');
    }
    anchors.forEach((el,i)=>{
      const s=Number(el.dataset.slot),[x,y]=centres[s],b=el.getBoundingClientRect();
      const start=b.left-box.left+b.width/2,top=b.y-box.y<height*.5;
      const origin=top?b.bottom-box.y:b.y-box.y;
      const joint=origin+(top?1:-1)*Math.min(25,Math.abs(y-origin)*.34);
      const line=lines.childNodes[i];
      line.style.display=x<0||x>width||y<0||y>height?'none':'';
      line.classList.toggle('active',s===socket);
      line.firstChild.setAttribute('d',`M${start} ${origin} V${joint} L${x} ${y}`);
      line.lastChild.setAttribute('cx',x);line.lastChild.setAttribute('cy',y);
    });
  }
  function pick(e){
    const b=canvas.getBoundingClientRect(),x=e.clientX-b.x,y=e.clientY-b.y;
    const under=assembly.filter(p=>p.s>=0&&p.pick&&p.pick.min[0]-4<=x&&p.pick.max[0]+4>=x&&p.pick.min[1]-4<=y&&p.pick.max[1]+4>=y);
    under.sort((a,b)=>a.pick.min[2]-b.pick.min[2]);
    if(under.length)onSocket(under[0].s);
  }
  const pointers=new Map();
  let start;
  function pinch(){
    if(pointers.size!==2)return;
    const [p,q]=pointers.values();
    return {x:(p.clientX+q.clientX)/2,y:(p.clientY+q.clientY)/2,
      span:Math.hypot(p.clientX-q.clientX,p.clientY-q.clientY)};
  }
  function scale(factor,from,to=from){
    const next=clamp(zoom*factor,.55,3.4);
    if(from){
      // Keep the model point under the cursor or the midpoint of a pinch.
      // Moving both fingers together pans without changing the magnification.
      const r=canvas.getBoundingClientRect();
      const centre=(i,a,b,origin,extent)=>clamp(
        pan[i]*next/zoom+((a-origin)/extent-.5)*(1-next/zoom)+(b-a)/extent,-.65,.65);
      pan=[centre(0,from.x,to.x,r.left,r.width),centre(1,from.y,to.y,r.top,r.height)];
    }
    zoom=next;request();
  }
  canvas.addEventListener('pointerdown',e=>{
    if(e.button>1||pointers.size>=2)return;
    canvas.setPointerCapture(e.pointerId);pointers.set(e.pointerId,e);
    if(pointers.size===1){start=e;drag=false;}
    else drag=true;
  });
  canvas.addEventListener('pointermove',e=>{
    const p=pointers.get(e.pointerId);if(!p)return;
    const dx=e.clientX-p.clientX,dy=e.clientY-p.clientY;
    const before=pinch();
    pointers.set(e.pointerId,e);
    drag=drag||Math.hypot(e.clientX-start.clientX,e.clientY-start.clientY)>4;
    if(!drag)return;
    if(before){
      const after=pinch();
      scale(before.span?after.span/before.span:1,before,after);
      return;
    }
    if(e.shiftKey||e.buttons===4){
      pan=[clamp(pan[0]+dx/width,-.65,.65),clamp(pan[1]+dy/height,-.65,.65)];
    }else{spin+=dx*.44;tilt=clamp(tilt+dy*.38,-89,89);}
    request();
  });
  canvas.addEventListener('pointerup',e=>{if(!drag&&pointers.has(e.pointerId))pick(e);});
  for(const type of ['pointercancel','lostpointercapture','pointerup'])canvas.addEventListener(type,e=>pointers.delete(e.pointerId));
  canvas.addEventListener('dblclick',home);
  canvas.addEventListener('wheel',e=>{
    if(!e.ctrlKey&&!e.shiftKey&&document.activeElement!==canvas)return;
    e.preventDefault();scale(Math.exp(-e.deltaY*.0015),{x:e.clientX,y:e.clientY});
  },{passive:false});
  canvas.addEventListener('keydown',e=>{
    if(e.key==='ArrowRight')spin+=10;
    else if(e.key==='ArrowLeft')spin-=10;
    else if(e.key==='ArrowUp')tilt-=10;
    else if(e.key==='ArrowDown')tilt+=10;
    else if(e.key==='Home')home();
    else if(e.key==='+'||e.key==='=')scale(1.2);
    else if(e.key==='-')scale(1/1.2);
    else return;
    tilt=clamp(tilt,-89,89);e.preventDefault();request();
  });
  canvas.addEventListener('webglcontextlost',e=>{
    e.preventDefault();token++;gl=null;clear();panel.classList.add('drawing');if(shown)fallback(shown);
  });
  canvas.addEventListener('webglcontextrestored',()=>{
    init();const b=shown;shown=null;if(b)display(b);
  });
  init();new ResizeObserver(request).observe(panel);document.fonts.ready.then(request);
  return {
    display,request,home,scale,turn:n=>{spin+=n;request();},
    view:v=>{
      from=open;changed=performance.now();
      split=v==='exploded';hands=v==='hands';
      if(reduced.matches){
        if(paint)cancelAnimationFrame(paint);
        draw(changed);
      }else request();
    },
    fire:r=>{
      shot=performance.now();recoil=r.kick;
      light=[r.red,r.green,r.blue].map(v=>r.flash*(.71*v+.26));
      request();
    }
  };
};
})();
