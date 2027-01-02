// ================= after the lighting: bloom, motion blur, sharpening, film look
#ifdef E_bloom_down
layout(buffer_reference,scalar,buffer_reference_align=16) restrict readonly buffer C0_ { int first_; };
void bloom_down(uint3 tid_){ const bool first=C0_(SB(0)).first_!=0; uint2 g=tid_.xy;  float2 r=1/float2(imageSize(IMG(1))), uv=((float2(g))+.5)*r; float3 c=float3(0); float W=0; const float2 k[5]={(float2(0)),float2(-1,-1),float2(1,-1),float2(-1,1),float2(1,1)}; for(int i=0;i<5;i++){ float3 x=textureLod(sampler2D(TEX(0),smpC),uv+k[i]*r*.75,0).rgb; float w=i>0?1.f:2.f; if(first){ x=min(x,18.f); w/=1+max3(x.r,x.g,x.b)*.35f; } c+=x*w; W+=w; } imageStore(IMG(1),int2(g),float4(c/W,1)); }
layout(local_size_x=8,local_size_y=8) in;
void main(){ bloom_down(gl_GlobalInvocationID); }
#endif
#ifdef E_bloom_up
float3 hdrKnee(float3 v){ float m=max3(v.r,v.g,v.b); float s=smoothstep(1.10f,2.40f,m)*max(m-1.05f,0.f)/max(m,1e-4f); return v*s; }
void bloom_up(uint3 tid_){  uint2 g=tid_.xy;  float2 r=1/float2(imageSize(IMG(2))), uv=((float2(g))+.5)*r; float3 c=float3(0); for(int y=-1;y<=1;y++)for(int x=-1;x<=1;x++) c+=textureLod(sampler2D(TEX(0),smpC),uv+float2(x,y)*r*1.5,0).rgb*(2-abs(x))*(2-abs(y))/16.f; imageStore(IMG(2),int2(g),float4(hdrKnee(texelFetch(TEX(1),ivec2(g),0).rgb)*.42f+c*.55f,1)); }
layout(local_size_x=8,local_size_y=8) in;
void main(){ bloom_up(gl_GlobalInvocationID); }
#endif
// the camera's light meter: how bright the whole picture is, judged like an eye does. st.x = the aperture now, st.y = the measured brightness
#ifdef E_meter
layout(buffer_reference,scalar,buffer_reference_align=16) restrict readonly buffer C1_ { float4 k_; };
void meter(){ const float4 k=C1_(SB(1)).k_;           // k = the usual brightness of this road, how strongly to react, seconds passed (below 0 = a new shot)
    const float4 st=F4W(SB(0)).v[0]; float sum=0,W=0; const uint w=uint(dimT(TEX(0)).x),h=uint(dimT(TEX(0)).y); for(uint y=0;y<h;y++) for(uint x=0;x<w;x++){ float2 q=(float2(x,y)+.5f)/float2(w,h)-.5f; float g=1-1.2f*dot(q,q); sum+=g*log2(max(lum(texelFetch(TEX(0),ivec2(uint2(x,y)),0).rgb),1e-4f)); W+=g; }
    float L=exp2(sum/W), want=clamp(pow(k.x/L,k.y),.28f,1.45f); F4W(SB(0)).v[0]=float4(k.z<0?want:mix(st.x,want,1-exp(-k.z*(want<st.x?2.6f:1.5f))),L,want,0); }
