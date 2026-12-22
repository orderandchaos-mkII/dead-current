#include "storm-audio.hpp"
#include "puddles.hpp"
#include "foley.hpp"
#include "acoustic-space.hpp"
#include <fstream>
#include <zlib.h>

namespace dc::foley {
static_assert(rate==48000);
bool StormAudio::load(const string &file) {
    std::ifstream in(file,std::ios::binary);
    auto read=[&](void *out,size_t len){return bool(in.read(static_cast<char *>(out),len));};
    uint32_t magic=0,expected=0,crc=0;
    uint16_t hz=0,count=0;
    if(!read(&magic,4) || magic!=0x31574344 || !read(&hz,2) || hz!=sourceRate ||
       !read(&count,2) || count!=Count || !read(&expected,4))return false;
    Tracks incoming;
    static_assert(sizeof(Frame)==4);
    for(auto &clip:incoming){
        uint32_t n=0;
        if(!read(&n,4) || n<sourceRate/2 || n>10*sourceRate)return false;
        clip.resize(n);
        if(!read(clip.data(),4*n))return false;
        crc=crc32(crc,reinterpret_cast<const Bytef*>(&n),4);
        crc=crc32(crc,reinterpret_cast<const Bytef*>(clip.data()),4*n);
    }
    if(incoming[Drops].size()!=6*(sourceRate/10) || crc!=expected || in.peek()!=-1)return false;
    tracks.swap(incoming);
    reset();
    return true;
}

StormAudio::Stereo StormAudio::Player::read(const vector<Frame> &clip,float speed,bool loop){
    const int size=int(clip.size());
    if(position>=size){
        if(!loop)return {};
        position-=size;
    }
    int i=int(position);
    int j=i+1<size?i+1:loop?0:i;
    const float fraction=float(position-i);
    position+=speed*(float(sourceRate)/rate);
    Stereo result;
    for(int k=0;k<2;++k)
        result[k]=(clip[i][k]+fraction*(clip[j][k]-clip[i][k]))*(1.f/32768);
    return result;
}

void StormAudio::reset(){
    waves={};
    district=last=-1;
    wind=street=carrier=glass={};
    lee.position=.42*tracks[Wind].size();
    spray.position=.68*tracks[Street].size();
    drone.position=.31*tracks[Carrier].size();
    strain.position=tracks[Strain].size();
    spark.position=tracks[Induction].size();
    slant=hard=toSlant=toHard=soak=surge=charge=mask=0;
    nextDrop=dropEnd=0;
    seed=0;
    strained=false;
    airLow=rainLow=opening=toOpening={};
}

void StormAudio::Wave::turn(const Actor &ear){
    const Vec delta=origin-ear.pos;
    aim=std::sin(std::atan2(delta.x,-delta.z)-ear.yaw);
}

void StormAudio::doors(const Actor &ear,WorldState bits,int room){
    toOpening={};
    if(room<0)return;
    const auto &plan=acoustic::plan(bits);
    const auto &space=plan.spaces[room];
    const Vec side=right(ear.yaw);
    for(int i=0;i<space.count;++i){
        const auto &p=plan.portals[space.first+i];
        Vec d=p.at-ear.pos;
        float gap=p.opening(bits),metres=d.len();
        if(gap<=0 || metres>16)continue;
        float strength=gap*std::min(1.f,p.width/2)/(1+.36f*metres);
        if(!acoustic::audible(ear.pos,p.at-p.outward*.4f,bits))strength*=.19f;
        float pan=(side.x*d.x+side.z*d.z)/std::max(.1f,metres);
        for(int ch=0;ch<2;++ch){
            float level=strength*(1+(ch?.78f:-.78f)*pan);
            toOpening[ch]=std::max(toOpening[ch],level);
        }
    }
}

void StormAudio::listen(const Actor &ear,int now,WorldState bits,const storm::Weather &air,int room){
    if(!ready())return;
    if(district!=bits.district || weatherSeed!=bits.weatherSeed || now<last-60 || now-last>60){
        reset();
        district=bits.district;
        weatherSeed=bits.weatherSeed;
        seed=storm::mix(0x83024613u*weatherSeed+uint32_t(district));
        // A new listener joins a moving weather field. The timing of a
        // loop must not reveal the beginning of a new area or shot.
        auto start=[&](Player &p,Sound sound){
            seed=storm::mix(seed+1);
            p.position=(seed+uint32_t(now)*(sourceRate/60))%tracks[sound].size();
        };
        start(wind,Wind);start(lee,Wind);
        start(street,Street);start(spray,Street);
        start(glass,Glass);start(carrier,Carrier);start(drone,Carrier);
    }
    if(last<0 || now/2!=last/2)doors(ear,bits,room);
    last=now;
    for(auto &w:waves)if(w.gain)w.turn(ear);
    // Cable tension peaks on the leading gust, before the first heavy drops.
    // Crossing the threshold again during the same squall can't retrigger it.
    if(air.gust<.27f && air.rain<.04f)strained=false;
    if(!strained && air.gust>.72f && air.rain<.1f){
        strained=true;
        strain.position=0;
    }
    toSlant=air.glass;
    if(air.rain>0){
        auto floor=rainfall::surface(ear.pos,bits,now);
        toHard=floor==Earth?.05f:floor==Waterway?.33f:floor==Road?.62f:1.f;
    }
}

void StormAudio::strike(const Event &event,const Actor &ear){
    if(!ready())return;
    const float metres=dist(event.pos,ear.pos);
    if(!(metres<4096))return;
    auto &w=(!waves[0].gain || (waves[1].gain && waves[0].elapsed>waves[1].elapsed))?waves[0]:waves[1];
    w={};
    w.origin=event.pos;
    w.turn(ear);
    w.pan=w.aim;
    w.elapsed=-int(std::round(metres*(rate/343.f)));
    w.far=storm::ease(330,840,metres);
    w.across=event.tone==uint8_t(storm::Bolt::Crawler);
    w.gain=std::min(1.2f,event.volume);
    w.head=w.across?Crawler:(event.take&1)?Rip:Fork;
    w.rate=.91f+.042f*(event.take%4)-.08f*w.far;
    // A short induced burst in the receiver belongs to the flash. The
    // acoustic wave and all its reflections wait for sound to arrive.
    spark.position=0;
    sparkRate=w.rate*(w.across?.80f:1.f);
    charge=.095f*w.gain*(1-.34f*w.far);
}

StormAudio::Stereo StormAudio::drip(float intensity,float shelter,float crosswind){
    // No gameplay RNG. Two groups of three plips, selected by the surface
    // and angle of the rain. Drop density falls as the gutters empty.
    if(--nextDrop<=0){
        auto draw=[&](){seed=storm::mix(seed+1);return float(seed>>8)*(1.f/16777216);};
        nextDrop=rate/8;
        if(intensity>.015f){
            const bool pane=draw()<.52f*hard+.34f*slant+.42f*(1-shelter);
            const int start=(int(draw()*3)+(pane?3:0))*(sourceRate/10);
            bead.position=start;
            dropEnd=start+sourceRate/10;
            beadSpeed=.68f+.51f*draw()+.09f*slant;
            float gain=(.024f+.088f*draw())*std::sqrt(intensity)*shelter;
            float pan=1.46f*draw()-.73f+.19f*crosswind;
            beadGain={gain*(1-pan),gain*(1+pan)};
            nextDrop=int(rate*(.18f+.87f*draw())/(.31f+intensity));
        }
    }
    if(bead.position>=dropEnd)return {};
    const auto frame=bead.read(tracks[Drops],beadSpeed);
    float x=.5f*(frame[0]+frame[1]);
    return {x*beadGain[0],x*beadGain[1]};
}

float StormAudio::mix(Stereo &bed,float shelter,float gust,float rain,float crosswind,
                      float aurora,float foreground){
    if(!ready())return 0;
    const float indoor=std::max(0.f,(.61f-shelter)/.39f);
    const float canopy=1-std::abs((shelter-.61f)/.39f);
    // Let a close voice or attack cut through. Only audible signals drive
    // this envelope. Fast attack, gentle recovery, never duck the dry cue.
    float target=std::min(1.f,foreground*7);
    mask+=(target>mask?.003f:.000086f)*(target-mask);
    const float focus=1-.46f*mask;
    float space=1;
    Stereo thunder{};
    for(auto &w:waves){
        if(!w.gain)continue;
        w.pan+=.00072f*(w.aim-w.pan);
        const int frame=w.elapsed++;
        // The short lull opens up the last half second of the flash-to-bang
        // gap and gives the first wave room to breathe. Never cut the rain.
        float t=float(frame)/rate;
        if(t>-.68f && t<1.8f)
            space=std::min(space,1-(.47f-.16f*w.far)*storm::ease(-.68f,-.02f,t)*(1-storm::ease(.13f,1.8f,t)));
        if(frame<0)continue;
        // Allow even the slowest branch its full decay. A second slot
        // catches the next bolt if it arrives before the tail is gone.
        if(frame>=rate*13){w.gain=0;continue;}
        const auto attack=w.front.read(tracks[w.head],w.rate);
        const auto body=w.roll.read(tracks[Peal],w.rate*.86f);
        Stereo scatter{};
        if(t>.54f+.91f*w.far)
            scatter=w.branch.read(tracks[w.across?Fork:Crawler],.90f*w.rate);
        // The strike starts in the direction of the channel. A sheet of
        // lightning travels sideways. The later rolls spread to both ears.
        float pan=w.pan*(1-.72f*std::min(1.f,t*.44f));
        if(w.across)pan=pan*.68f+.53f*(2*storm::ease(0,1.68f,t)-1);
        float distance=w.far;
        float level=w.gain*(1-.22f*distance)*(1-.31f*indoor);
        float alpha=(.57f-.42f*distance)*(1-.77f*indoor-.24f*canopy);
        float width=.61f+.25f*std::min(t,1.f);
        for(int ch=0;ch<2;++ch){
            float side=ch?1.f:-1.f;
            float direct=attack[ch]*width+(1-width)*.5f*(attack[0]+attack[1]);
            w.distant[ch]+=.067f*(scatter[1-ch]-w.distant[ch]);
            float x=direct*(1.08f-.65f*distance)*(1+side*pan*.56f)
                   +body[ch]*(.61f+.36f*distance)*(1+side*pan*.21f)
                   +w.distant[ch]*.39f*(1-side*pan*.38f);
            w.low[ch]+=alpha*(x-w.low[ch]);
            thunder[ch]+=level*(w.low[ch]+opening[ch]*.27f*x);
        }
    }

    // The lee side drifts against the main wind. Different lengths and
    // speed curves keep individual large droplets from repeating in sync.
    const auto air=wind.read(tracks[Wind],.79f+.23f*gust,true);
    const auto back=lee.read(tracks[Wind],.55f+.13f*gust,true);
    const auto line=carrier.read(tracks[Carrier],.68f+.24f*gust,true);
    const auto undertone=drone.read(tracks[Carrier],.315f+.063f*gust,true);
    const auto cable=strain.read(tracks[Strain],.90f);
    const auto arc=spark.read(tracks[Induction],sparkRate);
    surge+=.000042f*(std::max(0.f,gust-rain)-surge);
    slant+=.00008f*(toSlant-slant);
    hard+=.00027f*(toHard-hard);
    soak+=(rain>soak?.00012f:.000004f)*(rain-soak);
    const auto down=street.read(tracks[Street],.85f+.14f*rain,true);
    const auto sides=spray.read(tracks[Street],.619f+.11f*gust,true);
    const auto roof=glass.read(tracks[Glass],.69f+.265f*slant+.18f*hard,true);
    const auto drop=drip(std::max(rain,soak),shelter,crosswind);
    const float drops=rain*(.79f+.21f*rain);
    const float overhead=.023f+.063f*hard+.139f*slant+.125f*canopy+.036f*indoor;
    const float open=1-.64f*canopy-.86f*indoor;
    for(int ch=0;ch<2;++ch){
        float side=ch?1.f:-1.f;
        float face=1+side*crosswind*.32f;
        float rush=(.037f+.203f*gust)*(.83f*air[ch]*face+.56f*back[1-ch])
                  +line[ch]*(.044f*surge+.082f*aurora)
                  +undertone[1-ch]*(.022f+.119f*surge+.084f*aurora)
                  +cable[ch]*.155f*face;
        float fall=drops*((.224f-.075f*slant)*down[ch]+.11f*sides[1-ch])*open;
        // Water on the overhead surface stays local. The yard outside
        // loses its high end first and the last few drips outlive the front.
        float patter=(drops*overhead+.078f*std::max(0.f,soak-rain))*roof[ch];
        airLow[ch]+=(.087f+.64f*shelter)*(rush-airLow[ch]);
        rainLow[ch]+=(.046f+.81f*shelter*shelter)*(fall-rainLow[ch]);
        // The bright outside signal can still enter through an open gate.
        // Closing a leaf narrows the corresponding path, even mid-stroke.
        opening[ch]+=.00041f*(toOpening[ch]-opening[ch]);
        float through=opening[ch]*(.38f*rush+.19f*drops*sides[ch]);
        float weather=.19f*bed[ch]+shelter*airLow[ch]+rainLow[ch]+patter*(1-.58f*indoor)+drop[ch];
        bed[ch]=focus*((weather+through)*space+thunder[ch]+arc[ch]*charge);
    }
    return focus*(thunder[0]+thunder[1])*(.035f+.10f*indoor);
}
} // namespace dc::foley
