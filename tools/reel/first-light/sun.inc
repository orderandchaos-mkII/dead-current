// Rendered alternating bands of ink, based on a turbulent, rotating photosphere.
// The large occulting disc is the projected dimensional opening in the story.
void Camera::sun(float s,bool jet){
    float sec=jet?6+s:s;
    float collapse=smooth(sec,.43f,5.12f);
    float lens=smooth(sec,1.74f,5.25f);
    float sweep=jet?smooth(s,.3f,4):0;
    float acc=jet?s:sec-6;
    V centre=mix({576,374},{960,525},collapse)+V{-394*sweep,181*sweep};
    float r=12+430*collapse-129*sweep;
    V star=mix({1222,642},{960,525},smooth(sec,.9f,4.98f));
    float sunR=524-245*smooth(sec,1.35f,4.96f);
    float start=jet?smooth(s,.13f,1.22f):0;
    float flare=expf(-sq((sec-4.25f)*2.75f));
    paint(0x06060a);
    stars(sec,1+.035f*sec);
    // Hand-inked prominence curves round the star, anchored to two rotating footpoints.
    if(!jet && sec<4.61f){
        for(int i=0;i<14;i++){
            float a=noise.r[i+950]*6.283f+.056f*sec;
            float height=(12+sq(noise.r[411+i])*259)*(.72f+.11f*sinf(a*2+sec*1.4f));
            for(int j=0;j<29;j++){
                float q=noise.r[2392+29*i+j];
                P p;
                for(int k=0;k<=37;k++){
                    float u=k/37.f;
                    float h=height*(.57f+.7f*q)*sinf(u*pi)*(1+.15f*sinf(4*u+sec+i));
                    float ra=a+(.14f+noise.r[i+51]*.42f)*(u-.5f)+.089f*sinf(u*2*pi+sec*.54f+i)+q*.026f;
                    p.push_back(star+unit(ra)*(sunR-7+h+13*noise.at(u*45,i+sec+q*2)));
                }
                pathLine(p,1+q*2,j%4?rose:rag,.23f+noise.r[112+j]*.58f);
            }
        }
    }
    // Lensing and gas density are evaluated separately from the moving surface.
    float tx=-sec*1.89f;
    float cy=cosf(sec*.082f),sy=sinf(sec*.082f);
    scan([&](float x,float y,int bg){
        float dx=x-centre.x,dy=y-centre.y,rad=sqrtf(dx*dx+dy*dy);
        float dist=rad-r;
        if(dist<-.38f)return 0x030305;
        float xx=(x-star.x)/sunR,yy=(y-star.y)/sunR;
        float d2=xx*xx+yy*yy;
        float gra=noise.r[((int(y)&511)<<9)+(int(x)&511)];
        if(!jet && d2<1.14f){
            float z=sqrtf(max(0.f,1-d2));
            float ax=xx*cy+z*sy,az=z*cy-xx*sy;
            float nx=16*(ax+.2f*az)+sec*.4f,ny=16*(yy+.4f*az);
            float loop=noise.field(nx+tx*.33f,ny);
            float grain=noise.field(nx*3.42f+loop*6,ny*3.3f+tx*.52f+6*loop);
            float minor=noise.field(nx*9+3*grain,ny*15+tx*1.1f);
            float edge=(sqrtf(d2)-1)*sunR;
            float body=.45f*loop+.36f*grain+.19f*minor;
            float density=body+.056f*(gra-.5f)+.43f*(1-z)*.64f;
            if(edge<10*(grain-.5f)){
                float p=smooth(density,.24f,.83f);
                int colour=p<.27f?night:p<.49f?raspberry:p<.78f?rose:rag;
                if(density>.57f || minor>.71f)colour=rag;
                if(minor>.62f&&p>.27f&&gra>.65f)colour=rag;
                if(grain<.32f&&minor<.55f)colour=0x2a091f;
                bg=colour;
            }else if(edge<(body-.33f)*86)bg=grain>.59f?rag:rose;
        }
        // Angular density of the hot gas. Eased expansion keeps the edge alive
        // while the solar disc disappears behind the mouth of the break.
        float scale=72+.63f*r;
        float d=dist/scale;
        if(d<1.7f){
            float theta=atan2f(dy,dx);
            float phi=theta+.72f*d-.42f*sec;
            float n=noise.field(5.2f*cosf(phi)+d*1.3f,5.2f*sinf(phi)+d*1.3f+sec*.5f);
            float sw=theta+.72f*d+.21f*n-.25f*sec;
            float fuzz=noise.field(44*cosf(sw)+d*5,44*sinf(sw)+d*3+sec);
            float p=n*.58f+.42f*fuzz+(gra-.5f)*.14f-.43f*d+.11f*flare;
            if(p>.432f)bg=blend(bg,0x650733,min(1.f,.56f+lens));
            if(p>.51f)bg=rose;
            if(p>.673f)bg=rag;
            if(dist<2+r*.008f+2.3f*gra)bg=rag;
            else if(dist<3+r*.022f+4*gra)bg=rose;
        }
        return bg;
    });
    // Streams of plasma are pulled off the star into the moving inner rim.
    if(!jet && sec<5.18f){
        float life=smooth(sec,-.4f,.74f)*smooth(sec,5.18f,3.67f);
        for(int j=0;j<478;j++){
            float fan=(noise.r[5092+j]-.5f);
            V a=star+unit(3.98f+fan*.48f)*(sunR*.92f+fan*85);
            V d=centre+unit(-1.91f+fan*.57f)*(r+3);
            V b=a+V{-95,-169-fan*113};
            V e=d+V{415+190*fan,-169};
            float tail=frac(noise.r[j+80]+sec*(.45f+.66f*noise.r[901+j]));
            P arc;
            for(int k=0;k<=24;k++){
                float q=max(0.f,tail-(24-k)*.013f);
                V p=cubic(a,b,e,d,q);
                p.y+=sinf(q*13+sec*3)*fan*23;
                if(sq(p.x-centre.x)+sq(p.y-centre.y)>r*r)arc.push_back(p);
            }
            pathLine(arc,1+4*noise.r[j+253],j%4?rose:rag,life*.79f);
        }
    }
    // Tilted circular orbits, projected in front of and behind the opaque disc.
    if(r>36){
        const float tilt=-.18f+sweep*.16f;
        V ax=unit(tilt),ay=unit(tilt+pi/2);
        for(int j=0;j<1390;j++){
            float q=noise.r[j+2101];
            float radius=(1.11f+sq(q)*.91f);
            float speed=1.2f/(radius*sqrtf(radius));
            float angle=6.283f*noise.r[6000+j]+acc*speed;
            int col=j%12==0?cyan:j%4?rose:rag;
            float a=noise.r[903+j];
            float opa=lerp(.1f,.93f,a)*smooth(sec,.84f,4.7f);
            float size=(.61f+1.84f*noise.r[j+3001]);
            float thick=noise.r[3897+j]-.56f;
            P p;
            for(int k=0;k<=15;k++){
                float arc=angle+(k-15)*.018f*sq(a);
                float X=cosf(arc),Z=sinf(arc);
                float k2=(1.f/(1.f-Z*.08f))*r*radius;
                V position=ax*(X*k2)+ay*((.27f*Z+.067f*thick)*k2);
                if(Z<0&&sq(position.x)+sq(position.y)<sq(r))continue;
                p.push_back(centre+position);
            }
            if(a<.57f && !p.empty())disc(p.back(),size,col,opa);
            else pathLine(p,size,col,opa);
        }
    }
    float pulse=(.58f+.18f*cosf(3.7f*sec))*smooth(sec,1.18f,4.96f);
    V point=centre+unit(3.42f)*r;
    halo(point,147,rose,pulse);
    flint(point,85,rag,pulse,.71f);
    if(jet){
        // An ejection from the near side of the ring. The head of the stream
        // comes towards the lens. Each knot has its own depth and velocity.
        V core=centre+unit(-.75f)*r;
        float emit=smooth(s,.05f,.85f);
        halo(core,315,rose,emit*.92f);
        flint(core,261*emit,rag,emit,.51f);
        for(int i=0;i<1550;i++){
            float offset=i==0?0:noise.r[2390+i]*3.16f;
            float age=s-.65f-offset;
            if(age<=0)continue;
            float depth=2.5f-age*(.87f+noise.r[8808+i]*.96f);
            if(depth<=.06f)continue;
            float u=(2.5f/depth-1);
            float theta=noise.r[881+i]*2*pi;
            float scatter=(noise.r[407+i]*noise.r[502+i])*664+66;
            V flow=unit(theta)*scatter+V{455,-84};
            V tip=core+flow*u;
            if(tip.x<-400||tip.x>2420||tip.y<-600||tip.y>1610)continue;
            float b=(.6f+sq(noise.r[4357+i])*4)*(1+1.8f*u);
            V tail=mix(core,tip,.43f+noise.r[13159+i]*.41f);
            tapered(tail,tip,b*1.5f,i%8?rose:ice,.9f);
            if(i%5==0){
                disc(tip,b,rag);
                disc(tip,b*.65f,black);
            }else disc(tip,b*.45f,i%3?rose:rag);
        }
        if(s>2.5f){
            // One resolved heavy particle fills the lens before the cut to Earth.
            float phase=sat((s-2.5f)/1.5f);
            float k=phase/(1.037f-phase);
            V target=mix(core,{977,524},phase);
            float size=5+k*53;
            tapered(core,target,size*1.92f,rose);
            halo(target,size*1.94f,rose,.94f);
            disc(target,size*1.07f,rag);
            disc(target,size,0x05040b);
            disc(target,size*1.17f,rose,1,4);
            flint(target+unit(-.72f)*size,min(74.f,size*.82f),rag);
        }
        paint(rose,.079f*start);
    }
    paint(rag,flare*.18f);
}
