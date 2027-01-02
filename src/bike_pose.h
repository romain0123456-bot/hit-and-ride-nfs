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
// How the player's bike stands on its springs and on which wheel (radians and metres). The others show it by their pitch alone.
struct Stance { float up=0, nose=0, fork=0, shock=0; bool on=false; };
inline Stance stanceOf(const Race&r,int i){
    if(i!=0||r.b.empty()||r.b[0].state!=RIDING) return {};
    Stance s{r.wheelie,r.stoppie,r.fork,r.shock,true};
    s.on=s.up!=0||s.nose!=0||s.fork!=0||s.shock!=0;          // rides saved long ago know only the pitch
    return s;
}
struct BikePose { float4x4 stand,body,front,rear; float foot; };          // stand = the ground under it, body = frame and rider, front and rear = what carries each wheel
// A wheel goes up and down in its guides; the swingarm is part of the frame, so behind only a part of the travel is shown.
inline constexpr float SHOCK_SHOWN=.6f;
inline BikePose bikePose(const Body& b,bool riding,bool parked,float rearZ,float rearRadius,float frontZ,float frontRadius,float time,int index,const Stance&st={}){
    const float shake=b.shake*.02f*(vnoise(time*23,index*7.f)-.5f);
    const float foot=riding&&!parked?sstep(2.4f,.3f,fabsf(b.speed)):0;
    const float lean=b.lean-.060f*foot;
    const auto position=translate(v3(b.x,b.y+(riding?.080f*(1-cosf(lean)):0),b.z));
    const auto tilt=matrix_multiply(rot(-b.grade,v3(1,0,0)),rot(-lean,v3(0,0,1)));
    const auto stand=matrix_multiply(position,matrix_multiply(rot(b.yaw,v3(0,1,0)),tilt));
    auto about=[](float y,float z,float angle,float drop){ return matrix_multiply(translate(v3(0,y-drop,z)),matrix_multiply(rot(angle,v3(1,0,0)),translate(v3(0,-y,-z)))); };
    if(st.on&&riding&&!parked){
        // The springs first: the frame sinks at both ends, turning about the rear axle. Then the whole bike turns about the wheel that stays down.
        const float behind=st.shock*SHOCK_SHOWN, sunk=asinf(std::clamp((st.fork-behind)/std::max(.5f,frontZ-rearZ),-.3f,.3f));
        const auto springs=about(rearRadius,rearZ,sunk,behind-shake);
        if(st.up>0){ const auto lifted=matrix_multiply(stand,about(rearRadius,rearZ,-st.up,0)); return {stand,matrix_multiply(lifted,springs),lifted,stand,foot}; }
        if(st.nose>0){ const auto lifted=matrix_multiply(stand,about(frontRadius,frontZ,st.nose,0)); return {stand,matrix_multiply(lifted,springs),stand,lifted,foot}; }
        return {stand,matrix_multiply(stand,springs),stand,stand,foot};
    }
    const float lift=riding?std::max(0.f,-b.pitch-.05f):0.f;
    const float stop=riding?std::max(0.f,b.pitch-.06f):0.f;
    const bool lifted=lift>.005f||stop>.005f;
    const float z=lift>.005f?rearZ:stop>.005f?frontZ:0.f;
    const float y=lift>.005f?rearRadius:stop>.005f?frontRadius:.42f;
    const auto body=matrix_multiply(stand,about(y,z,b.pitch*(lifted?1.f:.55f),(lifted?0.f:fabsf(b.brake)*.012f)-shake));
    return {stand,body,lift>.005f?body:stand,stop>.005f?body:stand,foot};
}
// The fork as the spring leaves it: shorter between the handlebar, which stays, and the axle.
inline float4x4 forkSunk(float3 pivot,float3 axis,float3 axle,float barY,float by){
    const float3 a=normalize(axis), top=pivot+a*((barY-pivot.y)/a.y); const float len=fabsf(dot(top-axle,a)), k=std::clamp(by/std::max(len,.3f),-.2f,.25f);
    float4x4 m=matrix_identity_float4x4; for(int i=0;i<3;i++) m.columns[i]=make_float4(v3(i==0,i==1,i==2)-a*(k*a[i]),0);
    return matrix_multiply(translate(top),matrix_multiply(m,translate(-top)));
}
