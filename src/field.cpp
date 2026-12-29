#include "game.hpp"
namespace dc {
bool Game::use(int id, int cell, int zone) {
    if (id < 0 || id >= clients || zone < 0 || zone > zoneCount) return false;
    auto &b = p[id];
    auto &actor = a[id];
    Item item = b.gear.at({Place::Cell, cell});
    if (actor.hp <= 0 || !usable(item))
        return fail(Problem::Missing);
    float hp = actor.hp, water = b.water, food = b.food, stamina = b.stam;
    if (zone && !treatment(item)) return fail(Problem::WrongSlot);
    Health next = b.health;
    bool treated = false;
    switch (item) {
    case Water: water += 44; break;
    case Ration: food += 42; break;
    case Patch: case Bandage: case Trauma: {
        Zone selected = zone ? Zone(zone) : next.choose(item);
        if (!next.treat(item,selected)) {
            const bool disabled=zone ? next.hp[zone-1]==0 :
                std::find(next.hp.begin(),next.hp.end(),0)!=next.hp.end();
            return fail(item==Patch && disabled ? Problem::Disabled : Problem::AlreadyFull);
        }
        treated=true;
        hp=float(next.vitality());
        break;
    }
    case Stim: stamina += 55; break;
    case Salts: water += 25; stamina += 25; break;
    case Cell:
        // Old sealed cells remain useful. Unpacking retains a physical
        // stack in the original square and never creates a universal reserve.
        b.gear.set(cell,LumenShard,false,0,18);
        emit(Sound::Clink,id,actor.pos,.61f);
        return true;
    case Antiserum:
        if (!b.venom) return fail(Problem::AlreadyFull);
        b.venom=b.poisonLoss=0;
        treated=true;
        break;
    case FogCapsule: case EchoLure: case FlareBulb: case TanglePad:
        if (!fieldItem(id,item)) return false;
        treated=true;
        break;
    case Glowstick:
    case Flare: {
        auto slot = std::find_if(beacons.begin(), beacons.end(), [&](const Beacon &s) {
            return s.until <= time;
        });
        if (slot == beacons.end())
            return fail(Problem::Limit);
        *slot=placeBeacon(id,item,item==Flare?30:12,60*(item==Flare?45:120));
        emit(Sound::Note, -1, slot->pos, item == Flare ? .95f : .35f);
        break;
    }
    default:
        if(!specimen(item) || !consumePart(id,item))return false;
        treated=true;
        break;
    }
    food = std::min(100.f, food);
    water = std::min(100.f, water);
    stamina = std::min(b.maxStam(), stamina);
    if (item != Glowstick && item != Flare && hp == actor.hp && food == b.food && water == b.water &&
        stamina == b.stam && !treated)
        return fail(Problem::AlreadyFull);
    actor.hp = hp;
    b.food = food;
    b.water = water;
    b.stam = stamina;
    b.health = next;
    actor.limp=next.gait();
    if (treatment(item)) {
        seepUntil[id]=0;
        actor.wound=b.diet.has(Benefit::Clot)?Bleed::None:next.worst();
    }
    if (b.gear.extra[cell]) --b.gear.extra[cell];
    else b.gear.set(cell, None);
    if (!actor.heave) emit(Sound::Clink, id, actor.pos, .6f);
    return true;
}
bool Game::lit(int id) const {
    if(night && outage(a[id].pos))return false;
    if (!night || ((a[id].look & 8) && a[id].faction!=2))
        return true;
    Vec at = a[id].pos;
    for (auto &s : beacons)
        if (s.until > time && (s.kind==Glowstick || s.kind==Flare || s.kind==FlareBulb) &&
            dist(s.pos, at) < (s.kind == Flare ? 10 : 5) &&
            s.to(a[id],bits,s.kind==Flare?.52f:.27f).loss(bits,true)==0)
            return true;
    for (auto &l : world(bits).lamps)
        if (dist(l, at) < 4 && std::abs(l.y-a[id].eye(bits))<4 &&
            Ray{a[id].view(),l,a[id].eye(bits),l.y-.12f}.loss(bits,true)==0)
            return true;
    return false;
}
} // namespace dc
