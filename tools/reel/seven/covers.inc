// Shoot on the same street as the attack. Each camera passes through a
// legible silhouette on frame 26 and keeps travelling while the name clears.
inline void cover(Camera &camera,Lane l,bool test){
    auto &g=camera.app.game;
    auto &v=g.a[firstVisitor];
    g.a[0].hp=0;
    g.beacons={};
    if(g.night){
        // The portrait has no raider to carry the torch. Light the face
        // with a flashlight on the moving camera, leaving the street dark.
        g.p[1].torch=1;
    }
    if(!l.choir())v.focusHeight=27;
    // Take off from the lamp and clear the pole before the camera turns
    // back towards Cold Store 7. The pole can cross a wing without
    // interrupting the centre ray that the combat camera tests.
    if(l.id==5)v.pos=l.mark=l.mark+front(l.angle())*3.55f;
    for(int f=0;f<covers::frames;f++){
        if(camera.proof && !covers::proof(f))continue;
        const int beat=f-covers::hero;
        const float enter=Haunting::curve(-beat/26.f);
        const float exit=Haunting::curve((f-36)/12.f);
        auto pose=[&](int time,float angle,Gesture gesture=Gesture::Challenge) {
            g.time=time+2*beat;
            v.yaw=l.angle()+angle;
            v.animate(gesture,.61f+.007f*beat-.38f*enter+.18f*exit);
        };
        auto shoot=[&](float pan,float radius,float level,float aim,float zoom) {
            Vec from=l.mark+front(l.angle()+pan)*radius;
            if(test){
                const auto target=unit::marks(g,l);
                unit::Sightline{camera.app,target,'B'}.shoot(60+f,l.mark,from,level,aim,zoom,0);
            }else camera.shoot(f,l.mark,from,level,aim,zoom);
        };
        switch(l.id){
        case 3:
            // Keep the open case next to his name. Dip under the hood
            // on the way out to meet camera B on the other side.
            pose(1336,.28f+.68f*enter-.17f*exit);
            shoot(.24f*enter+.004f*beat+.43f*exit,4.38f*.912f+.25f*enter-.004f*beat-.26f*exit,
                  .77f+.51f*enter-.004f*beat-.34f*exit,1.812f-.22f*enter+.092f*exit,
                  1.91f-.58f*enter+.09f*exit);
            break;
        case 2:
            // Come up from the hooves. Look across the ribs and let the
            // antennae lead the turn back towards the raider.
            pose(931,-.93f-.66f*enter+.24f*exit);
            shoot(-.4f-.24f*enter-.006f*beat-.18f*exit,4.515f+.49f*enter-.009f*beat,
                  .77f-.38f*enter+.01f*beat+.19f*exit,1.6965f-.58f*enter+.079f*exit,
                  1.74f-.49f*enter+.26f*exit);
            break;
        case 1:
            // Swing from behind the receiver until its eye looks
            // directly down the lens during the electrical discharge.
            pose(2021,.01f+.39f*enter-.08f*exit,Gesture::Coil);
            shoot(-.67f*enter+.006f*beat+.24f*exit,3.721f+.53f*enter-.37f*exit,
                  .77f+1.67f*enter-.013f*beat+.53f*exit,1.822f-.37f*enter+.11f*exit,
                  1.98f-.78f*enter+.28f*exit);
            break;
        case 4:
            // Dive past the crown and catch the face from underneath.
            pose(780,.10f-.34f*enter-.17f*exit,Gesture::Coil);
            shoot(.47f*enter-.006f*beat+.30f*exit,4.88f+.33f*enter-.01f*beat-.46f*exit,
                  .77f+2.42f*enter-.012f*beat,2.006f+.19f*enter-.32f*exit,
                  1.89f-.43f*enter+.17f*exit);
            break;
        case 7:
            // Open on the side of the flower and line up the pupil.
            pose(749,-.26f-.47f*enter+.15f*exit);
            shoot(.62f*enter-.007f*beat-.18f*exit,4.761f-.56f*enter-.44f*exit,
                  .77f+.55f*enter+.012f*beat+.60f*exit,2.291f-.20f*enter-.09f*exit,
                  2.12f-.76f*enter+.55f*exit);
            break;
        case 9:{
            // Rise to the conductor's height. The first sung note opens
            // all seven mouths before the camera breaks symmetry.
            g.time=575+2*beat;
            auto &c=g.choir;
            c.stage=Choir::Hunt;c.since=509;c.callAt=561;
            c.bearing=int16_t((pi-l.angle()-.25f*enter+.21f*exit)*10000);
            g.haunt.voices={int16_t(1440*enter),-11,uint8_t((1-enter)*255)};
            shoot(-.025f-.52f*enter+.004f*beat+.42f*exit,3.048f+1.73f*enter-.15f*exit,
                  3.16f-1.84f*enter+.011f*beat-.69f*exit,3.24f-.64f*enter+.41f*exit,
                  1.122f+.18f*enter+.31f*exit);
            break;
        }
        case 5:{
            // Draw back from the lamp for the wing stroke and bank
            // under it as the Moth climbs out of frame.
            pose(1039,-.18f-.32f*enter+.24f*exit);
            v.stride=uint8_t(39+.7f*beat);
            v.jump=.85f-.52f*enter+.009f*beat+.24f*exit;
            shoot(.38f*enter+.005f*beat-.43f*exit,5.32f-.91f*enter-.51f*exit,
                  1.32f+1.16f*enter+.48f*v.jump-.46f*exit,2.04f+v.jump+.20f*enter,
                  1.29f+.61f*enter+.41f*exit);
            break;
        }
        default:throw std::runtime_error("No cover camera for this horror");
        }
    }
    if(test)std::cout<<"Cover "<<l.id<<" clear for "<<covers::frames<<" frames\n";
}
