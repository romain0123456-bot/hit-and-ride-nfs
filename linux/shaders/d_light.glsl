// ================= lighting: one pass over the whole picture
float shadowAt(float3 w,float3 N,texture2DArray S,float ang){
    float2 cs=float2(cos(ang),sin(ang));
    for(int i=0;i<3;i++){ const float rim=i<2?.02f+.09f*fract(ang*1.618f):.02f;          // the finer picture gives way to the coarser one dot by dot: no line on the ground that moves with us
       float tex=(i==0?16.f:i==1?80.f:520.f)/2048; float4 p=mul(FRAME.shadow[i],float4(w+N*tex*1.6f,1)); float2 uv=p.xy*float2(.5,-.5)+.5; if(anyBelow(uv,rim)||anyAbove(uv,1.f-rim)||p.z<=0||p.z>=1) continue; float s=0;
        float grazing=1.f-saturate(dot(N,FRAME.sun.xyz));
        float rad=(i==0?1.58f+.62f*grazing:i==1?1.38f:1.16f)/2048.f;
        int taps=i==0?6:4;
        if(i<2&&FRAME.weather.x>=.42f){ float near_=0, hit=0, wide=i==0?9.f:3.f; for(int k=0;k<4;k++){ float2 b=float2(k<2?-1.f:1.f,(k&1)==0?-1.f:1.f)*wide*(k==0||k==3?1.f:.45f); b=float2(b.x*cs.x-b.y*cs.y,b.x*cs.y+b.y*cs.x); float zb=texelFetch(S,ivec3(int2(uv*2048.f+b),i),0).r; if(zb>p.z+.0012f){ near_+=zb-p.z; hit+=1.f; } }          // how far above is the thing in the way?
            if(hit>0){ float texels=near_/hit*(i==0?240.f:640.f)*.011f/tex; rad=clamp(texels,rad*2048.f,i==0?18.f:5.f)/2048.f; if(texels>4.f) taps=10; } }
        for(int k=0;k<taps;k++){ float r=sqrt((k+.5f)/float(taps)), a=k*2.39996f; float2 o=float2(cos(a),sin(a))*r; o=float2(o.x*cs.x-o.y*cs.y,o.x*cs.y+o.y*cs.x); s+=shadowTap(S,float3(uv+o*rad,i),p.z+(i==2?.0012f:.0006f)); } return s/float(taps); }
    return 1;
}
float ggx(float nh,float a){ float a2=a*a,d=nh*nh*(a2-1)+1; return a2/(PI*d*d); }
float Vis(float nv,float nl,float a){ float k=a*.5f; return .25f/((nv*(1-k)+k)*(nl*(1-k)+k)); }
float3 envBRDF(float3 F0,float r,float nv){ float4 c0=float4(-1,-.0275,-.572,.022),c1=float4(1,.0425,1.04,-.04),q=r*c0+c1; float a=min(q.x*q.x,exp2(-9.28f*nv))*q.x+q.y; float2 ab=float2(-1.04,1.04)*a+q.zw; return F0*ab.x+ab.y; }
float3 envSpec(texture2D E,float3 r,float rough,float rot){ return textureLod(sampler2D(E,smpSky),dirUV(r,rot),rough*5).rgb; }
float3 litBy(float3 L,float3 col,float3 N,float3 V,float3 diff,float3 F0,float a,float nv,float coat){ float nl=saturate(dot(N,L)); if(nl<=0) return float3(0); float3 H=normalize(L+V); float nh=saturate(dot(N,H)), fr=pow(1-saturate(dot(V,H)),5.f); float3 F=F0+(1-F0)*fr, c=diff/PI*(1-F)+F*min(ggx(nh,a)*Vis(nv,max(nl,.02f),a),60.f); if(coat>0) c+=coat*(.04f+.96f*fr)*min(ggx(nh,.0035f)*Vis(nv,max(nl,.02f),.0035f),900.f); return c*col*nl; }
// reflections of what is already on the screen: walk along the mirror ray until it goes behind something.
// On a rough surface the ray is tipped a little differently at every pixel, and the picture it finds is a blurred one: long soft streaks.
float4 mirror(float3 w,float3 R,float dist,float nz,float rough,texture2D Z,texture2D last,texture2D s1,texture2D s2){
    float st=.14f+dist*.020f, t=0; int K=FRAME.weather.x<.42f?12:18; for(int i=0;i<K;i++){
        t+=st; float3 q=w+R*(t-st*.6f*nz); float4 c=mul(FRAME.viewProj,float4(q,1)); if(c.w<.12f) break; float2 uv=c.xy/c.w*float2(.5,-.5)+.5; if(anyBelow(uv,0)||anyAbove(uv,1)) { if(uv.y<0&&uv.x>0&&uv.x<1&&FRAME.sunCol.w>.3f) return float4(textureLod(sampler2D(s2,smpC),float2(uv.x,.03f),0).rgb,.85f*smoothstep(.3f,.8f,FRAME.sunCol.w)*smoothstep(-.9f,-.05f,uv.y)*smoothstep(0.f,.08f,uv.x)*smoothstep(1.f,.92f,uv.x)); break; } float z=texelFetch(Z,ivec2((uint2(uv*FRAME.inres.xy))),0).r, dz=c.w-(z>0?.1f/z:1e6f);
        if(dz>0){ if(dz>st*1.65f+.65f){ st*=1.28f; continue; } float lo=t-st,hi=t; for(int k=0;k<4;k++){ float m=(lo+hi)/2; float4 e=mul(FRAME.viewProj,float4(w+R*m,1)); float2 u=e.xy/e.w*float2(.5,-.5)+.5; float zz=texelFetch(Z,ivec2((uint2(saturate(u)*(FRAME.inres.xy-1)))),0).r; if(e.w>(zz>0?.1f/zz:1e6f)) hi=m; else lo=m; }
            float4 p=mul(FRAME.prevViewProjNJ,float4(w+R*hi,1)); float2 h=p.xy/p.w*float2(.5,-.5)+.5, e=smoothstep(0.f,.08f,h)*smoothstep(1.f,.92f,h); if(h.y<.5f) e.y=max(e.y,.85f*smoothstep(.3f,.8f,FRAME.sunCol.w)); float b=saturate((rough-.045f)*8.5f)*saturate(hi/3.2f); float3 c0=textureLod(sampler2D(last,smpC),h,0).rgb; if(b>0) c0=b<.5f?mix(c0,textureLod(sampler2D(s1,smpC),h,0).rgb,b*2):mix(textureLod(sampler2D(s1,smpC),h,0).rgb,textureLod(sampler2D(s2,smpC),h,0).rgb,b*2-1); return float4(c0,e.x*e.y*saturate(1.85f-i/11.f)); }
        st*=1.28f; }
    if(rough<.32f){ float4 c=mul(FRAME.viewProj,float4(R,0)), p=mul(FRAME.prevViewProjNJ,float4(R,0)); if(c.w>.01f&&p.w>.01f){ float2 uv=c.xy/c.w*float2(.5,-.5)+.5, h=p.xy/p.w*float2(.5,-.5)+.5, e=float2(smoothstep(.30f,.05f,fabs(h.x-.5f)-.5f),smoothstep(0.f,.05f,h.y)*smoothstep(1.f,.95f,h.y)); uv.x=clamp(uv.x,.004f,.996f); h.x=clamp(h.x,.004f,.996f); if(uv.y>0&&uv.y<1&&e.x*e.y>0){ float z=texelFetch(Z,ivec2((uint2(uv*FRAME.inres.xy))),0).r, far=z>0?.1f/z:1e6f; return float4(min(textureLod(sampler2D(last,smpC),h,0).rgb,10.f),e.x*e.y*smoothstep(24.f,56.f,far)*smoothstep(.32f,.10f,rough)); } } }
    return float4(0);
}
// air: thin haze everywhere, mist lying in the valleys. Walk along the view ray and ask at every step whether the sun reaches that spot.
float3 skyGlow(float3 vd){
    float up = saturate(max(vd.y, 0.f));
    float3 g = mix(FRAME.skyH.rgb, FRAME.skyZ.rgb, pow(up, 0.56f));
    float sd = saturate(dot(vd, FRAME.sunSky.xyz)*.5f + .5f);
    float low = smoothstep(.72f, .0f, max(vd.y, 0.f));
    g += FRAME.sunCol.rgb * (pow(sd, 5.5f) * low * 0.055f * (1.f - FRAME.sunCol.w));
    return g;
}
// the same with its stars: round, of many sizes, a few of them warm. Rough things mirror the sky without them
float3 dynSkyAt(float3 vd){
    float3 g = skyGlow(vd); float clear_ = FRAME.skyH.w * (1.f - smoothstep(.18f, .55f, FRAME.weather.w));
    if(clear_ > .02f && vd.y > .04f){
        float2 uv = dirUV(vd, 0.f) * float2(1400.f, 700.f), su = floor(uv); float k = h01(int(su.x), int(su.y));
        if(k > .9955f){ float m = (k - .9955f) / .0045f, q = h01(int(su.y) + 71, int(su.x) + 13); m = m*m*m;
            float2 d = (uv - su - float2(.35f + .3f*q, .35f + .3f*fract(q*57.f))) * float2(sqrt(max(1.f - vd.y*vd.y, .01f)), 1.f); float r = .13f + .07f*m;
            g += mix(float3(.80f,.88f,1.f), float3(1.f,.86f,.68f), step(.72f, q)) * (exp(-dot(d,d)/(r*r)) * (.30f + 3.2f*m) * clear_ * smoothstep(.04f, .25f, vd.y)); }
    }
    return g;
}
float3 fogColour(float3 vd,float rot,texture2D E,texture2D Ed){ return mix(textureLod(sampler2D(Ed,smpSky),dirUV(normalize(float3(vd.x,.22,vd.z)),rot),0).rgb,textureLod(sampler2D(E,smpSky),dirUV(normalize(float3(vd.x,max(vd.y,.05f),vd.z)),rot),4).rgb,.65f); }
float3 skySeen(float3 vd,float most,texture2D sky,texture2D E,texture2D Ed){ float3 s=min(textureLod(sampler2D(sky,smpSky),dirUV(vd,FRAME.sun.w)*float2(1,1/SKYCUT),0).rgb,most)*FRAME.grade.w; if(FRAME.skyZ.w>.001f) s*=min(1.f,1.36f/max(lum(s),.001f));
    s=mix(float3(lum(s)),s,FRAME.fill.y); const float cs=saturate(dot(vd,FRAME.sunSky.xyz)*.5f+.5f), low=smoothstep(.75f,.0f,vd.y), warm=pow(cs,8.f)*low; s*=mix((float3(1)),FRAME.grade.rgb,mix(warm,pow(cs,3.5f)*low,.25f));
    { const float gold=saturate((FRAME.grade.r-FRAME.grade.b)*1.35f)*warm, l=lum(s), k=.55f; if(l>k&&gold>0){ const float q=(k+(l-k)/(1+(l-k)*.62f))/l; s=mix(s,s*q*mix((float3(1)),float3(1.14f,.86f,.58f),smoothstep(k,3.f,l)),gold); } }
    s=mix(s,fogColour(vd,FRAME.sun.w,E,Ed),smoothstep(.05f,-.02f,vd.y)*.7f); if(FRAME.skyZ.w>.001f) s=mix(s,dynSkyAt(vd),FRAME.skyZ.w); if(FRAME.sunCol.w>.5f) s+=float3(.028,.022,.026)*exp(-max(vd.y,0.f)*5.2f)*smoothstep(.45f,.95f,FRAME.sunCol.w); return s; }