layout(local_size_x=1,local_size_y=1) in;
void main(){ meter(); }
#endif
float3 aces(float3 c){ const float3x3 A=float3x3(float3(.59719,.07600,.02840),float3(.35458,.90834,.13383),float3(.04823,.01566,.83777)), B=float3x3(float3(1.60475,-.10208,-.00327),float3(-.53108,1.10813,-.07276),float3(-.07367,-.00605,1.07602)); c=A*c; c=(c*(c+.0245786f)-.000090537f)/(c*(.983729f*c+.4329510f)+.238081f); return saturate(B*c); }
// film turns every bright colour into white. Half of the time we keep the colour: sunsets stay orange, neon stays neon
float3 film(float3 c){ const float p=max3(c.r,c.g,c.b)+1e-4f, q=aces((float3(p))).g; float3 keep=c/p*q; keep=mix(keep,(float3(q)),.85f*smoothstep(2.2f,16.f,p)); return mix(aces(c),keep,.5f); }
float3 squash(float3 x){ return x/(1+max3(x.r,x.g,x.b)); }
float2 mvAt(texture2D M,float2 ir,float2 q){ return texelFetch(M,ivec2((uint2(saturate(q)*ir))),0).xy; }
#ifdef E_post_fs
float4 post_fs(FS v){
    const float4 eye=F4R(SB(1)).v[0]; if(FRAME.art.x==1) return float4(saturate(textureLod(sampler2D(TEX(0),smpC),v.uv,0).rgb),1);
    float2 uv=v.uv, sz=FRAME.res.xy, ir=FRAME.inres.xy-1;
    if(FRAME.art.w>.001f){ float sh=FRAME.art.w*.0075f; uv+=float2(sin(FRAME.eye.w*67.f+1.1f),cos(FRAME.eye.w*83.f+2.3f))*sh; uv=saturate(uv); }
    float4 lens=float4(0.f);
    if(FRAME.roof.w>.012f){
        lens=glassDrops(uv,sz.x/max(sz.y,1.f),FRAME.weather.y,FRAME.weather.z,FRAME.roof.w,FRAME.weather.x);
        uv=clamp(uv+lens.xy,0.f,1.f);
    }
    float nz=ign(v.pos.xy,FRAME.jitter.z);
    const float night_=fract(FRAME.roadc.z)>.25f?smoothstep(.4f,.95f,FRAME.sunCol.w):0.f;          // the real town after dark: stronger glow, deeper colours
    float2 radDir=(uv-.5f); float spdVfx=saturate(FRAME.art.y), nosVfx=saturate(FRAME.art.z);
    float side=smoothstep(.16f,.52f,length(radDir*float2(1.f,.72f)))*(1.f-FRAME.look.w);
    float2 vel=mvAt(TEX(1),ir,uv)*(.11f+.27f*side) + radDir*(spdVfx*.0075f + nosVfx*.022f)*dot(radDir,radDir)*4.f;
    float len=length(vel*sz), cap=sz.y*(.008f + .019f*side + nosVfx*.012f); if(len>cap) vel*=cap/len; len=min(len,cap);
    float3 c=textureLod(sampler2D(TEX(0),smpC),uv,0).rgb; float W=1, k1=sz.y/1080; if(len>.8f*k1){ int n=int(clamp(len/k1*.5f,6.f,16.f)); for(int i=0;i<n;i++){ float t=(i+.25f+.5f*nz)/n-.5f; float2 q=uv+vel*t; float w=saturate(length(mvAt(TEX(1),ir,q)*sz)*(.11f+.27f*side)/len*1.25f-.12f + (spdVfx*.28f+nosVfx*.45f)); c+=textureLod(sampler2D(TEX(0),smpC),q,0).rgb*w; W+=w; } } c/=W;
    if(lens.z+lens.w>.001f){
        float3 glint=float3(.64f,.82f,1.f)+min(c,float3(3.f))*.55f;
        c=c*(1.f-lens.w)+glint*lens.z;
    }
    float ca=(spdVfx*.0006f + nosVfx*.0048f)*smoothstep(.18f,.78f,length(radDir));
    if(ca>.0003f){ float2 co=radDir*ca; c.r=mix(c.r,textureLod(sampler2D(TEX(0),smpC),saturate(uv+co),0).r,.75f); c.b=mix(c.b,textureLod(sampler2D(TEX(0),smpC),saturate(uv-co),0).b,.75f); }
    { float2 px=1/sz; float3 A=squash(textureLod(sampler2D(TEX(0),smpC),uv+float2(0,-px.y),0).rgb),B=squash(textureLod(sampler2D(TEX(0),smpC),uv+float2(0,px.y),0).rgb),L=squash(textureLod(sampler2D(TEX(0),smpC),uv+float2(-px.x,0),0).rgb),Q=squash(textureLod(sampler2D(TEX(0),smpC),uv+float2(px.x,0),0).rgb),E=squash(c), mn=min(min(min(A,B),min(L,Q)),E), mx=max(max(max(A,B),max(L,Q)),E), amt=sqrt(saturate(min(mn,1-mx)/max(mx,1e-4f))); float g=-.05f*saturate(1.25f-len*.08f/k1)*amt.g*mix(.30f,1.f,smoothstep(.50f,.78f,FRAME.inres.x/FRAME.res.x)); E=saturate((E+(A+B+L+Q)*g)/(1+4*g)); c=E/max(1-max3(E.r,E.g,E.b),1e-3f); }
    c+=textureLod(sampler2D(TEX(2),smpC),uv,0).rgb*(.040f+.040f*night_+nosVfx*.026f); if(FRAME.look.w>0) c=mix(c,textureLod(sampler2D(TEX(3),smpC),uv,0).rgb,FRAME.look.w); float2 q=uv-.5; c*=1-(.42f+nosVfx*.18f)*dot(q,q)*1.25f; c=film(c*FRAME.look.z*eye.x); { float l=lum(c); c=mix((float3(l)),c,1.12f+.16f*night_+nosVfx*.08f); c*=mix(float3(1.f),float3(.93f,.965f,1.11f),night_*(1.f-smoothstep(.0f,.22f,l))); c*=mix(float3(.99f,.995f,1.01f),float3(1.02f,1.0f,.97f),smoothstep(.02f,.45f,l)); c=mood(c,l,FRAME.sun.y,FRAME.sunCol.w); }
    float gr=h01(int(v.pos.x)+int(FRAME.jitter.z)*37,int(v.pos.y)+int(FRAME.jitter.z)*91)-.5f; c=sqrt(c); c=max(c+gr*.012f,0.f); return float4(c*c,1);
}
layout(location=0) in float2 i_uv; layout(location=0) out float4 c0;
void main(){ FS v; v.pos=gl_FragCoord; v.uv=i_uv; c0=post_fs(v); }
#endif

