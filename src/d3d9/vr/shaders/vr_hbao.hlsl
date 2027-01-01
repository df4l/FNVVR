// One eye at a time. View space has positive Z forward and Y up.
sampler2D sceneZ : register(s0);
sampler2D field : register(s1);
float4 ray : register(c0);       // left, top, right-left, bottom-top
float4 projection : register(c1); // depth = x + y / z, clear value, cell pitch
float4 pixel : register(c2);     // reciprocal eye size and AO size
sampler3D occupancy : register(s2);
sampler3D coarseField : register(s6);
float4 coarseEye : register(c23); // cells, reciprocal pitch (0 if disabled)
float4 coarseScale : register(c24); // reciprocal side, fine blend end, tangent UV stride
float4 eyeCell : register(c4); // camera in grid cells, reciprocal side
// w lanes carry depth tolerance, AO pixel size and eye pixel size per unit Z.
float4 worldX : register(c5);
float4 worldY : register(c6);
float4 worldZ : register(c7);
float4 aoFade : register(c8); // start, end, strength
float4 eyeOffset : register(c9);  // world offset from stereo midpoint
float4 axis : register(c3);      // bilateral filter direction in UV

#ifndef DIRECTIONS
#define DIRECTIONS 6

#endif

float depthAt(float2 uv) {
    float z = tex2Dlod(sceneZ, float4(uv, 0, 0)).r;
    return z == projection.z ? 0.0 : abs(projection.y) / max(abs(z - projection.x), 1e-10);
}

float3 positionAt(float2 uv) {
    return float3(ray.xy + uv * ray.zw, 1) * depthAt(uv);
}

// Use the shorter derivative across a silhouette to keep normals on the surface.
float3 tangentAt(float2 uv, float3 p, float2 delta, out float jump) {
    float3 a = positionAt(uv + delta) - p;
    float3 b = p - positionAt(uv - delta);
    // Average similar slopes. At a depth discontinuity use only the
    // shorter side, without toggling sides on nearly equal lengths.
    float aa=dot(a,a), bb=dot(b,b);
    // Keep the longer side for detecting cutout silhouettes. The normal
    // alone uses the shorter side and cannot distinguish them from walls.
    jump=max(abs(a.z),abs(b.z));
    float t=saturate(0.5 + (bb-aa)/max(aa+bb,1e-12));
    return lerp(b,a,t);
}

float3 toWorld(float3 v) {
    return float3(dot(worldX.xyz,v),dot(worldY.xyz,v),dot(worldZ.xyz,v));
}

// A contact needs a continuous ramp towards the eye, not just a
// foreground silhouette. Reject a gap larger than the local footprint.
float contact(float3 d, float3 n, float span) {
    float d2 = dot(d,d);
    float above = saturate(dot(n,d) * rsqrt(max(d2,1e-7)) - 0.08);
    float connected = 1.0 - smoothstep(1.0,2.0,abs(d.z)/span);
    return above * connected;
}

float contacts(float2 uv, float3 p, float3 n, float footprint) {
    // Keep distinct inner/middle/outer samples at distance, including
    // reduced AO targets. Only the search radius grows, not the fade limit.
    float aoPixel = p.z*worldY.w;
    float span = max(max(6.0*footprint, 3.0*aoPixel), min(18.0+p.z*0.012, p.z*0.055));
    float2 stepUV = span / (p.z * abs(ray.zw));
    float sum = 0;
    [loop] for (int k=0; k<DIRECTIONS; ++k) {
        float phi = (k+0.125)*(6.28318530718/DIRECTIONS);
        float2 offset = stepUV*float2(cos(phi),sin(phi));
        float2 endUV = uv+offset;
        float2 border=min(endUV,1-endUV);
        if (any(border<=0)) continue;
        float coverage=smoothstep(0.0,0.3,min(border.x/stepUV.x,border.y/stepUV.y));
        float3 a = positionAt((floor((uv+offset*0.33)/pixel.xy)+0.5)*pixel.xy)-p;
        float3 b = positionAt((floor((uv+offset*0.67)/pixel.xy)+0.5)*pixel.xy)-p;
        float3 c = positionAt((floor(endUV/pixel.xy)+0.5)*pixel.xy)-p;
        // An abrupt jump followed by a plateau is a detached layer.
        float jump = max(abs(a.z),max(abs(b.z-a.z),abs(c.z-b.z)));
        float weight = 1.0 - smoothstep(0.42,0.82,jump/span);
        float inner = contact(a,n,span*0.33);
        float middle = contact(b,n,span*0.67);
        float outer = contact(c,n,span);
        // Keep rejecting foreground plateaus, but soften the transition
        // when a thin contact crosses the outer sample.
        float ramp = smoothstep(0.008,0.12,dot(n,c-b)/span);
        sum += coverage * weight * min(max(inner,middle),outer) * ramp;
    }
    return sum / DIRECTIONS;
}

