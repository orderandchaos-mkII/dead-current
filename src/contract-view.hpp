#pragma once
#include "game.hpp"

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
    for(const auto &r:recipes)if(r.job==j) return string("Workbench / ")+r.tool;
    if(j>=storyCount && !result.empty())result="Stock / "+result;
    if(j==Ion5)result+=" + final log";
    if(extraRows(j))result+="   /   +"+std::to_string(extraRows(j)*storeWidth)+" stash cells";
#endif
    return result.empty()?(j<storyCount?"Relay record":"Cash only"):result;
}
inline int priority(const Profile &profile,int j,int area) {
    const int bit=1<<j;
    if(profile.done&bit)return 0;
    if(!jobOpen(j,profile.done))return 1;
    if(profile.secured&bit)return 100;
    return 5+(profile.accepted&bit?30:0)+(jobs[j].district==area?10:0)+(j<storyCount?3:0);
}
// Keep all objectives on the map, but paginate the right-hand list. Active
// jobs and deliveries go first even if their ID is on a later page.
inline vector<int> local(const Profile &profile,int district) {
    vector<int> order;
    for(int j=0;j<jobCount;++j)if(jobs[j].district==district)order.push_back(j);
    std::sort(order.begin(),order.end(),[&](int a,int b){
        int pa=priority(profile,a,district),pb=priority(profile,b,district);
        return pa!=pb ? pa>pb : a<b;
    });
    return order;
}
} // namespace dc::contracts
