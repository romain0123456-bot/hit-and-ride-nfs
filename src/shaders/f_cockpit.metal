// ================= the glass of the cockpit in the first-person view: two mirrors and the windscreen, drawn over the lit picture.
// What lies right behind the mirrors' glass (a black plate) has already written depth and movement, so colour is all that is left to do.
struct GlassO { float4 pos [[position]]; float3 w; float3 n; float2 uv; float edge; float kind; float depth; };          // edge 0 = rim; kind 0 left mirror, 1 right mirror, 2 windscreen
vertex GlassO glass_vs(uint id [[vertex_id]], constant Frame&f [[buffer(0)]], constant Obj&ob [[buffer(1)]], const device Vtx*vb [[buffer(2)]]) {
    const device Vtx&v=vb[id]; const float3 w=(ob.model*float4(float3(v.p),1.f)).xyz; GlassO o;
    o.pos=f.viewProj*float4(w,1.f); o.w=w; o.n=(ob.model*float4(float3(v.n),0.f)).xyz; o.uv=float2(v.uv); o.edge=float(v.col.x)/255.f; o.kind=float(v.mr.w); o.depth=dot(w-f.eye.xyz,f.fwd.xyz);
    return o;
}
// the picture of the road behind, turned round as a mirror does; the glass is a little convex
static float2 mirrorUV(float2 uv){ float2 q=uv*2.f-1.f; q*=(1.f+.06f*dot(q,q))/1.10f; return float2(.5f-.5f*q.x,.5f+.5f*q.y); }
fragment float4 glass_fs(GlassO v [[stage_in]], constant Frame&f [[buffer(0)]], depth2d<float> Z [[texture(0)]], texture2d<float> leftT [[texture(1)]], texture2d<float> rightT [[texture(2)]], texture2d<float> E [[texture(3)]]) {
    const float2 m=mirrorUV(v.uv), dx=dfdx(m)*.25f, dy=dfdy(m)*.25f;
    const float z=Z.read(uint2(v.pos.xy)); if(z>0.f&&.1f/z<v.depth-.0025f) discard_fragment();
    if(v.kind<1.5f){
        const bool left=v.kind<.5f; float3 c=float3(0.f);          // four looks inside one dot of the screen
        for(int i=0;i<4;i++){ const float2 at=m+dx*((i&1)!=0?1.f:-1.f)+dy*((i&2)!=0?1.f:-1.f); c+=min(left?leftT.sample(smpC,at,level(0.f)).rgb:rightT.sample(smpC,at,level(0.f)).rgb,float3(16.f)); }
        return float4(c*.25f*float3(.88f,.92f,.94f)*mix(.35f,1.f,smoothstep(0.f,.07f,v.edge)),1.f);
    }
    const float3 V=normalize(f.eye.xyz-v.w); float3 N=normalize(v.n); if(dot(N,V)<0.f) N=-N; const float nv=saturate(dot(N,V)), day=1.f-f.sunCol.w; const float3 R=reflect(-V,N);
    float3 sky=min(E.sample(smpSky,dirUV(R,f.sun.w),level(1.5f)).rgb,float3(1.65f)); if(f.skyZ.w>.001f) sky=mix(sky,dynSkyAt(R,f),f.skyZ.w*.85f);
    const float fr=.04f+.96f*pow(1.f-nv,5.f), rim=1.f-smoothstep(0.f,.55f,v.edge), line=1.f-smoothstep(0.f,.13f,v.edge), s=saturate(dot(R,f.sun.xyz));
    const float a=.065f+.07f*rim+.20f*line;
    const float3 c=sky*(.035f+min(fr,.45f)*.70f+.085f*rim+.17f*line)+f.sunCol.rgb*day*(pow(s,700.f)*.9f+pow(s,40.f)*.012f);
    return float4(c+float3(.010f,.012f,.014f)*a,a);
}
