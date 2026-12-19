// Crossfire offline edit. Run from the repository root after acquiring the rolls.
#include "graphics.hpp"
namespace crossfire {
bool hasPicture(const Cut &c){return c.kind!="portrait" && c.kind!="black";}
fs::path source(const Cut &c,int i){return rushes/c.name/(number(c.in+i)+".png");}

void verify(){
    if(edit.front().start!=0)throw std::runtime_error("Missing head");
    for(auto &q:edit) {
        if(q.name=="stop")continue;
        if(q.in<0 || q.span<1 || q.start+q.span>2688)throw std::runtime_error("Invalid cue "+q.name);
        if(!hasPicture(q))continue;
        for(int i=0;i<q.span;i++) {
            if(!fs::is_regular_file(source(q,i)))throw std::runtime_error("Missing "+source(q,i).string());
        }
        if(q.kind=="atlas"||q.kind=="bench"||q.kind=="assembly")continue;
        if(fs::file_size(rushes/q.name/"raid.f32")<size_t(q.in+q.span)*1600*2*sizeof(float))
            throw std::runtime_error("Short game audio on "+q.name);
    }
    std::cerr<<edit.size()-1<<" shots. "<<edit.back().start<<" frames at 30 fps.\n";
}

Image develop(int frame){
    auto &cut=at(frame);
    int i=frame-cut.start;
    if(cut.kind=="black")return {};
    Image im=hasPicture(cut)?Image(source(cut,i)):Image();
    if(im.width!=w || im.height!=h)throw std::runtime_error("Resolution mismatch on "+cut.name);
    if(cut.kind=="assembly")workbench(im,i);
    if(cut.name=="hook" && cut.start==0 && frame>=53){
        float fade=anim(frame,57,52);
        for(auto &d:im.data)d=byte(d*fade);
    }
    if(cut.name=="exit" && cut.start==2328){
        const float time=i/float(cut.span);
        crop(im,1.f+.70f*time+.49f*time*time,.5f,.608f);
    }
    if(cut.kind=="portrait"){
        casts(im,i,cut);
        burnish(im,frame,.89f);
    }
    if(cut.kind=="load" || cut.name=="approach" || (cut.name=="runline" && cut.start==1056))land(im,cut,i);
    if(cut.kind=="opener"||cut.kind=="end"||cut.kind=="play")cards(im,i,cut);
    if(cut.kind=="opener" && i<7)glitchFromBlack(im,frame,i);
    if(frame==384 || frame==1248 || frame==2448 || frame==2568)splice(im,frame,1);
    if(frame==386 || frame==1250 || frame==2451 || frame==2570 || frame==143 || frame==431 ||
       frame==1343 || frame==2559 || frame==2441)splice(im,frame,.44f);
    return im;
}
int print(int argc,char **argv){
    read();
    if(argc>1){
        fs::create_directories(dir/"proof");
        for(int i=1;i<argc;i++){
            string arg=argv[i];
            if(arg=="--check"){verify();continue;}
            if(arg=="--cover"){cover().save(dir/"Dead-Current-Crossfire.png");continue;}
            int frame=std::stoi(arg);
            develop(frame).save(dir/"proof"/(number(frame)+".png"));
        }
        return 0;
    }
    verify();
    std::deque<std::future<Image>> spool;
    constexpr int rollSize=8;
    int total=edit.back().start;
    for(int i=0;i<total+rollSize-1;i++){
        if(i<total)spool.emplace_back(std::async(std::launch::async,develop,i));
        if(i<rollSize-1)continue;
        Image im=spool.front().get();
        spool.pop_front();
        if(std::fwrite(im.data.data(),1,im.data.size(),stdout)!=im.data.size())
            throw std::runtime_error("Encoder stopped");
    }
    return std::fflush(stdout)==0?0:1;
}
}
int main(int argc,char **argv){
    try{return crossfire::print(argc,argv);}
    catch(const std::exception &e){std::cerr<<"Cannot print frame. "<<e.what()<<'\n';return 1;}
}
