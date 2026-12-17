// An on-demand turntable for the native LOD0 mesh export. No engine download.
(() => {
  'use strict';
  const sources = window.DCMeshes = Object.create(null);
  const requests = new Map();

  function load(slug) {
    if (!window.DCData.models.includes(slug)) throw Error('Unknown figure');
    if (sources[slug]) return Promise.resolve(sources[slug]);
    if (!requests.has(slug)) {
      requests.set(slug, new Promise((resolve, reject) => {
        const script = document.createElement('script');
        script.src = 'media/models/' + slug + '.js';
        script.onload = () => sources[slug] ? resolve(sources[slug]) : reject(Error('Empty figure'));
        script.onerror = () => reject(Error('Could not load figure'));
        document.head.append(script);
      }).finally(() => requests.delete(slug)));
    }
    return requests.get(slug);
  }

  // The export is a single mesh with interleaved position, normal and colour.
  // Its material batches share the same vertex buffer.
  function unpack(encoded) {
    const bytes = Uint8Array.from(atob(encoded), c => c.charCodeAt(0));
    const view = new DataView(bytes.buffer);
    const word = at => view.getUint32(at, true);
    if (word(0)!==0x46546c67 || word(4)!==2 || word(8)!==bytes.length || word(16)!==0x4e4f534a)
      throw Error('Invalid GLB');
    const end = 20+word(12);
    const scene = JSON.parse(new TextDecoder().decode(bytes.subarray(20,end)));
    if (word(end+4)!==0x004e4942 || end+8+word(end)!==bytes.length) throw Error('Missing BIN chunk');
    const bin = bytes.subarray(end+8);
    const batches = scene.meshes[0].primitives;
    const {min,max} = scene.accessors[batches[0].attributes.POSITION];
    const radius = Math.hypot(Math.max(-min[0],max[0]),Math.max(-min[2],max[2]));
    function stream(n) {
      const a = scene.accessors[n], b = scene.bufferViews[a.bufferView];
      return {offset:(a.byteOffset||0)+(b.byteOffset||0),stride:b.byteStride||0,
              type:a.componentType,count:a.count};
    }
    const attrs = ['POSITION','NORMAL','COLOR_0'].map(k => stream(batches[0].attributes[k]));
    const groups = batches.map(p => ({...stream(p.indices),glow:scene.materials[p.material].emissiveFactor}));
    if (groups.some(g => g.type!==5123 || g.offset+g.count*2>bin.length) ||
        attrs.some(a => a.type!==5126 || a.offset+(a.count-1)*a.stride+12>bin.length))
      throw Error('Unrecognised figure layout');
    return {bin,attrs,groups,radius,height:max[1]-min[1],middle:(max[1]+min[1])/2};
  }

  const vertex = `#version 300 es
    layout(location=0) in vec3 pos;
    layout(location=1) in vec3 norm;
    layout(location=2) in vec3 tint;
    uniform vec4 camera;
    uniform float middle;
    out vec3 normal, albedo;
    void main() {
      mat2 turn=mat2(camera.x,-camera.y,camera.y,camera.x);
      vec3 p=pos;
      p.xz=turn*p.xz;
      normal=norm;
      normal.xz=turn*norm.xz;
      albedo=tint;
      gl_Position=vec4(p.x*camera.z,(p.y-middle)*camera.w+0.06,-p.z*0.25,1.0);
    }`;
  const fragment = `#version 300 es
    precision highp float;
    in vec3 normal,albedo;
    uniform vec3 glow;
    out vec4 pixel;
    void main() {
      vec3 n=normalize(normal);
      float key=dot(n,normalize(vec3(-0.56,0.73,0.48)));
      float level=0.34+0.43*smoothstep(-0.18,-0.11,key)+0.36*smoothstep(0.40,0.47,key);
      float rim=pow(1.0-abs(n.z),3.);
      vec3 light=mix(vec3(0.60,0.70,1.),vec3(1.,0.96,0.86),level*0.9);
      vec3 colour=albedo*level*light + glow*0.86;
      colour+=mix(vec3(0.12,0.79,0.64),vec3(1.,0.10,0.28),step(0.,n.x))*rim*0.35;
      colour*=mix(0.23,1.,smoothstep(0.03,0.12,abs(n.z)));
      pixel=vec4(pow(max(colour,vec3(0.)),vec3(0.455)),1.);
    }`;

  function renderer(canvas) {
    const gl = canvas.getContext('webgl2',{alpha:true,depth:true,antialias:true});
    if (!gl) throw Error('WebGL 2 unavailable');
    const program = gl.createProgram();
    for (const [kind,code] of [[gl.VERTEX_SHADER,vertex],[gl.FRAGMENT_SHADER,fragment]]) {
      const shader = gl.createShader(kind);
      gl.shaderSource(shader,code);
      gl.compileShader(shader);
      if (!gl.getShaderParameter(shader,gl.COMPILE_STATUS)) throw Error(gl.getShaderInfoLog(shader));
      gl.attachShader(program,shader);
      gl.deleteShader(shader);
    }
    gl.linkProgram(program);
    if (!gl.getProgramParameter(program,gl.LINK_STATUS)) throw Error(gl.getProgramInfoLog(program));
    gl.useProgram(program);
    const camera = gl.getUniformLocation(program,'camera'), middle = gl.getUniformLocation(program,'middle');
    const glow = gl.getUniformLocation(program,'glow');
    gl.bindBuffer(gl.ARRAY_BUFFER,gl.createBuffer());
    gl.bindBuffer(gl.ELEMENT_ARRAY_BUFFER,gl.createBuffer());
    gl.enable(gl.DEPTH_TEST);
    let model;
    return {
      set(mesh) {
        model=mesh;
        // A separate index target is required by WebGL. Copy just the used ranges.
        const start = Math.min(...model.groups.map(g=>g.offset));
        gl.bufferData(gl.ARRAY_BUFFER,model.bin.subarray(0,start),gl.STATIC_DRAW);
        gl.bufferData(gl.ELEMENT_ARRAY_BUFFER,model.bin.subarray(start),gl.STATIC_DRAW);
        for(const group of model.groups) group.offset-=start;
        model.attrs.forEach((a,i)=>{
          gl.enableVertexAttribArray(i);
          gl.vertexAttribPointer(i,3,a.type,false,a.stride,a.offset);
        });
        gl.uniform1f(middle,model.middle);
      },
      draw(yaw) {
        if (!model || canvas.hidden) return;
        const dpr=Math.min(2,window.devicePixelRatio||1);
        const w=Math.round(canvas.clientWidth*dpr), h=Math.round(canvas.clientHeight*dpr);
        if (!w || !h) return;
        if (canvas.width!==w || canvas.height!==h) { canvas.width=w; canvas.height=h; }
        gl.viewport(0,0,w,h);
        gl.clear(gl.COLOR_BUFFER_BIT|gl.DEPTH_BUFFER_BIT);
        const scale=Math.min(1.68/model.height,0.93*w/(h*model.radius));
        gl.uniform4f(camera,Math.cos(yaw),Math.sin(yaw),scale*h/w,scale);
        for (const group of model.groups) {
          gl.uniform3fv(glow,group.glow);
          gl.drawElements(gl.TRIANGLES,group.count,group.type,group.offset);
        }
      }
    };
  }

  function turntable(canvas) {
    let engine, epoch=0, yaw=0, lastX=null, frame=0;
    const redraw=()=>{
      if (frame || canvas.hidden) return;
      frame=requestAnimationFrame(()=>{ frame=0; engine?.draw(yaw); });
    };
    function turn(step) { yaw+=step; redraw(); }
    canvas.addEventListener('pointerdown',e=>{
      if(!e.isPrimary) return;
      lastX=e.clientX;
      canvas.setPointerCapture(e.pointerId);
    });
    canvas.addEventListener('pointermove',e=>{
      if(lastX==null || !e.isPrimary) return;
      turn((e.clientX-lastX)*Math.PI*2/Math.max(180,canvas.clientWidth));
      lastX=e.clientX;
    });
    canvas.addEventListener('lostpointercapture',()=>lastX=null);
    canvas.addEventListener('keydown',e=>{
      if (!['ArrowLeft','ArrowRight'].includes(e.key)) return;
      e.preventDefault();
      turn(e.key==='ArrowLeft' ? -0.22 : 0.22);
    });
    if ('ResizeObserver' in window) new ResizeObserver(redraw).observe(canvas);
    window.addEventListener('resize',redraw);
    return {
      hide(){ ++epoch; canvas.hidden=true; lastX=null; },
      turn:dir=>turn(dir*Math.PI/6),
      async show(slug) {
        const id=++epoch;
        canvas.hidden=true;
        const data=await load(slug);
        if (id!==epoch) return false;
        engine ||= renderer(canvas);
        engine.set(unpack(data));
        yaw=-0.26;
        canvas.hidden=false;
        redraw();
        return true;
      }
    };
  }
  window.DCFigure={turntable,unpack};
})();
