// What makes two stretches of the sea front their own: the wall, railing, rocks and blue chairs of Rauba-Capeù, and the private
// beaches with their parasols below the Quai des États-Unis. Placed along the real streets. Included by nicecity.h, inside namespace nicetown.
#pragma once

// one of the blue chairs of the sea front, looking along f
static void blueChair(Geo&g,float3 p,float3 f){
    const float3 r=v3(-f.z,0,f.x),up=v3(0,1,0); const u8x4 blue={34,92,196,255},paint={60,90,60,0}; const float yaw=yawOf(r);
    box(g,p+up*.44f,v3(.62f,.06f,.54f),yaw,blue,paint);
    for(float k=-.22f;k<=.23f;k+=.11f) tube(g,{p-f*.26f+r*k+up*.46f,p-f*.44f+r*k+up*1.02f},.018f,.018f,4,blue,paint);
    tube(g,{p-f*.44f-r*.28f+up*1.02f,p-f*.44f+r*.28f+up*1.02f},.026f,.026f,4,blue,paint);
    for(float k:{-.28f,.28f}){ tube(g,{p+r*k+f*.24f,p+r*k+f*.22f+up*.66f,p+r*k-f*.34f+up*.66f},.022f,.022f,4,blue,paint); tube(g,{p+r*k-f*.36f,p+r*k-f*.28f+up*.5f},.022f,.022f,4,blue,paint); }
}

static void rauba(const CityGrid& G,CityGeo& O){
    const NiceMap&M=*G.real; const auto loop=G.raceLoop("chateau"); if(loop.size()<8) return;
    const float3 up=v3(0,1,0); const u8x4 stone={196,172,140,255},cope={232,222,202,255},paved={150,122,108,255},band={190,172,150,255},white={236,236,230,255},rock={150,136,116,255},iron={40,44,50,255};
    const u8x4 rough={0,222,0,0},satin={80,120,0,0};
    struct At { float2 road,n; float kerb,edge,y; }; std::vector<At> line;
    for(size_t i=0;i<loop.size();i+=2){
        const float2 p=loop[i]; if(p.x<860||p.x>1275||p.y>-440) continue; const float2 t=simd_normalize(loop[(i+2)%loop.size()]-p); if(t.x<.15f) continue;      // the way along the sea only
        const float2 n=simd_make_float2(t.y,-t.x); float kerb=2.f; while(kerb<14&&M.tarmac(p.x+n.x*kerb,p.y+n.y*kerb)<1.4f) kerb+=.5f;
        float edge=kerb; while(edge<45&&M.height(p.x+n.x*edge,p.y+n.y*edge)>.2f) edge+=1.f; if(edge>=45||edge<kerb+1) continue;
        line.push_back({p,n,kerb,edge,M.height(p.x,p.y)+.19f});
    }
    if(line.size()<4) return;
    std::vector<float> e; for(size_t i=0;i<line.size();i++){ float s=0; int k=0; for(int j=-3;j<=3;j++){ const size_t q=size_t(std::clamp(int(i)+j,0,int(line.size())-1)); s+=line[q].edge; k++; } e.push_back(std::max(line[i].kerb+1.5f,s/k-.5f)); }
    auto at=[&](size_t i,float d,float y){ const float2 q=line[i].road+line[i].n*d; return v3(q.x,y,q.y); };
    float chairs=0,lamp_=10,palm=4;
    for(size_t i=0;i+1<line.size();i++){
        const size_t j=i+1; if(simd_distance(line[i].road,line[j].road)>9) continue;
        const float y0=line[i].y,y1=line[j].y; const float3 n3=v3(line[i].n.x,0,line[i].n.y),along_=at(j,e[j],0)-at(i,e[i],0); const float len=length(along_); if(len<.1f) continue; const float3 t=along_/len;
        Geo&W=O.bPlain[size_t(farBlock(line[i].road))],&D=O.bPlain[size_t(nearBlock(line[i].road))];
        port::face(W,at(i,line[i].kerb,y0),at(j,line[j].kerb,y1),at(i,e[i],y0),at(j,e[j],y1),up,paved,rough);
        port::face(W,at(i,e[i]+.25f,-1.2f),at(j,e[j]+.25f,-1.2f),at(i,e[i],y0),at(j,e[j],y1),n3,stone,rough);          // the wall on the sea, a little battered
        port::face(W,at(i,e[i]+.04f,y0-.35f),at(j,e[j]+.04f,y1-.35f),at(i,e[i]+.22f,y0),at(j,e[j]+.22f,y1),n3,cope,rough);
        port::face(W,at(i,e[i]-.45f,y0+.06f),at(j,e[j]-.45f,y1+.06f),at(i,e[i]+.22f,y0+.06f),at(j,e[j]+.22f,y1+.06f),up,cope,rough);
        if(i%2==0) port::face(D,at(i,line[i].kerb+.3f,y0+.012f),at(i,line[i].kerb+.3f,y0+.012f)+t*.35f,at(i,e[i]-.5f,y0+.012f),at(i,e[i]-.5f,y0+.012f)+t*.35f,up,band,rough);          // pale joints across the pavement
        port::face(W,at(i,e[i]-1.1f,y0+.014f),at(j,e[j]-1.1f,y1+.014f),at(i,e[i]-.45f,y0+.014f),at(j,e[j]-.45f,y1+.014f),up,band,rough);
        for(palm+=len;palm>17;palm-=17){ if(e[i]-line[i].kerb<4.f) continue; const float2 q=line[i].road+line[i].n*(line[i].kerb+1.3f); O.grown[palmKind].at.push_back({simd_make_float4(q.x,y0-.1f,q.y,.8f+.3f*h01(int(i),91)),simd_make_float4(h01(int(i),92)*6.28f,0,0,h01(int(i),93))}); }
        tube(D,{at(i,e[i]-.15f,y0+1.05f),at(j,e[j]-.15f,y1+1.05f)},.045f,.045f,6,white,satin); tube(D,{at(i,e[i]-.15f,y0+.58f),at(j,e[j]-.15f,y1+.58f)},.025f,.025f,4,white,satin);
        for(float u=0;u<len;u+=1.8f){ const float3 p=at(i,e[i]-.15f,y0)+t*u+up*((y1-y0)*u/len); tube(D,{p,p+up*1.05f},.035f,.035f,5,white,satin); }
        for(int k=0;k<3;k++){ const int seed=int(i)*3+k; const float3 p=at(i,e[i]+.4f+2.6f*h01(seed,41),0)+t*(len*h01(seed,43)); const float s=.5f+1.3f*h01(seed,47); blob(W,p+up*(-.1f),s,s*.6f,7,4,rock,seed); }
        for(chairs+=len;chairs>11;chairs-=11){ if(e[i]-line[i].kerb<2.2f) continue; const float2 q=line[i].road+line[i].n*(e[i]-1.5f); const float3 p=v3(q.x,y0,q.y); const float3 sea=normalize(n3+v3(0,0,-.2f)),side=v3(-sea.z,0,sea.x);
            for(int k=0;k<3;k++) blueChair(D,p+side*((k-1)*.85f)+sea*(.1f*h01(int(i),k)),sea); }
        for(lamp_+=len;lamp_>26;lamp_-=26){ const float2 q=line[i].road+line[i].n*(line[i].kerb+.25f); const float3 p=v3(q.x,y0,q.y); tube(D,{p,p+up*4.6f},.09f,.06f,8,white,satin);
            tube(D,{p+up*4.1f,p+up*4.45f+t*.5f},.035f,.03f,5,white,satin); tube(D,{p+up*4.1f,p+up*4.45f-t*.5f},.035f,.03f,5,white,satin);
            for(float k:{-.5f,0.f,.5f}) blob(D,p+t*k+up*(k==0?4.86f:4.66f),.17f,.2f,8,5,{255,240,214,255},3),box(D,p+t*k+up*(k==0?4.86f:4.66f),v3(.19f,.19f,.19f),0,{255,226,180,255},{0,40,24,255});
            O.lamps.push_back({make_float4(p+up*4.6f+n3*.8f,17),make_float4(v3(1,.76f,.48f)*90,0),make_float4(0,1,0,-1)}); (void)iron; }
    }
}

