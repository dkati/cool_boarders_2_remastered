/* The shaders of video.c (HLSL), compiled when the game starts */
#define LINE(...) #__VA_ARGS__ "\n"

/* ---- drawing the PS1's primitives ---- */
static const char draw_text[] =
LINE(cbuffer C : register(b0) {
    float4 size;     /* x: left edge, y: width, z: height of the picture in VRAM pixels, w: shift */
    float4 from;     /* shown part: x0, y0, x1, y1 as 0-1 of the texture */
    float4 look;     /* x: smooth textures, y: effect, z: lines of the picture */
    float4 texels;   /* size of the shown texture, size of the place on the screen */
    float4 haze;     /* the weather: its colour, how much of the sky it covers */
    float4 fog;      /* from which distance, how fast, at most */
    float4 light;    /* and what it does to the colours: gpu.c has done it, but for powder and shadows; w: the sky is dyed: */
    float4 top;      /* its colour at the top, w: so much of it everywhere */
    float4 low;      /* and down at the mountains, w: so much more by how light the picture is */
};)
LINE(Texture2D<uint> vram : register(t0);)
LINE(Texture2D clothes : register(t2);)      /* the player's own, 128 x 256 points as vram has them, but finer */
LINE(Texture2D hd : register(t3);)           /* an HD picture of the player's in place of the game's (hd_pictures.c) */
LINE(SamplerState sharp : register(s1);)
LINE(struct V {
    float4 pos : POSITION; float4 col : COLOR; float2 uv : TEXCOORD0;   /* pos: x, y, distance, depth */
    uint4 page : TEXCOORD1;  /* texpage, clut, window, flags */
    uint4 edge : TEXCOORD2;  /* smallest u, v, largest u, v */
};)
LINE(struct P {
    float4 pos : SV_Position; float4 col : COLOR; float2 uv : TEXCOORD0;
    nointerpolation uint4 page : TEXCOORD1; nointerpolation uint4 edge : TEXCOORD2;
    float dist : TEXCOORD3;
};)
LINE(P draw_vs(V v) {
    P o;
    float2 at = float2((v.pos.x + size.w - size.x) / size.y * 2 - 1, 1 - (v.pos.y + size.w) / size.z * 2);
    o.pos = float4(at, v.pos.w, 1) * v.pos.z;
    o.col = v.col; o.uv = v.uv; o.page = v.page; o.edge = v.edge; o.dist = v.pos.z;
    return o;
})
LINE(uint fetch(int2 c, P p) {
    c = clamp(c, int2(p.edge.xy & 0xFFFF), int2(p.edge.zw));
    if (p.page.w & 32) return vram.Load(int3(c, 0));
    uint2 mask = uint2(p.page.z, p.page.z >> 5) & 31;
    uint2 off = uint2(p.page.z >> 10, p.page.z >> 15) & 31;
    uint2 t = (uint2(c) & 255 & ~(mask * 8)) | ((off & mask) * 8);
    uint2 at = uint2((p.page.x & 15) * 64, ((p.page.x >> 4) & 1) * 256);
    uint depth = (p.page.x >> 7) & 3;
    if (depth > 1) return vram.Load(int3((at.x + t.x) & 1023, at.y + t.y, 0));
    uint bits = depth ? 8 : 4;
    uint per = 16 / bits;
    uint w = vram.Load(int3((at.x + t.x / per) & 1023, at.y + t.y, 0));
    uint i = (w >> ((t.x % per) * bits)) & ((1u << bits) - 1);
    return vram.Load(int3(((p.page.y & 63) * 16 + i) & 1023, (p.page.y >> 6) & 511, 0));
})
LINE(float3 rgb(uint t) { return float3(t & 31, (t >> 5) & 31, (t >> 10) & 31) / 31.0; })
/* the texture at uv: smooth (between the 4 nearest points) or as one point; its colour and how much of it is there */
LINE(float4 texture_at(float2 uv, P p, bool smooth) {
    if (!smooth) {
        uint t = fetch(int2(floor(uv + 1.0 / 512)), p);
        return float4(rgb(t), t != 0);
    }
    float2 a = uv - 0.5;
    float2 f = frac(a);
    int2 i = int2(floor(a));
    uint t0 = fetch(i, p), t1 = fetch(i + int2(1, 0), p), t2 = fetch(i + int2(0, 1), p), t3 = fetch(i + int2(1, 1), p);
    float4 k = float4((1 - f.x) * (1 - f.y), f.x * (1 - f.y), (1 - f.x) * f.y, f.x * f.y);
    k *= float4(t0 != 0, t1 != 0, t2 != 0, t3 != 0);   /* transparent ones do not count */
    float sum = k.x + k.y + k.z + k.w;
    return float4(sum > 0 ? (rgb(t0) * k.x + rgb(t1) * k.y + rgb(t2) * k.z + rgb(t3) * k.w) / sum : 0, sum);
})
/* Far away a dot of the screen covers several of the texture: 4 of them across it, so that it does not flicker */
LINE(float4 far_texture(float2 uv, float2 dx, float2 dy, P p, bool smooth, inout uint t) {
    float4 s = 0;
    float2 g[4] = {float2(-0.125, -0.375), float2(0.375, -0.125), float2(0.125, 0.375), float2(-0.375, 0.125)};
    [unroll] for (int k = 0; k < 4; k++) {
        float2 u = uv + dx * g[k].x + dy * g[k].y;
        float4 a = texture_at(u, p, smooth);
        s += float4(a.rgb * a.a, a.a);
        if (t == 0) t = fetch(int2(floor(u + 1.0 / 512)), p);
    }
    return float4(s.a > 0 ? s.rgb / s.a : 0, s.a / 4);
})
LINE(struct O { float4 c : SV_Target0; float4 keep : SV_Target1; };)
LINE(O draw_ps(P p) {
    O o;
    uint flags = p.page.w;
    float3 c = p.col.rgb;
    bool semi = (flags & 4) != 0;
    if (flags & 8192) {   /* a flake or a drop: a line with round ends, soft at its edge */
        float r = length(float2(p.uv.x - clamp(p.uv.x, 0, p.page.z / 256.0), p.uv.y));
        float a = p.col.a * (1 - smoothstep(0.35, 1, r));
        o.c = float4(c * a, 0);
        o.keep = 1 - a;
        return o;
    }
    if (flags & 16384) {   /* a board's track: the snow darker and bluer in it, with a light edge where it was pushed aside */
        float v = abs(p.uv.y), far = fog.z * (1 - exp(-max(p.dist - fog.x, 0) * fog.y));
        float groove = 1 - smoothstep(0.45, 0.8, v), edge = smoothstep(0.55, 0.8, v) * (1 - smoothstep(0.8, 1, v));
        float a = p.col.a * (1 - far);
        if (p.uv.x > 0.5) {
            float k = a * (0.8 * groove + 0.35 * edge);
            o.c = float4(c * k, 0);
            o.keep = 1 - k;
        } else {
            o.c = float4(0.07 * edge * a * light.rgb, 0);
            o.keep = float4(1 - a * groove * float3(0.40, 0.31, 0.17), 1);
        }
        return o;
    }
    float2 dx = ddx(p.uv);
    float2 dy = ddy(p.uv);
    float soft = 1, solid = 1;
    if (flags & 1) {
        uint t = fetch(int2(floor(p.uv + 1.0 / 512)), p);
        float3 q;
        if (flags & 512) {   /* an HD picture: its own colours, and its own edges, which may be soft */
            float2 low = float2(p.edge.x & 0xFFFF, p.edge.y);
            float4 f = hd.Sample(sharp, (p.uv - low) / (float2(p.edge.zw) + 1 - low));
            if (f.a < 0.004) discard;
            q = f.rgb / f.a;
            solid = f.a;
            if (t == 0) t = 0x8000; /* outside the old picture's edge: see-through as the picture is drawn */
        } else if (!(flags & 32) && size.w == 0 && max(dot(dx, dx), dot(dy, dy)) > 1) {   /* far away, finer than the PS1 */
            float4 f = far_texture(p.uv, dx, dy, p, look.x != 0, t);
            if (f.a < 0.5) discard;
            q = f.rgb;
        } else if (look.x != 0 && !(flags & 32)) {
            float2 a = p.uv - 0.5;
            int2 i = int2(floor(a));
            float4 f = texture_at(p.uv, p, true);
            if (f.a < 0.5) discard;
            q = f.rgb;
            if (t == 0) {
                uint t0 = fetch(i, p), t1 = fetch(i + int2(1, 0), p), t2 = fetch(i + int2(0, 1), p), t3 = fetch(i + int2(1, 1), p);
                t = t0 ? t0 : t1 ? t1 : t2 ? t2 : t3;
            }
        } else {
            if (t == 0 && !(flags & 32)) discard;
            q = rgb(t);
        }
        if (flags & 64) {
            /* not further than to the middle of the last point, however large the points are from this far */
            float side = 0.0625 * clamp(8 * sqrt(max(dot(dx, dx), dot(dy, dy))), 1, 8);
            float2 a = clamp(p.uv, float2(p.edge.xy & 0xFFFF) + side, float2(p.edge.zw) + 1 - side);
            a.x += float(p.edge.x >> 16) - 1024;
            float2 all = float2(128, 256);
            float4 f = clothes.SampleGrad(sharp, a / all, dx / all, dy / all);
            q = f.rgb + q * (1 - f.a);
        }
        c = flags & 2 ? q : min(q * c * (255.0 / 128), 1);
        semi = semi && (t & 0x8000);
        float2 low = float2(p.edge.x & 0xFFFF, p.edge.y);
        float2 at = (p.uv - low) / (float2(p.edge.zw) + 1 - low);   /* 0-1 across the quad */
        if (flags & 128) {   /* a puff of powder: a round cloud, shaded blue where its picture is dark, with flakes */
            float life = ((flags >> 20) & 15) / 15.0;                /* 1 = new */
            float lum = max(q.r, max(q.g, q.b));
            float r = length((at - float2(0.5, 0.56)) * 2);
            float m = saturate((1 - r) * 1.6 + (lum - 0.4) * 1.3);
            m = m * m * (3 - 2 * m);
            float flake = 0;
            float2 big = abs(ddx(at)) + abs(ddy(at));                  /* of the quad in one pixel */
            for (int k = 0; k < 2; k++) {                             /* large and small flakes */
                float n = k ? 24 : 11;
                float2 g = at * n + ((flags >> 16) & 15) * 3.17 + k * 5.3;
                float h = frac(sin(dot(floor(g), float2(12.9898, 78.233))) * 43758.5453);
                float2 to = (frac(g) - (0.25 + 0.5 * frac(h * float2(7.13, 3.71)))) * (k ? 3.5 : 2.8);
                float px = 1 / max(max(big.x, big.y) * n, 1e-4);      /* pixels across a flake's cell */
                flake = max(flake, step(k ? 0.7 : 0.8, h) * exp(-4 * dot(to, to)) * saturate(2 - px / 28));
            }
            flake *= saturate(1.3 - r);
            c = lerp(float3(0.58, 0.66, 0.84), 1, saturate(lum * 1.5 - 0.15));
            float3 dye = p.col.rgb / max(max(p.col.r, max(p.col.g, p.col.b)), 0.01); /* white, or the prize's colour, */
            float strong = 1 - min(dye.r, min(dye.g, dye.b));                         /* which glows a little in the dark */
            c = min(lerp(c, 1, flake) * dye * lerp(light.rgb, 1, 0.5 * strong), 1);
            soft = saturate(m * 0.9 + flake) * (0.25 + 0.75 * life);
        } else if (flags & 256) {   /* a shadow: blurred, dark in the middle and nothing at the edge */
            float r = length((at - 0.5) * 2);
            soft = r < 1 ? (exp(-3 * r * r) - exp(-3.0)) / (1 - exp(-3.0)) : 0;
            c = 0.68 * light.rgb;
        }
    }
    if ((flags & 4096) && light.w > 0)   /* gpu.c, sky_dye */
        c = min(lerp(top.rgb, low.rgb, flags & 1 ? pow(saturate(p.uv.y / 255), 1.3) : 0) * (top.w + low.w * dot(c, float3(0.299, 0.587, 0.114))), 1);
    if ((flags & 6144) && !(flags & 256)) {   /* the weather's haze; light that is added gets weaker in it */
        float f = flags & 4096 ? haze.w : fog.z * (1 - exp(-max(p.dist - fog.x, 0) * fog.y));
        c = lerp(c, semi && !(flags & 128) && (flags & 24) ? 0 : haze.rgb, f);
    }
    if (PASS == 1 && semi) discard;
    if (PASS == 2 && !semi) discard;
    uint kind = (flags >> 3) & 3;
    o.c = float4(c, 1);
    o.keep = 0;
    if (semi) {
        o.c.rgb *= kind == 0 ? 0.5 : kind == 3 ? 0.25 : 1;
        o.keep = kind == 0 ? 0.5 : 1;
    }
    if (flags & 128) {   /* powder: over what is behind, not added to it, so that it is seen on white snow too */
        o.c.rgb = c * soft;
        o.keep = 1 - soft;
    } else if (flags & 256) {   /* a shadow takes away as much as it is dark */
        o.c.rgb = c * soft;
        o.keep = semi ? (kind == 0 ? 1 - 0.5 * soft : 1) : 1 - soft;
    }
    o.c.rgb *= solid;                        /* the soft edges of an HD picture */
    o.keep = o.keep * solid + (1 - solid);
    o.c.a = (flags & 1024) ? 1 : 0;          /* from the 3D maths: show_ps smooths its edges */
    return o;
});