#ifdef E_air_walk
layout(buffer_reference,scalar,buffer_reference_align=16) restrict readonly buffer C1_ { Light beams_[40]; };
layout(buffer_reference,scalar,buffer_reference_align=16) restrict readonly buffer C2_ { int nBeams_; };
void air_walk(uint3 tid_){  uint2 g=tid_.xy;
    uint2 px=min(g*2+uint2(int(FRAME.jitter.z)&1,(int(FRAME.jitter.z)>>1)&1),(uint2(FRAME.inres.xy))-1); if(any(greaterThanEqual(float2(g*2),FRAME.inres.xy))) return; float z=texelFetch(TEX(1),ivec2(px),0).r; float2 nd=float2((px.x+.5f)*FRAME.inres.z*2-1,1-(px.y+.5f)*FRAME.inres.w*2); float4 h=mul(FRAME.invViewProj,float4(nd,max(z,1e-6f),1)); float3 w=h.xyz/h.w, vd=normalize(w-FRAME.eye.xyz); float dist=z>0?distance(w,FRAME.eye.xyz):vd.y>0?min(5200.f,420/max(vd.y,.02f)):5200.f;
    const int nBeams=C2_(SB(2)).nBeams_;
    float nz=ign((float2(g))+.5f,FRAME.jitter.z), T=1, prev=0, sd=saturate(dot(vd,FRAME.sunSky.xyz)), gg=.60f, ph=(1-gg*gg)/pow(1+gg*gg-2*gg*sd,1.5f)*.0796f+.035f; float3 sum=float3(0), amb=mix(textureLod(sampler2D(TEX(6),smpSky),float2(.5f,.02f),0).rgb,fogColour(vd,FRAME.sun.w,TEX(5),TEX(6)),.6f), sunc=FRAME.sunCol.rgb*(1-FRAME.sunCol.w); if(FRAME.skyZ.w>.001f) amb=mix(amb,FRAME.skyH.rgb*.85f+FRAME.skyZ.rgb*.25f,FRAME.skyZ.w*.85f); // Spend most samples near the ground, where haze outlines the ridges.
    int K=dist<25.f?0:(FRAME.weather.x<.42f||dist<180.f)?7:11;
    dist=min(dist,5200.f);
    for(int i=0;i<K;i++){ float u=(i+1-.95f*nz)/K, t=dist*u*u*sqrt(u), dt=t-prev; prev=t; float3 q=FRAME.eye.xyz+vd*t; float2 uv=mapUV(q.xz); float base=landH(TEX(3),q.xz,6.5f), low=saturate((base+4-q.y)/60+.12f), nf=textureLod(sampler2D(TEX(4),smpR),q.xz/930+q.y*.004f+FRAME.eye.w*.0006f,1).r;
        float d=((.00014f+.000055f*FRAME.weather.w)*exp(-max(0.f,q.y-18.f)*.0034f)+.0030f*FRAME.sunSky.w*low*low*smoothstep(.36f,.68f,nf)*smoothstep(60.f,380.f,t))*FRAME.look.y; float lit=reliefLight(textureLod(sampler2D(TEX(2),smpC),uv,0),FRAME.relief,q.y-2.f,4.f); float a=1-exp(-d*dt); sum+=T*a*(amb+sunc*ph*lit); T*=1-a; }
    const float deck=fract(FRAME.roadc.z)>.25f?1.f:max(sstep(.45f,.80f,FRAME.skyZ.w),sstep(.10f,.45f,FRAME.weather.w));          // outside the town the photo of the sky has its own clouds by day: one set is enough
    if(z==0.f&&vd.y>.008f&&FRAME.skyZ.w>.001f&&deck>.001f){
        float2 cloudUV=(vd.xz/(vd.y+.14f))*.163f + FRAME.eye.xz*.000072f
                       +float2(.0016f,.00048f)*FRAME.eye.w;
        float lod=1.f+2.f*(1.f-sstep(.04f,.42f,vd.y));
        float3 billow=textureLod(sampler2D(TEX(4),smpR),cloudUV,lod).rgb;
        float lee=textureLod(sampler2D(TEX(4),smpR),cloudUV+FRAME.sunSky.xz*.019f,lod).r;
        float4 cloud=cloudLayer(billow,lee,FRAME.skyH.rgb,FRAME.skyZ.rgb,FRAME.sunCol.rgb,
                                sd,vd.y,FRAME.sunCol.w,FRAME.weather.w);
        sum+=T*cloud.rgb*deck;
        T*=mix(1.f,cloud.a,deck);
    }
    // shafts of low sun between the palms: eight looks into the middle shadow picture on the first 75 m
    const float slant=sstep(.56f,.26f,FRAME.sun.y)*sstep(.03f,.12f,FRAME.sun.y)*(1.f-sstep(.45f,.80f,FRAME.sunCol.w));
    if(slant>.01f&&FRAME.weather.x>=.42f){
        const float way=min(dist,75.f); const float4 a0=mul(FRAME.shadow[1],float4(FRAME.eye.xyz,1)), a1=mul(FRAME.shadow[1],float4(vd*way,0)); float open=0;
        for(int i=0;i<8;i++){ const float3 q=a0.xyz+a1.xyz*((i+.25f+.5f*nz)/8.f); open+=(fabs(q.x)<.97f&&fabs(q.y)<.97f)?shadowTap(TEXA(7),float3(q.xy*float2(.5f,-.5f)+.5f,1),q.z+.0008f):1.f; }
        sum+=FRAME.sunCol.rgb*(slant*open*way*(.00006f+.0023f*pow(sd,8.f))/8.f);
    }
    const float thick=(.00024f+.00046f*FRAME.weather.w+.00008f*FRAME.look.x);          // how much the air shows of a beam: a little on a dry night, a lot in rain
    for(int i=0;i<nBeams;i++) sum+=lampAir(C1_(SB(1)).beams_[i],FRAME.eye.xyz,vd,dist)*thick;
    imageStore(IMG(0),int2(g),float4(sum,T));
}
layout(local_size_x=8,local_size_y=8) in;
void main(){ air_walk(gl_GlobalInvocationID); }
#endif
float4 airHere(float2 uv,float z,texture2D Air,texture2D Z){      // of the four half-size dots round this one, trust those at the same distance
    float2 p=uv*FRAME.inres.xy*.5f-.5f, b=floor(p), k=p-b; float4 s=float4(0); float W=0; int2 mx=(int2(FRAME.inres.xy*.5f))-1; uint2 o=uint2(int(FRAME.jitter.z)&1,(int(FRAME.jitter.z)>>1)&1); float me=z>0?.1f/z:1e5f;
    for(int i=0;i<4;i++){ int2 d=int2(i&1,i>>1), q=clamp((int2(b))+d,(int2(0)),mx); float zz=texelFetch(Z,ivec2((uint2(q))*2+o),0).r, e=zz>0?.1f/zz:1e5f, w=(d.x!=0?k.x:1-k.x)*(d.y!=0?k.y:1-k.y)*(1/(1e-3f+fabs(e-me)/me))+1e-5f; s+=texelFetch(Air,ivec2((uint2(q))),0)*w; W+=w; } return s/W; }
