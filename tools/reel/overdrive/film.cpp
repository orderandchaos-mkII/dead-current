// Dead Current / Overdrive. Run from repository root. The stream is BGRA at 30 fps.
#include "bench.hpp"
#include "closing.hpp"
using namespace od;
struct Edit{
 string name,stem;
 bool tall=false;
 int intro=0,hold=0,reprise=0,finish=0;
 explicit Edit(const string &id){
  if(id=="loops"){
   name=id;hold=144;return;
  }
  ifstream manifest("tools/reel/overdrive/edits.tsv");string row;
  while(getline(manifest,row)){
   istringstream fields(row);
   if((fields>>name>>tall>>intro>>hold>>reprise>>finish>>stem)&&name==id)return;
  }
  throw runtime_error("Unknown edit "+id);
 }
 bool loop()const{return name=="loops";}
 int count()const{return intro+hold*8+reprise+finish;}
 float onBench(int n)const{return n*240.f/intro;}
 float onCard(int n)const{
  float u=float((n-intro)%hold)/hold;
  if(loop())return u*144;
  // The 15s version starts with a complete, readable build on frame zero.
  // Join the regular card path before the first change of configuration.
  return intro?u*96:std::max(9.f+u*26.f,u*96);
 }
 void load()const{
  posters.load(tall);
  if(!loop()){setupBench(tall);closing.load();}
 }
 unique_ptr<Canvas> draw(int n)const{
  if(n<0||n>=count())throw runtime_error("Out of range "+to_string(n));
  auto image=make_unique<Canvas>(tall?1080:1920,tall?1920:1080);
  auto &c=*image;
  if(n<intro)bench(c,onBench(n));
  else if(n<intro+hold*8)poster(c,(n-intro)/hold,onCard(n),loop());
  else if(n<count()-finish)lineup(c,n-intro-hold*8);
  else closing.end(c,n-count()+finish,finish);
  c.check();c.flush();
  return image;
 }
 // Test the individual vertices against the oblique caption, type block,
 // and page boundaries, excluding the deliberate bleed of the two whips.
 void check()const{
  if(intro)blockCamera(tall);
  int examined=0;
  for(int n=0;n<intro+hold*8;++n){
   if(n<intro){
    float f=onBench(n);
    if(f<17||f>=192)continue;
    BenchTime b(cards[0],f);
    auto box=measure(cards[0].at(b.id),workPose(f,b,tall));
    if(box.lo.y<(tall?408:147)||box.hi.y>(tall?1219:845)||box.lo.x<42||box.hi.x>(tall?1011:1850))
     throw runtime_error(name+" travels beyond workbench at "+to_string(n));
    ++examined;continue;
   }
   float f=onCard(n);
   if(!loop()&&(f<7||f>=91))continue;
   int i=(n-intro)/hold;auto tm=change(f,loop());
   auto p=cardPose(i,f,loop(),tall,tm);
   auto v=Projector(p);
   for(const auto &k:cards[i].at(tm.look).parts){
    Rigid pack(k,p.slot(k.slot));
    for(const auto &tri:k.mesh->tris){
     for(auto u:{tri.a,tri.b,tri.c}){
      auto a=v.xy(pack.point(u));float x=a.x,y=a.y;
      bool pass=tall?(x>=45&&x<=1015&&y>=705&&y+.096f*(x-490)<=1385):
         (x>=45&&x<=1875&&y>=180&&y<1005&&(x>=1090||y+.12f*x>=515)
          &&(x>=840||y+.08f*(x-440)<=892));
      if(!pass)throw runtime_error(name+" type or edge collision on "+cards[i].name+" at frame "+to_string(n));
     }
    }
   }
   ++examined;
  }
  cerr<<name<<" / "<<examined<<" held frames clear of trim and titles\n";
 }
};
// Keep one output slot per worker. Queued work and memory stay bounded
// regardless of cut length, and disk writes always follow presentation order.
void stream(const Edit &edit,int first,int end,int jobs){
 if(first<0||first>=end||end>edit.count())throw runtime_error("Bad stream range");
 mutex lock;condition_variable signal;bool stop=false;exception_ptr error;
 vector<thread> crew;
 vector<unique_ptr<Canvas>> slots(jobs);
 for(int j=0;j<jobs;j++){
  crew.emplace_back([&,j]{
   try{
    for(int n=first+j;n<end;n+=jobs){
     {
      unique_lock<mutex> guard(lock);
      signal.wait(guard,[&]{return !slots[j]||stop;});
      if(stop)return;
     }
     auto frame=edit.draw(n);
     {lock_guard<mutex> guard(lock);slots[j]=std::move(frame);}
     signal.notify_all();
    }
   }catch(...){
    {lock_guard<mutex> guard(lock);error=current_exception();stop=true;}
    signal.notify_all();
   }
  });
 }
 for(int n=first;n<end;++n){
  auto &dest=slots[(n-first)%jobs];unique_ptr<Canvas> image;
  {
   unique_lock<mutex> guard(lock);signal.wait(guard,[&]{return dest||stop;});
   if(stop)break;
   image=std::move(dest);
  }
  signal.notify_all();
  if(fwrite(image->pix.data(),4,image->pix.size(),stdout)!=image->pix.size()){
   {lock_guard<mutex> guard(lock);stop=true;}
   signal.notify_all();break;
  }
  if(n%96==0||n+1==end)cerr<<edit.name<<" / "<<n+1<<" of "<<end<<"\n";
 }
 for(auto &thread:crew)thread.join();
 if(error)rethrow_exception(error);
 if(stop||fflush(stdout))throw runtime_error("Output pipe failed");
}
int main(int argc,char **argv)try{
 catalogue();
 if(argc<2)throw runtime_error("Expected --check or a cut name, followed by frames or --pipe [first end]");
 string id=argv[1];
 if(id=="--check"){
  ifstream manifest("tools/reel/overdrive/edits.tsv");string row,id;
  while(getline(manifest,row)){
   istringstream line(row);
   if(line>>id && id[0]!='#')Edit(id).check();
  }
  Edit("loops").check();
  return 0;
 }
 if(argc<3)throw runtime_error("Expected a frame number or --pipe");
 Edit shot(id);shot.load();
 if(const char *q=getenv("OVERDRIVE_SS"))samples=clamp(atoi(q),1,4);
 if(string(argv[2])=="--pipe"){
  const char *jobs=getenv("OVERDRIVE_JOBS");
  stream(shot,argc>3?stoi(argv[3]):0,argc>4?stoi(argv[4]):shot.count(),jobs?clamp(atoi(jobs),1,12):6);
 }else for(int i=2;i<argc;i++){
  int f=stoi(argv[i]);shot.draw(f)->save(string(tmp)+id+"-"+to_string(f)+".png");
 }
 return 0;
}catch(const exception &e){cerr<<e.what()<<"\n";return 1;}