float volumeAO(float3 cell, float3 n) {
    // A fixed world-space hemisphere keeps the directions independent
    // of headset rotation. Offset from the receiver to avoid self-shadow.
    float3 helper = abs(n.z)<0.95 ? float3(0,0,1) : float3(1,0,0);
    float3 u = normalize(cross(helper,n));
    float3 v = cross(n,u);
    float occ = 0;
    [unroll] for (int i=0; i<DIRECTIONS; ++i) {
        float phi = (i+0.25)*(6.28318530718/DIRECTIONS);
        float3 across = cos(phi)*u + sin(phi)*v;
        float3 a = cell + n*1.65 + across*1.5;
        float3 b = cell + n*2.35 + across*2.75;
        float3 c = cell + n*3.00 + across*4.0;
        float first = tex3Dlod(occupancy,float4(a*eyeCell.w,0)).r;
        float second = tex3Dlod(occupancy,float4(b*eyeCell.w,0)).r;
        float third = tex3Dlod(occupancy,float4(c*eyeCell.w,0)).r;
        occ += max(first,max(0.7*second,0.42*third));
    }
    return occ / DIRECTIONS;
}

// Four short taps keep the distant kernel compact even at long draw distances.
float coarseAO(float3 world, float3 normal) {
    float3 cell = coarseEye.xyz + world*coarseEye.w;
    float3 helper = abs(normal.z)<0.95 ? float3(0,0,1) : float3(1,0,0);
    float3 u = normalize(cross(helper,normal));
    float3 v = cross(normal,u);
    float3 centre = (cell + normal*1.55)*coarseScale.x;
    u *= 1.25*coarseScale.x;
    v *= 1.25*coarseScale.x;
    float a = tex3Dlod(coarseField,float4(centre+u,0)).r;
    float b = tex3Dlod(coarseField,float4(centre-u,0)).r;
    float c = tex3Dlod(coarseField,float4(centre+v,0)).r;
    float d = tex3Dlod(coarseField,float4(centre-v,0)).r;
    // A coarse cell can span an entire bush. Only shade receivers
    // supported by solid geometry, not leaves suspended above the ground.
    float support=tex3Dlod(coarseField,float4(cell*coarseScale.x,0)).r;
    return (a+b+c+d)*0.25*smoothstep(0.08,0.44,support);
}

float4 WorldAO(float2 coord : TEXCOORD0) : COLOR0 {
    float2 uv = (floor(coord / pixel.xy) + 0.5) * pixel.xy;
    float3 p = positionAt(uv);
    float3 world = toWorld(p);
    float distanceToHead = length(world + eyeOffset.xyz);
    float stored = min(p.z, 65000.0);
    [branch] if (p.z <= 0 || distanceToHead >= aoFade.y)
        return float4(1,stored,0,1);

    float3 cell = eyeCell.xyz + world / projection.w;
    float3 edge = min(cell, rcp(eyeCell.w) - cell);
    float margin = min(edge.x,min(edge.y,edge.z));
    // Geometry mode has no screen contribution outside the volume.
    [branch] if (aoFade.w==1 && coarseEye.w==0 && margin<=6.0)
        return float4(1,stored,0,1);

    float2 stride = coarseScale.zw;
    float2 jumps;
    float3 dx = tangentAt(uv,p,float2(stride.x,0),jumps.x);
    float3 dy = tangentAt(uv,p,float2(0,stride.y),jumps.y);
    float3 n = cross(dx,dy);
    float n2 = dot(n,n);
    float footprint = p.z*worldZ.w;
    float limit = max(1.0,6.0*p.z*max(abs(ray.z)*stride.x,abs(ray.w)*stride.y));
    float extent2=max(dot(dx,dx),dot(dy,dy))/(limit*limit);
    [branch] if (n2 < 1e-14 || extent2 >= 1.0)
        return float4(1,stored,0,1);
    n *= (dot(n,p)>0 ? -1.0 : 1.0) * rsqrt(n2);

    float occ = 0;
    [branch] if (aoFade.w!=1) occ = contacts(uv,p,n,footprint);

    [branch] if (aoFade.w!=2) {
        float3 wn = normalize(toWorld(n));
        // Radial blend about the stereo midpoint, independent of grid snaps.
        float blend = coarseEye.w>0 ? smoothstep(0.65*coarseScale.y,coarseScale.y,distanceToHead) : 0;
        float geom = 0;
        [branch] if (blend<1 && margin>6.0) {
            float support=tex3Dlod(occupancy,float4(cell*eyeCell.w,0)).r;
            geom = volumeAO(cell,wn)*smoothstep(0.04,0.30,support);
            if (coarseEye.w==0) geom *= smoothstep(6.0,18.0,margin);
        }
        [branch] if (blend>0) geom = lerp(geom,coarseAO(world,wn),blend);
        // Reject disconnected depth on either axis without extra Z taps.
        float continuity=1.0-smoothstep(1.0,2.0,max(jumps.x,jumps.y)/limit);
        occ = max(occ,geom*continuity);
    }
    float fade = saturate((aoFade.y-distanceToHead)/max(aoFade.y-aoFade.x,1e-5));
    float obscurance = min(0.95,min(0.30,0.65*occ) * aoFade.z);
    float confidence=1.0-smoothstep(0.64,1.0,extent2);
    return float4(1.0 - confidence*fade*obscurance,stored,0,1);
}

