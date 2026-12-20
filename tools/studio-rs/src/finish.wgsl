// Shared viewport and headless resolve. The first pass leaves reflection
// strength in alpha, so walls and dry materials never reflect an upside-down sky.
@group(0) @binding(1) var scene: texture_2d<f32>;
@group(0) @binding(2) var linear_sampler: sampler;
@group(0) @binding(3) var depth: texture_depth_2d;

struct BlitOut {
    @builtin(position) pos: vec4<f32>,
    @location(0) uv: vec2<f32>,
};

@vertex
fn vs_blit(@builtin(vertex_index) i:u32) -> BlitOut {
    let xy=vec2<f32>(f32((i<<1u)&2u),f32(i&2u));
    var out:BlitOut;
    out.pos=vec4<f32>(xy*2.0-1.0,0.0,1.0);
    out.uv=vec2<f32>(xy.x,1.0-xy.y);
    return out;
}

fn at(uv:vec2<f32>)->vec4<f32>{
    return textureSampleLevel(scene,linear_sampler,uv,0.0);
}
fn depth_at(uv:vec2<f32>)->f32{
    let size=vec2<i32>(textureDimensions(depth));
    return textureLoad(depth,clamp(vec2<i32>(uv*vec2<f32>(size)),vec2<i32>(0),size-1),0);
}
fn world(uv:vec2<f32>,z:f32)->vec3<f32>{
    let v=u.inverse_vp*vec4<f32>(uv*vec2<f32>(2.0,-2.0)+vec2<f32>(-1.0,1.0),z,1.0);
    return v.xyz/v.w;
}
fn hash(p:vec2<f32>)->f32{
    let a=fract(vec3<f32>(p.xyx)*0.1031);
    let b=a+dot(a,a.yzx+33.33);
    return fract((b.x+b.y)*b.z);
}

// March the view ray reflected by a horizontal surface and refine a crossing
// in the depth buffer. Missing or offscreen rays fade to the lit base colour.
fn reflection(p:vec3<f32>,v:vec3<f32>,texel:vec2<f32>,rough:f32)->vec4<f32>{
    let ray=reflect(-v,vec3<f32>(0.0,1.0,0.0));
    let origin=u.view_proj*vec4<f32>(p,1.0);
    let step=u.view_proj*vec4<f32>(ray,0.0);
    var last=0.0;
    var t=0.11;
    for(var j=0;j<27;j++){
        let clip=origin+t*step;
        let coord=clip.xy/clip.w*vec2<f32>(0.5,-0.5)+0.5;
        let edge=min(coord,vec2<f32>(1.0)-coord);
        if(clip.w<=0.0 || min(edge.x,edge.y)<0.002){break;}
        let z=depth_at(coord);
        let pixel_w=1.0/(u.inverse_vp[2].w*z+u.inverse_vp[3].w);
        let delta=clip.w-pixel_w;
        if(delta>=0.0 && delta<0.10+(t-last)*1.7){
            var a=last;
            var b=t;
            var uv=coord;
            for(var i=0;i<4;i++){
                let m=(a+b)*0.5;
                let q=origin+step*m;
                uv=q.xy/q.w*vec2<f32>(0.5,-0.5)+0.5;
                if(q.z/q.w>depth_at(uv)){b=m;}else{a=m;}
            }
            let fade=smoothstep(0.0,0.08,min(edge.x,edge.y))*(1.0-smoothstep(16.0,44.0,t));
            let r=texel*vec2<f32>(0.35,1.0)*(0.45+rough*2.5);
            let c=0.5*at(uv).rgb+0.25*(at(uv-r).rgb+at(uv+r).rgb);
            return vec4<f32>(c,fade);
        }
        last=t;
        t=t*1.175+0.094;
    }
    return vec4<f32>(0.0);
}

@fragment
fn fs_blit(in:BlitOut)->@location(0) vec4<f32> {
    let uv=in.uv;
    let base=at(uv);
    let z=depth_at(uv);
    let texel=1.0/vec2<f32>(textureDimensions(scene));
    let p=world(uv,z);
    let n0=cross(dpdy(p),dpdx(p));
    let n=n0*inverseSqrt(max(dot(n0,n0),0.0000000001));
    let v=normalize(u.eye_cut.xyz-p);
    let d=distance(u.eye_cut.xyz,p);
    let night=smoothstep(0.0,2.0,u.flags.z);
    let grain=hash(floor(uv/texel))-0.5;
    var col=base.rgb;
    if(z<0.9999999 && d<130.0 && u.trace_opts.w<0.5){
        // Short-range hemispherical depth samples ground the feet of chairs,
        // the foot of a facade and the contact between two panels.
        var occ=0.0;
        let radius=clamp(0.57/d,0.005,0.058);
        for(var i=0;i<12;i++){
            let a=f32(i)*2.39996;
            let q=uv+radius*(0.11+0.075*f32(i))*vec2<f32>(cos(a),sin(a));
            let delta=world(q,depth_at(q))-p;
            let len=length(delta);
            occ+=max(0.0,dot(delta,n)/max(len,0.001)-0.09)*(1.0-smoothstep(0.06,1.15,len));
        }
        col*=1.0-clamp(occ*0.196,0.0,0.60);
        if(night>0.0 && base.a>0.03 && v.y>0.001 && d<58.0){
            let noise=grain*0.13+0.42*hash(floor(p.xz*vec2<f32>(4.0,64.0)));
            let reflected=reflection(p,v,texel,1.0-base.a+noise);
            let fresnel=0.32+0.68*pow(1.0-v.y,2.0);
            let factor=base.a*reflected.a*(0.63+night*0.37)*fresnel;
            col=col*(1.0-0.52*factor)+reflected.rgb*factor;
        }
    }
    if(night>0.0){
        // A soft shoulder on self-lit surfaces plus a small halation halo.
        var glow=vec3<f32>(0.0);
        for(var i=0;i<20;i++){
            let a=f32(i)*2.39996;
            let r=1.5+0.10*f32(i*i);
            let c=at(uv+vec2<f32>(cos(a),sin(a))*texel*r).rgb;
            glow+=max(c-0.44,vec3<f32>(0.0))/(1.0+r*0.105);
        }
        col+=glow*(0.038+0.051*night);
        let offset=uv-0.5;
        col*=1.0-night*0.48*dot(offset,offset);
        col=mix(col,vec3<f32>(1.0)-exp(-col*1.17),0.86);
        col+=grain*0.005;
    }
    col=max(col,vec3<f32>(0.0));
    if(u.render.y>0.5){
        col=select(12.92*col,1.055*pow(col,vec3<f32>(1.0/2.4))-0.055,col>vec3<f32>(0.0031308));
    }
    return vec4<f32>(col,1.0);
}
