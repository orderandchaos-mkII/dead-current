#include "app.hpp"
#include "relay.hpp"
#include "field-guide.hpp"
#include "archive.hpp"

namespace dc {
namespace {
string entryNo(int i) { return (i<9 ? "0" : "")+std::to_string(i+1); }

float paragraph(Ui &ui,float x,float y,float w,const string &copy,float em,Color shade) {
    string line;
    for (size_t p=0;p<copy.size();) {
        auto end=std::min(copy.size(),copy.find(' ',p));
        string word=copy.substr(p,end-p);
        if (!line.empty() && ui.measure(line+" "+word,em)>w) {
            ui.text(x,y,line,em,shade);
            line.clear();
            y+=em*1.38f;
        }
        if (!line.empty()) line+=" ";
        line+=word;
        p=end+1;
    }
    ui.text(x,y,line,em,shade);
    return y+em*1.38f+14;
}
}

void App::turnLeaf(int delta) {
    int from=leaf;
    // Open testimony is always available, even before a first deployment.
    do {
        leaf=(leaf+relay::total+(delta<0 ? -1 : 1))%relay::total;
    } while (!relay::available(leaf,user().done));
    if (from!=leaf) chime();
}

void App::relayLog() {
    using namespace relay;
    if (alive) { show(Help); return; }
    int done=user().done;
    if (!available(leaf,done)) leaf=0;
    float r=ui.w-52;
    ui.rect(0,0,ui.w,720,{.015f,.021f,.045f},.946f);
    for (int i=0;i<3;i++) ui.rect(52+i*7,31,4,23,orange);
    ui.text(86,26,"RELAY LOG",29);
    int accessed=0;
    for (int i=0;i<total;i++) accessed+=available(i,done);
    ui.text(r,32,"NORTH RELAY    /    "+std::to_string(accessed)+" OF "+
            std::to_string(total)+" RECORDS",15,mint,1);
    for (int y:{72,631}) ui.rect(52,y,ui.w-104,1,gray,.4f);
    if (button(52,646,174,"ESC    SAFEHOUSE",false,40)) { show(Base); return; }
    ui.text(248,659,"Arrows or wheel   /   Browse records",14,gray);
    if (button(r-336,646,162,"<   PREVIOUS",false,40)) turnLeaf(-1);
    if (button(r-162,646,162,"NEXT   >",false,40)) turnLeaf(1);
    float list=clamp(ui.w*.21f,222.f,300.f);
    ui.text(52,96,"WITNESS STATEMENTS",14,mint);
    // Fit every record above the bottom rule in both district configurations.
    constexpr int step=(631-125-36)/total, row=step-3;
    for (int i=0;i<total;i++) {
        bool open=available(i,done);
        float y=125+i*step+(i>=openLeaves ? 36 : 0);
        if (i==openLeaves) ui.text(52,y-26,"CONTRACT EVIDENCE",14,mint);
        bool hover=mx>=52 && mx<52+list && my>=y && my<y+row;
        if (hover && click) {
            click=false;
            if (open) { if (leaf!=i) chime(); leaf=i; }
            else if (i!=last) { visit(i-openLeaves); return; }
            else notify("Deliver all "+std::to_string(jobCount)+" contracts to recover the outgoing call");
        }
        bool current=leaf==i;
        ui.rect(52,y,list,row,current ? steel : hover ? Color{.1f,.21f,.2f} : ink,current || hover ? 1 : .82f);
        if (current) ui.rect(52,y,3,row,orange);
        ui.text(64,y+9,entryNo(i),13,current ? mint : gray);
        string label=open ? records[i].title : i==last ? "Sealed" : jobs[i-openLeaves].name;
        ui.text(97,y+8,label,std::min(15.f,(list-54)/std::max(.01f,ui.measure(label,1))),open ? white : gray);
        if (!open) ui.text(52+list-11,y+10,i==last ? std::to_string(accessed-openLeaves)+"/"+std::to_string(jobCount) : "JOB",11,orange,1);
    }
    auto &entry=records[leaf];
    float x=52+list+30;
    float plate=std::min(308.f,(r-x)*.335f);
    float w=std::min(652.f,r-x-plate-32);
    float ex=x+(r-x-w-plate-32)*.5f;
    float imageX=ex+w+32;
    float y=123;
    ui.rect(imageX,y,plate,plate*1.5f,ink);
    if (!ui.plate(entry.plate,0,imageX,y,plate,plate*1.5f))
        ui.portrait(entry.plate,imageX,y,plate,plate);
    ui.rect(imageX,y,plate,3,orange);
    ui.text(ex,y,"DC   /   "+entryNo(leaf),15,orange);
    ui.text(ex,y+32,entry.title,std::min(38.f,w/std::max(1.f,ui.measure(entry.title,1))));
    ui.text(ex,y+91,entry.source,std::min(14.f,w/std::max(1.f,ui.measure(entry.source,1))),mint);
    ui.rect(ex,y+124,w,1,gray,.36f);
    float em=clamp(w*.034f,16.f,20.f);
    y=paragraph(ui,ex,y+151,w,entry.a,em,white);
    y=paragraph(ui,ex,y,w,entry.b,em,leaf ? white : mint);
    paragraph(ui,ex,y,w,entry.c,em,white);
}
void App::backToFile() {
    archiveId=bestiary::reports[report].plate;
    archiveView=report<4 ? 2 : 0;
    if (report<4) archiveForm=report;
    show(Archive);
}

void App::fieldGuide() {
    if (alive) { show(Help); return; }
    using namespace bestiary;
    float r=ui.w-52;
    ui.rect(0,0,ui.w,720,{.016f,.022f,.046f},.95f);
    for (int i=0;i<3;i++) ui.rect(52+i*7,31,4,23,orange);
    ui.text(86,26,"HORROR GUIDE",29);
    ui.text(r,33,"DISTRICT 09    /    FIELD ARCHIVE",15,mint,1);
    for (int y:{72,631}) ui.rect(52,y,ui.w-104,1,gray,.4f);
    if (button(52,646,182,"ESC    FIELD ARCHIVE",false,40)) { backToFile(); return; }
    ui.text(254,659,"Arrows or wheel   /   Change entry",14,gray);
    if (button(r-336,646,162,"<   PREVIOUS",false,40)) report=(report+count-1)%count;
    if (button(r-162,646,162,"NEXT   >",false,40)) report=(report+1)%count;
    float left=std::max(52.f,(ui.w-1280)*.5f),list=238;
    ui.text(left,89,"HOLLOW FORMS",14,mint);
    for (int i=0;i<count;i++) {
        if (i==4) ui.text(left,224,"THROUGHBORN",14,mint);
        float y=110+i*28+(i>=4 ? 24 : 0);
        if (button(left,y,list,entryNo(i)+"    /    "+reports[i].subject,false,25)) { report=i; chime(); }
        if (i==report) ui.rect(left,y,4,25,orange);
    }
    if (button(left,565,list,report<4 ? "FIELD RECORDINGS" : "MOTION + SOUND",true,47)) {
        backToFile();
        archiveView=2;
        archiveStart=v.time;
        archiveClip=0;
        return;
    }
    const auto &entry=reports[report];
    float x=left+list+30, span=ui.w-x-left;
    float width=std::min(324.f,span*.344f), imageX=ui.w-left-width;
    float w=span-width-28, y=108;
    const bool variant=report>0 && report<folio::forms;
    if (!ui.plate(variant ? report : entry.plate,variant ? folio::study : 0,imageX,y,width,width*1.5f))
        ui.portrait(entry.plate,imageX,y,width,width);
    ui.rect(imageX,y,width,3,orange);
    ui.text(x,y,entry.source,std::min(15.f,w/std::max(1.f,ui.measure(entry.source,1))),mint);
    ui.text(x,y+30,entry.subject,36);
    ui.text(x,y+80,entry.threat,17,orange);
    ui.rect(x,y+112,w,1,gray,.34f);
    y+=132;
    for (auto p:entry.paragraphs) y=paragraph(ui,x,y,w,p,clamp(w/29.f,15.f,18.f),white);
    ui.rect(x,516,w,1,gray,.34f);
    ui.text(x,535,"WARNING",14,orange);
    paragraph(ui,x,561,w,entry.warning,16,gray);
}
} // namespace dc
