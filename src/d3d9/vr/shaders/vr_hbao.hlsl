// One eye at a time. View space has positive Z forward and Y up.
sampler2D sceneZ : register(s0);
sampler2D field : register(s1);
float4 ray : register(c0);       // left, top, right-left, bottom-top
float4 projection : register(c1); // depth = x + y / z, clear value, cell pitch
float4 pixel : register(c2);     // reciprocal eye size and AO size
sampler3D occupancy : register(s2);
float4 eyeCell : register(c4); // camera in grid cells, reciprocal side
float4 worldX : register(c5);
float4 worldY : register(c6);
float4 worldZ : register(c7);
float4 axis : register(c3);      // bilateral filter direction in UV

#ifndef DIRECTIONS
#define DIRECTIONS 6

#endif

float depthAt(float2 uv) {
    float z = tex2Dlod(sceneZ, float4(uv, 0, 0)).r;
    return z == projection.z ? 60000.0 :
        min(60000.0, abs(projection.y) / max(abs(z - projection.x), 1e-8));
}

float3 positionAt(float2 uv) {
    return float3(ray.xy + uv * ray.zw, 1) * depthAt(uv);
}

// Use the shorter derivative across a silhouette to keep normals on the surface.
float3 tangentAt(float2 uv, float3 p, float2 delta) {
    float3 a = positionAt(uv + delta) - p;
    float3 b = p - positionAt(uv - delta);
    return dot(a,a) < dot(b,b) ? a : b;
}

float3 toWorld(float3 v) {
    return float3(dot(worldX.xyz,v),dot(worldY.xyz,v),dot(worldZ.xyz,v));
}

// The depth buffer identifies the receiver only. All blockers, including
// geometry beyond the eye frustum, come from the same world volume.
float4 WorldAO(float2 coord : TEXCOORD0) : COLOR0 {
    float2 uv = (floor(coord / pixel.xy) + 0.5) * pixel.xy;
    float3 p = positionAt(uv);
    float3 cell = eyeCell.xyz + toWorld(p) / projection.w;
    float3 edge = min(cell, rcp(eyeCell.w) - cell);
    float margin = min(edge.x,min(edge.y,edge.z));
    [branch] if (margin <= 6.0 || p.z >= 60000.0)
        return float4(1,p.z,0,1);

    float3 dx = tangentAt(uv,p,float2(pixel.x,0));
    float3 dy = tangentAt(uv,p,float2(0,pixel.y));
    float3 n = cross(dx,dy);
    float n2 = dot(n,n);
    [branch] if (n2 < 1e-14 || max(dot(dx,dx),dot(dy,dy)) > 1.0)
        return float4(1,p.z,0,1);
    n = toWorld(n * ((dot(n,p)>0 ? -1.0 : 1.0) * rsqrt(n2)));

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
    float fade = smoothstep(6.0,18.0,margin);
    float visibility = 1.0 - fade * min(0.30, occ * (0.65/DIRECTIONS));
    return float4(visibility,p.z,0,1);
}

float compatible(float z, float other) {
    float x = abs(z-other) / clamp(z*0.005, 0.35, 2.0);
    return exp2(-x*x);
}

float4 BilateralPS(float2 uv : TEXCOORD0) : COLOR0 {
    float2 center = tex2Dlod(field,float4(uv,0,0)).rg;
    float sum = center.x * 6.0, total = 6.0;
    [unroll] for (int k = -2; k <= 2; ++k) {
        if (k == 0) continue;
        float2 tap = tex2Dlod(field,float4(uv + k*axis.xy,0,0)).rg;
        float w = (abs(k)==1 ? 4.0 : 1.0) * compatible(center.y,tap.y);
        sum += w*tap.x;
        total += w;
    }
    return float4(sum/total,center.y,0,1);
}

// Reconstruct at eye resolution, rejecting samples across depth discontinuities.
float4 CompositePS(float2 uv : TEXCOORD0) : COLOR0 {
    float z = depthAt(uv);
    [branch] if (z >= 3200.0) return 1.0;
    float2 pos = uv / pixel.zw - 0.5;
    float2 base = floor(pos);
    float2 f = pos - base;
    float sum = 0.0, total = 0.0;
    [unroll] for (int y = 0; y < 2; ++y) {
        [unroll] for (int x = 0; x < 2; ++x) {
            float2 tc = (base + float2(x,y) + 0.5) * pixel.zw;
            float2 a = tex2Dlod(field,float4(tc,0,0)).rg;
            float w = (x ? f.x : 1-f.x) * (y ? f.y : 1-f.y) * compatible(z,a.y);
            sum += a.x*w;
            total += w;
        }
    }
    float visibility = total > 0.001 ? sum/max(total,0.001) : 1.0;
    return float4(visibility.xxx,1);
}
