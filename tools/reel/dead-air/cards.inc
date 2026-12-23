// Titles stay in the same 1920 x 1080 gate as the game. Positions are pixels.
void Screen::phone(){
    // Follow the pulse from the telephone to the tape reel.
    float k=out((75-n)/6.f);
    grad(0,630,120,1080,{{0,ink,0},{1,0x050819,.67f*k}});
    Scoped state(c);cairo_translate(c,112-84*(1-k),750);
    if(k<.02f)return;
    block("DEAD CURRENT",0,0,64*k,paper,0,578,true);
    signal(n,1,105,566*k,26,mint,78);
}
void Screen::briefing(const Surface &s){
    int j=e.i;
    float travel=1-out(j/11.f);
    image(s,220,-93,2190);
    grad(890,980,1390,-20,{{0,0x09071c,.98f},{.48f,0x0a0b22,.89f},{1,0x290d32,.58f}});
    glow(1600,880,770,0x94134a,.21f);
    dots(700,0,1220,1080,9.2f,1.84f,ink,.33f);
    // Ink portrait in a tapering, misregistered panel.
    const float edge=902-62*t-720*travel;
    {
        Scoped save(c);
        path({{0,0},{edge+79,0},{edge-94,1080},{0,1080}});
        cairo_clip(c);
        image(a.mara,-156-t*65-300*travel,-50-92*t,1175+140*t);
        grad(0,1040,84,690,{{0,0x210926,.53f},{1,0x200928,0}});
        glow(-145,880,588,0x9e164b,.32f);
    }
    line(edge+79,0,edge-94,1080,32,ink);
    line(edge+71,0,edge-102,1080,12,mint);
    line(edge+100,0,edge-73,1080,9,pink);
    // The two lines of the contract are revealed in the rhythm of the call.
    float x=1028-21*t+84*travel;
    stripes(x,199,35,pink);
    text("MARA VENN",x+74,231,43,paper,0,5,1);
    line(x+391,217,1774,217,2,paper,.39f);
    float k=out(j/8.f),h=out((j-50)/8.f);
    text("My brother went",x,394+23*(1-k),83,paper,0,0,0,k,785);
    text("off air in 1980.",x,491+23*(1-k),83,paper,0,0,0,k,785);
    text("Last night his voice",x,677+35*(1-h),83,paper,0,0,0,h,785);
    text("came back.",x,774+35*(1-h),83,mint,0,0,0,h);
    float last=out((j-55)/11.f);
    if(last>0)poly({{x,802},{x+434*last,795},{x+367*last,803},{x+21,811}},pink,.96f);
    if(j<7||j>114)paint(ink,.21f*(1-min(out(j/6.f),out((120-j)/6.f))));
}

void Screen::contract(const Surface &s){
    float k=out(e.i/7.f),l=out((e.i-4)/8.f);
    // Push Lamplighter to the right without cropping the face or making a cutout.
    base(s,1.26f+.065f*t,642,487);
    grad(267,482,1268,624,{{0,ink,1},{.55f,ink,.78f},{1,ink,0}});
    glow(215,865,810,0xb41656,.23f);
    shadeEdges(.26f,1290,523);
    float x=164-35*t;
    if(spot>=0){
        Scoped state(c);
        cairo_translate(c,x,348);cairo_rotate(c,-.051f);
        block("DEAD",31,0,154,paper,0,608,true);
        block("CURRENT",0,179,156,paper,0,852,true);
        signal(spot,7,426,789,54,mint,91);
        return;
    }
    stripes(x+29,269,31,pink);
    text("CONTRACT   /   140 CR",x+95,298,40,mint,0,3,1,1,721);
    {
        Scoped state(c);
        cairo_translate(c,x+23-401*(1-k),381);
        block("BRING ME",0,0,160,paper,0,853);
    }
    if(l>0)block("THE TAPE.",x-240*(1-l),567,166,pink,0,892);
}

void Screen::bench(const Surface &s){
    paint(ink);
    glow(1089,537,978,0x18435e,.89f);
    glow(724,680,801,0x70305f,.53f);
    for(int j=-1;j<=25;j++)line(85*j+t*18,0,85*j-66+t*18,1080,1.7f,0x9fe8ed,.087f);
    for(int j=-1;j<=13;j++)line(0,j*85+32*t,1920,j*85+32*t,1.7f,0x9fe8ed,.087f);
    const float burst=smooth(e.i,0,15)*(1-smooth(e.i,39,54)),cx=1015+57*t,cy=540;
    float size=354+64*burst;
    circ(cx,cy,size,mint,.35f,1.8f);
    circ(cx,cy,size-8,mint,.115f,1.8f);
    for(int j=0;j<6;j++)circ(cx,cy,size+45,mint,.23f,2.1f,j*pi/3-.7f*t,j*pi/3+.49f-.7f*t);
    for(int j=0;j<96;j++){
        float angle=(j+t*6)*pi/48,q=cos(angle),r=sin(angle);
        float len=j%4==0?17:7;
        line(cx+size*q,cy+size*r,cx+(size+len)*q,cy+(size+len)*r,2,mint,.52f);
    }
    float w=1920*(.963f+.058f*t);
    image(s,cx-w*.5f,cy-w*9/32,w);
    shadeEdges(.28f);
    float x=130;
    stripes(x+8,792,27,pink);
    text("WORKBENCH",x+72,819,37,mint,0,4,1);
    block("LUMEN",x,857,102,paper);
}

