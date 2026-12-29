// Included in workshop.cpp, alongside the native inspection controls.
namespace {
Slot benchSource(const App::Workbench &work,const Profile &u) {
    return work.target.place==Place::Invalid ? Slot{Place::Wear,u.gear.active} : work.target;
}
string locationOf(const Profile &u,Slot s) {
    if(s.place==Place::Wear)return s.index==Holster?"Holster":s.index==Sling?"Sling":"Back";
    if(s.place==Place::Cell)return "Carried  /  "+to_string(s.index+1);
    auto cell=[](int i,int width) {return string(1,char('A'+i%width))+to_string(i/width+1);};
    const bool table=tableSlot(s.place);
    if(stockSlot(s.place)) {
        auto &bag=table?u.table:u.stash;
        return string(table?"Table":"Stash")+"  /  "+cell(bag.anchor(s.index,s.bag),storeWidth);
    }
    auto &tree=table?u.staged:externalSlot(s.place)?u.stored:u.packed;
    const auto *bag=tree.get(s.bag);
    if(!bag)return "Missing bag";
    // Bag keys are internal. Number the containers in this tree instead.
    const int number=1+int(std::distance(tree.nodes.begin(),tree.nodes.find(s.bag)));
    return string(table?"Table":externalSlot(s.place)?"Stash":"Carried")+"  /  "+
           items[bag->type].name+" "+to_string(number)+"  /  "+cell(s.index,packWidth);
}
Command refit(Slot source,const Kit &old,const Kit::Sockets &parts) {
    Command c{Action::Refit};
    c.from=source;
    c.original=old;
    c.build.frame=old.frame;
    c.build.parts=parts;
    return c;
}
string partSource(Item k) {
    const int vendor=stockist(k);
    if(vendor<0)return "RAID";
    string label=traders[vendor];
#ifdef DC_FULL_DISTRICTS
    label+=" Lv "+to_string(offer(k).level);
#endif
    return label;
}
string previewSource(Item k,const Profile &owner,const Game &g) {
    if(!sold(k))return "Preview only   /   Find this part in a raid.";
    string label=partSource(k)+"   /   "+to_string(g.lotPrice(k))+" CR";
#ifdef DC_FULL_DISTRICTS
    const auto listing=offer(k);
    const bool levelLocked=traderLevel(listing.vendor,owner.done)<listing.level;
    if(levelLocked) {
        const int chapter=unlockJob({listing.vendor,listing.level});
        label+="   /   Requires "+string(jobs[chapter].name);
    }
    if(listing.extra>=0 && !(owner.done&(1<<listing.extra)))
        label+=(levelLocked?" + ":"   /   Requires ")+string(jobs[listing.extra].name);
#endif
    if(isCoil(k))label+="   /   Also in weapon crates";
    return label;
}
string partsLine(const Kit::Sockets &parts) {
    string list;
    for(Item k:parts)if(k!=None) {
        if(!list.empty())list+="  /  ";
        list+=items[k].name;
    }
    return list.empty()?"Factory fittings":list;
}
}

void App::modWeapon(Slot where) {
    if(alive)return;
    const auto kit=user().weapon(where);
    if(kit.frame==None) {notify(explain(Problem::Missing));return;}
    show(Bench);
    if(page!=Bench)return;
    work.target=where;
    work.frame=kit.frame;
}

