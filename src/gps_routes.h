#pragma once
#include "career.h"
#include "citygrid.h"

// The directory, route preview, minimap and guidance card share one route per
// fixed POI. Match the exact pose so turns and the 46 m arrival boundary stay
// in sync with interactions, even at a junction or during a U-turn.
class GpsRoutes {
    struct Entry {
        float x=0, z=0, yaw=0;
        bool valid=false;
        CityGrid::GpsRoute route;
    };
    std::vector<Entry> entries;
    const void* town=nullptr;
public:
    const CityGrid::GpsRoute& to(int index,float x,float z,float yaw){
        const auto& places=cityPoiList();
        if(town!=&places){ town=&places; entries.assign(places.size(),{}); }      // another town, other places
        Entry& e=entries.at(size_t(index));
        if(!e.valid||e.x!=x||e.z!=z||e.yaw!=yaw){
            const auto& p=places[size_t(index)];
            e.route=cityGrid().route(x,z,yaw,p.wx,p.wz);
            e.x=x; e.z=z; e.yaw=yaw; e.valid=true;
        }
        return e.route;
    }
};
