#pragma once
#include "game.hpp"

// Extra ground routes between the original watch posts. All coordinates
// are in district metres. A patrol has three destinations in the same
// walkable component. Nests occupy cover off the route, not its endpoints.
namespace dc::activity {
struct Beat {
    int strength;
    Vec a,b,c;
    Vec point(int i) const {return i==0?a:i==1?b:c;}
};
enum class Trade { Supply, Security, Signal, Works, Medical };
// Ellipses follow the compounds and their loading courts. Shift 1 or 3
// ties a delivery to the corresponding stronghold. Zero is steady stock.
struct Zone {
    Vec centre;
    float width,depth; // radii in metres
    int shift;
    Trade trade;
    bool contains(Vec point) const {
        Vec d=point-centre;
        return d.x*d.x/(width*width)+d.z*d.z/(depth*depth)<=1;
    }
};
struct Exposure {
    int risk=0; // quiet, contested, active delivery
    Trade trade=Trade::Supply;
};
struct Plan {
    vector<Beat> beats;
    vector<Vec> nests;
    vector<Zone> zones;
    Exposure exposure(Vec at,int surge) const {
        Exposure result;
        for (const auto &z:zones) if (z.contains(at)) {
            if (z.shift && z.shift==surge) return {2,z.trade};
            result={1,z.trade};
        }
        return result;
    }
    int guards() const {
        int count=firstShift;
        for(const auto &b:beats)count+=b.strength;
        return count;
    }
    int hollows() const {return hollowStart+int(nests.size());}
};
inline const Plan &plan(int district) {
    static const Plan plans[]={
        { // switchyard
            {
                {2, {-16,-95.5}, {-5.5,-128.5}, {11,-105}}, // Switch House feeder
                {1, {-77,73.5}, {-65,109}, {-32,90}}, // South crossing approach
                {1, {70.5,4}, {86,26}, {50,36}}, // Pump House bank
                {1, {43.5,77}, {61,96}, {42.5,113}}, // Depot approach
            },
            {{86,-70}, {-36,29}, {37,64}, {15,2.5}},
            {
                {{21,-117}, 29,26, 3, Trade::Signal}, // Switch House
                {{8,10}, 32,27, 0, Trade::Supply}, // Canal freight
                {{45,33}, 26,29, 1, Trade::Works}, // Pump House
                {{-70,-104}, 27,29, 3, Trade::Works}, // Spindle loading
                {{63,111}, 31,28, 1, Trade::Security}, // Parcel depot
            },
        },
        { // breakwater
            {
                {2, {-26.5,30.5}, {-55,29}, {-14.5,4.5}}, // West crossing
                {1, {84,63}, {65.5,66.5}, {72,28}}, // Ferry causeway
                {1, {38,135.5}, {21,105}, {-9,117}}, // Cold store quay
                {1, {-91,9}, {-72,-17.5}, {-52.5,-7.5}}, // Netters road
            },
            {{-51.5,3.5}, {19,79}, {104,-52}, {-11.5,104.5}},
            {
                {{32,-108}, 31,24, 3, Trade::Supply}, // North Ice
                {{76,-81}, 23,18, 3, Trade::Works}, // Saw Mill
                {{68,-23}, 27,21, 1, Trade::Signal}, // Ferry pier
                {{-15,-9}, 24,18, 0, Trade::Security}, // Bonded stores
                {{-71,47}, 27,20, 1, Trade::Supply}, // West quay
                {{-30,132}, 27,19, 0, Trade::Medical}, // Cold Store
            },
        },
        { // meridian
            {
                {2, {-71.5,-114.5}, {-22,-118}, {-40.5,-86.5}}, // West tram yards
                {1, {19,49.5}, {5,21}, {33.5,5.5}}, // Arcade interchange
                {1, {84,99}, {110.5,114}, {79,127.5}}, // Hi Fi side road
                {1, {-51,124}, {-84,113.5}, {-89,98}}, // Lodge supply cut
            },
            {{57,-24}, {-77,-18}, {15,-126}, {-26,128.5}},
            {
                {{-57,-107}, 34,27, 3, Trade::Security}, // West tram
                {{87,-107}, 32,26, 1, Trade::Signal}, // Night Press
                {{13,-31}, 38,32, 0, Trade::Signal}, // Exchange
                {{57,23}, 33,25, 1, Trade::Medical}, // Arcade
                {{58,110}, 31,25, 3, Trade::Works}, // Hi Fi
                {{-75,134}, 29,29, 0, Trade::Supply}, // Chapel lane
            },
        },
        { // highcross
            {
                {2, {-90,-275}, {-44.5,-267.5}, {-127,-252}}, // Union to ambulance cut
                {2, {96,-315}, {77,-272.5}, {140,-250}}, // Hospital motor court
                {1, {220,-244}, {169,-217}, {148,-184}}, // East substations
                {2, {-81.5,-158.5}, {-22,-121}, {-72,-99}}, // Records forecourt
                {1, {-214,-59}, {-152.5,-96}, {-180.5,-28.5}}, // Parcel loading apron
                {2, {93.5,-82.5}, {115,-29}, {60,-8}}, // East viaduct north bank
                {1, {227,42}, {246,-18}, {176,-50}}, // Ash crossing
                {2, {42,91}, {4,46}, {-46.5,101}}, // Subway arcade
                {2, {-220,91}, {-167.5,124}, {-203,147}}, // Market service yard
                {1, {-120,204}, {-142,162.5}, {-60,158}}, // Night market backstreet
                {2, {-62,320}, {-14,270}, {-103,264}}, // South tram depot
                {2, {136.5,293}, {148,238}, {86,264}}, // District heat intake
            },
            {{-192,-198.5}, {-98,-334}, {66,-222}, {237,-71}, {-106,-47}, {68,-121}, {-237,44}, {83,66}, {-170,227}, {-15,209}, {149.5,312.5}, {-122,309}},
            {
                {{-152,-288}, 40,31, 3, Trade::Supply}, // Tenants' Union
                {{34,-287}, 49,39, 3, Trade::Medical}, // Outpatients
                {{232,-246}, 38,43, 0, Trade::Medical}, // Medical stores
                {{-45,-106}, 46,40, 1, Trade::Security}, // Records
                {{44,-96}, 37,43, 3, Trade::Signal}, // Control loop
                {{189,-149}, 46,52, 1, Trade::Security}, // Vault intake
                {{-143,0}, 45,47, 1, Trade::Supply}, // Parcel Exchange
                {{227,2}, 41,35, 0, Trade::Signal}, // Train radio
                {{-151,118}, 59,36, 1, Trade::Supply}, // Market Hall
                {{18,63}, 52,44, 0, Trade::Security}, // Subway
                {{130,237}, 66,47, 3, Trade::Works}, // District heat
                {{-47,298}, 68,58, 0, Trade::Works}, // Tram depot
            },
        },
        { // blackpine
            {
                {2, {-208,-233.5}, {-147.5,-237.5}, {-130,-292}}, // Saw line dispatch
                {1, {54,-314}, {87,-270}, {9.5,-311.5}}, // Northern scrap line
                {2, {211,-220}, {177,-178}, {182,-135}}, // Caster bay
                {2, {-204,-152.5}, {-141,-160.5}, {-173,-102}}, // Motor hall
                {1, {-28,-127}, {39,-105}, {12.5,-71.5}}, // Traffic office
                {2, {79,-70}, {154,-48}, {101,-117}}, // Forge run
                {2, {-136,-30}, {-161,9}, {-85,-25}}, // Weld and recovery
                {1, {-11,17}, {14,68}, {65,46}}, // Conveyor underpass
                {2, {-135,145}, {-196.5,99.5}, {-154,180.5}}, // Bonded freight
                {2, {204,67}, {235,119}, {165,151}}, // Barracks refit
                {1, {-72,298}, {-113.5,242.5}, {-71,200.5}}, // Pithead service road
                {2, {5.5,313.5}, {105.5,266.5}, {90.5,329.5}}, // Range deliveries
            },
            {{-63,-331}, {46,-233}, {256,-209}, {-101.5,-186}, {-139,-25}, {167,-45}, {58,28}, {-231,93}, {-29,144}, {223,222}, {-136,308}, {29.5,346.5}},
            {
                {{-5,-309}, 50,40, 3, Trade::Signal}, // North signal
                {{-137,-225}, 56,47, 3, Trade::Supply}, // Dispatch scales
                {{-180,-145}, 42,38, 0, Trade::Works}, // Motor hall
                {{239,-220}, 38,36, 0, Trade::Medical}, // Oxygen plant
                {{114,-144}, 58,47, 3, Trade::Works}, // Furnace control
                {{22,-94}, 33,33, 1, Trade::Signal}, // Traffic office
                {{-99,19}, 39,30, 1, Trade::Works}, // Kerr's Toolroom
                {{162,135}, 41,36, 1, Trade::Security}, // Armour inspection
                {{246,108}, 44,53, 3, Trade::Security}, // Barracks
                {{-174,140}, 39,42, 0, Trade::Supply}, // Bonded freight
                {{136,295}, 47,39, 1, Trade::Signal}, // Sight Assembly
                {{127,252}, 35,28, 0, Trade::Security}, // Test gallery
                {{-7,300}, 30,32, 0, Trade::Supply}, // Range deliveries
            },
        },
    };
    static_assert(std::size(plans)>=districtCount);
    return plans[district];
}
} // namespace dc::activity