void App::weaponRack() {
    auto &u=user();
    vector<Slot> guns;
    std::array<int,frameCount> counts{};
    auto add=[&](Item k,Slot s) {
        if(!isFrame(k))return;
        ++counts[frameIndex(k)];
        if(work.filter<0 || work.filter==frameIndex(k))guns.push_back(s);
    };
    for(int i=Holster;i<Head;++i)add(u.gear.wear(i),{Place::Wear,i});
    for(Item k:frames)for(Place place:{Place::Store,Place::Table}) {
        auto &stock=place==Place::Store?u.stash:u.table;
        for(int i=0;i<stock[k];++i)add(k,{place,k,uint32_t(i)});
    }
    for(int i=0;i<cellCount;++i)add(u.gear.cells[i],{Place::Cell,i});
    for(Place place:{Place::StoredBag,Place::TableBag,Place::CarriedBag}) {
        const auto &tree=tableSlot(place)?u.staged:externalSlot(place)?u.stored:u.packed;
        for(const auto &[key,grid]:tree.nodes)
            for(int i=0;i<grid.capacity();++i)add(grid.cells[i],{place,i,key});
    }
    const float left=52,right=ui.w-left,w=right-left;
    ui.text(left,94,"OWNED WEAPONS",21,mint);
    fitText(ui,left+236,98,"Choose a copy to work on it in place. Your equipped weapons stay where they are.",15,w-420,gray);
    if(button(right-132,86,132,"BACK",false,36)) {work.rack=false;scroll=0;return;}
    const float span=(w+5)/(frameCount+1);
    for(int n=-1;n<frameCount;++n) {
        const string label=n<0?"ALL":string(items[frames[n]].name)+"  "+to_string(counts[n]);
        if(button(left+(n+1)*span,134,span-5,label,n==work.filter,34)) {
            work.filter=n;
            scroll=0;
            return;
        }
    }
    if(guns.empty()) {
        ui.text(ui.w*.5f,350,"NO WEAPONS HERE",20,gray,.5f);
        ui.text(ui.w*.5f,384,"Choose another frame or visit the traders.",15,white,.5f);
        return;
    }
    constexpr int perPage=10;
    const int end=(int(guns.size())-1)/perPage;
    scroll=clamp(scroll,0,end);
    const float column=(w+10)*.5f;
    for(int row=0;row<perPage && scroll*perPage+row<int(guns.size());++row) {
        const auto source=guns[scroll*perPage+row];
        const auto gun=u.weapon(source);
        const float x=left+column*(row%2),y=181+79*(row/2),ww=column-10;
        const bool over=mx>=x && mx<x+ww && my>=y && my<y+74;
        const bool current=source==benchSource(work,u);
        ui.rect(x,y,ww,74,over?steel:ink,.91f);
        if(over || current)ui.rect(x,y,3,74,current?mint:gold);
        ui.icon(gun.frame,x+10,y+5,105,64,false,1,gun);
        ui.text(x+128,y+7,items[gun.frame].name,18,current?mint:white);
        fitText(ui,x+230,y+9,locationOf(u,source),14,ww-311,gray);
        fitText(ui,x+128,y+31,partsLine(gun.parts),13,ww-148,white);
        const string status=to_string(gun.shots())+" / "+to_string(gun.fullShots())+" shots    "+items[gun.ammo()].name;
        fitText(ui,x+128,y+52,status,13,ww-148,gray);
        ui.text(x+ww-12,y+9,"MOD  >",14,mint,1);
        if(over && click) {modWeapon(source);return;}
    }
    ui.text(left,596,to_string(guns.size())+" weapons",15,gray);
    if(end>0) {
        if(button(right-223,585,46,"<",false,35))scroll=scroll?scroll-1:end;
        if(button(right-46,585,46,">",false,35))scroll=scroll==end?0:scroll+1;
        ui.text(right-112,596,to_string(scroll+1)+" / "+to_string(end+1),15,mint,.5f);
    }
}

void App::saveBuild() {
    const auto &u=user();
    const auto source=benchSource(work,u);
    auto gun=u.weapon(source);
    if(gun.frame==None || (work.frame!=None && gun.frame!=work.frame))return;
    Command c{Action::SaveBuild,-1};
    c.from=source;
    c.original=gun;
    c.build.frame=gun.frame;
    c.build.parts=gun.parts;
    while(!work.name.empty() && work.name.back()==' ')work.name.pop_back();
    if(work.name.empty()) {notify("Enter a build name");return;}
    std::copy_n(work.name.begin(),std::min<size_t>(work.name.size(),buildNameLength),c.build.name.begin());
    for(int i=0;i<buildLimit;++i) {
        const auto &preset=u.builds[i];
        if(preset.frame==None && c.k<0)c.k=i;
        if(preset.frame==gun.frame && preset.name==c.build.name) {
            if(!work.overwrite) {work.overwrite=true;return;}
            c.k=i;
            break;
        }
    }
    if(c.k<0) {notify("Delete a saved build to make room");return;}
    if(dispatch(c)) {
        work.selected=c.k;
        work.name.clear();
        work.overwrite=work.naming=false;
        work.presets=true;
        scroll=0;
        if(!online)notify("Build saved");
    }
}