float depthTolerance(float z) {
    // At low AO resolutions adjacent samples on a slope can differ more
    // than 0.3% in depth. Bound the acceptance at 0.6% for silhouettes.
    return max(z*worldX.w,0.35);
}

float4 BilateralPS(float2 uv : TEXCOORD0) : COLOR0 {
    float2 center = tex2Dlod(field,float4(uv,0,0)).rg;
    [branch] if (center.y<=0 || center.y>=eyeOffset.w)
        return float4(1,center.y,0,1);
    float2 a=tex2Dlod(field,float4(uv-2*axis.xy,0,0)).rg;
    float2 b=tex2Dlod(field,float4(uv-axis.xy,0,0)).rg;
    float2 c=tex2Dlod(field,float4(uv+axis.xy,0,0)).rg;
    float2 d=tex2Dlod(field,float4(uv+2*axis.xy,0,0)).rg;
    float4 values=float4(a.x,b.x,c.x,d.x);
    // A constant footprint has identical output for any depth weights.
    [branch] if (all(values==center.x)) return float4(center,0,1);
    float4 delta=(float4(a.y,b.y,c.y,d.y)-center.y)/depthTolerance(center.y);
    float4 weights=float4(1,4,4,1)*exp2(-delta*delta);
    float sum=6*center.x+dot(weights,values);
    float total=6+dot(weights,float4(1,1,1,1));
    return float4(sum/total,center.y,0,1);
}

// Shared light-space depth maps. The scene depth only identifies the receiver.
// D3D9 rasterises at integer centres. Convert to texture centres before PCF.
sampler2D sunNear : register(s3);
sampler2D sunMid : register(s4);
sampler2D sunFar : register(s5);
float4 sunFade : register(c25);
float4 sunlight : register(c10); // opacity, reciprocal resolution, split distances
float4 nearX : register(c11);
float4 nearY : register(c12);
float4 nearZ : register(c13);
float4 nearBias : register(c14);
float4 midX : register(c15);
float4 midY : register(c16);
float4 midZ : register(c17);
float4 midBias : register(c18);
float4 farX : register(c19);
float4 farY : register(c20);
float4 farZ : register(c21);
float4 farBias : register(c22);

float sunPCF(sampler2D mapZ, float4 p, float4 x, float4 y, float4 z, float4 bias, float slope) {
    float2 uv = float2(dot(p,x),dot(p,y))*float2(0.5,-0.5)+0.5;
    float receiver = dot(p,z)-bias.x-bias.y*slope;
    [branch] if (any(uv<=0) || any(uv>=1) || receiver<=0 || receiver>=1) return 0;
    float2 texel = uv/sunlight.y;
    float2 f = frac(texel);
    float2 baseUV = (floor(texel)+0.5)*sunlight.y;
    float2 stepUV = float2(sunlight.y,0);
    float4 depths;
    depths.x = tex2Dlod(mapZ,float4(baseUV,0,0)).r;
    depths.y = tex2Dlod(mapZ,float4(baseUV+stepUV.xy,0,0)).r;
    depths.z = tex2Dlod(mapZ,float4(baseUV+stepUV.yx,0,0)).r;
    depths.w = tex2Dlod(mapZ,float4(baseUV+stepUV.xx,0,0)).r;
    // A half-texel depth ramp prevents quantisation near the receiver
    // from repeatedly flipping a sample between lit and shadowed.
    float4 shadowed = saturate((receiver.xxxx-depths)*bias.z);
    float shade=lerp(lerp(shadowed.x,shadowed.y,f.x),lerp(shadowed.z,shadowed.w,f.x),f.y);
    // Only the fallback map during a delayed refresh reaches this border.
    float2 edge=min(uv,1.0-uv);
    return shade*saturate((min(edge.x,edge.y)-sunlight.y)*100.0);
}

