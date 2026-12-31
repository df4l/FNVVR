// One eye at a time. View space has positive Z forward and Y up.
sampler2D sceneZ : register(s0);
sampler2D field : register(s1);
float4 ray : register(c0);       // left, top, right-left, bottom-top
float4 projection : register(c1); // depth = x + y / z, clear value, radius
float4 pixel : register(c2);     // reciprocal eye size and AO size
float4 axis : register(c3);      // bilateral filter direction in UV

#ifndef DIRECTIONS
#define DIRECTIONS 6
#define STEPS 4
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

float4 Horizon(float2 coord : TEXCOORD0) : COLOR0 {
    float2 uv = (floor(coord / pixel.xy) + 0.5) * pixel.xy;
    float3 p = positionAt(uv);
    float radius = projection.w;
    float2 reach = radius / (p.z * abs(ray.zw));
    [branch] if (p.z >= 3200.0 || reach.x < pixel.x)
        return float4(1, p.z, 0, 1);

    float3 dx = tangentAt(uv, p, float2(pixel.x,0));
    float3 dy = tangentAt(uv, p, float2(0,pixel.y));
    float3 n = cross(dx,dy);
    float3 v = normalize(-p);
    float n2 = dot(n,n);
    [branch] if (n2 < 1e-14) return float4(1,p.z,0,1);
    n *= rsqrt(n2);
    if (dot(n,v) < 0) n = -n;

    // A one-pixel silhouette has no reliable surface normal.
    float footprint = p.z * max(abs(ray.z)*pixel.x, abs(ray.w)*pixel.y);
    float limit = max(4.0*footprint, radius*0.12);
    [branch] if (max(dot(dx,dx),dot(dy,dy)) > limit*limit)
        return float4(1,p.z,0,1);

    // Interleave directions and radial steps across the filter footprint.
    // No frame counter, previous eye texture or history buffer.
    float2 cell = floor(coord / pixel.zw);
    float rotation = frac(dot(cell, float2(0.25, 0.5625)));
    float jitter = frac(dot(cell, float2(0.6875, 0.25)));
    float invRadius2 = 1.0 / (radius*radius);
    float occlusion = 0;
    [loop] for (int i = 0; i < DIRECTIONS; ++i) {
        float phi = (i + rotation) * (6.28318530718 / DIRECTIONS);
        float2 dir = float2(cos(phi), sin(phi));
        float3 lateral = float3(dir,0);
        lateral = normalize(lateral - v * dot(v,lateral));
        // Elevation of the tangent in this view-ray slice, expressed as sine.
        float slope = dot(n,lateral);
        float nv = max(dot(n,v), 0.001);
        float horizon = -slope * rsqrt(nv*nv + slope*slope);
        horizon = min(1.0, horizon + 0.055);
        float2 stride = dir * float2(1,-1) * reach;
        stride *= min(1.0, 0.06 / max(reach.x,reach.y));
        [loop] for (int j = 1; j <= STEPS; ++j) {
            float t = (float(j) - 0.85*jitter) / STEPS;
            float2 q = uv + stride * (t * (0.4 + 0.6*t));
            if (any(q < 0) || any(q >= 1)) break;
            q = (floor(q / pixel.xy) + 0.5) * pixel.xy;
            float3 d = positionAt(q) - p;
            float d2 = dot(d,d);
            // Only a new horizon can hide additional solid angle. A distant
            // object beyond the radius must never block a subsequent sample.
            if (d2 > 1e-6 && d2 < radius*radius) {
                float invD = rsqrt(d2);
                float elevation = dot(d,v) * invD;
                // Snapping a ray to depth texels changes its actual azimuth.
                // Reject coplanar samples even on a steeply tilted wall.
                float facing = saturate((dot(n,d)*invD - 0.045) * 8.0);
                float falloff = saturate(1.0 - d2 * invRadius2);
                float rise = max(elevation - horizon, 0) * facing;
                occlusion += rise * falloff * falloff;
                horizon += rise;
            }
        }
    }
    float fade = (1.0 - smoothstep(2200.0, 3200.0, p.z))
               * smoothstep(1.0, 4.0, radius / footprint);
    // Forward lighting is already present. Preserve the direct light floor.
    float obscurance = min(0.32, (0.85 / DIRECTIONS) * occlusion);
    return float4(1.0 - fade * obscurance, p.z, 0, 1);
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