float3 oneLamp(Light l,float3 w,float3 N,float3 V,float3 diff,float3 F0,float3 alb,float a,float nv,float coat,float trans){ float3 d=l.posR.xyz-w; float r2=dot(d,d), R2=l.posR.w*l.posR.w; if(r2>=R2) return (float3(0)); float3 e=d*rsqrt(r2); float at=1-r2/R2; at=at*at/(r2+.6f); if(l.dir.w>.6f){ float k=smoothstep(l.dir.w,1.f,dot(-e,l.dir.xyz)); at*=k*k*(1+3*k*k)*r2/(r2+110)*1.06f*mix((.10f+.90f*r2/(r2+30))*mix(1.f,1.f/(1+6*max(lum(alb)-.28f,0.f)),30/(r2+30)),1.f,smoothstep(.45f,.90f,N.y)); /* it is aimed at the road ahead: a wall right in front of the wheel only gets its edge */ } else if(l.dir.w>-1) at*=smoothstep(l.dir.w,mix(l.dir.w,1.f,.45f),dot(-e,l.dir.xyz)); if(at<=0) return (float3(0)); float3 streak=float3(0.f);
        if(N.y>.88f&&a<.18f&&nv<.68f&&!(l.dir.w>.6f&&l.posR.w>25.f)){
            float3 reflected=reflect(-V,N);
            float lateral=e.x*reflected.z-e.z*reflected.x;
            float offset=e.y-reflected.y;
            float width=.00085f+.024f*a;
            float band=1.f/(1.f+lateral*lateral/width+offset*offset*10.f);
            bool isUnder=(l.dir.y<-.7f&&l.posR.w<8.f);
            float wetGain=isUnder?(.72f*FRAME.look.x):(.62f*smoothstep(1.2f,3.5f,l.posR.y-w.y));
            streak=l.col.rgb*(min(at,.45f)*band*band*(1.f-sstep(.010f,.18f,a))*(1.f-sstep(.14f,.68f,nv))*wetGain);
        }
        return streak+litBy(e,l.col.rgb*at,N,V,diff,F0,max(a,.006f),nv,coat*.5f)+(trans>0?l.col.rgb*at*alb*.08f:(float3(0))); }
