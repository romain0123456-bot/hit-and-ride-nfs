// What holds the fast roads of Nice up: decks, parapets, pillars, the tunnel, their lamps and their lines of light. Included by nicecity.h.
#pragma once
#include "niceways.h"

static void fastRoads(const CityGrid& G,CityGeo& O){
    const NiceWays* F=niceWays(); if(!F) return; const float3 up=v3(0,1,0); int lamps0=int(O.lamps.size());
    const u8x4 concrete={150,146,138,255},pale={176,172,162,255},under={92,90,86,255},matt={0,214,0,0},tile={196,190,176,255},gloss={0,96,0,0},steel={120,126,134,255};
    static const float3 LINE[4]={v3(.05f,.75f,1),v3(1,.08f,.55f),v3(.45f,.15f,1),v3(1,.45f,.08f)};           // a colour for every 400 m of parapet
    auto flat=[](float3 a){ return simd_make_float2(a.x,a.z); };
    for(const auto& w:F->ways){
        const size_t N=w.at.size(); float lastLamp=-99;
        auto side=[&](size_t i){ const float3 t=w.at[std::min(N-1,i+1)].p-w.at[i?i-1:0].p; return normalize(v3(t.z,0,-t.x)); };
        for(size_t i=0;i+1<N;i++){
            const auto&a=w.at[i],&b=w.at[i+1]; const float3 ra=side(i),rb=side(i+1); const float2 m=(flat(a.p)+flat(b.p))*.5f; Geo&P=O.bPlain[size_t(farBlock(m))],&D=O.bPlain[size_t(nearBlock(m))];
            const bool high=std::max(a.p.y-a.ground,b.p.y-b.ground)>1.1f; const float3 glow=LINE[int(a.s/400)&3]; const u8x4 lit={uint8_t(glow.x*255),uint8_t(glow.y*255),uint8_t(glow.z*255),255};
            if(a.tunnel||b.tunnel){
                const float H=5.3f; for(float s:{-1.f,1.f}){ const float3 p=a.p+ra*(s*(a.half+.25f))-up*.1f,q=b.p+rb*(s*(b.half+.25f))-up*.1f; quad(P,p,q,p+up*3.4f,q+up*3.4f,tile,gloss); quad(P,p+up*3.4f,q+up*3.4f,p+up*H,q+up*H,under,matt); const float3 x=p-ra*(s*.06f)+up*3.35f,y=q-rb*(s*.06f)+up*3.35f; quad(P,x,y,x+up*.13f,y+up*.13f,lit,{0,60,34,255}); }
                const float3 p=a.p+up*(H-.1f),q=b.p+up*(H-.1f); quad(P,p-ra*(a.half+.3f),q-rb*(b.half+.3f),p+ra*(a.half+.3f),q+rb*(b.half+.3f),under,matt);
                { const float3 u=up*.9f; quad(P,p+u-ra*(a.half+.28f),q+u-rb*(b.half+.28f),p+u+ra*(a.half+.28f),q+u+rb*(b.half+.28f),concrete,matt); for(float s:{-1.f,1.f}) quad(P,p+u+ra*(s*(a.half+.28f)),q+u+rb*(s*(b.half+.28f)),p+ra*(s*(a.half+.28f))-up*3.f,q+rb*(s*(b.half+.28f))-up*3.f,concrete,matt); }          // a lid, so that no sun comes in
                if(i%2==0){ const float3 c=(p+q)*.5f-up*.05f,d=normalize(q-p); for(float s:{-1.f,1.f}){ const float3 o=c+ra*(s*a.half*.45f); quad(P,o-d*.8f-ra*.11f,o+d*.8f-ra*.11f,o-d*.8f+ra*.11f,o+d*.8f+ra*.11f,{255,214,150,255},{0,60,120,255}); } }
                if(i%4==0) O.lamps.push_back({make_float4(a.p+up*4.7f,15),make_float4(v3(1,.74f,.44f)*150+glow*70,0),make_float4(0,-1,0,-1)});
                // the mouth: a frame of stone around the hole
                for(int e=0;e<2;e++){ const auto&k=e?b:a; const auto&o=e?a:b; if(k.tunnel||!o.tunnel) continue; const float3 r=e?rb:ra; for(float s:{-1.f,1.f}){ const float3 c=k.p+r*(s*(k.half+1.0f)); NiceWays::Hit other; if(F->find(c.x,c.z,c.y,2,2,other)) continue; quad(P,c-r*.8f-up*.5f,c+r*.8f-up*.5f,c-r*.8f+up*7.4f,c+r*.8f+up*7.4f,pale,matt); } const float3 c=k.p; quad(P,c-r*(k.half+1.8f)+up*5.1f,c+r*(k.half+1.8f)+up*5.1f,c-r*(k.half+1.8f)+up*7.4f,c+r*(k.half+1.8f)+up*7.4f,pale,matt); }
                continue;
            }
            for(float s:{-1.f,1.f}){
                const float3 p=a.p+ra*(s*a.half),q=b.p+rb*(s*b.half),op=ra*(s*.30f),oq=rb*(s*.30f);
                if(F->parapet(w,i,s)&&F->parapet(w,i+1,s)){
                    const float3 h=up*NiceWays::WALL; quad(P,p-up*.1f,q-up*.1f,p+h,q+h,concrete,matt); quad(P,p+h,q+h,p+h+op,q+h+oq,pale,matt); quad(P,p+op-up*.3f,q+oq-up*.3f,p+op+h,q+oq+h,concrete,matt);
                    const float3 x=p-ra*(s*.03f)+up*.62f,y=q-rb*(s*.03f)+up*.62f; quad(P,x,y,x+up*.07f,y+up*.07f,lit,{0,60,34,255});
                    tube(D,{p+op*.5f+up*1.22f,q+oq*.5f+up*1.22f},.045f,.045f,5,steel,SM); if(i%2==0) tube(D,{p+op*.5f+h,p+op*.5f+up*1.22f},.03f,.03f,4,steel,SM);
                }
                if(high){ const float3 lp=p+op-up*.75f,lq=q+oq-up*.75f,bp=a.p+ra*(s*a.half*.55f)-up*1.75f,bq=b.p+rb*(s*b.half*.55f)-up*1.75f; quad(P,lp,lq,p+op,q+oq,concrete,matt); quad(P,lp,lq,bp,bq,under,matt); }
                else quad(P,p+op-up*.9f,q+oq-up*.9f,p+op,q+oq,concrete,matt);
            }
            if(high) quad(P,a.p-ra*(a.half*.55f)-up*1.75f,b.p-rb*(b.half*.55f)-up*1.75f,a.p+ra*(a.half*.55f)-up*1.75f,b.p+rb*(b.half*.55f)-up*1.75f,under,matt);
            // lamps on the outside, one every 36 m
            if(!w.turn&&a.s-lastLamp>36&&a.s>14&&w.at[N-1].s-a.s>14&&F->parapet(w,i,1)){
                lastLamp=a.s; const float3 f=a.p+ra*(a.half+.15f)+up*NiceWays::WALL,t=f+up*7.6f,e=t-ra*2.2f+up*.35f; tube(D,{f,t,e},.10f,.05f,6,steel,SM); const float3 d=normalize(b.p-a.p); quad(P,e-d*.35f,e+d*.35f,e-d*.35f-ra*.5f,e+d*.35f-ra*.5f,{255,226,176,255},{0,60,120,255});
                O.lamps.push_back({make_float4(e-up*.2f,24),make_float4(v3(1,.80f,.54f)*420,0),make_float4(0,-1,0,.15f)});
                O.lamps.push_back({make_float4(a.p-ra*(a.half-.4f)+up*.9f,9),make_float4(glow*46,0),make_float4(0,1,0,-1)});
            }
        }
    }
    for(auto& at:F->pillars){ NiceWays::Hit h; if(!F->find(at.x,at.y,1e4f,0,1e9f,h)) continue; const float y=G.elevation(at.x,at.y),top=h.h-1.7f; Geo&P=O.bPlain[size_t(farBlock(at))]; const float3 b=v3(at.x,y-.6f,at.y),t=v3(at.x,top-1.1f,at.y),r=v3(h.dir.y,0,-h.dir.x); tube(P,{b,t},.85f,.85f,12,concrete,matt); tube(P,{t,t+up*1.15f},.85f,1.0f,12,concrete,matt); for(float s:{-1.f,1.f}) tube(P,{t+up*.2f,t+up*.9f+r*(s*h.half*.52f)},.55f,.45f,8,concrete,matt); }
    printf("nice: %zu fast roads, %zu pillars, %d lamps on them\n",F->ways.size(),F->pillars.size(),int(O.lamps.size())-lamps0);
}
