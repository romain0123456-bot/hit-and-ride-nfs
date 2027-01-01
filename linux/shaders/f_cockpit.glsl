// ================= the glass of the cockpit in the first-person view: two mirrors and the windscreen, drawn over the lit picture.
// What lies right behind the mirrors' glass (a black plate) has already written depth and movement, so colour is all that is left to do.
struct GlassO { float4 pos; float3 w; float3 n; float2 uv; float edge; float kind; float depth; };          // edge 0 = rim; kind 0 left mirror, 1 right mirror, 2 windscreen
#ifdef E_glass_vs
layout(buffer_reference,scalar,buffer_reference_align=16) restrict readonly buffer C1_ { Obj ob_; };
GlassO glass_vs(uint id){ const Obj ob=C1_(SB(1)).ob_;
    VtxU v=vtx(VtxR(SB(2)).v[id]); float3 w=mul(ob.model,float4(v.p,1)).xyz;
    return GlassO(mul(FRAME.viewProj,float4(w,1)),w,mul(ob.model,float4(v.n,0)).xyz,v.uv,float(v.col.x)/255.f,float(v.mr.w),dot(w-FRAME.eye.xyz,FRAME.fwd.xyz));
}
layout(location=0) out float3 o_w; layout(location=1) out float3 o_n; layout(location=2) out float2 o_uv; layout(location=3) out float o_edge; layout(location=4) out float o_kind; layout(location=5) out float o_depth;
void main(){ GlassO o=glass_vs(uint(gl_VertexIndex)); gl_Position=o.pos; o_w=o.w; o_n=o.n; o_uv=o.uv; o_edge=o.edge; o_kind=o.kind; o_depth=o.depth; }
#endif
#ifdef E_glass_fs
// the picture of the road behind, turned round as a mirror does; the glass is a little convex
float2 mirrorUV(float2 uv){ float2 q=uv*2.f-1.f; q*=(1.f+.06f*dot(q,q))/1.10f; return float2(.5f-.5f*q.x,.5f+.5f*q.y); }
float4 glass_fs(GlassO v){
    float2 m=mirrorUV(v.uv), dx=dfdx(m)*.25f, dy=dfdy(m)*.25f;
    float z=texelFetch(TEX(0),ivec2(v.pos.xy),0).r; if(z>0.f&&.1f/z<v.depth-.0025f) discard;
    if(v.kind<1.5f){
        bool left=v.kind<.5f; float3 c=float3(0.f);          // four looks inside one dot of the screen
        for(int i=0;i<4;i++){ float2 at=m+dx*((i&1)!=0?1.f:-1.f)+dy*((i&2)!=0?1.f:-1.f); c+=min(left?textureLod(sampler2D(TEX(1),smpC),at,0).rgb:textureLod(sampler2D(TEX(2),smpC),at,0).rgb,float3(16.f)); }
        return float4(c*.25f*float3(.88f,.92f,.94f)*mix(.35f,1.f,smoothstep(0.f,.07f,v.edge)),1.f);
    }
    float3 V=normalize(FRAME.eye.xyz-v.w), N=normalize(v.n); if(dot(N,V)<0.f) N=-N; float nv=saturate(dot(N,V)), day=1.f-FRAME.sunCol.w; float3 R=reflect(-V,N);
    float3 sky=min(textureLod(sampler2D(TEX(3),smpSky),dirUV(R,FRAME.sun.w),1.5f).rgb,float3(1.65f)); if(FRAME.skyZ.w>.001f) sky=mix(sky,dynSkyAt(R),FRAME.skyZ.w*.85f);
    float fr=.04f+.96f*pow(1.f-nv,5.f), rim=1.f-smoothstep(0.f,.55f,v.edge), line=1.f-smoothstep(0.f,.13f,v.edge), s=saturate(dot(R,FRAME.sun.xyz));
    float a=.065f+.07f*rim+.20f*line;
    float3 c=sky*(.035f+min(fr,.45f)*.70f+.085f*rim+.17f*line)+FRAME.sunCol.rgb*day*(pow(s,700.f)*.9f+pow(s,40.f)*.012f);
    return float4(c+float3(.010f,.012f,.014f)*a,a);
}
layout(location=0) in float3 i_w; layout(location=1) in float3 i_n; layout(location=2) in float2 i_uv; layout(location=3) in float i_edge; layout(location=4) in float i_kind; layout(location=5) in float i_depth; layout(location=0) out float4 c0;
void main(){ GlassO v; v.pos=gl_FragCoord; v.w=i_w; v.n=i_n; v.uv=i_uv; v.edge=i_edge; v.kind=i_kind; v.depth=i_depth; c0=glass_fs(v); }
#endif