#ifdef E_light_fs
layout(buffer_reference,scalar,buffer_reference_align=16) restrict readonly buffer C3_ { Light moving_[24]; };
layout(buffer_reference,scalar,buffer_reference_align=16) restrict readonly buffer C4_ { int nMoving_; };
float4 light_fs(FS v){ const int nMoving=C4_(SB(4)).nMoving_;
    uint2 px=(uint2(v.pos.xy)); float z=texelFetch(TEX(3),ivec2(px),0).r; float2 nd=float2(v.uv.x*2-1,1-v.uv.y*2); float rot=FRAME.sun.w, night=FRAME.sunCol.w; float3 L=FRAME.sun.xyz; float4 h=mul(FRAME.invViewProj,float4(nd,max(z,1e-6f),1)); float3 w=h.xyz/h.w, V=normalize(FRAME.eye.xyz-w), vd=-V; float sd=saturate(dot(vd,FRAME.sunSky.xyz)); float3 glow=FRAME.sunCol.rgb*(.007f*pow(sd,24.f)+.064f*pow(sd,490.f))*(1.f-.78f*FRAME.weather.w);
    float4 air=airHere(v.uv,z,TEX(10),TEX(3));
    if(FRAME.art.x==1){ float3 a=texelFetch(TEX(0),ivec2(px),0).rgb; bool ours=a.r>.97f&&a.g<.35f&&a.b<.05f; return float4(z==0?(float3(1)):mix(ours?float3(1,.075f,0):(float3(.006f)),(float3(1)),smoothstep(12.f,ours?500.f:300.f,.1f/z)*.93f),1); }
    if(z==0&&(FRAME.art.x==3||FRAME.art.x==4)) return float4((float3(.9f))/max(FRAME.look.z,.05f),1);
    if(z==0){
        float3 s=skySeen(vd,60,TEX(5),TEX(6),TEX(7));
        float off=2.f*(1.f-sd);
        float sunset=1.f-sstep(.12f,.62f,L.y);
        float radius=.0074f+.0036f*sunset;
        float feather=1.6f*FRAME.inres.w;
        float sunDisc=1.f-sstep(radius-feather,radius+feather,sqrt(off));
        float day=1.f-sstep(.51f,.69f,night);
        float aureole=.31f/(1.f+off*760.f);
        float3 sunBody=FRAME.sunCol.rgb*(sunDisc*5.4f+aureole)*day;
        float moon=sstep(.94f,.99f,night);
        float moonDisc=1.f-sstep(.011f-feather,.011f+feather,sqrt(off));
        float3 moonBody=float3(.62f,.79f,1.f)*moon*(2.85f*moonDisc+.085f/(1.f+off*170.f));
        float3 skyLight=s+glow*.76f+(sunBody+moonBody)*(1.f-.84f*FRAME.weather.w);
        return float4(skyLight*air.a+air.rgb,1.f);
    }
    float4 a4=texelFetch(TEX(0),ivec2(px),0),n4=texelFetch(TEX(1),ivec2(px),0),m4=texelFetch(TEX(2),ivec2(px),0); float3 alb=a4.rgb*a4.rgb, N=normalize(n4.xyz); float rough=n4.w, metal=m4.x, coat=m4.y, trans=m4.z; if(FRAME.art.x==3&&m4.w<=.9f){ alb=(float3(.36f)); rough=.85f; metal=0; coat=0; trans=0; } if(FRAME.art.x==4) return float4(alb*2.2f/max(FRAME.look.z,.05f),1); bool lamp=m4.w>.9f, sea=m4.w>.4f&&!lamp; if(lamp) coat=0; float dist=distance(w,FRAME.eye.xyz), nv=max(dot(N,V),.04f), nl=saturate(dot(N,L)), nz=ign(v.pos.xy,FRAME.jitter.z);
    // corners and creases get less TEX(5): look around in the depth picture
    float occ=0, eyeZ=dot(w-FRAME.eye.xyz,FRAME.fwd.xyz), slack=.010f+eyeZ*(.0012f+FRAME.inres.w*1.3f/max(nv,.03f)); if(dist<110&&!sea){ int K=FRAME.weather.x<.42f?5:7; float3 t=normalize(cross(N,fabs(N.y)<.9f?float3(0,1,0):float3(1,0,0))),b=cross(N,t); for(int i=0;i<K;i++){ float u=(i+nz)/K, an=i*2.39996f+nz*6.283f, y=1-u*.92f, s=sqrt(1-y*y), R=i%3==0?.28f:i%3==1?1.15f:2.7f; float3 q=w+N*.012f+(t*cos(an)*s+b*sin(an)*s+N*y)*R*(.25f+.75f*fract(u*7.3f+nz)); float4 c=mul(FRAME.viewProj,float4(q,1)); float2 uv=c.xy/c.w*float2(.5,-.5)+.5; if(anyBelow(uv,0)||anyAboveEq(uv,1)) continue; float zz=texelFetch(TEX(3),ivec2((uint2(uv*FRAME.inres.xy))),0).r, dz=c.w-.1f/max(zz,1e-6f); occ+=step(slack,dz)*smoothstep(R*2.2f,R*.6f,dz); } occ*=smoothstep(110.f,60.f,dist)/K; }
    // from up high the whole town lies open: blocks and courtyards far beyond the near look-around get their shade here, and below the shadows that the shadow pictures no longer reach
    const bool nice=fract(FRAME.roadc.z)>.25f; const float high=nice?smoothstep(20.f,48.f,FRAME.eye.y):0.f, town=(sea||lamp)?0.f:high*smoothstep(70.f,150.f,dist)*smoothstep(3200.f,1800.f,dist);
    if(town>.01f){ const float3 t=normalize(cross(N,fabs(N.y)<.9f?float3(0,1,0):float3(1,0,0))), b=cross(N,t); float o=0; for(int i=0;i<6;i++){ float u=(i+nz)/6, an=i*2.39996f+nz*6.283f, y=1-u*.85f, s=sqrt(1-y*y), R=i%3==0?4.f:i%3==1?9.f:17.f; float3 q=w+N*.4f+(t*cos(an)*s+b*sin(an)*s+N*y)*R*(.3f+.7f*fract(u*7.3f+nz)); float4 c=mul(FRAME.viewProj,float4(q,1)); float2 uv=c.xy/c.w*float2(.5,-.5)+.5; if(anyBelow(uv,0)||anyAboveEq(uv,1)) continue; float dz=c.w-.1f/max(texelFetch(TEX(3),ivec2(uint2(uv*FRAME.inres.xy)),0).r,1e-6f); o+=step(.35f+eyeZ*.0024f,dz)*smoothstep(R*2.4f,R*.7f,dz); } occ=max(occ,o/6*town*.95f); }
    float ao=a4.a*saturate(1-1.15f*occ), sh=0; if(FRAME.art.x==5) return float4(alb*textureLod(sampler2D(TEX(7),smpSky),dirUV(float3(0,1,0),rot),0).rgb*1.25f,1);
    float hillLight=1.f;
    if(night<.99f){
        hillLight=reliefLight(textureLod(sampler2D(TEX(8),smpC),mapUV(w.xz),0),FRAME.relief,w.y+.76f,1.66f);
        sh=hillLight;
        if(nice&&FRAME.sun.y>.10f&&!lamp&&(sea||high>0.f)) sh*=mix(1.f,cloudShade(w,L,FRAME.eye.w),(sea?max(high,smoothstep(150.f,520.f,dist)):high*smoothstep(60.f,260.f,dist))*smoothstep(.10f,.30f,FRAME.sun.y)*(1.f-smoothstep(.10f,.45f,night))*(1.f-FRAME.weather.w));
        if(sh>0&&(nl>0||trans>0)) sh*=shadowAt(w,trans>.3f&&dot(N,L)<0?-N:N,TEXA(4),nz*6.283f);
        if(town>.01f&&sh>0&&nl>0&&dist>230){ float len=2.2f, hit=0; for(int i=0;i<11;i++){ float3 q=w+N*(.5f+dist*.0006f)+L*len*(.78f+.44f*nz); float4 c=mul(FRAME.viewProj,float4(q,1)); float2 uv=c.xy/c.w*float2(.5,-.5)+.5; if(anyBelow(uv,0)||anyAboveEq(uv,1)) break; float dz=c.w-.1f/max(texelFetch(TEX(3),ivec2(uint2(uv*FRAME.inres.xy)),0).r,1e-6f); if(dz>.45f+eyeZ*.0016f&&dz<9.f+len*.6f){ hit=1; break; } len*=1.36f; } sh*=1-hit*town*smoothstep(230.f,340.f,dist); }
        if(sh>0&&dist<34&&(nl>0||trans>0)&&!sea){ float len=.10f+dist*.012f; for(int i=1;i<=6;i++){ float3 q=w+N*.006f+L*len*(i-.5f+nz*.5f)/6; float4 c=mul(FRAME.viewProj,float4(q,1)); float2 uv=c.xy/c.w*float2(.5,-.5)+.5; if(anyBelow(uv,0)||anyAboveEq(uv,1)) break; float dz=c.w-.1f/max(texelFetch(TEX(3),ivec2((uint2(uv*FRAME.inres.xy))),0).r,1e-6f); if(dz>.006f+dist*.0008f+dist*.0045f*(1-nl)*(1-nl)&&dz<.10f+dist*.01f){ sh*=mix(trans>.3f?.55f:.12f,1.f,smoothstep(15.f,33.f,dist)); break; } } } }
    float3 F0=mix(sea?(float3(.02)):(float3(.04)),alb,metal), diff=alb*(1-metal), sun=FRAME.sunCol.rgb*sh; float a=max(rough*rough,.0035f), Fc=coat>0?(.04f+.96f*pow(1-nv,5.f))*coat:0;
    float3 envD = textureLod(sampler2D(TEX(7),smpSky),dirUV(N,rot),0).rgb;
    if(FRAME.skyZ.w>.001f){ float3 dynD = mix(FRAME.skyH.rgb*.70f, FRAME.skyZ.rgb*1.25f + FRAME.skyH.rgb*.45f, saturate(N.y*.5f+.5f)) * mix(1.45f, .38f, night); envD = mix(envD, dynD, FRAME.skyZ.w*.88f); }
    // Cool indirect skylight contrasts with warm sunlit surfaces at low sun.
    float shade=(1.f-sh)*(1.f-night)*sstep(.04f,.58f,N.y+.32f);
    const float noon=sstep(.40f,.66f,L.y)*(1.f-night);
    envD*=mix(float3(1.f),mix(float3(.78f,.87f,1.04f),float3(1.f),noon),shade);
    envD=mix(envD,lum(envD)*float3(1.05f,1.f,.93f),noon*.78f);          // at noon the shade is lit by pale walls and pale ground as much as by the blue: things keep their own colour in it
    float3 c=diff*envD*ao*FRAME.fill.x; { float l=lum(c); c=mix((float3(l)),c,FRAME.fill.z); } if(nl>0&&sh>0) c+=litBy(L,sun,N,V,diff,F0,a,nv,coat);
    if(sea){ const float fr=.02f+.98f*pow(1.f-saturate(dot(V,normalize(L+V))),5.f); c+=FRAME.sunCol.rgb*(night<.99f?sh:1.f)*min(seaGlitter(N,V,L,dist,w.xz,FRAME.eye.w)*fr/(4.f*max(nv,.10f)),2.2f)*(1.f-.85f*FRAME.weather.w)*(1.f-.55f*sstep(.35f,.70f,L.y)*(1.f-night)); }
    // the sunlit ground throws light back up: it brightens whatever looks down or sideways
    if(night<.65f&&!sea){ const float b=floor(FRAME.roadc.z); const float3 soil=b==DESERT?float3(.44,.25,.13):b==ALPINE?mix(float3(.09,.10,.05),float3(.62,.66,.74),smoothstep(118.f,150.f,w.y)):b==CITY?float3(.26,.22,.16):float3(.17,.14,.08); const float open=hillLight; c+=diff*FRAME.sunCol.rgb*soil*L.y*(.5f-.5f*N.y)*(.20f+.55f*open)*ao*(1.f-smoothstep(.35f,.65f,night)); }
    if(trans>0){ const float back_=saturate(.25f-.85f*dot(N,L)), glare=pow(saturate(dot(vd,L)),4.f); c+=FRAME.sunCol.rgb*(trans>.3f?mix(sh,hillLight*(1.f-step(.99f,night)),.55f):sh)*alb*mix(float3(1.f),float3(1.30f,1.18f,.48f),smoothstep(.5f,.65f,trans))*trans*(.05f+.34f*back_+(trans>.3f?2.8f:1.1f)*glare)*ao; }                     // light coming through leaves and grass
    // the crowns of trees along the streets at night: the town's own light from below, violet or blue or warm by the quarter, so that no tree next to the road is a black hole
    if(night>.05f&&fract(FRAME.roadc.z)>.25f&&trans>.55f&&trans<.65f&&dist<260){ float q=vnoise(w.x*.021f,w.z*.021f); c+=mix(mix(float3(.34f,.30f,1.f),float3(.16f,.62f,1.f),smoothstep(.30f,.50f,q)),float3(1.f,.56f,.26f),smoothstep(.52f,.72f,q))*(alb*1.6f+.022f*saturate(alb.g*9.f))*ao*night*.95f*saturate(.95f-.75f*N.y)*smoothstep(260.f,140.f,dist); }
    // TEX(5) and, on wet or polished flat things, the scene itself
    float3 R=reflect(-V,N); if(sea||N.y>.8f) R.y=fabs(R.y); float so=saturate(pow(nv+ao,exp2(-16*rough-1))-1+ao)*mix(1.f,.55f,saturate(occ*2)); float3 spec=envSpec(TEX(6),R,rough,rot); if(FRAME.skyZ.w>.001f) spec=mix(min(spec,float3(1.65f)),skyGlow(R)*mix(1.1f,.65f,rough),FRAME.skyZ.w*.85f); if(!sea&&rough<.30f&&N.y>.8f) spec=mix(spec,skySeen(R,6,TEX(5),TEX(6),TEX(7)),smoothstep(.30f,.12f,rough)); else if(!sea&&sh<1) spec*=mix(1.f,.6f+.4f*sh,smoothstep(.5f,.1f,rough)*(1-night));
    float reach=mix(145.f,360.f,FRAME.weather.x);
    if(rough<.58f&&(sea||N.y>.80f)&&(dist<reach||(sea&&dist<3000))){ float3 Rm=R; if(!sea&&rough>.055f){ float x1=min(fract(nz*7.13f+.37f),.80f), an=nz*6.283f*5, tn=a*sqrt(x1/(1-x1)); float3 tx=normalize(cross(N,float3(1,0,0))), ty=cross(N,tx), Hh=normalize(N+(tx*cos(an)+ty*sin(an))*tn); Rm=reflect(-V,Hh); if(Rm.y<.02f) Rm=R; } float4 m=mirror(w+N*.012f,Rm,dist,nz,rough,TEX(3),TEX(9),TEX(11),TEX(12)); spec=mix(spec,m.rgb,m.a*smoothstep(.58f,.38f,rough)*(sea?1.f:(1.f-sstep(reach*.72f,reach,dist)))); }
    float wetBoost=(!sea&&N.y>.85f)?mix(1.f,mix(1.42f,2.2f,night),smoothstep(.34f,.06f,rough)*FRAME.look.x):1.f;
    c+=spec*envBRDF(F0,rough,nv)*so*wetBoost; if(coat>0){ float3 cr=reflect(-V,N); float3 cs_=envSpec(TEX(6),cr,.03f,rot); if(FRAME.skyZ.w>.001f) cs_=mix(cs_,skyGlow(cr),FRAME.skyZ.w*.85f); if(!sea&&N.y>.85f&&rough<.14f) cs_=mix(cs_,spec,.72f); c=c*(1-Fc)+cs_*Fc*so; }
    // lamps that stand still (looked up in a grid) and lamps that move
    const float lampAmt = smoothstep(.14f, .64f, night);
    if(lampAmt>0||nMoving>0){
        if(lampAmt>0){ int2 cl=(int2((w.xz-FRAME.map.xy)/16)); if(allAboveEq(cl,0)&&allBelow(cl,512)){ LampCell q=CellR(SB(2)).v[cl.y*512+cl.x]; for(int i=0;i<16&&lampId(q,i)!=65535;i++){ float3 k=oneLamp(LightR(SB(1)).v[lampId(q,i)],w,N,V,diff,F0,alb,a,nv,coat,trans)*mix(.35f,1.f,ao)*lampAmt; if(max(k.r,k.b)>1e-4f) for(int j=0;j<3;j++) if(FRAME.lampSh[j]==float(lampId(q,i))&&dist<90){ float4 p=mul(FRAME.shadow[j],float4(w+N*.025f,1)); float2 uv=p.xy/p.w*float2(.5,-.5)+.5; if(p.w>.3f&&allAbove(uv,.01f)&&allBelow(uv,.99f)){ float s=0; for(int t=0;t<6;t++){ float r=sqrt((t+nz)/6)*3.2f/2048, an=t*2.39996f+nz*6.283f; s+=shadowTap(TEXA(4),float3(uv+float2(cos(an),sin(an))*r,j),p.z/p.w*1.008f); } k*=s/6; } } c+=k; } } }
        for(int i=0;i<nMoving;i++){ Light l=C3_(SB(3)).moving_[i]; c+=oneLamp(l,w,N,V,diff,F0,alb,a,nv,coat,trans); if(l.dir.w<-1.5f&&l.col.w>.01f&&N.y>.80f&&rough<.55f&&!sea&&!lamp) c+=flameMirror(l,w,R,rough,FRAME.eye.w)*envBRDF(F0,rough,nv)*(so*mix(1.f,2.2f,FRAME.look.x)*smoothstep(.55f,.30f,rough)); } }
    if(lamp) c=alb*(.35f+m4.y*mix(4.5f,42.f,lampAmt)); if(night>.12f) c+=texelFetch(TEX(13),ivec2(px),0).rgb*smoothstep(.12f,.62f,night);
    // Distant Riviera hillside villa & seafront lights along Mont Boron / Cap de Nice at night!
    if(int(FRAME.roadc.z)==CITY&&night>.22f&&!sea&&!lamp&&trans<=0&&dist>(fract(FRAME.roadc.z)>.25f?380.f:140.f)&&w.y>10.f&&w.y<155.f&&N.y>.22f){
        float2 gc=floor(w.xz/13.f), lc=fract(w.xz/13.f)-.5f;
        float h1=h01(int(gc.x)*17+31,int(gc.y)*29+7);
        float density=smoothstep(145.f,28.f,w.y)*.28f+.05f;
        if(h1<density){
            float2 off=(float2(h01(int(gc.x)+5,int(gc.y)*3),h01(int(gc.x)*7,int(gc.y)+11))-.5f)*.55f;
            float r=length(lc-off);
            float dotL=smoothstep(.16f,.03f,r);
            float tw=.82f+.18f*sin(FRAME.eye.w*(1.8f+h1*8.f)+h1*40.f);
            float3 lcol=h1<density*.68f?float3(1.f,.74f,.34f):h1<density*.90f?float3(1.f,.88f,.66f):float3(.78f,.90f,1.f);
            c+=lcol*(dotL*tw*4.8f*smoothstep(.22f,.72f,night)*smoothstep(140.f,260.f,dist));
        }
    }
    if(nice&&night>.15f&&!lamp&&w.y<5.f&&w.x>-2100&&w.x<1000){ const float off=promKerb(w.x)-w.z; if(off>0) c+=alb*float3(1.f,.68f,.38f)*((sea?.34f:.20f)*exp(-max(0.f,off-45.f)/36.f)*smoothstep(.20f,.75f,night)*smoothstep(1000.f,820.f,w.x)); }          // the lamps of the Promenade light the pebbles and the surf
    if(sea&&nice){
        if(night>.15f&&dist<5200) c+=shoreLights(w.xz,reflect(vd,float3(0,1,0)),N.xz,FRAME.eye.w)*(.62f*smoothstep(.20f,.75f,night)*saturate(1-rough)*(.35f+2.2f*pow(1-nv,3.f)));
        const float3 over=normalize(float3(vd.x,.035f,vd.z)); c=mix(c,skyGlow(over),(1-exp(-max(0.f,dist-900.f)*(.000045f+.00003f*FRAME.weather.w)))*.86f);          // far out the sea melts into the air above the horizon
    }
    c=c*air.a+air.rgb+glow*(1-air.a); return float4(c,1);
}
layout(location=0) in float2 i_uv; layout(location=0) out float4 c0;
void main(){ FS v; v.pos=gl_FragCoord; v.uv=i_uv; c0=light_fs(v); }
#endif
