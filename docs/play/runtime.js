/* The game owns its state. This file implements its platform calls only. */
(() => {
  'use strict';
  const read = new TextDecoder(), write = new TextEncoder();
  const saveNames = ['profile.bin','preferences.ini'];
  const storageKey = name => 'dead-current:solo:' + name;

  // No site-wide state. Only the two files written by the game's save code
  // can be committed, and a failed persistent write keeps the last good copy.
  function files(memory, assets, storage) {
    const local = new Map();
    let lastProfile;
    for (const name of saveNames) {
      const data = storage?.getItem(storageKey(name));
      if (name==='profile.bin') lastProfile=data;
      if (data && data.length < 4000000) {
        try { local.set(name, Uint8Array.from(atob(data), c => c.charCodeAt(0))); }
        catch { /* Invalid development save. App::loadProfile starts fresh. */ }
      }
    }
    function data(path) {
      const name=memory.string(path);
      return assets.get(name) ?? local.get(name);
    }
    return {
      webSize: p => data(p)?.byteLength ?? -1,
      webRead(p, to, start, n) {
        const src=data(p);
        if (!src || start<0 || n<0 || start+n>src.byteLength) return -1;
        memory.u8().set(src.subarray(start,start+n),to);
        return n;
      },
      webWrite(p, from, n) {
        const name=memory.string(p);
        if (!saveNames.some(k => name===k+'.tmp') || n<0 || n>3000000) return -1;
        local.set(name,memory.u8().slice(from,from+n));
        return n;
      },
      rename(a,b) {
        const src=memory.string(a), dst=memory.string(b);
        const bytes=local.get(src);
        if (!saveNames.includes(dst) || src!==dst+'.tmp' || !bytes) return -1;
        if (storage) {
          let encoded='';
          for (let i=0;i<bytes.length;i+=8192)
            encoded+=String.fromCharCode(...bytes.subarray(i,i+8192));
          try {
            const key=storageKey(dst), value=btoa(encoded);
            // A stale tab must not write its kit back over a reset or a
            // newer save on pagehide. Settings can still be saved separately.
            if (dst==='profile.bin' && storage.getItem(key)!==lastProfile) return -1;
            storage.setItem(key,value);
            if (dst==='profile.bin') lastProfile=value;
          } catch { return -1; }
        }
        local.set(dst,bytes);
        local.delete(src);
        return 0;
      },
      remove(p) {
        const file=memory.string(p);
        return file.endsWith('.tmp') && local.delete(file) ? 0 : -1;
      }
    };
  }

  function graphics(m, gl) {
    // Index zero is GL's null object. Native code allocates a fixed set of
    // buffers, render targets, programs and uniform locations during startup.
    const objects=[null];
    const bind=o => o==null ? 0 : objects.push(o)-1;
    const location=i => objects[i] ?? null;
    function pixels(ptr,w,h,d,format) {
      if (!ptr) return null;
      // RG8 interleaves standing water and roof coverage on the same grid.
      const channels=format===0x1908 ? 4 : format===0x1907 ? 3 : format===0x8227 ? 2 : 1;
      return m.u8().subarray(ptr,ptr+w*h*d*channels);
    }
    function info(log,limit,used,out) {
      const data=write.encode(log||'').subarray(0,Math.max(0,limit-1));
      if (used) m.i32()[used>>>2]=data.length;
      if (limit) { m.u8().set(data,out); m.u8()[out+data.length]=0; }
    }
    const abi={
      webTextureLimit() { return gl.getParameter(gl.MAX_TEXTURE_SIZE); },
      webAnisotropy() {
        const ext=gl.getExtension('EXT_texture_filter_anisotropic');
        return ext ? gl.getParameter(ext.MAX_TEXTURE_MAX_ANISOTROPY_EXT) : 1;
      },
      glDeleteTextures(n,ptr) {
        for (let i=0;i<n;i++) {
          const id=m.i32()[(ptr>>>2)+i];
          if (!objects[id]) continue;
          gl.deleteTexture(objects[id]);
          objects[id]=null;
        }
      },
      glCreateShader: type=>bind(gl.createShader(type)),
      glCreateProgram: ()=>bind(gl.createProgram()),
      glShaderSource(id,count,strings,lengths) {
        let code='';
        for (let i=0;i<count;i++) {
          const p=m.i32()[(strings>>>2)+i], n=lengths ? m.i32()[(lengths>>>2)+i] : -1;
          code+=n<0 ? m.string(p) : read.decode(m.u8().subarray(p,p+n));
        }
        gl.shaderSource(objects[id],code);
      },
      glAttachShader: (p,s)=>gl.attachShader(objects[p],objects[s]),
      glCompileShader: s=>gl.compileShader(objects[s]),
      glLinkProgram: p=>gl.linkProgram(objects[p]),
      glDeleteShader: s=>gl.deleteShader(objects[s]),
      glGetShaderiv(s,n,o) { m.i32()[o>>>2]=+gl.getShaderParameter(objects[s],n); },
      glGetProgramiv(p,n,o) { m.i32()[o>>>2]=+gl.getProgramParameter(objects[p],n); },
      glGetShaderInfoLog: (s,...args)=>info(gl.getShaderInfoLog(objects[s]),...args),
      glGetProgramInfoLog: (p,...args)=>info(gl.getProgramInfoLog(objects[p]),...args),
      glUseProgram: p=>gl.useProgram(objects[p]),
      glGetUniformLocation: (p,key)=>bind(gl.getUniformLocation(objects[p],m.string(key))) || -1,
      glUniform3fv(i,count,ptr) {
        gl.uniform3fv(location(i),m.f32().subarray(ptr>>>2,(ptr>>>2)+3*count));
      },
      glUniform4fv(i,count,ptr) {
        gl.uniform4fv(location(i),m.f32().subarray(ptr>>>2,(ptr>>>2)+4*count));
      },
      glClearBufferfv: (which,attachment,data)=>gl.clearBufferfv(which,attachment,m.f32().subarray(data>>>2,(data>>>2)+4)),
      glBufferSubData: (target,offset,size,ptr)=>gl.bufferSubData(target,offset,m.u8().subarray(ptr,ptr+size)),
      glBufferData: (target,size,ptr,usage)=>gl.bufferData(target,ptr ? m.u8().subarray(ptr,ptr+size) : size,usage),
      glTexImage2D: (t,l,i,w,h,b,f,ty,p)=>gl.texImage2D(t,l,i,w,h,b,f,ty,pixels(p,w,h,1,f)),
      glTexImage3D: (t,l,i,w,h,d,b,f,ty,p)=>gl.texImage3D(t,l,i,w,h,d,b,f,ty,pixels(p,w,h,d,f)),
      glTexSubImage3D: (t,l,x,y,z,w,h,d,f,ty,p)=>gl.texSubImage3D(t,l,x,y,z,w,h,d,f,ty,pixels(p,w,h,d,f)),
      glTexSubImage2D: (t,l,x,y,w,h,f,ty,p)=>gl.texSubImage2D(t,l,x,y,w,h,f,ty,pixels(p,w,h,1,f)),
      glDrawBuffers: (n,ptr)=>gl.drawBuffers(m.i32().subarray(ptr>>>2,(ptr>>>2)+n)),
      glFramebufferTexture2D: (t,a,b,o,l)=>gl.framebufferTexture2D(t,a,b,objects[o],l),
      glFramebufferRenderbuffer: (t,a,b,o)=>gl.framebufferRenderbuffer(t,a,b,objects[o]),
      glBindVertexArray: id=>gl.bindVertexArray(objects[id])
    };
    for (const type of ['Buffer','VertexArray','Texture','Framebuffer','Renderbuffer']) {
      abi['glGen'+type+'s']=(n,ptr)=>{
        for (let i=0;i<n;i++) m.i32()[(ptr>>>2)+i]=bind(gl['create'+type]());
      };
      if (type!=='VertexArray') abi['glBind'+type]=(target,id)=>gl['bind'+type](target,objects[id]);
    }
    for (const type of ['1i','1f','2f','3f','4f']) {
      abi['glUniform'+type]=(id,...args)=>gl['uniform'+type](location(id),...args);
    }
    for (const op of ['ActiveTexture','BlendFunc','BlendFuncSeparate','CheckFramebufferStatus','Clear','ClearColor',
        'ColorMask','CopyTexSubImage2D','DepthMask','DepthFunc','Disable','DrawArrays','DrawArraysInstanced',
        'Enable','EnableVertexAttribArray','VertexAttribDivisor',
        'GenerateMipmap','PolygonOffset','ReadBuffer','RenderbufferStorage','Scissor','TexParameteri','VertexAttribPointer','Viewport']) {
      const method=op[0].toLowerCase()+op.slice(1);
      abi['gl'+op]=(...args)=>gl[method](...args);
    }
    return abi;
  }

  async function create(wasm, assets, storage, gl) {
    let heap, bytes, ints, floats;
    // A district change or large model upload may grow memory between calls.
    function refresh() {
      if (bytes?.buffer===heap.buffer) return;
      bytes=new Uint8Array(heap.buffer);
      ints=new Int32Array(heap.buffer);
      floats=new Float32Array(heap.buffer);
    }
    const m={
      u8(){refresh();return bytes;}, i32(){refresh();return ints;}, f32(){refresh();return floats;},
      string(ptr){ refresh(); return read.decode(bytes.subarray(ptr,bytes.indexOf(0,ptr))); }
    };
    const env={
      ...files(m,assets,storage),
      ...graphics(m,gl),
      webFatal(ptr) { throw Error(m.string(ptr)); },
      SDL_GetTicks: ()=>BigInt(Math.floor(performance.now())),
      dcEpochSeconds: ()=>Math.floor(Date.now()/1000),
      SDL_GetWindowFlags: ()=>0n
    };
    // No SDL window exists here. Settings disables native window modes.
    for (const call of ['GetWindowSize','GL_GetCurrentContext','GL_GetSwapInterval','GL_SetSwapInterval',
       'GetDesktopDisplayMode','GetDisplayForWindow','GetDisplayUsableBounds','GetWindowBordersSize',
       'RestoreWindow','SetWindowFullscreen','SetWindowRelativeMouseMode','SetWindowSize','SyncWindow']) {
      env['SDL_'+call]=()=>0;
    }
    const module=await WebAssembly.compile(wasm);
    const missing=WebAssembly.Module.imports(module).filter(i => i.module!=='env' || !env[i.name]);
    if (missing.length) throw Error('Unsupported runtime imports: '+missing.map(i=>i.name).join(', '));
    const {exports:api}=await WebAssembly.instantiate(module,{env});
    heap=api.memory;
    api.__wasm_call_ctors();
    return api;
  }

  // Keep the scheduling horizon short on steady displays so a turn is
  // audible quickly. A long frame increases the reserve immediately.
  // Drain it gradually without cutting a buffer or shifting playback rate.
  function stereoOutput() {
    const frames=1024, rate=48000;
    let next=0, previous=-1, reserve=.080;
    return (audio,api)=>{
      if (audio?.state!=='running') return;
      const now=audio.currentTime;
      if (previous>=0) {
        const elapsed=now-previous;
        reserve=Math.min(.12,Math.max(.037,elapsed*1.45+.006,reserve-elapsed*.032));
      }
      previous=now;
      if (!next || next<now) next=now+.006;
      while (next<now+reserve) {
        const ptr=api.dcMix(frames);
        if (!ptr) break;
        // Web Audio resamples the stereo pair together at the device rate.
        const samples=new Float32Array(api.memory.buffer,ptr,frames*2);
        const buffer=audio.createBuffer(2,frames,rate);
        const l=buffer.getChannelData(0),r=buffer.getChannelData(1);
        for(let i=0;i<frames;i++) { l[i]=samples[2*i]; r[i]=samples[2*i+1]; }
        const node=audio.createBufferSource();
        node.buffer=buffer;
        node.connect(audio.destination);
        node.start(next);
        next+=frames/rate;
      }
    };
  }

  // Match the native range. Letterbox portrait and extremely wide windows,
  // keep the pixel budget bounded independently of browser zoom and HiDPI.
  function fit(w,h,dpr=1) {
    w=Math.max(1,w); h=Math.max(1,h);
    const aspect=Math.min(2.4,Math.max(1.5,w/h));
    const cssW=Math.min(w,h*aspect), cssH=cssW/aspect;
    const scale=Math.min(Math.max(1,dpr),1920/cssW,1080/cssH);
    const height=Math.max(2,Math.round(cssH*scale));
    const width=Math.min(1920,Math.round(height*aspect));
    return {width,height,cssW,cssH};
  }
  const runtime={create,fit,stereoOutput,profileKey:storageKey('profile.bin')};
  if (typeof module!=='undefined' && module.exports) module.exports=runtime;
  else window.DeadCurrent=runtime;
})();