// ================= menus and dials: rounded boxes, letters, pictures
struct UO { float4 pos; float2 uv; float2 q; float4 col; float4 box; float4 kind; };
#ifdef E_ui_vs
layout(buffer_reference,scalar,buffer_reference_align=16) restrict readonly buffer C1_ { float2 size_; };
UO ui_vs(uint id){ const float2 size=C1_(SB(1)).size_;  UIV v=UivR(SB(0)).v[id]; return UO(float4(v.pos.x/size.x*2-1,1-v.pos.y/size.y*2,0,1),v.uv,v.uv,v.col,v.box,v.kind); }
layout(location=0) out float2 o_uv; layout(location=1) out float2 o_q; layout(location=2) out float4 o_col; layout(location=3) out float4 o_box; layout(location=4) out float4 o_kind;
void main(){ UO o=ui_vs(uint(gl_VertexIndex)); gl_Position=o.pos; o_uv=o.uv; o_q=o.q; o_col=o.col; o_box=o.box; o_kind=o.kind; }
#endif
#ifdef E_ui_fs
float4 ui_fs(UO v){
    float4 c=v.col; float a=c.a; if(v.kind.x>4.5f){ float4 t=textureLod(sampler2DArray(TEXA(1),smpC),float3(v.uv,uint(v.kind.y)),0); a*=t.a; return float4(c.rgb*t.rgb*a,a); }          // a piece cut out of a picture
    if(v.kind.x>3.5) return float4(textureLod(sampler2D(TEX(3),smpC),v.uv,0).rgb*c.rgb*a,a);          // a bar seen from inside
    if(v.kind.x>2.5f){ float4 t=texture(sampler2D(TEX(2),smpC),v.uv,-.6f); return float4((c.rgb*t.r*(1-t.g)+v.box.rgb*t.g)*t.b*a,max(t.r,t.g)*a); }          // the painted name
    if(v.kind.x>.5f&&v.kind.x<1.5f) a*=textureLod(sampler2D(TEX(0),smpC),v.uv,0).r;
    else { float2 b=v.box.xy, p=v.kind.x>1.5f?(v.q-.5f)*2*b:v.q; if(v.kind.x>1.5f){ float4 t=textureLod(sampler2DArray(TEXA(1),smpC),float3(float2(v.kind.z+v.uv.x*(v.kind.w-v.kind.z),v.box.w>0?.5f+(v.uv.y-.5f)*v.box.w:v.uv.y),uint(v.kind.y)),0); if(v.kind.y>7.5f){ c.rgb*=t.rgb; a*=t.a; } else c.rgb*=t.rgb*(1-.88f*smoothstep(.52f,.90f,v.uv.y)); }          // darker at the bottom, where the name stands
        float2 d=fabs(p)-b+v.box.z; float s=length(max(d,0.f))+min(max(d.x,d.y),0.f)-v.box.z, w=max(fwidth(s),1e-4f); if(v.box.w>0&&v.kind.x<.5f&&v.kind.y>0) a*=saturate(.5f-s/w)*saturate(.5f+(s+v.kind.y)/w); else a*=v.box.w>0&&v.kind.x<.5f?smoothstep(0.f,-v.box.w,s):saturate(.5f-s/w); }
    return float4(c.rgb*a,a);                    // colours arrive linear; blending happens in the sRGB target
}
layout(location=0) in float2 i_uv; layout(location=1) in float2 i_q; layout(location=2) in float4 i_col; layout(location=3) in float4 i_box; layout(location=4) in float4 i_kind; layout(location=0) out float4 c0;
void main(){ UO v; v.pos=gl_FragCoord; v.uv=i_uv; v.q=i_q; v.col=i_col; v.box=i_box; v.kind=i_kind; c0=ui_fs(v); }
#endif