bool App::benchKey(const SDL_Event &event) {
    if(event.type!=SDL_EVENT_KEY_DOWN && event.type!=SDL_EVENT_KEY_UP)return false;
    const auto key=event.key.scancode;
    if(event.type==SDL_EVENT_KEY_DOWN && key==SDL_SCANCODE_ESCAPE && (work.naming || work.presets || work.rack)) {
        if(work.naming)work.overwrite=work.naming=false;
        else if(work.deleting>=0)work.deleting=-1;
        else if(work.presets)work.presets=false;
        else work.rack=false;
        scroll=0;
        return true;
    }
    if(!work.naming)return false;
    if(event.type==SDL_EVENT_KEY_UP)return true;
    if(key==SDL_SCANCODE_RETURN || key==SDL_SCANCODE_KP_ENTER) {
        if(!event.key.repeat)saveBuild();
        return true;
    }
    work.overwrite=false;
    if(key==SDL_SCANCODE_BACKSPACE) {
        if(!work.name.empty())work.name.pop_back();
        return true;
    }
    if(work.name.size()>=buildNameLength)return true;
    if(key>=SDL_SCANCODE_A && key<=SDL_SCANCODE_Z)work.name+=char('A'+key-SDL_SCANCODE_A);
    else if(key>=SDL_SCANCODE_1 && key<=SDL_SCANCODE_9)work.name+=char('1'+key-SDL_SCANCODE_1);
    else if(key==SDL_SCANCODE_0)work.name+='0';
    else if(key==SDL_SCANCODE_MINUS)work.name+='-';
    else if(key==SDL_SCANCODE_PERIOD)work.name+='.';
    else if(key==SDL_SCANCODE_SPACE && !work.name.empty() && work.name.back()!=' ')work.name+=' ';
    return true;
}

