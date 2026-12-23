// Save the Choir's last close-up for the real captive camera. The changing
// angle and the shake there come from Renderer::render while Choir::Hold.
inline void wakeChoir(Game &g,const Lane &l,float t,bool detail,float &aim,float &level,float &zoom){
    auto &c=g.choir;
    c.stage=Choir::Hunt;c.since=g.time-47;c.callAt=g.time-int(58*t);
    c.bearing=int16_t((pi-l.angle()+.28f*(1-t))*10000);
    g.haunt.voices={int16_t(1440*(1-t)),-11,uint8_t(t*255)};
    level=1.73f+.62f*t;aim=detail?3.77f:2.81f+.62f*t;
    zoom=detail?2.27f+.44f*t:1.19f+.29f*t;
}
inline void choirAction(Camera &cam,const Lane &l,int n){
    auto &g=cam.app.game;
    Vec mark=g.choir.pos,p=g.a[0].pos;
    bool pov=n>=47 && n<72,throwing=n>=72;
    float t=Haunting::curve(n/46.f),release=Haunting::curve((n-75)/20.f);
    Vec centre=mark*.56f+p*.44f;
    if(!throwing && !cam.tall())centre=centre+(p-mark)*(.12f*(1-t));
    float side=throwing?1.32f:l.side+l.swing*(t-.5f);
    float radius=throwing?5.8f+1.55f*release:l.radius-1.83f*t;
    if(cam.tall()) {
        side*=throwing?.63f:.65f;
        radius+=throwing?1.49f+release:1.12f+2.63f*(1-t);
        centre=centre+front(l.angle())*(.15f*dist(p,mark));
    }
    cam.shoot(60+n,centre,centre+front(l.angle()+side)*radius,throwing?1.13f:l.height-.56f*t,
              throwing?2.12f:l.focus-.17f*(1-t),cam.tall()?.91f:1.15f+.08f*t,0,pov);
}