void Screen::deadline(){
    grad(0,224,0,1080,{{0,ink,0},{.44f,ink,.18f},{1,ink,.78f}});
    float k=1-out(e.i/8.f),h=1-out((e.i-12)/8.f);
    float x=944+33*t;
    Scoped save(c);
    cairo_translate(c,x,713);cairo_rotate(c,-.0524);
    block("20 MINUTES",-340*k,-174+27*k,144,paper,.5f,1340);
    if(h<1)block("TWO WAYS OUT",345*h,2,153,mint,.5f,1530);
}

void Screen::loot(const Surface &s){
    // The mouse is outside the game framebuffer. Follow the coordinates fed
    // into the inventory, rather than changing the contents of either grid.
    float drag=smooth(e.tick,39,103),hover=smooth(e.tick,0,27),release=smooth(e.tick,120,157);
    float x=846-304*drag-102*(1-hover)+31*release;
    float y=142+164*drag+165*(1-hover)-23*sin(drag*pi)+68*release;
    float z=1.49f+.13f*smooth(t,.02f,.42f)+.137f*drag;
    float anchor=756-117*drag;
    float top=75+drag;
    base(s,z,anchor*1.5f,top*1.5f+540/z);
    shadeEdges(.26f);
    {
        Scoped state(c);
        cairo_translate(c,960+(x-anchor)*1.5f*z+17,(y-top)*1.5f*z+21);
        float u=1-.21f*(1-smooth(abs(e.tick-37),0,7))-.22f*(1-smooth(abs(e.tick-106),0,7));
        cairo_scale(c,u,u);
        path({{0,0},{2,48},{14,37},{24,58},{34,53},{24,32},{42,31}});
        set(0x04081a);cairo_set_line_width(c,6);cairo_stroke_preserve(c);set(paper);cairo_fill(c);
    }
    // Separate editorial ribbon from the unaltered in-game item transfer.
    float k=out((e.i-7)/9.f);
    if(k>0){
        grad(0,638,0,1080,{{0,ink,0},{1,ink,.77f*k}});
        float bound=2007-1580*(1-k);
        poly({{0,778},{bound,728},{bound,1080},{0,1080}},ink,.99f);
        line(0,775,bound,725,5,pink);
        {
            Scoped state(c);cairo_translate(c,-424*(1-k),0);
            cairo_rectangle(c,142,720,258,241);cairo_clip(c);
            image(a.tape,145,508,674);
        }
        if(k>.23f){
            float l=out((e.i-24)/9.f);
            Scoped state(c);
            cairo_translate(c,420,829);cairo_rotate(c,-.0249f);
            block("DIE HERE.",-237*(1-k),0,86,paper,0,496);
            if(l>0)block("LOSE YOUR GEAR.",486+109*(1-l),0,86,pink,0,849);
        }
    }
}
void Screen::end(const Surface &s){
    // Bring the eclipse clear of the lettering. The pier keeps moving to the last click.
    base(s,1.251f,960,631);
    grad(0,160,0,1080,{{0,ink,.04f},{.4f,ink,.35f},{.68f,0x080920,.72f},{1,0x050518,.985f}});
    shadeEdges(.55f,960,361);
    float j=e.i,p=out(j/8.f),y=459+7*t;
    {
        Scoped save(c);
        cairo_translate(c,960,y);
        float z=(1.123f-.123f*p)+t*.012f;
        cairo_scale(c,z,z);
        block("DEAD CURRENT",0,-98,183,paper,.5f,1574,true);
    }
    float line1=out((j-5)/7.f),line2=out((j-(spot>=0?6:19))/9.f);
    text("FIRST-PERSON EXTRACTION HORROR",960,637+23*(1-line1),42,mint,.5f,6,1,line1);
    if(line2>0){
        Scoped state(c);
        cairo_translate(c,960,752+28*(1-line2));
        cairo_push_group(c);
        poly({{-415,-45},{442,-45},{416,47},{-439,47}},pink);
        block("PLAY THE SOLO DEMO",0,-24,48,ink,.5f,761,false,false);
        text(link,0,127,46,paper,.5f,.6f,1,1,1490);
        cairo_pop_group_to_source(c);cairo_paint_with_alpha(c,line2);
    }
    if(spot<0&&j>34&&j<140)signal(n,738,941,444,19,mint,76);
}

void Screen::cover(){
    auto art=png("art/campaign/floodline.png");
    if(height(frame)>width(frame)){
        float w=1920.f*width(art)/height(art);
        image(art,-w*.565f,0,w);
        grad(0,668,0,1920,{{0,ink,0},{.48f,ink,.61f},{1,ink,.961f}});
        glow(980,1500,652,0x781449,.226f);
        Scoped state(c);cairo_translate(c,536,996);cairo_rotate(c,-.052f);
        block("DEAD",0,0,170,paper,.5f,708,true);
        block("CURRENT",0,194,172,paper,.5f,901,true);
        text("FIRST-PERSON EXTRACTION HORROR",0,477,41,mint,.5f,4,1,1,854);
        return;
    }
    float w=1080.f*width(art)/height(art);
    image(art,(1920-w)*.81f,0,w);
    grad(121,940,1162,175,{{0,ink,.78f},{.59f,ink,.46f},{.84f,ink,.09f},{1,ink,0}});
    shadeEdges(.24f,1200,520);
    Scoped state(c);cairo_translate(c,111,319);cairo_rotate(c,-.047f);
    block("DEAD",36,0,203,paper,0,722,true);
    block("CURRENT",0,228,203,paper,0,1090,true);
    stripes(19,503,33,pink);
    text("FIRST-PERSON EXTRACTION HORROR",95,534,39,mint,0,4,1,1,961);
}
