#pragma once

// Single cut list for the native camera, mixer and finishing pass.
namespace dc::showreel {
constexpr int fps=24;
enum Cut { Receiver,Relay,Forecourt,Search,Street,Watch,Fall,Rush,Chapel,Choir,
           Arc,Breach,Lash,Leap,Captive,Inside,Black,Title,End };
constexpr int edges[]={0,45,105,135,180,210,255,300,330,375,
                       420,465,510,540,565,592,615,630,720};
constexpr const char* slate[]={"receiver","relay","forecourt","search","street",
    "watch","fall","rush","chapel","choir","halo","breach","lash","leap",
    "captive","inside","cut","title"};
static_assert(sizeof(edges)/sizeof(*edges)==End+1 && sizeof(slate)/sizeof(*slate)==End);
constexpr Cut at(int frame) {
    int i=0;
    while(i<End && edges[i+1]<=frame)++i;
    return Cut(i);
}
constexpr bool silt(Cut c) {return c==Receiver || c==Chapel || c==Choir;}
constexpr bool tide(Cut c) {return c>=Breach && c<=Inside;}
constexpr int knock=edges[Fall]+8;
constexpr int collapse=knock+7;
constexpr int release=edges[Arc]+31;
} // namespace dc::showreel
