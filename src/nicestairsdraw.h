// The look of the stairs of the Colline du Château: included by nicecity.h, inside namespace nicetown.
#pragma once
#include "nicestairs.h"

static void hillStairs(const CityGrid& G,CityGeo& O){
    using namespace stairs;
    const u8x4 tread={214,204,184,255},nose={128,114,94,255},brick={172,112,84,255},edge={230,220,198,255},iron={44,50,56,255},rough={0,206,0,0},smooth={0,130,0,0};
    const float3 up=v3(0,1,0);
    for(const auto& e:G.edges){
        if(!are(e.name)) continue;
        const std::vector<Pt> line=walk(e.pts,.8f); if(line.empty()) continue;
        const float w=e.halfW; float posts=0; float3 hand=v3(0,0,0); bool held=false;
        auto at=[&](const Pt&q,float d,float y){ return v3(q.p.x+q.n.x*d,y,q.p.y+q.n.y*d); };
        auto ground=[&](const Pt&q,float d){ const float x=q.p.x+q.n.x*d,z=q.p.y+q.n.y*d; return G.elevation(x,z)+G.kerb(x,z); };      // the paving stands a kerb above the land
        // a strip of ground from d0 to d1, following the slope, in pieces narrow enough to follow it across too
        auto strip=[&](Geo&g,const Pt&a,const Pt&b,float d0,float d1,float lift,u8x4 col,u8x4 mr){ const int n=std::max(1,int(ceilf((d1-d0)/.6f)));
            for(int k=0;k<n;k++){ const float p=d0+(d1-d0)*k/n,q=d0+(d1-d0)*(k+1)/n; quad(g,at(a,p,ground(a,p)+lift),at(a,q,ground(a,q)+lift),at(b,p,ground(b,p)+lift),at(b,q,ground(b,q)+lift),col,mr); } };
        for(size_t i=0;i+1<line.size();i++){
            const Pt&a=line[i],&b=line[i+1]; const float2 mid=(a.p+b.p)*.5f;
            Geo&F=O.bPlain[size_t(farBlock(mid))],&P=O.bPlain[size_t(nearBlock(mid))];
            // the strip for bikes: brick, flat, between two lines of pale stone
            strip(F,a,b,-(w-.25f),RAIL-.3f,LIFT,brick,rough);
            strip(F,a,b,-(w-.05f),-(w-.25f),LIFT+.02f,edge,smooth); strip(F,a,b,RAIL-.3f,RAIL-.1f,LIFT+.02f,edge,smooth);
            if(w-RAIL<.9f) continue;
            // the steps: each one level, as high as the ground at its upper end, with its face towards who climbs
            const float d0=RAIL+.1f,d1=w-.05f,dm=(d0+d1)*.5f,ya=ground(a,dm),yb=ground(b,dm);
            float top=-1e9f,foot=1e9f; for(int k=0;k<=4;k++) for(const Pt*q:{&a,&b}){ const float y=ground(*q,d0+(d1-d0)*k/4); top=std::max(top,y); foot=std::min(foot,y); }          // no ground shows through a step, on either side
            const bool climbs=yb>=ya; const Pt&low=climbs?a:b,&high=climbs?b:a; const float yl=foot+.04f,yh=top+LIFT;
            if(fabsf(yb-ya)<.025f){ strip(F,a,b,d0,d1,LIFT,tread,rough); continue; }
            quad(F,at(a,d0,yh),at(a,d1,yh),at(b,d0,yh),at(b,d1,yh),tread,rough);
            const float2 back=(high.p-low.p)*.18f; Pt lip=low; lip.p+=back;
            quad(P,at(climbs?low:lip,d0,yh+.004f),at(climbs?low:lip,d1,yh+.004f),at(climbs?lip:low,d0,yh+.004f),at(climbs?lip:low,d1,yh+.004f),nose,rough);
            // the face of the step and its two sides, seen from either way
            quad(P,at(low,d0,yl),at(low,d1,yl),at(low,d0,yh),at(low,d1,yh),nose,rough); quad(P,at(low,d1,yl),at(low,d0,yl),at(low,d1,yh),at(low,d0,yh),nose,rough);
            for(float d:{d0,d1}){ const float sa=ground(a,d),sb=ground(b,d); quad(P,at(a,d,sa),at(b,d,sb),at(a,d,yh),at(b,d,yh),tread,rough); quad(P,at(b,d,sb),at(a,d,sa),at(b,d,yh),at(a,d,yh),tread,rough); }
        }
        // the handrail: iron posts every other metre or so, one rail across them
        for(size_t i=0;i<line.size();i++){
            if(i) posts+=simd_distance(line[i-1].p,line[i].p);
            if(!line[i].rail){ held=false; continue; }
            if(held&&posts<2.2f&&i+1<line.size()&&line[i+1].rail) continue; posts=0;
            const Pt&q=line[i]; const float3 foot=at(q,RAIL,ground(q,RAIL)),top=foot+up*.98f; Geo&P=O.bPlain[size_t(nearBlock(q.p))];
            tube(P,{foot,top},.035f,.03f,6,iron,smooth); if(held) tube(P,{hand,top},.028f,.028f,6,iron,smooth); hand=top; held=true;
        }
        // and stone bollards across both ends of the steps, so that no wheel goes up them
        for(const Pt*q:{&line.front(),&line.back()}) for(float d=RAIL+.75f;d<w-.1f;d+=.8f){ const float3 foot=at(*q,d,ground(*q,d)); Geo&P=O.bPlain[size_t(nearBlock(q->p))]; tube(P,{foot,foot+up*.8f},.09f,.07f,8,edge,rough); }
    }
}
