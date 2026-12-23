// The seed and position choose a real landing near a camera mark. The
// camera moves closer for the take. Everything after selection runs at 60 Hz.
void Roll::strike() {
    const bool rain=scene=="fall-rain";
    check(rain || scene=="fall-side","Unknown particle setup");
    stage(2,rain);
    for(auto &socket:p.gear.arms[p.gear.active].parts)if(socket==Laser)socket=None;
    g.bits.weatherSeed=rain?5254:62632;
    a.pos=Vec{34,3};
    g.nextParticle=g.time;
    g.particleFall();
    check(g.particle.active(g.time),"Strike could not start");
    const auto fall=g.particle;
    const float angle=fall.bearing*pi/128, off=rain?.93f:.48f-angle;
    const float aim=angle+off;
    a.pos=fall.site-front(aim)*10.25f;
    check(clear(a.pos,fall.site,g.bits),"Obstructed shot");
    auto &enemy=g.a[particleSlot];
    for(int n=0;n<(rain?204:276);++n){
        const float pan=ease(n,43,119);
        in={aim-off*(.62f-.62f*pan),.416f-.411f*ease(n,51,121)};
        move(n);
        if(n+1==ParticleFall::emerge){
            check(enemy.hp>0 && dist(enemy.pos,fall.site)<.18f,"No arrival at impact");
            log<<n<<" Hollow "<<int(hollow(enemy))<<" at "<<enemy.pos.x<<", "<<enemy.pos.z<<'\n';
        }
        View cam=v;
        cam.cleanPlate=true;cam.ads=1;cam.zoom=1.02f+.69f*ease(n,96,258);
        print("street",n,cam);
    }
}
