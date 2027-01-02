// How the bikers of the gangs get about in the real town when nobody races them: on their side of the street, with the one-way signs,
// slower before a bend, behind the cars they cannot pass, and waiting at red lights. Only rivals.cpp includes this.
#pragma once
#include "citygrid.h"

// pushes a point of the way; lo, hi = how far the rider may step aside there without leaving our half of the tarmac (in a duel, without leaving the tarmac)
static void cruisePush(Cruise& w, float2 p, float lo, float hi, int light){ const int k=(w.first+w.count++)%Cruise::N; w.p[k]=p; w.lo[k]=lo; w.hi[k]=hi; w.light[k]=int16_t(light); }
static float2 cruiseLane(const CityGrid& G,const Cruise& w,float pos,float& yaw,float* lo=nullptr,float* hi=nullptr,bool racing=false){
    const auto& e=G.edges[size_t(w.edge)]; const float lane=e.laneAt(w.fast&&e.lanesPerWay()>1);
    if(lo){ *lo=std::min(0.f,(e.oneway?-e.halfW+.9f:racing?std::max(-e.halfW+.9f,-2.f):.55f)-lane); *hi=std::max(0.f,e.halfW-.9f-lane); }
    GridNav g; g.edge=w.edge; g.dir=w.dir; g.pos=pos; g.lane=lane; return trafficPose(G,g,yaw);
}
// where to go at the end of a street: rather straight on, rather along the big streets, never into a dead end or out of the town
static int cruiseTurn(const CityGrid& G,int from,int node,float2 heading,float2 to,bool racing,float pick){
    int opt[16],n=0; float wt[16],sum=0;
    for(int id:G.nodes[size_t(node)].adj){
        const auto& e=G.edges[size_t(id)]; if(id==from||n==16||!e.traffic||(e.oneway&&e.a!=node)||e.a==e.b) continue;
        const int far=e.a==node?e.b:e.a; bool on=false; for(int q:G.nodes[size_t(far)].adj){ const auto& f=G.edges[size_t(q)]; on|=q!=id&&f.traffic&&(!f.oneway||f.a==far); } if(!on) continue;
        float2 d=e.a==node?e.pts[1]-e.pts[0]:e.pts[e.pts.size()-2]-e.pts.back(); d/=std::max(1e-4f,simd_length(d)); const float c=simd_dot(d,heading);
        float w=c>.8f?3.f:c>-.3f?1.f:.04f; w*=e.isMain||e.seafront?2.f:1.f; w*=e.halfW<2.2f?.3f:1.f; if(simd_dot(d,to)>0) w*=1.8f;
        opt[n]=id; wt[n++]=racing?w*w:w; sum+=racing?w*w:w;
    }
    if(!n) return -1; pick*=sum; for(int i=0;i<n;i++) if((pick-=wt[i])<=0) return opt[i]; return opt[n-1];
}
// the way ahead, a point every two metres: the lane as far as the street goes, then the same bend a car takes into the next one
static bool cruiseExtend(const CityGrid& G,Cruise& w,float2 to,bool racing,float& seed){
    while(w.count<Cruise::N-18){
        const auto& e=G.edges[size_t(w.edge)]; const float trim=std::min(13.f,e.len*.31f), left=(w.dir>0?e.len-w.pos:w.pos)-trim;
        float yaw,lo,hi;
        if(left>Cruise::STEP){
            const float before=w.dir>0?e.len-w.pos:w.pos, line=e.stopFor(w.dir); w.pos+=w.dir*Cruise::STEP; const float after=before-Cruise::STEP;
            const float2 p=cruiseLane(G,w,w.pos,yaw,&lo,&hi,racing); const bool stop=e.signalFor(w.dir)>=0&&((before>line&&after<=line)||(left<=2*Cruise::STEP&&line<trim));
            cruisePush(w,p,lo,hi,stop?e.signalFor(w.dir):-1); continue;
        }
        const int node=w.dir>0?e.b:e.a; const float2 p0=cruiseLane(G,w,w.pos,yaw); const float2 h0=simd_make_float2(sinf(yaw),cosf(yaw));
        seed=seed*16807.f+.137f; seed-=floorf(seed); const int next=cruiseTurn(G,w.edge,node,h0,to,racing,seed); if(next<0) return false;
        const auto& f=G.edges[size_t(next)]; w.edge=next; w.dir=f.a==node?1:-1; const float in=std::min(13.f,f.len*.31f); w.pos=w.dir>0?in:f.len-in;
        const float2 p3=cruiseLane(G,w,w.pos,yaw,&lo,&hi,racing), h1=simd_make_float2(sinf(yaw),cosf(yaw)); const float span=simd_distance(p0,p3), arm=span*.39f; const float2 p1=p0+h0*arm,p2=p3-h1*arm;
        const int M=std::clamp(int(span*1.1f/Cruise::STEP),1,16);
        for(int i=1;i<=M;i++){ const float t=float(i)/M,u=1-t; cruisePush(w,p0*(u*u*u)+p1*(3*u*u*t)+p2*(3*t*t*u)+p3*(t*t*t),0,0,-1); }
    }
    return true;
}
// starts the way anew from where the bike stands, along the street it is on
static bool cruiseBegin(const CityGrid& G,Cruise& w,const Body& k,int id){
    w.first=w.count=0; w.step=0; w.fast=(id%3)==0;
    const float2 at=simd_make_float2(k.x,k.z), h=simd_make_float2(sinf(k.yaw),cosf(k.yaw)); float mid; int e=G.streetAlong(at,h,6.f,mid);
    if(e<0||!G.edges[size_t(e)].traffic){ e=0; G.distToStreet(k.x,k.z,nullptr,&e); } const auto& E=G.edges[size_t(e)]; if(!E.traffic) return false;
    w.edge=e; w.pos=alongRoad(E,at); float x,z,yaw; G.edgePose(e,w.pos,1,0,x,z,yaw); w.dir=E.oneway||cosf(yaw-k.yaw)>=0?1:-1; return true;
}
