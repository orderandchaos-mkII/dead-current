// First Light. Hold each original drawing in register. Match the printed
// page lettering, with dialogue on paper and dates on the black rail.
void Camera::board(const string &key,float s) {
    if(key=="slate"){
        paint(black);
        block("FIRST LIGHT",960,372,200,rose,.5f,1410);
        text("D E A D   C U R R E N T",960,706,42,rag,.5f,2,1);
        return;
    }
    if(key=="beam")beam(s);
    else hold(key);
    auto rail=[&](const string &line,float y=66) {
        const float w=line.size()*23.5f+70.f;
        poly({{84,y},{84+w,y},{74+w,y+78},{84,y+78}},black);
        rect(84,y,10,78,rose);
        text(line,114,y+53,37,ice,0,1,1,1,w-50);
    };
    auto paper=[&](const string &line,float x,float y,float w,bool red=false) {
        Scoped scope(c);
        cairo_translate(c,x,y);
        cairo_rotate(c,-.026f);
        for(int z:{11,0}) {
            float a=float(z);
            poly({{a+18,a},{a+w,a},{a+w-19,a+109},{a,a+109}},z?black:red?rose:rag);
        }
        cairo_matrix_t lean{1,0,-.095,1,0,0};cairo_transform(c,&lean);
        text(line,45,75,55,red?rag:black,0,0,0,1,w-74);
    };
    if(key=="lab")rail("16 NOV 1980   /   KESTREL PARTICLE LAB");
    if(key=="beam")rail("PERIHELION   /   BEAM TEST");
    if(key=="blackout")rail("BOTH SIGNALS LOST",912);
    if(key=="extension")rail("17 NOV 1980   /   02:10   /   ELI VENN   /   EXT 09");
    if(key=="eye"){
        rail("CALLER   /   E. VENN   /   EXT 09");
        paper("GET EVERYONE OFF THE GROUND FLOOR.",96,769,1206);
        if(s>=1.67f)paper("YOU'VE GOT EIGHT MINUTES.",869,884,908,true);
    }
    if(key=="hold")rail("02:17");
    if(key=="tram")rail("17 NOV 1980   /   02:18");
    if(key=="refuge")rail("03:18   /   KESTREL PARTICLE LAB");
    if(key=="proof")rail("WEEKS LATER");
    if(key=="infall")rail("PERIHELION   /   RECONSTRUCTION");
    if(key=="broadcast" && s>=.42f)paper("OUR EXPERIMENT CAUSED THE RIP.",710,886,1082);
    if(key=="chapel")rail("TIDE CHAPEL   /   FIRST WINTER");
    if(key=="foundry")rail("1982   /   KESTREL PARTICLE LAB");
    if(key=="trial")rail("LUMEN   /   TEST 01");
    if(key=="null")rail("TEAR CLOSED   /   8 SECONDS",912);
    if(key=="cassette")rail("ONLY COPY   /   PULSE TIMING");
    if(key=="highstreet")rail("KESTREL   /   NOV 1991");
    if(key=="mara"){
        rail("17 NOV 1991   /   02:10");
        if(s>=.58f)paper("MARA?",1480,611,299);
        if(s>=1.84f)paper("WHY'D YOU LEAVE ME ON HOLD?",823,846,963);
    }
    if(key=="offer"){
        rail("DEAD AIR   /   140 CR");
        if(s>=.58f)paper("BRING ME MY BROTHER'S TAPE.",113,866,984,true);
    }
}
