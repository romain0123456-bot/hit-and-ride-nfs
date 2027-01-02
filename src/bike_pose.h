#pragma once
#include "race.h"

// Model-local measurements in metres (+X right, +Z forward), independent
// of wheelbase tuning. Keep the lamp and particle emitter on the same socket.
struct ExhaustSocket { float3 tip,axis; };
inline ExhaustSocket exhaustSocket(int model){
    static const ExhaustSocket sockets[]={
        {{.16f,.43f,-.95f},{.03f,.10f,-1}},
        {{.19f,.51f,-.86f},{.05f,.24f,-1}},
        {{.23f,.31f,-1.14f},{.01f,.025f,-1}},
        {{.18f,.61f,-.81f},{.03f,.17f,-1}},
        {{.17f,.38f,-.88f},{.04f,.14f,-1}},
        {{.17f,.38f,-.88f},{.04f,.14f,-1}},          // supermoto
        {{.30f,.30f,-1.10f},{.01f,.02f,-1}}          // bagger
    };
    return sockets[std::clamp(model,0,6)];
}
struct BikePose { float4x4 stand,body; float lift,stoppie,foot; };
inline BikePose bikePose(const Body& b,bool riding,bool parked,float rearZ,float rearRadius,float frontZ,float frontRadius,float time,int index){
    const float shake=b.shake*.02f*(vnoise(time*23,index*7.f)-.5f);
    const float foot=riding&&!parked?sstep(2.4f,.3f,fabsf(b.speed)):0;
    const float lean=b.lean-.060f*foot;
    const float lift=riding?std::max(0.f,-b.pitch-.05f):0.f;
    const float stop=riding?std::max(0.f,b.pitch-.06f):0.f;
    const auto position=translate(v3(b.x,b.y+(riding?.080f*(1-cosf(lean)):0),b.z));
    const auto tilt=matrix_multiply(rot(-b.grade,v3(1,0,0)),rot(-lean,v3(0,0,1)));
    const auto stand=matrix_multiply(position,matrix_multiply(rot(b.yaw,v3(0,1,0)),tilt));
    const bool lifted=lift>.005f||stop>.005f;
    const float z=lift>.005f?rearZ:stop>.005f?frontZ:0.f;
    const float y=lift>.005f?rearRadius:stop>.005f?frontRadius:.42f;
    const auto pitch=rot(b.pitch*(lifted?1.f:.55f),v3(1,0,0));
    const auto offset=translate(v3(0,-y-(lifted?0.f:fabsf(b.brake)*.012f),-z));
    const auto pivot=matrix_multiply(translate(v3(0,y+shake,z)),matrix_multiply(pitch,offset));
    return {stand,matrix_multiply(stand,pivot),lift,stop,foot};
}