void App::buildList(Slot source,const Kit &arm,Kit &display,const std::array<int,Count> &spares,string &hint,Color &hintColor) {
    auto &u=user();
    const float left=ui.w*.56f,right=ui.w-52,w=right-left;
    ui.rect(left,87,w,39,ink,.93f);
    ui.text(left+12,97,work.naming?"SAVE BUILD":"SAVED BUILDS",17,mint);
    if(button(right-100,91,94,"PARTS",false,31)) {
        work.presets=work.naming=work.overwrite=false;
        work.deleting=-1;
        scroll=0;
        return;
    }
    if(work.naming) {
        ui.rect(left,129,w,377,ink,.87f);
        ui.text(left+16,150,"NAME   /   "+to_string(work.name.size())+" OF "+to_string(buildNameLength),14,gray);
        ui.rect(left+16,174,w-32,46,steel,.88f);
        fitText(ui,left+26,187,work.name+"_",20,w-52,white);
        ui.text(left+16,237,work.overwrite?"Replace the saved build with this name?":"Letters, numbers, spaces, dots and hyphens",14,work.overwrite?gold:gray);
        if(button(left+16,276,154,work.overwrite?"REPLACE":"SAVE",true,38))saveBuild();
        if(button(left+178,276,106,"CANCEL",false,38))work.overwrite=work.naming=false;
        ui.text(left+16,344,items[arm.frame].name,19,mint);
        wrapped(ui,left+16,377,partsLine(arm.parts),15,w-36,white);
        hint="Saves the fittings. Ammo and spare parts stay with you.";
        return;
    }
    // A free factory pattern is always available. Applying it strips parts
    // atomically, even in the presence of a coupled optic and lens.
    vector<int> rows{-2};
    for(int i=0;i<buildLimit;++i)if(u.builds[i].frame==arm.frame)rows.push_back(i);
    constexpr int visible=5;
    const int end=std::max(0,int(rows.size())-visible);
    scroll=clamp(scroll,0,end);
    if(end) {
        if(button(right-263,91,34,"<",false,31))scroll=scroll?std::max(scroll-visible,0):end;
        if(button(right-143,91,34,">",false,31))scroll=scroll==end?0:std::min(scroll+visible,end);
        fitText(ui,right-217,99,to_string(scroll+1)+"-"+to_string(scroll+visible)+" / "+to_string(rows.size()),14,68,gray);
    } else fitText(ui,left+160,99,items[arm.frame].name,15,w-276,gray);
    int preview=work.selected;
    for(int i=scroll;i<std::min(scroll+visible,int(rows.size()));++i) {
        const float y=129+75*(i-scroll);
        const int index=rows[i];
        const bool factory=index<0;
        const auto preset=factory?WeaponBuild{}:u.builds[index];
        auto trial=arm;
        trial.parts=preset.parts;
        trial.charge=uint8_t(std::min<int>(trial.charge,trial.capacity()));
        const bool over=!benchDrag && mx>=left && mx<right && my>=y && my<y+72;
        if(over)preview=index;
        ui.rect(left,y,w,72,over||index==work.selected?steel:ink,.91f);
        ui.icon(arm.frame,left+5,y+5,77,62,false,1,trial);
        fitText(ui,left+88,y+8,factory?"FACTORY":preset.name.data(),16,w-238,white);
        string needs;
        for(int s=0;s<partCount;++s) {
            const Item k=trial.parts[s];
            if(k!=None && k!=arm.parts[s] && !spares[k]) {
                if(!needs.empty())needs+=", ";
                needs+=items[k].name;
            }
        }
        const bool fitted=trial.parts==arm.parts;
        const bool deleting=work.deleting==index && !factory;
        const string status=deleting?"Delete this saved build?":!needs.empty()?"Missing  /  "+needs:
                 fitted?"Fitted":to_string(trial.fullShots())+" shots   /   ADS "+to_string(trial.handling().ms)+" ms";
        fitText(ui,left+88,y+31,status,13,w-238,needs.empty()&&!deleting?mint:gold);
        fitText(ui,left+88,y+51,partsLine(trial.parts),13,w-104,gray);
        if(deleting) {
            if(button(right-141,y+8,85,"DELETE",true,33)) {
                Command c{Action::ForgetBuild,index};
                c.build=preset;
                if(dispatch(c)) {
                    work.deleting=work.selected=-1;
                    if(!online)notify("Build deleted");
                }
                return;
            }
            if(button(right-51,y+8,44,"NO",false,33))work.deleting=-1;
        } else {
            if(!fitted && needs.empty() && button(right-141,y+8,85,factory?"STRIP":"APPLY",false,33)) {
                if(dispatch(refit(source,arm,trial.parts))) {
                    work.selected=index;
                    work.deleting=-1;
                    if(!online)notify(factory?"Mods returned to stash":"Build fitted");
                }
                return;
            }
            if(!factory && button(right-51,y+8,44,"X",false,33)) {work.deleting=index;return;}
            if(over && click) {
                work.deleting=-1;
                work.selected=work.selected==index?-1:index;
                click=false;
            }
        }
    }
    hint="Choose a build to preview. Apply uses loose parts only.";
    if(rows.size()==1)hint="Use SAVE BUILD to remember this weapon's fittings.";
    if(preview==-2 || (preview>=0 && preview<buildLimit && u.builds[preview].frame==arm.frame)) {
        display.parts=preview<0?Kit::Sockets{}:u.builds[preview].parts;
        display.charge=uint8_t(std::min<int>(display.charge,display.capacity()));
        const auto previous=game.problem;
        if(display.parts!=arm.parts && !game.workshopCommand(id,refit(source,arm,display.parts),true)) {
            hint=game.problem==Problem::Missing?"Missing parts. Other weapons keep their fittings.":explain(game.problem);
            hintColor=gold;
        }
        game.problem=previous;
    }
}