static void beaches(const CityGrid& G,CityGeo& O){
    const NiceMap&M=*G.real; const float3 up=v3(0,1,0); const u8x4 cloth={0,190,0,0},pole={232,232,228,255},wood={196,160,112,255};
    static const u8x4 CLOTH[3]={{30,96,190,255},{214,50,44,255},{240,176,40,255}},WHITE={244,242,234,255};
    int row=0;
    for(float x=150;x<640;x+=3.6f,row++){
        const int club=int((x-150)/120); if(fmodf(x-150,120.f)>100) continue;          // each beach has its colour, with a gap to the next
        float z=-425; while(z>-560&&M.ground(x,z)!=NiceMap::PEBBLES) z-=1.f; if(z<=-560) continue; float last=z; while(last>z-60&&M.height(x,last-1)>.25f&&M.ground(x,last-1)==NiceMap::PEBBLES) last-=1.f;
        for(int k=0;k<3;k++){ const float zz=last+3.f+k*4.2f; if(zz>z-1.5f) break; const float y=M.height(x,zz); if(y<.2f) continue; const float3 p=v3(x,y,zz); Geo&D=O.bPlain[size_t(nearBlock(simd_make_float2(x,zz)))];
            if((row+k)%2==0){ tube(D,{p,p+up*2.1f},.03f,.03f,5,pole,cloth); const u8x4 c=CLOTH[club%3]; lathe(D,p+up*1.78f,{simd_make_float2(1.25f,0),simd_make_float2(.66f,.3f),simd_make_float2(.03f,.46f)},10,[&](int i){ return i?WHITE:c; },cloth); }
            else for(float s:{-.55f,.55f}){ box(D,p+v3(s,.3f,-.15f),v3(.65f,.1f,1.3f),0,CLOTH[club%3],cloth); box(D,p+v3(s,.5f,.62f),v3(.65f,.1f,.5f),0,WHITE,cloth); box(D,p+v3(s,.14f,0),v3(.55f,.18f,1.7f),0,wood,cloth); } }
    }
}
