#pragma once
#include "game.hpp"
#include "locks.hpp"

namespace dc::contracts {
inline string code(int j) {
    return string(1,traders[jobs[j].vendor][0])+(j>=storyCount?"+":"")+
           std::to_string((j%storyCount)/3+1);
}
inline string location(const Mission &m) {
    if(m.venue[0])return string(m.address)+" "+m.venue;
    return districts[m.district].rooms[m.building].name;
}
inline string action(const Mission &job) {
    switch(job.objective) {
    case Objective::Recover:return string("Recover ")+items[job.item].name;
    case Objective::Supply:return string("Leave 1 ")+items[job.item].name;
    case Objective::Militia:case Objective::Horror:
        return string(objectiveName(job))+" within "+std::to_string(contractRadius)+" m";
    default:return objectiveName(job);
    }
}
inline string reward(int j) {
    string result;
#ifdef DC_FULL_DISTRICTS
    if(j>=3 && j<storyCount)result=string(traders[jobs[j].vendor])+" Lv "+std::to_string(j/3+1);
    for(int k=0;k<Count;++k)if(unlockJob(offer(k))==j) {
        if(!result.empty())result+=result.find(" / ")==string::npos && j<storyCount?" / ":", ";
        result+=items[k].name;
    }
    for(const auto &r:recipes)if(r.job==j) return string("Facilities / ")+r.tool;
    if(j>=storyCount && !result.empty())result="Stock / "+result;
    if(j==Ion5)result+=" + final log";
    if(extraRows(j))result+="   /   +"+std::to_string(extraRows(j)*storeWidth)+" stash cells";
#endif
    return result.empty()?(j<storyCount?"Relay record":"Cash only"):result;
}
#ifdef DC_FULL_DISTRICTS
inline bool packed(const Profile &u,Item key) {return u.gear.count(key) || u.packed.contains(key);}
inline bool stored(const Profile &u,Item key) {
    return u.stash[key] || u.stored.contains(key) || u.table[key] || u.staged.contains(key);
}
inline bool seek(const Profile &u,const locks::Room &r) {return !packed(u,r.key) && !stored(u,r.key);}
struct KeyArea {Vec centre{};float radius=19;};
inline KeyArea searchArea(const locks::Room &r) {
    // No information from the raid's loot draw is used in either map.
    const auto &sites=districts[r.source].sites;
    KeyArea area;
    int count=0;
    for(int n:r.search)if(n){area.centre=area.centre+sites[n].display();++count;}
    area.centre=area.centre*(1.f/count);
    for(int n:r.search)if(n)area.radius=std::max(area.radius,dist(area.centre,sites[n].display())+10.f);
    return area;
}
#endif
inline int nextDistrict(const Profile &u,int j) {
#ifdef DC_FULL_DISTRICTS
    if(const auto *r=locks::mission(j))if(seek(u,*r))return r->source;
#endif
    return jobs[j].district;
}
inline int priority(const Profile &profile,int j,int area) {
    const int bit=1<<j;
    if(profile.done&bit)return 0;
    if(!jobOpen(j,profile.done))return 1;
    if(profile.secured&bit)return 100;
    return 5+(profile.accepted&bit?30:0)+(nextDistrict(profile,j)==area?10:0)+(j<storyCount?3:0);
}
// Keep all objectives on the map, but paginate the right-hand list. Active
// jobs and deliveries go first even if their ID is on a later page.
inline vector<int> local(const Profile &profile,int district) {
    vector<int> order;
    for(int j=0;j<jobCount;++j)
        if(jobs[j].district==district ||
           ((profile.accepted&(1<<j)) && nextDistrict(profile,j)==district))order.push_back(j);
    std::sort(order.begin(),order.end(),[&](int a,int b){
        int pa=priority(profile,a,district),pb=priority(profile,b,district);
        return pa!=pb ? pa>pb : a<b;
    });
    return order;
}
} // namespace dc::contracts
