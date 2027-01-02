// Draws one frame: shadows, grass, surfaces, light, particles, upscaling, bloom, film look, menus.
#pragma once
#import <Metal/Metal.h>
#import <MetalFX/MetalFX.h>
#include "models.h"
#include "cars.h"
#include "props.h"
#include "flora.h"
#include "pickups.h"
#include "race.h"
#include "citygrid.h"
#include "ride_weather.h"
#include "ui.h"
#include <map>
#include <memory>
struct Camera { float3 eye, at; float fov=62, roll=0; };
struct Look { float3 paint=v3(.50f,.016f,.012f), suit=v3(.42f,.012f,.010f), trim=v3(.62f,.60f,.57f), neon=v3(0,0,0); int flame=0, finish=0, vinyl=0, vinylCol=0, rimCol=0, swingarm=0, neonMode=0, rimNeon=0; float bpm=120.f; int exhaust=0; };   // colours + custom paint finish, vinyl, rims, drag swingarm, neon sync & NOS flame of one rider
// In the workshop of a shop: the bike is drawn into a photograph of the room (src/shaders/studio.h, src/garage.h)
struct Studio { float zoom=1; float2 focus={0,-.38f}; int mood=0; float flame=0, floorFx=1; };
// eyes = we look out of the helmet of "who", so it is not drawn; bare = parked bikes without riders; only the one called who has its lamps on
struct View { const Race*race=nullptr; const std::vector<Look>*looks=nullptr; Camera cam; int who=0; float t=0, blur=0, black=0, rain=0, storm=0, dayHour=-1.f; bool cut=false, bare=false, eyes=false; const std::vector<Sprite>*sprites=nullptr; const std::vector<Light>*lights=nullptr; const Studio*studio=nullptr; };
struct World {                    // everything that belongs to one track
    // Sparse CPU copy of the exact 16 m cells uploaded for deferred lighting.
    // Mist and tyre spray only evaluate lights that can reach the particle.
    static constexpr int CELL_LAMPS=16;          // as many as LampCell in the shaders
    struct LocalLights { int cell; uint16_t ids[CELL_LAMPS]; };
    std::vector<LocalLights> localLights;
    void indexLights(const std::vector<uint16_t>& cells){
        localLights.clear();
        for(size_t offset=0;offset+CELL_LAMPS<=cells.size();offset+=CELL_LAMPS){
            if(cells[offset]==65535) continue;
            LocalLights entry{int(offset/CELL_LAMPS),{}};
            std::copy_n(cells.data()+offset,CELL_LAMPS,entry.ids);
            localLights.push_back(entry);
        }
    }
    const LocalLights* lightsNear(float x,float z) const {
        const int col=int(floorf((x-trk.ox)/16)), row=int(floorf((z-Track::ORG)/16));
        if(col<0||row<0||col>=512||row>=512) return nullptr;
        const int id=row*512+col;
        auto it=std::lower_bound(localLights.begin(),localLights.end(),id,
            [](const LocalLights& entry,int key){ return entry.cell<key; });
        return it!=localLights.end()&&it->cell==id?&*it:nullptr;
    }
    Track trk; Props props; FloraSet flora; std::vector<FloraDraw> floraDraws; id<MTLTexture> ground[8],land,landNrm,info,hill,sky,env,envD; id<MTLBuffer> roadVB,roadIB,gridVB,gridIB,lampB,lampCells; std::vector<int> roadAt[2]; std::vector<GridRoadChunk> gridChunks; float sunRot=0; float3 sunDir, sunSky;
};
struct Renderer {
    static int checkMetal(const std::string& root);
    id<MTLDevice> dev; id<MTLCommandQueue> q; int OW=0,OH=0,W=0,H=0,MW=0,MH=0; UI ui; Models models; CarModels cars; PickupModels things; std::shared_ptr<World> w; float ss=.6f, ssMin=.42f, ssMax=.67f; float gpuMs=0; int drawing=0; float apart[2]={0,0}, jitterSign[2]={1,1};   // for films: 1 = only the triangles, 2 = every flat tree in orange; bikes come apart from second .. to second ..   ss = how much smaller the picture is before upscaling
    void init(const std::string&root); void loadModels(); void resize(int outW,int outH,float ssMin,float ssMax); std::shared_ptr<World> build(const TrackDef&d,std::function<void(float,const char*)> progress=nullptr); void blank(id<MTLTexture> out,id<MTLCommandBuffer> cb);      // blank = only the menu, no world
    void render(const View&v,id<MTLTexture> out,id<MTLCommandBuffer> cb); void readStamps(); void printStamps(); float4 light() const;      // PROFILE=1: how long each part of the frame takes
private:
    RideWeather weather;
    std::string root; id<MTLLibrary> lib; long frame=0; const World*drawn=nullptr; bool hold=true;             // hold = first frame, there is no past to blend with
    id<MTLRenderPipelineState> pTerrain,pRoad,pWater,pGrass,pMesh,pMeshL,pInst,pInstL,pSky,pWall,pNeon,pRain, pWire,pLight,pPost,pStudio,pSprite,sMesh,sInst,sInstA; id<MTLComputePipelineState> cPlain,cDown,cUp,cMeter,cGrass,cArgs,cEnv,cEnvF,cHill;
    id<MTLDepthStencilState> ds; id<MTLTexture> g0,g1,g2,vel,em,depth,hdr,taa[2],shadow,bloom[6],bloomU[6],white; id<MTLFXTemporalScaler> fx;
    id<MTLTexture> noise,waves,canopy,black,airT; id<MTLComputePipelineState> cAir; id<MTLRenderPipelineState> pFlora,pImp,sFlora,sImp,pBake; id<MTLComputePipelineState> cFlora,cFloraArgs; id<MTLBuffer> floraI,floraC,floraA; id<MTLBuffer> ringIB,discIB,blades,bargs; std::vector<int> ringAt,discAt;
    id<MTLTexture> studioRoom,studioT[5],studioZ;          // the workshop: its photograph and the drawing of the bike
    id<MTLBuffer> instB[3],boneB[3],sprB[3],meterB; Frame prev; std::vector<float4x4> prevRoot,prevStand,prevFront,prevBack,prevSuit,prevTool,prevCar; std::vector<float> prevWheel,prevRear,prevCarW; std::vector<float3> chain; Mesh bat,link,baton,copKit,stand,armExtension;
    // the cockpit of the first-person view (cockpit.h): its pieces for every bike, and what the road behind is drawn into, one small picture for each mirror
    static constexpr int GLOWS=14000, REAR_GLOWS=300; std::vector<Cockpit> pits; id<MTLRenderPipelineState> pGlass; id<MTLTexture> rearG[5],rearZ,rearAir,rearPic[2]; bool mirrorsOld=true;
    id<MTLCounterSampleBuffer> stamps; std::vector<std::string> stampName; std::map<std::string,double> stampSum; int stampN=0; void stamp(MTLRenderPassDescriptor*r,const char*n); id<MTLComputeCommandEncoder> compute(id<MTLCommandBuffer> cb,const char*n);
    void loadSky(World&w); void loadLand(World&w); void loadRoad(World&w);
};
