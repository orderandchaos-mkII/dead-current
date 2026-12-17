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
        if ((zone || selected != Zone::Auto) && !next.treat(item, selected)) {
            if (item == Bandage && next.bleed[zoneIndex(selected)] == Bleed::Heavy)
                return fail(Problem::HeavyBleed);
            return fail(Problem::AlreadyFull);
        }
        if (item == Bandage && selected == Zone::Auto && next.worst() == Bleed::Heavy)
            return fail(Problem::HeavyBleed);
        treated = selected != Zone::Auto;
        hp += Health::restore(item);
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
        b.venom=0;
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
        // Step the short placement arc along the ground to stop at shut doors and cover.
        Vec end = actor.pos;
        for (int j = 1; j <= (item == Flare ? 30 : 12); j++) {
            Vec point = actor.pos + front(actor.yaw) * (j * .2f);
            if (blocked(point, bits, .08f)) break;
            end = point;
        }
        *slot = {end, time + 60 * (item == Flare ? 45 : 120), item};
        emit(Sound::Note, -1, end, item == Flare ? .95f : .35f);
        break;
    }
    default: return false;
    }
    hp = std::min(100.f, hp);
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
        actor.wound=next.worst();
    }
    if (b.gear.extra[cell]) --b.gear.extra[cell];
    else b.gear.set(cell, None);
    emit(Sound::Clink, id, actor.pos, .6f);
    return true;
}
bool Game::lit(int id) const {
    if(night && outage(a[id].pos))return false;
    if (!night || ((a[id].look & 8) && a[id].faction!=2))
        return true;
    Vec at = a[id].pos;
    for (auto &s : beacons)
        if (s.until > time && (s.kind==Glowstick || s.kind==Flare || s.kind==FlareBulb) &&
            dist(s.pos, at) < (s.kind == Flare ? 10 : 5) && clear(at, s.pos, bits))
            return true;
    for (auto &l : world(bits).lamps)
        if (dist(l, at) < 4 && clear(at, l, bits))
            return true;
    return false;
}
} // namespace dc