float sunVisibility(float3 world, float3 plane) {
    float dist = length(world+eyeOffset.xyz);
    float t = dist/max(sunFade.y,1.e-5);
    [branch] if (t>=1) return 1;
    float4 p = float4(world,1);
    // The light basis is common to the cascades within the tracking
    // tolerance. Bound the slope correction on depth discontinuities.
    float ndl=abs(dot(plane,normalize(farZ.xyz)));
    float slope=min(5.0,sqrt(max(0.0,dot(plane,plane)-ndl*ndl))/max(ndl,1e-8));
    float blendA = 1-nearBias.w*(1-smoothstep(sunlight.z-.03,sunlight.z,t));
    float blendB = 1-midBias.w*(1-smoothstep(sunlight.w-.06,sunlight.w,t));
    float shade = 0;
    [branch] if (blendA<1)
        shade = (1-blendA)*sunPCF(sunNear,p,nearX,nearY,nearZ,nearBias,slope);
    [branch] if (blendA>0 && blendB<1)
        shade += blendA*(1-blendB)*sunPCF(sunMid,p,midX,midY,midZ,midBias,slope);
    [branch] if (blendA*blendB>0)
        shade += blendA*blendB*sunPCF(sunFar,p,farX,farY,farZ,farBias,slope);
    float fade = saturate((sunFade.y-dist)/max(sunFade.y-sunFade.x,1.e-5));
    return 1-sunlight.x*shade*fade;
}

// Reconstruct at eye resolution, rejecting samples across depth discontinuities.
float4 CompositePS(float2 uv : TEXCOORD0) : COLOR0 {
    float z = depthAt(uv);
    // Take derivatives in uniform control flow, before the sky/range exit.
    float3 world = toWorld(float3(ray.xy+uv*ray.zw,1)*z);
    float3 plane = cross(ddx(world),ddy(world));
    [branch] if (z <= 0 || z >= max(aoFade.z>0 ? aoFade.y : 0, sunlight.x>0 ? sunFade.y : 0) + length(eyeOffset.xyz)) return 1.0;
    float sun = 1;
    [branch] if (sunlight.x>0) sun = sunVisibility(world,plane);
    [branch] if (aoFade.z==0 || z>=eyeOffset.w) return float4(sun.xxx,1);
    z = min(z,65000.0);
    float2 pos = uv / pixel.zw - 0.5;
    float2 base = floor(pos);
    float2 f = pos - base;
    float2 tc = (base + 0.5) * pixel.zw;
    float2 a = tex2Dlod(field,float4(tc,0,0)).rg;
    float2 b = tex2Dlod(field,float4(tc + float2(pixel.z,0),0,0)).rg;
    float2 c = tex2Dlod(field,float4(tc + float2(0,pixel.w),0,0)).rg;
    float2 d = tex2Dlod(field,float4(tc + pixel.zw,0,0)).rg;
    float4 values = float4(a.x,b.x,c.x,d.x);
    // Fully lit footprints cannot change the shadow result, even if
    // all four depth weights would be rejected at a silhouette.
    [branch] if (all(values == 1.0)) return float4(sun.xxx,1);
    float4 delta = (float4(a.y,b.y,c.y,d.y)-z) / depthTolerance(z);
    float4 weights = float4(1-f.x,f.x,1-f.x,f.x) * float4(1-f.y,1-f.y,f.y,f.y);
    weights *= exp2(-delta*delta);
    float total = dot(weights,float4(1,1,1,1));
    float sum = dot(values,weights);
    // Let unreliable footprints fade continuously instead of toggling
    // between a full contact and white at a single acceptance threshold.
    float visibility = lerp(1.0,sum/max(total,1e-6),smoothstep(0.0,0.006,total));
    return float4(visibility.xxx*sun,1);
}

// Resolve the scaled world to the game's attachments before native-resolution
// passes. Point sampling preserves depth discontinuities and reversed depth.
void ScaleScenePS(float2 uv : TEXCOORD0, out float4 color : COLOR0, out float depth : DEPTH) {
    depth = tex2Dlod(sceneZ,float4(uv,0,0)).r;
    color = tex2Dlod(field,float4(uv,0,0));
}
