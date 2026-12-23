#include "camera.hpp"

namespace first {
#include "experiment.inc"
#include "sun.inc"
#include "earth.inc"
#include "road.inc"
#include "edit.inc"
#include "boards.inc"
#include "noir.inc"
}

int main(int argc,char **argv) try{
    using namespace first;
    check(argc>=4,"print WIDTH MODE SHOTS.file   or   print WIDTH proof outPrefix shot frame ...");
    int w=stoi(argv[1]);
    check(w>=320&&w<=3840&&w%16==0,"Use a 16:9 canvas");
    Library lib;
    if(string(argv[2])=="plates"||string(argv[2])=="noirplates"){
        const string dir=string(argv[2])=="noirplates"?"noir/":"";
        // Encode at the original dimensions. The PDF handles all layout and clipping.
        for(int i=4;i<argc;i++)
            still(lib.plate(dir+argv[i]),string(argv[3])+argv[i]+".jpg");
        return 0;
    }
    if(string(argv[2])=="proof"||string(argv[2])=="cleanproof"||string(argv[2])=="boardproof"||string(argv[2])=="noirproof"){
        check((argc-4)%2==0,"Shot and frame pairs");
        for(int i=4;i<argc;i+=2){
            int local=stoi(argv[i+1]);
            Camera cam(lib,w,local);
            if(string(argv[2])=="noirproof")cam.noir(argv[i],local/24.f);
            else if(string(argv[2])=="boardproof")cam.board(argv[i],local/24.f);
            else cam.expose(argv[i],local/24.f,string(argv[2])=="proof");
            auto path=string(argv[3])+argv[i]+"-"+argv[i+1]+".jpg";
            still(cam.frame,path);
            cerr<<path<<'\n';
        }
        return 0;
    }
    bool titles=string(argv[2])!="clean";
    ifstream list(argv[3]);
    check(bool(list),"Missing shot list");
    int i=0,start,count;
    string key;
    while(list>>key>>start>>count){
        cerr<<i<<"   "<<key<<"   "<<count<<'\n';
        for(int n=0;n<count;n++,i++){
            Camera cam(lib,w,i);
            if(string(argv[2])=="noir")cam.noir(key,(start+n)/24.f);
            else if(string(argv[2])=="board")cam.board(key,(start+n)/24.f);
            else cam.expose(key,(start+n)/24.f,titles);
            check(fwrite(bytes(cam.frame),4,w*(w*9/16),stdout)==size_t(w*(w*9/16)),"Pipe closed");
        }
    }
    check(i>0&&list.eof(),"Invalid shot list");
    return 0;
} catch(const std::exception &e){std::cerr<<e.what()<<'\n';return 2;}
