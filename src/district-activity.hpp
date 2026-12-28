#pragma once
#include "orders.hpp"

// Extra ground routes between the original watch posts. All coordinates
// are in district metres. A patrol has three destinations in the same
// walkable component. Nests occupy cover off the route, not its endpoints.
namespace dc::activity {
struct Beat {
    int minimum;
    Vec a,b,c;
    int maximum=minimum;
    int strength(unsigned seed,int beat) const {
        return minimum+int(orders::decision(seed,beat,47)%unsigned(maximum-minimum+1));
    }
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
    int guards(unsigned seed) const {
        int count=firstShift;
        for(int i=0;i<int(beats.size());++i)count+=beats[i].strength(seed,i);
        return count;
    }
    int capacity() const {
        int count=0;
        for(const auto &b:beats)count+=b.maximum;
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
                {1, {-195.5,-392}, {-215,-362}, {-155,-329}}, // Estate laundry and milk round
                {2, {36.5,-303.5}, {13,-352}, {76,-274}}, // Ambulance ramp to the outpatient doors
                {1, {226,-158}, {246.5,-84}, {174,-127}}, // Bailiffs and bonded vault
                {1, {-115,-136}, {-95,-158}, {-49,-118}}, // Library loading and Records
                {1, {-234.5,-2.5}, {-219,-31}, {-163,-46}}, // Parcel loading apron
                {1, {12,-135}, {-25,-155}, {54,-123}}, // Switchboard and ticket return
                {1, {233,18.5}, {187,58}, {163,16}}, // Radio siding
                {2, {94,88.5}, {89,128}, {54,118}}, // Arcade to the coach court
                {1, {-250,91.5}, {-220,89.5}, {-174,125.5}}, // Market carts
                {1, {-197,157}, {-158,182}, {-117,155}}, // Auction and cold storage
                {1, {-98.5,358.5}, {-94,329}, {-45,267}}, // South tram depot
                {1, {205.5,364.5}, {168,306.5}, {150,273}}, // District heat intake
                {1, {-325.5,-257}, {-307,-276}, {-385,-287}, 5}, // Coach inspection
                {2, {317.5,361}, {321,264}, {392,248}, 4}, // Ash weighbridge
                {1, {-316,-375.5}, {-291,-370}, {-340.5,-348.5}}, // Ambulance dispatch and service court
                {1, {-350,-309}, {-332,-334}, {-370,-300}}, // Coach layover
                {1, {-49.5,-359.5}, {-19,-349}, {-74,-316}}, // North steps
                {1, {-196.5,-120.5}, {-207,-150.5}, {-176,-106}}, // Motor pool and records annexe
                {1, {13,393}, {50,365.5}, {3,329}}, // Terminus tram head
                {1, {218,154}, {227,118}, {182,199}}, // Valve shop and heat office
            },
            {{-190,-198}, {-98,-334}, {66,-222}, {237,-71}, {-106,-47}, {68,-121}, {-236.5,29}, {83,66}, {-161.5,222}, {77,173}, {149.5,312.5}, {-102.5,270}},
            {
                {{-352,-271}, 58,62, 0, Trade::Supply}, // Coach depot
                {{350,266}, 47,68, 1, Trade::Works}, // Ash weighbridge
                {{-152,-288}, 40,31, 3, Trade::Supply}, // Tenants' Union
                {{34,-287}, 49,39, 3, Trade::Medical}, // Outpatients
                {{190,-210}, 36,40, 0, Trade::Medical}, // Medical stores
                {{-45,-106}, 46,40, 1, Trade::Security}, // Records
                {{44,-96}, 37,43, 3, Trade::Signal}, // Control loop
                {{189,-149}, 46,52, 1, Trade::Security}, // Vault intake
                {{-143,0}, 45,47, 1, Trade::Supply}, // Parcel Exchange
                {{227,2}, 41,35, 0, Trade::Signal}, // Train radio
                {{-151,118}, 59,36, 1, Trade::Supply}, // Market Hall
                {{18,63}, 52,43, 0, Trade::Security}, // Subway
                {{69,135}, 34,26, 0, Trade::Supply}, // Coach hotel and band room
                {{-196,172}, 49,27, 0, Trade::Works}, // Refrigeration and auction rooms
                {{130,237}, 66,47, 3, Trade::Works}, // District heat
                {{-47,298}, 68,58, 0, Trade::Works}, // Tram depot
            },
        },
        { // blackpine
            {
                {1, {-250,-249}, {-232,-281}, {-155.5,-237.63}}, // Kiln to the crossing behind the timber racks
                {2, {-14,-372.5}, {-64.5,-335.5}, {10,-311}}, // Scrap and crane road
                {1, {281.5,-191}, {281,-224}, {211,-220}}, // Oxygen store
                {1, {-33,-106}, {-64,-88}, {-141,-152.5}}, // Motor workshop
                {1, {12,-170.5}, {-27,-129}, {-25,-174}}, // Rail traffic office
                {1, {206.5,-55}, {212,-102}, {154,-48}}, // Forge return road
                {1, {-196.5,-5}, {-209.5,25}, {-140,-30}}, // Welders and recovery bay
                {1, {44,15}, {13,67}, {63.5,46}}, // Conveyor underpass
                {2, {-175.5,129}, {-197,98}, {-154,180}}, // Bonded freight
                {1, {239,178}, {236.5,118}, {165,151}}, // Barracks refit
                {1, {-207.5,303.5}, {-117,308.5}, {-174,260}}, // Shift change and baths
                {1, {-4.5,339.5}, {-44,373.5}, {45,316}}, // Range deliveries
                {2, {-282,14.5}, {-376,41}, {-320.5,67}, 4}, // Timber winch
                {1, {202.5,-270.5}, {310,-313}, {329,-265.5}, 5}, // Slag convoy
                {1, {-206.5,-372}, {-235,-386}, {-187,-322}}, // Camp gates
                {1, {194.5,-369}, {219,-377}, {248,-333.5}}, // Quarry dispatch
                {1, {-48,-247}, {-68,-222}, {-133,-289}}, // Case works and rigging
                {1, {202,-16.5}, {198,17}, {161,42}}, // Dog section
                {1, {-210,361}, {-230.5,387.5}, {-168,366.5}}, // Night bus and forester road
                {1, {-2,142.5}, {-36,158}, {14.5,103}}, // Freight bend and switch hut
            },
            {{-63,-331}, {46,-233}, {242,-210}, {-101.5,-186}, {-146.5,-17}, {170,-46}, {58,28}, {-231,93}, {-29,144}, {223,222}, {-171,319}, {29.5,346.5}},
            {
                {{-352,65}, 46,48, 0, Trade::Works}, // Winch crew
                {{353,-303}, 48,46, 3, Trade::Works}, // Slag haul
                {{-5,-309}, 50,40, 3, Trade::Signal}, // North signal
                {{-137,-225}, 56,47, 3, Trade::Supply}, // Dispatch scales
                {{-180,-145}, 42,38, 0, Trade::Works}, // Motor hall
                {{250,-210}, 54,43, 0, Trade::Medical}, // Oxygen plant
                {{114,-144}, 58,47, 3, Trade::Works}, // Furnace control
                {{22,-94}, 33,33, 1, Trade::Signal}, // Traffic office
                {{-99,19}, 39,30, 1, Trade::Works}, // Kerr's Toolroom
                {{162,135}, 41,36, 1, Trade::Security}, // Armour inspection
                {{246,108}, 44,53, 3, Trade::Security}, // Barracks
                {{-174,140}, 39,42, 0, Trade::Supply}, // Bonded freight
                {{136,295}, 47,39, 1, Trade::Signal}, // Sight Assembly
                {{127,252}, 35,28, 0, Trade::Security}, // Test gallery
                {{-7,300}, 30,32, 0, Trade::Supply}, // Range deliveries
                {{-186,318}, 45,28, 0, Trade::Supply}, // Canteen, rescue and lodging
                {{-235,-255}, 43,29, 0, Trade::Works}, // Kiln and saw doctors
            },
        },
    };
    static_assert(std::size(plans)>=districtCount);
    return plans[district];
}
} // namespace dc::activity