/* ---- showing the picture ---- */
static const char show_text[] =
LINE(cbuffer C : register(b0) { float4 size; float4 from; float4 look; float4 texels; };)
LINE(Texture2D picture : register(t1);)
LINE(SamplerState blur : register(s0);)
LINE(struct S { float4 pos : SV_Position; float2 at : TEXCOORD0; };)
LINE(S show_vs(uint i : SV_VertexID) {
    S o;
    o.at = float2(i & 1, i >> 1);
    o.pos = float4(o.at.x * 2 - 1, 1 - o.at.y * 2, 0, 1);
    return o;
})
LINE(float4 show_ps(S s) : SV_Target {
    float2 at = s.at;
    float shade = 1;
    if (look.y >= 2) {                           /* a television's glass */
        float2 b = at * 2 - 1;
        b *= 1 + float2(b.y * b.y, b.x * b.x) * float2(0.025, 0.035);
        at = b * 0.5 + 0.5;
        if (any(at < 0) || any(at > 1)) return float4(0, 0, 0, 1);
        float2 e = at * (1 - at) * 4;
        shade = 0.75 + 0.25 * pow(saturate(e.x * e.y * 4), 0.4);
    }
    /* hard pixels with only their edges mixed, so that none looks wider than the next */
    float2 t = lerp(from.xy, from.zw, at) * texels.xy;
    float2 grow = max(texels.zw / ((from.zw - from.xy) * texels.xy), 1);
    float2 m = floor(t - 0.5) + 0.5;
    t = m + saturate((t - m - 0.5) * grow + 0.5);
    float2 side = 0.5 / texels.xy;
    float2 uv = clamp(t / texels.xy, from.xy + side, from.zw - side);
    float3 c = picture.SampleLevel(blur, uv, 0).rgb;
    if (look.w > 0) {                            /* smooth edges (FXAA), only where all around is from the 3D maths */
        float2 r = 1 / texels.xy;
        float4 nw = picture.SampleLevel(blur, uv - r, 0), se = picture.SampleLevel(blur, uv + r, 0);
        float4 ne = picture.SampleLevel(blur, uv + float2(r.x, -r.y), 0), sw = picture.SampleLevel(blur, uv + float2(-r.x, r.y), 0);
        float4 m = picture.SampleLevel(blur, uv, 0);
        if (min(min(m.a, nw.a), min(min(ne.a, sw.a), se.a)) > 0.5) {
            float3 w = float3(0.299, 0.587, 0.114);
            float lnw = dot(nw.rgb, w), lne = dot(ne.rgb, w), lsw = dot(sw.rgb, w), lse = dot(se.rgb, w), lm = dot(m.rgb, w);
            float low = min(lm, min(min(lnw, lne), min(lsw, lse))), high = max(lm, max(max(lnw, lne), max(lsw, lse)));
            float2 dir = float2(-((lnw + lne) - (lsw + lse)), (lnw + lsw) - (lne + lse));
            float reduce = max((lnw + lne + lsw + lse) * (0.25 / 8), 1.0 / 128);
            dir = clamp(dir / (min(abs(dir.x), abs(dir.y)) + reduce), -3, 3) * r;
            float3 a = 0.5 * (picture.SampleLevel(blur, uv + dir * (1.0 / 3 - 0.5), 0).rgb +
                              picture.SampleLevel(blur, uv + dir * (2.0 / 3 - 0.5), 0).rgb);
            float3 b = a * 0.5 + 0.25 * (picture.SampleLevel(blur, uv - dir * 0.5, 0).rgb +
                                         picture.SampleLevel(blur, uv + dir * 0.5, 0).rgb);
            float lb = dot(b, w);
            if (high - low > max(0.2, high / 3))        /* a strong edge, an outline: not the inside of a texture */
                c = lerp(c, lb < low || lb > high ? a : b, 0.5); /* half way: softer steps, still crisp */
        }
    }
    if (look.y >= 1) {
        float beam = 0.5 - 0.5 * cos(at.y * look.z * 6.2831853);
        float light = max(c.r, max(c.g, c.b));
        c *= lerp(0.6, 1.12, lerp(beam, 1, light * 0.35));
    }
    if (look.y >= 2) {                           /* its red, green and blue dots */
        uint k = uint(s.pos.x) % 3;
        c *= float3(k == 0 ? 1.18 : 0.91, k == 1 ? 1.18 : 0.91, k == 2 ? 1.18 : 0.91);
    }
    return float4(saturate(c * shade), 1);
});
