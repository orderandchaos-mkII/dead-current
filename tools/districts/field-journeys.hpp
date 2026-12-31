#pragma once
#include "navigation.hpp"

// Paired walks from each public start. Walkers seek the same far destination,
// either across the district or by the service side of the first neighbourhood.
// These pins are for the field guide and tests only. The raid has no set paths.
namespace dc::journey {
struct Walk {
    int end;
    Vec side;
    // Optional intermediate on the main street when the shortest route
    // would lead a player straight to the back of the block.
    Vec main{};
    // First corner for a service turn before the long leg.
    Vec turn{};
};
inline constexpr Walk city[]={
    {3, {-78,-389}}, // Estate loop to Ash service gate
    {4, {39,-376}}, // North Steps to Terminus lane
    {5, {-217,-391}}, // Ambulance yard to South heat gate
    {0, {201,339}}, // Ash service gate to Estate loop
    {1, {167,340}, {4,338}}, // Terminus lane to North Steps
    {2, {109,390}}, // South heat gate to Ambulance yard
    {23, {-224,-379}}, // Coach approach to Tram works
    {22, {-124,-361}}, // Pathology lane to Terminus mews
    // Pass Pathology and follow the delivery lane. Crossing Central Line
    // here would put the detour in view of the patrol outside the ward.
    {18, {104,-318}}, // Ambulance approach to Refrigeration yard
    {18, {297,-88}}, // Bailiffs’ bend to Refrigeration yard
    {20, {-202,-176}, {-273,-223}}, // Inspection lane to Valve store
    {23, {-238,-98}}, // Library steps to Tram works
    {22, {55,-114}}, // Bookstall ramp to Terminus mews
    {19, {-88,-192}}, // Estate motor pool to Arcade approach
    {23, {-199,-131}}, // West rail bank to Tram works
    {22, {258,-137}}, // Surveyors’ lane to Terminus mews
    {6, {271,111}}, // Radio siding to Coach approach
    {9, {-266,159}}, // Night freight to Bailiffs’ bend
    {7, {-296,102}}, // Refrigeration yard to Pathology lane
    {10, {43,216}}, // Arcade approach to Inspection lane
    {6, {99,148}, {204,1}}, // Valve store to Coach approach
    // Pass the west ticket doors and cross on Goods Lane. The main
    // approach goes straight down to the platforms instead.
    {23, {78,-59}, {}, {-40,-45}}, // Ticket hall ramp to Tram works
    {10, {29,373}}, // Terminus mews to Inspection lane
    {13, {64,355}}, // Tram works to Estate motor pool
};
inline constexpr Walk works[]={
    {3, {-90,-310}}, // Loggers’ camp to Forester’s road
    {4, {-85,-322}}, // Signal cut to Empty flats
    {5, {81,-367}}, // North quarry to Reservoir trail
    {0, {-116,334}}, // Forester’s road to Loggers’ camp
    {1, {-138,350}, {0,315}}, // Empty flats to Signal cut
    {2, {44,305}}, // Reservoir trail to North quarry
    {19, {-115,-204}, {-32,-166}}, // Rigging trail to Field kitchen
    {5, {-89,-308}, {-14,-310}}, // Skidder road to Reservoir trail
    {21, {291,-249}}, // Crane lay-by to Last bus
    {23, {-267,-160}}, // Kiln track to Line patrol hut
    {5, {-95,-130}}, // Sand siding to Reservoir trail
    {18, {260,-59}}, // Oxygen road to Load test bay
    {19, {-23,-233}}, // Coil yard to Field kitchen
    {3, {229,30}}, // Firebrick loading to Forester’s road
    {5, {-178,-40}, {-177,-2}}, // Recovery track to Reservoir trail
    {19, {-230,149}}, // Pipefitters’ lane to Field kitchen
    {0, {269,-48}}, // Dog section to Loggers’ camp
    // Follow the parcel shed loading face to the freight crossing. The
    // old detour ran north to the motor workshop's patrol stop.
    {21, {42.5,140.5}}, // Hauliers’ lay-by to Last bus
    {8, {-270,87}}, // Load test bay to Crane lay-by
    {9, {282,20}}, // Field kitchen to Kiln track
    {2, {66,139}}, // Freight bend to North quarry
    {8, {-116,335}}, // Last bus to Crane lay-by
    {2, {-19,285}}, // Cooperative yard to North quarry
    {9, {-83,365}, {13,308}}, // Line patrol hut to Kiln track
};
inline constexpr int starts=int(std::size(city));
static_assert(std::size(works)==starts);
inline Walk walk(int slot,int district) {
    return district==mapSize::highcross ? city[slot] : works[slot];
}
inline bool trace(int slot,bool side,WorldState state,vector<Vec> &path) {
    const auto &spawns=world(state).spawns;
    if(slot<0 || slot>=starts || spawns.size()!=starts)return false;
    const Walk trip=walk(slot,state.district);
    Vec from=spawns[slot];
    path.clear();
    auto via=[&](Vec to) {
        vector<Vec> leg;
        if(blocked(to,state) || !nav::path(from,to,state,leg))return false;
        // nav::path puts the next waypoint at the end.
        path.insert(path.begin(),leg.begin(),leg.end());
        from=to;
        return true;
    };
    if(side && (trip.turn.x || trip.turn.z) && !via(trip.turn))return false;
    if(side || trip.main.x || trip.main.z)if(!via(side ? trip.side : trip.main))return false;
    return via(spawns[trip.end]);
}
}
