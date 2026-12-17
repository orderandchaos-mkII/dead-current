// Kiln Ox. A pair of mismatched vocal folds behind a pressure vessel.
// All sources are generated at bank load, then spatialised at playback.
// The alternate contacts are a cloven hoof, a vent and a flooded landing.
vector<float> kilnVoice(Call cue,bool alternate=false) {
    bool foot=cue==Call::Foot,hoof=foot && alternate,wind=cue==Call::Wind;
    bool land=cue==Call::Land,quench=land && alternate;
    bool rush=cue==Call::Strike && !alternate,vent=cue==Call::Strike && alternate;
    bool idle=cue==Call::Idle,search=cue==Call::Search,death=cue==Call::Death;
    bool vocal=idle || search || cue==Call::Alert || cue==Call::Pain || rush || wind || death;
    const auto &spec=profile(Visitor::Kiln);
    float span=wind?spec.wind*tick:rush?spec.rush*tick:idle?1.58f:search?1.08f:death?1.94f:
               vent?.786f:quench?1.193f:land?.629f:hoof?.193f:foot?.318f:cue==Call::Pain?.464f:.781f;
    const int frames=int(rate*span+.5f);
    vector<float> out(4*frames);
    unsigned seed=0x5f59e93u+unsigned(cue)*761u+unsigned(alternate)*1291;
    auto hiss=[&]() {
        seed=seed*1664525u+1013904223u;
        return (seed>>8)*(1.f/8388608)-1;
    };
    float slow=0,brown=0,velvet=0,phase=0,split=0,whistle=0,old=0;
    Mode throat,cavity,nose,plate,flue,venturi;
    float peak=.0001f,energy=.00001f;
    for(int i=0;i<frames;i++) {
        float t=i/float(rate),u=t/span;
        float white=hiss();
        slow+=.0074f*(white-slow);
        brown+=.11f*(white-brown);
        velvet+=.37f*(white-velvet);
        float rasp=white-velvet;
        auto tap=[&](float pos,float decay){return ping(t,pos,decay)*sat((t-pos)*720);};
        float chuff=sn(3.44f*t+.076f*sn(2.1f*t)+.227f*slow);
        float chain=tap(.068f,31)+.61f*tap(.131f,42)+.319f*tap(.238f,33);
        if(death)chain+=tap(.572f,22)+.81f*tap(.829f,39)+.47f*tap(.915f,29);
        if(wind)chain+=.92f*tap(.427f,31)+.661f*tap(.548f,39);
        float links=chain*(sn(1281*t)+.57f*sn(1714*t)+.631f*sn(2254*t)+.314f*rasp);
        float sound=0;
        if(vocal) {
            float call=idle?.67f+.119f*sn(.721f*t):wind?.569f+1.039f*u*u:search?.881f+.241f*chuff:
                       rush?1.53f-.611f*u:death?1.51f-1.137f*u:1.494f-.479f*u;
            float pitch=62.f*call*(1+.038f*sn(6*t)+.31f*slow);
            phase+=pitch/rate;
            split+=(pitch*.493f+3.836f+1.614f*chuff)/rate;
            // Excite three moving resonances with irregular glottal pulses.
            float opening=.5f+.5f*sn(phase+.046f*sn(split));
            float folds=(opening*opening*opening-.314f)*(.96f+.426f*sn(split)+.14f*chuff);
            float air=velvet*(.296f+.771f*opening);
            float voice=throat.ring(folds+.485f*brown,139+67*call+17*chuff,.961f);
            float mouth=cavity.ring(folds+air,402+123*call+38*chuff,.963f);
            float snort=nose.ring(air,779+253*call+89*sn(t*2.381f),.94f);
            float grunt=.661f*sn(phase)+.385f*sn(split)+.522f*voice+.427f*mouth+.395f*snort;
            float breath=.356f*snort+.737f*brown+.581f*mouth;
            if(idle || search) {
                float inhale=sat(1-std::abs(u-.27f)*3.84f);
                float exhale=sat(1-std::abs(u-.678f)*2.81f);
                sound=breath*(.167f+inhale+.771f*exhale)+grunt*(.167f+.629f*exhale*(.769f+.217f*chuff));
                if(search)sound+=grunt*(.348f+.623f*tap(.111f,8))+.121f*links;
                if(idle)sound+=.149f*links+.121f*sn(86*t+.13f*chuff);
            } else if(wind) {
                // A short scrape, intake and a rising double pipe. The
                // sudden choke in the last two ticks belongs to the launch.
                whistle+=(172+182*u*u+12*chuff)/rate;
                float squeal=sn(whistle)+.67f*sn(whistle*1.426f+.039f*chuff);
                sound=(.78f*grunt+.3f*breath+.91f*u*velvet+.323f*u*squeal)*(.238f+.76f*u)+.21f*links;
                sound+=tap(.128f,6)*(.413f*rasp+.637f*voice);
            } else if(death) {
                float shudder=.344f+.656f*sat(1.544f*sn(4.93f*t-.63f*t*t));
                sound=grunt*(1-.79f*u)*shudder+.663f*breath*(1-u)+.322f*links;
                sound+=tap(.571f,7.7f)*(1.348f*sn(48*t)+brown);
            } else {
                float cough=cue==Call::Alert?tap(.099f,6.3f)+.73f*tap(.361f,6):tap(.014f,4.1f);
                sound=grunt*(.494f+cough)+breath*(.268f+.582f*cough)+.147f*links;
                if(rush)sound+=velvet*(.329f+.38f*chuff)+tap(.03f,7)*sn(45*t);
            }
        } else if(vent) {
            float jet=venturi.ring(velvet,422-284*u+30*chuff,.931f);
            sound=(1.284f*brown+.679f*jet+.341f*rasp)*(.317f+.763f*tap(.002f,2.491f))*
                  (.987f+.27f*chuff+.08f*sn(26*t));
            sound+=tap(.001f,7.41f)*1.203f*sn(41*t-.617f*std::exp(-34*t));
            sound+=tap(.016f,10)*sn(107*t)+tap(.051f,8)*velvet;
        } else {
            // Heel, toe and a delayed note from the loose chain.
            float kick=tap(.001f,hoof?36:land?10:19);
            float second=tap(hoof?.021f:land?.084f:.048f,hoof?59:land?16:37);
            float hz=hoof?154:foot?58:41;
            float thud=sn(hz*t-.593f*std::exp(-45*t));
            float crack=plate.ring(white,hoof?874:241,.959f);
            sound=kick*(1.29f*thud+.54f*sn(hz*t*1.416f)+.811f*brown+.51f*crack)
                 +second*(.774f*crack+.623f*velvet+.334f*thud)+links*(hoof?.048f:.141f);
            if(land) {
                sound+=.431f*sn(97*t)*tap(.037f,7.4f)+.861f*brown*tap(.029f,4.1f);
                if(quench) {
                    float steam=flue.ring(white,1843-995*u+78*chuff,.951f);
                    sound+=(.334f*steam+.249f*rasp)*sat(t*7)*(.88f-.54f*u);
                }
            }
        }
        float envelope=sat(t*(idle?11:wind?29:660))*sat((1-u)*(wind?17:death?2:idle?3.75f:5.61f));
        float sample=std::tanh(sound)*envelope;
        for(int j=0;j<4;j++)out[4*i+j]=old+(sample-old)*(.25f*(j+1));
        old=sample;
        peak=std::max(peak,std::abs(sample));
        energy+=sample*sample;
    }
    float rms=hoof?.069f:foot?.097f:idle?.089f:wind?.133f:land?.154f:.137f;
    float gain=std::min(.67f/peak,rms*std::sqrt(frames/energy));
    for(float &v:out)v*=gain;
    return out;
}
