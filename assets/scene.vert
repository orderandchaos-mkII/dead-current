layout(location=0)in vec3 pos;
  layout(location=1)in vec3 rgb;
  layout(location=2)in vec3 normal;
  layout(location=3)in float mat;
  layout(location=4)in vec3 rest;
  uniform vec3 eye;
  uniform vec4 rot;
  uniform vec2 lens;
  uniform int mode;
  uniform float time,coordScale;
  out vec3 P,inkRGB,N,Fibre;
  flat out int M;
  void main(){
    vec3 v=pos*coordScale;
    M=int(mat+.1);N=normal;inkRGB=rgb;
    if(M==4){
      float gust=sin(v.x*.43+v.z*.28+time*2.4)+.5*sin(v.z*.9+time*4.1);
      v.x+=.113*gust*normal.y*min(1.,rest.x/232.);
      inkRGB*=.7+.36*min(1.,rest.x/255.);
    }
    P=v;
    // Positions in the undeformed costume keep pigment on the cloth even
    // as a skinned character crosses the scene or rotates on the lightbox.
    Fibre=(mode==0 && (M==12 || (M>=54 && M<=59))) ? rest*.125 : rest;
    if(M>=20 && M<45)Fibre=rest/255.;
    if(mode==4){
      gl_Position=vec4(v.x*lens.x,(v.y-1.04)*lens.y-.072,-v.z*.49,1.);
      return;
    }
    vec3 d=v-eye;
    float f=d.x*rot.x-d.z*rot.y;
    vec3 q=vec3(d.x*rot.y+d.z*rot.x,d.y*rot.w-f*rot.z,f*rot.w+d.y*rot.z);
    if(mode==1){gl_Position=vec4(v.xy,.99999,1.);return;}
    if(mode==2)q=v;
    gl_Position=vec4(q.xy*lens,q.z*1.00026-.07001,q.z);
  }
