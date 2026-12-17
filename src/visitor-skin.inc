// Included in Study. Store a small ordered list of mesh sections, never
// a pointer into the vertex buffer. The two LODs share identical joints.
    VisitorFall::Rig rig{};
    // Project gravity into bind space. A hanging panel keeps its nailed
    // edge and spends excess length along the ground as the body rolls.
    // No extra particles, and the cached body needs no cloth simulation.
    struct Drapery {
        VisitorFall::Frame frame{};
        VisitorFall::Point pivot{};
        WorldState bits{};
        V3 up{};
        float pull=0;
        V3 hang(V3 root,V3 tip,V3 out)const {
            if(pull<=0)return tip;
            auto p=frame.place(VisitorFall::Point{root.x,root.y,root.z}-pivot);
            V3 d=tip-root;
            float len=std::sqrt(dot(d,d));
            float room=std::max(0.f,p.y-elevation({p.x,p.z},bits)-.044f);
            float drop=std::min(room,.76f*len);
            V3 across=d+out*(.26f*len);
            across=across-up*dot(across,up);
            if(dot(across,across)<.00001f)across=X-up*up.x;
            V3 spread=Sculpt::unit(across)*std::sqrt(std::max(0.f,len*len-drop*drop));
            return tip*(1-pull)+(root+spread-up*drop)*pull;
        }
    } drape{};
    void weight(const VisitorFall &body,WorldState bits) {
        const auto f=body.frame();
        drape={f,body.pivot,bits,{f.x.y,f.y.y,f.z.y},smooth((.975f-f.y.y)*1.37f)};
    }
    struct Section {size_t first,last;int chain;size_t split=0;};
    array<Section,10> regions{};
    int used=0;
    // Receiver moves with the wrist, the other end of the cord stays
    // plugged into the apron. Rebuild the slack between those anchors.
    struct Lead {V3 a,b,socket;float slack=0;} lead{};
    void brace(V3 head,V3 load,float pad) {
        if(!dead)return;
        rig.head={head.x,head.y,head.z};
        rig.load={load.x,load.y,load.z};
        rig.support=pad;
    }
    struct Flex {size_t first,last;V3 hinge;};
    // The Negative has eleven outer and nine inner petals, each
    // attached at its own root. Other heads use at most two feelers.
    array<Flex,20> flexible{};
    int spurs=0;
    void spur(size_t first,V3 p) {
        if(dead)flexible[spurs++]={first,r.data.size(),p};
    }
    void attach(size_t first,int slot) {
        if(dead && first<r.data.size())regions[used++]={first,r.data.size(),slot};
    }
    void limb(size_t first,int slot,V3 a,V3 b,V3 c,float pad=.106f,float knee=.101f) {
        if(!dead)return;
        rig.links[slot]={{a.x,a.y,a.z},{b.x,b.y,b.z},{c.x,c.y,c.z},knee,pad};
        attach(first,slot);
    }
    // Swing the original bone onto the new axis with no axial scaling.
    // A weighted join over the bend keeps neighbouring ink edges together.
    struct Bone {
        V3 root,to,axis,turn;
        float scale;
        Bone(V3 bind,V3 old,V3 start,V3 end):root(bind),to(start) {
            axis=Sculpt::unit(old-bind);
            V3 dest=Sculpt::unit(end-start);
            turn=Sculpt::cross(axis,dest);
            float c=1+dot(axis,dest);
            if(c<.001f) {
                turn=Sculpt::unit(Sculpt::cross(axis,std::abs(axis.y)>.85f?X:Y));
                scale=-1;
            } else scale=1/c;
        }
        V3 rotate(V3 d) const {
            if(scale<0)return turn*(2*dot(turn,d))-d;
            V3 v=Sculpt::cross(turn,d);
            return d+v+Sculpt::cross(turn,v)*scale;
        }
        V3 place(V3 p)const {return to+rotate(p-root);}
    };
    // Wing panels, antlers and feelers can fold independently against the floor.
    // Rotate an entire panel around its rib. Projecting individual vertices
    // instead would collapse its ink seams into overlapping triangles.
    void foldPanel(size_t start,size_t end,V3 root,WorldState bits) {
        for(int pass=0;pass<3;++pass) {
            float deepest=.004f;
            V3 edge{};
            for(size_t i=start;i<end;i+=2) {
                auto p=r.data[i].p;
                float d=elevation({p.x,p.z},bits)+.034f-p.y;
                if(d>deepest){deepest=d;edge=p-root;}
            }
            if(deepest<=.004f)break;
            V3 axis=Sculpt::cross(edge,Y);
            float horizontal=std::sqrt(dot(axis,axis));
            if(horizontal<.06f)break;
            axis=axis*(1/horizontal);
            float target=(edge.y+deepest)/std::sqrt(dot(edge,edge));
            float a=clamp(std::asin(clamp(target,-1.f,1.f))-std::atan2(edge.y,horizontal),0.f,.94f);
            const float c=std::cos(a),s=std::sin(a);
            auto swing=[&](V3 d) {return d*c+Sculpt::cross(axis,d)*s+axis*(dot(axis,d)*(1-c));};
            for(size_t i=start;i<end;i++) {
                auto &v=r.data[i];v.p=root+swing(v.p-root);v.n=swing(v.n);
            }
        }
    }
    void fall(size_t first,const VisitorFall &body,WorldState bits) {
        const auto frame=body.frame();
        const auto &points=body.pose();
        using P=VisitorFall::Point;
        auto coord=[](P p){return V3{p.x,p.y,p.z};};
        const V3 center=coord(frame.center),pivot=coord(body.pivot);
        const V3 x=coord(frame.x),y=coord(frame.y),z=coord(frame.z);
        auto rotate=[&](V3 p){return x*p.x+y*p.y+z*p.z;};
        auto place=[&](V3 p){return center+rotate(posture(p)-pivot);};
        // Transform in one pass. Hinges are associated with authored
        // surfaces so a folded leg cannot steal vertices from a rib.
        V3 ear{},mouth{},facing{};
        size_t start=first;
        for(int k=0;k<=used;k++) {
            size_t end=k==used?r.data.size():regions[k].first;
            for(;start<end;start++) {
                auto &v=r.data[start];
                v.p=place(v.p);v.n=rotate(twist!=0 ? turnLoad(v.n) : v.n);
            }
            if(k==used)break;
            int slot=regions[k].chain;
            auto &joint=rig.links[slot];
            V3 root=place(coord(joint.socket)),mid=place(coord(joint.bend)),tip=place(coord(joint.tip));
            V3 bend=coord(points[VisitorFall::core+slot*2]),foot=coord(points[VisitorFall::core+slot*2+1]);
            Bone upper(root,mid,root,bend),lower(mid,tip,bend,foot);
            V3 across=Sculpt::unit(upper.axis+lower.axis);
            for(;start<regions[k].last;start++) {
                auto &v=r.data[start];
                V3 p=place(v.p),n=rotate(twist!=0 ? turnLoad(v.n) : v.n);
                float weight=smooth(.5f+dot(p-mid,across)*6);
                v.p=upper.place(p)*(1-weight)+lower.place(p)*weight;
                v.n=Sculpt::unit(upper.rotate(n)*(1-weight)+lower.rotate(n)*weight);
            }
            if(lead.slack && slot==2) {
                ear=lower.place(place(lead.a));
                mouth=lower.place(place(lead.b));
                facing=lower.rotate(rotate({.93f,.01f,.32f}));
            }
            if(regions[k].split && id==19) {
                foldPanel(regions[k].split,regions[k].last,foot,bits);
            } else if(regions[k].split) {
                foldPanel(regions[k].first,regions[k].split,root,bits);
                foldPanel(regions[k].split,regions[k].last,root,bits);
            }
        }
        if(lead.slack) {
            handsetGrip(s,ear,mouth,facing,gold,detail);
            const V3 socket=place(lead.socket);
            const float h=std::min(ear.y-elevation({ear.x,ear.z},bits),
                                   socket.y-elevation({socket.x,socket.z},bits));
            phoneCord(s,ear,socket,clamp(h-.041f,0.f,lead.slack),rust,detail?10:0,t*4);
        }
        for(int i=0;i<spurs;i++) {
            const auto &f=flexible[i];
            foldPanel(f.first,f.last,place(f.hinge),bits);
        }
        for(size_t i=first;i<r.data.size();i++) {
            auto &v=r.data[i];
            const float ground=elevation({v.p.x,v.p.z},bits);
            // Preserve depth ordering of thin cloth, wires and claws
            // which can still trail beneath the support spheres.
            float h=v.p.y-ground;
            if(h<.036f)v.p.y=ground+.011f+.025f/(1.f+(.036f-h)/.025f);
            if(v.material==1){v.material=0;v.c=v.c*.32f;}
        }
    }
