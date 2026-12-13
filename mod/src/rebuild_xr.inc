// Death Stranding VR. Copyright (c) 2026 scubasteve2365. MIT licence.
// Rebuilt Stereo (RESTEREO_PLAN.md), after Rift Apart VR's rebuild.inc (same author, MIT; RiftApartVR src/rebuild.inc, its
// "Splat", "SplatOwn", "TryOwn", "TryOther" and source order 1).
// Included by xr.cpp before XrSubmitFrame. Runs on the slot's command list on the game's queue, after the eye pictures are in
// the slot. main.cpp hands in the eye cameras (every tick, by pose serial) and the per-eye depth copies (rebuild.inc, step 3).
//
// Step 4 (build 180, measured): one eye rebuilt from the drawn eye only. Forward splat of the drawn eye's depth into the other
// eye's view with InterlockedMax (key = 1 / view depth, the nearest wins), 3x3 crack close from the far side, then each output
// pixel looks its depth up in the drawn eye and takes the drawn eye's colour where the depths agree (within 7 %).
// Step 5 (build 181): the eye not drawn is rebuilt first from its OWN last picture and depth (one tick old), moved to its
// camera for this tick; the drawn eye only where its own picture has nothing that agrees, or where the drawn eye sees
// something clearly nearer (something that came in front). Last resort: its own last picture at the same place. Things that
// move are not moved on yet (step 6).
// Step 6 (build 182): moving things and edges, as Rift Apart 1.03 to 1.06. The own picture's texels are moved on by the
// object part of the game's motion vectors (the camera part taken out through the picture's previous camera); things that
// move by themselves, and a band of texels around them, come from the drawn eye (it has their pose now); each output pixel
// picks the best of the four nearest depth texels (edges follow the picture, not steps of 1.5 output pixels); places neither
// picture sees take the nearest background of the own picture (ring search). All behind `rbopt` (lab), each on by default.
// Build 187 (REBUILT_STEREO.md, reference 2.22): every colour fetch checked against its source depth both ways (`rbopt
// twoway <factor>`, 0 = old one-way check); sky (far depth) valid only where the source shows sky too and fetched at the
// nearest pixel (`rbopt sky`); places neither picture confirms filled by an 8-direction walk to the first valid texel, the
// nearest thing found left out, the closest of the rest stretched over the gap, reach from the eye geometry (`rbopt gap`,
// RBGAP line); source tint (`rbopt viz 1`); rebuild GPU time by timestamps (RBTIME); alternate eye source shares (RBALT).
// Step 7 (build 183): DLSS in alternate eye. Each eye's own DLSS feature (step 1) is evaluated only on the tick that eye is
// drawn, so its history is two ticks old, but the game's motion vectors point to the view drawn one tick before (the other
// eye). MvFix rebuilds them on the game's list right before that eye's DLSS: camera part to the eye's own camera two ticks
// before (from depth and the eye cameras), plus the object part (game vector minus the game's camera part) times `rbopt obj`
// (2: objects' vectors span one tick, as Rift Apart measured; check here). Lab `rbmvfix 1` (alternate eye), 2 = check only:
// in native, how well the camera part from our cameras matches the game's own vectors (RBMV line).
//
// Lab only. Nothing here runs unless `rbtest` is not 0 or `rbalt` is 1. Native stereo is untouched with both at 0.
// Native (both eyes drawn, so the rebuild can be scored against the real eye on the GPU):
//   rbtest 1 step 4, score only; 2 also show it in place of the real eye (holes magenta).
//   rbtest 3 step 5, score only (the eye's own picture is the real one from the frame before); 4 also show it.
// Alternate eye (lab `alteye 1`): rbalt 1 sends the eye not drawn rebuilt by step 5 instead of its held picture. No score
// (there is no real eye to compare with). Counted in the RBALT log line.

namespace rbx {

struct Cam { double pos[3]; float R[3], F[3], U[3]; float n, f, tl, tr, tu, td; uint64_t serial; };
static const int kRing = 16;
static Cam g_cams[kRing][2];
static std::mutex g_camLock;

static ID3D12Resource* g_depth[2] = {};
static uint32_t g_offX[2] = {}, g_mapW = 0, g_mapH = 0;
static std::atomic<int> g_test{0}, g_src{0}, g_lag{0}, g_farMode{1}, g_alt{0};
static std::atomic<float> g_tol{0.93f}, g_nearer{1.07f};
static ID3D12Resource* g_mv[2] = {};
static float g_mvScale[2] = {};   // the game's DLSS motion vector scale (to render pixels of the whole two-eye picture)
// Step 6 options (lab `rbopt <name> <value>`).
static std::atomic<int> g_optMove{1}, g_optEdge{1}, g_optBand{2}, g_optBack{8}, g_optPrevOther{1};
static std::atomic<float> g_optMovingFrom{0.003f}, g_optMvX{0.5f}, g_optMvY{1.0f}, g_optTicks{1.0f};
// Build 187 options (REBUILT_STEREO.md 2.22): twoway factor (0 off), sky nearest fetch, gap walk, source tint.
static std::atomic<float> g_optTwoWay{1.075f};
static std::atomic<int> g_optSky{1}, g_optGap{1}, g_optViz{0};
static float g_gapReach = 0, g_gapFocal = 0, g_gapEyeDist = 0, g_gapMin = 1e9f, g_gapMax = 0;
static uint64_t g_lastGapLogMs = 0;
// GPU timestamps around each rebuild (RBTIME), one pair per slot or vector set; read when that slot comes round again.
static ID3D12QueryHeap* g_tsHeap;
static ID3D12Resource* g_tsRead;
static uint64_t* g_tsMapped;
static bool g_tsUsed[16] = {};
static double g_tsFreq = 0, g_tsSum[2] = {}, g_tsMax[2] = {};
static uint64_t g_tsN[2] = {}, g_lastTsLogMs = 0;
// Alternate eye source shares (RBALT), read from the stats slot of a run kStatSlots/2 runs ago.
static uint64_t s_alt[16] = {}, s_altN = 0;

static ID3D12RootSignature* g_root;
static ID3D12PipelineState* g_psoClear, *g_psoSplat, *g_psoResolve, *g_psoSplatOwn, *g_psoResolveOwn, *g_psoSplatOwnMove, *g_psoMvFix;
static ID3D12DescriptorHeap* g_heap;
static UINT g_inc;
static bool g_failed = false;
static ID3D12Resource* g_map, *g_ownMap, *g_ownMove, *g_out, *g_stats, *g_read, *g_cb;
static uint8_t* g_cbMapped;
static uint32_t* g_readMapped, *g_read2Mapped;
static ID3D12Resource* g_read2, *g_stats2, *g_fixMv;
static int g_mvFix = 0;
static std::atomic<float> g_optObj{2.0f};
static uint64_t g_mvRuns = 0, s_mv[8] = {}, s_mvN = 0, g_lastMvLogMs = 0, c_mvNoCam = 0;
static int g_outW = 0, g_outH = 0;
// Native step 5 scoring: the scored eye's own picture, depth and camera from the frame before.
static ID3D12Resource* g_hist, *g_histDepth, *g_histMv;
static Cam g_histCam{}, g_histPrevCam{};
static bool g_histPrevValid = false;
static uint32_t g_histOffX = 0;
static bool g_histValid = false;
static const int kDescPerSlot = 12, kMvSets = 4, kStatSlots = 8, kStatWords = 16, kCbStride = 512;
static uint64_t g_frame = 0;
static uint64_t c_frames = 0, c_noCam = 0, c_noDepth = 0, c_camAge = 0, c_noHist = 0, c_noMotion = 0;
static uint64_t c_altRuns = 0, c_altNoCam = 0, c_altNoHeld = 0;
static uint64_t s_sum[kStatWords] = {}, s_n = 0;
static uint64_t g_lastLogMs = 0, g_lastAltLogMs = 0;

struct Cb {
    float sOff[4];                 // drawn eye position minus rebuilt eye position; w: drawn eye's x offset in its depth
    float sR[4], sU[4], sF[4];
    float dR[4], dU[4], dF[4];
    float hOff[4];                 // own held picture's eye position minus rebuilt eye position; w: its x offset in its depth
    float hR[4], hU[4], hF[4];
    float sTan[4], dTan[4], hTan[4];
    float dp[4];                   // near, far (0 infinite), map width, map height
    float misc[4];                 // depth agreement, stats slot, show holes magenta, score against the real eye
    float misc2[4];                // nearer factor for the drawn eye over the own picture
    float pOff[4];                 // the own picture's previous camera (its motion vectors point there) minus rebuilt eye; w: mv x offset
    float pR[4], pU[4], pF[4];
    float pTan[4];
    float motion[4];               // motion vector to own-eye uv x, y; ticks ahead over the vectors' interval; on
    float fill[4];                 // background stretch radius (0 off); band texels; moving-from (movement / distance / tick, 0 off); edge pick
    float opt3[4];                 // build 187: source tint; gap walk (0 old rings); sky nearest-pixel fetch; gap reach in texels
};

static const char kHlsl[] = R"(
cbuffer C : register(b0) {
    float4 sOff, sR, sU, sF;
    float4 dR, dU, dF;
    float4 hOff, hR, hU, hF;
    float4 sTan, dTan, hTan;
    float4 dp;
    float4 misc;
    float4 misc2;
    float4 pOff, pR, pU, pF, pTan;
    float4 motion;
    float4 fill;
    float4 opt3;
};
Texture2D<float4> srcColor : register(t0);
Texture2D<float4> realColor : register(t1);
Texture2D<float>  srcDepth : register(t2);
Texture2D<float4> histColor : register(t3);
Texture2D<float>  heldDepth : register(t4);
Texture2D<float2> heldMv : register(t5);
RWTexture2D<uint>   map : register(u0);
RWTexture2D<float4> outColor : register(u1);
RWByteAddressBuffer stats : register(u2);
RWTexture2D<uint>   ownMap : register(u3);
RWTexture2D<float4> ownMove : register(u4);
RWTexture2D<float2> outMv : register(u5);
SamplerState lin : register(s0);

float ViewZ(float d) {
    d = max(d, 0.0000001);
    return dp.y > 0 ? dp.x * dp.y / (d * (dp.y - dp.x) + dp.x) : dp.x / d;
}
float3 Ray(float2 uv, float4 t) { return float3(lerp(t.x, t.y, uv.x), lerp(t.z, t.w, uv.y), 1); }
float3 ToWorld(float3 v, float4 r, float4 u, float4 f) { return r.xyz * v.x + u.xyz * v.y + f.xyz * v.z; }
float3 ToView(float3 w, float4 r, float4 u, float4 f) { return float3(dot(w, r.xyz), dot(w, u.xyz), dot(w, f.xyz)); }
float2 ToUv(float3 v, float4 t) { float2 q = v.xy / v.z; return float2((q.x - t.x) / (t.y - t.x), (q.y - t.z) / (t.w - t.z)); }
float Diff(float3 a, float3 b) { return max(max(abs(a.r - b.r), abs(a.g - b.g)), abs(a.b - b.b)) * 255; }
bool IsSky(float z) { return dp.y > 0 ? z >= dp.y * 0.98 : z > 100000; }
// Colour of a picture at uv: bilinear, or the nearest pixel for sky (keeps the game's sky dither, REBUILT_STEREO.md "Sky").
float4 Fetch(bool own, float2 s, bool sky) {
    if (sky && opt3.z >= 0.5) {
        uint w, h;
        if (own) { histColor.GetDimensions(w, h); return histColor[min(uint2(s * float2(w, h)), uint2(w - 1, h - 1))]; }
        srcColor.GetDimensions(w, h);
        return srcColor[min(uint2(s * float2(w, h)), uint2(w - 1, h - 1))];
    }
    return own ? histColor.SampleLevel(lin, s, 0) : srcColor.SampleLevel(lin, s, 0);
}

[numthreads(16, 16, 1)] void Clear(uint3 id : SV_DispatchThreadID) {
    if (id.x < (uint)dp.z && id.y < (uint)dp.w) { map[id.xy] = 0; ownMap[id.xy] = 0; ownMove[id.xy] = 0; }
    if (id.x < 16 && id.y == 0) stats.Store((uint)misc.y * 64 + id.x * 4, 0);
}

// A depth texel of a picture (its eye at off, axes r u f, tangents t, depth x offset off.w) into the rebuilt eye's view.
// A texel of the own picture: how far it moved by itself since that picture (step 6). The motion vector gives where it was in
// the picture before (the previous camera); the same depth from that camera gives where it was in the world; for a still
// thing that is the same point, so only things that move get a movement. w is relative to the rebuilt eye.
float3 OwnMove(uint2 id, float2 uv, float3 w) {
    if (motion.w < 0.5) return 0;
    float2 prevUv = uv + heldMv[uint2(id.x + (uint)pOff.w, id.y)] * motion.xy;
    float3 ep = ToView(w - pOff.xyz, pR, pU, pF);
    if (ep.z <= 0.001) return 0;
    float3 was = pOff.xyz + ToWorld(Ray(prevUv, pTan) * ep.z, pR, pU, pF);
    float3 m = (w - was) * motion.z;
    return length(m) < 50 ? m : 0;
}
bool Project(uint2 id, Texture2D<float> depth, float4 off, float4 r, float4 u, float4 f, float4 t, bool own, out uint2 at, out uint key, out float3 move) {
    uint2 size = uint2(dp.z, dp.w);
    at = 0; key = 0; move = 0;
    if (id.x >= size.x || id.y >= size.y) return false;
    float z = ViewZ(depth[uint2(id.x + (uint)off.w, id.y)]);
    float2 uv = (id.xy + 0.5) / size;
    float3 w = off.xyz + ToWorld(Ray(uv, t) * z, r, u, f);
    if (own) { move = OwnMove(id, uv, w); w += move; }
    float3 v = ToView(w, dR, dU, dF);
    if (v.z <= 0.001) return false;
    float2 q = ToUv(v, dTan);
    if (any(q < 0) || any(q >= 1)) return false;
    at = uint2(q * size);
    key = asuint(1.0 / v.z);
    return true;
}
[numthreads(16, 16, 1)] void Splat(uint3 id : SV_DispatchThreadID) {
    uint2 at; uint key, old; float3 move;
    if (Project(id.xy, srcDepth, sOff, sR, sU, sF, sTan, false, at, key, move)) InterlockedMax(map[at], key, old);
}
[numthreads(16, 16, 1)] void SplatOwn(uint3 id : SV_DispatchThreadID) {
    uint2 at; uint key, old; float3 move;
    if (Project(id.xy, heldDepth, hOff, hR, hU, hF, hTan, true, at, key, move)) InterlockedMax(ownMap[at], key, old);
}
// Second pass: the texel that won each place leaves its movement there, so the resolve can find where it came from.
[numthreads(16, 16, 1)] void SplatOwnMove(uint3 id : SV_DispatchThreadID) {
    uint2 at; uint key; float3 move;
    if (Project(id.xy, heldDepth, hOff, hR, hU, hF, hTan, true, at, key, move) && ownMap[at] == key) ownMove[at] = float4(move, 1);
}

// The key at a place, with cracks closed from the farthest neighbour (the background side of an outline).
uint KeyAt(uint k0, int2 at, int2 size, bool own, out int2 from) {
    from = at;
    if (k0 != 0) return k0;
    uint k = 0;
    for (int y = -1; y <= 1; ++y) for (int x = -1; x <= 1; ++x) {
        int2 p = clamp(at + int2(x, y), int2(0, 0), size - 1);
        uint q = own ? ownMap[p] : map[p];
        if (q != 0 && (k == 0 || q < k)) { k = q; from = p; }
    }
    return k;
}
// A depth guess for this output pixel, looked up in a picture: true when that picture's depth agrees there.
// Returns how well that picture's depth agrees (smaller is better), 1e9 when it does not. own: moved back by the movement
// left at q (step 6).
float TryM(uint key, float3 ray, int2 size, bool own, int2 q, float4 off, float4 r, float4 u, float4 f, float4 t, out float4 c) {
    c = 0;
    if (key == 0) return 1e9;
    float z = 1.0 / asfloat(key);
    float3 p = ToWorld(ray * z, dR, dU, dF) - off.xyz;
    if (own) p -= ownMove[q].xyz;
    float3 v = ToView(p, r, u, f);
    float2 s = ToUv(v, t);
    if (!(v.z > 0 && all(s >= 0) && all(s <= 1))) return 1e9;
    int2 ds = clamp(int2(s * size), int2(0, 0), size - 1);
    uint2 dt = uint2(ds.x + (int)off.w, ds.y);
    float seen = ViewZ(own ? heldDepth[dt] : srcDepth[dt]);
    // Build 187: both ways. Nearer in the source = hidden there; farther = the guess is not on a surface the source saw
    // (REBUILT_STEREO.md "Check every colour fetch ... both directions"). misc2.y 0 = the old one-way check. Sky only where
    // the source shows sky too.
    bool sky = misc2.y > 0 && IsSky(v.z);
    if (sky) { if (!IsSky(seen)) return 1e9; }
    else {
        if (!(seen > v.z * misc.x)) return 1e9;
        if (misc2.y > 0 && !(seen < v.z * misc2.y)) return 1e9;
    }
    c = Fetch(own, s, sky);
    return abs(seen - v.z) / v.z;
}
bool Try(uint key, float3 ray, int2 size, bool own, int2 q, float4 off, float4 r, float4 u, float4 f, float4 t, out float4 c) {
    return TryM(key, ray, size, own, q, off, r, u, f, t, c) < 1e8;
}

groupshared uint gs[16];
void Count(uint slot, uint n) { uint o; InterlockedAdd(gs[slot], n, o); }
void Flush(uint gi) {
    GroupMemoryBarrierWithGroupSync();
    if (gi < 16 && gs[gi] != 0) { uint o; stats.InterlockedAdd((uint)misc.y * 64 + gi * 4, gs[gi], o); }
}

// Step 4. Stats: 0 rebuilt, 1 holes, 2 hidden in the drawn eye, 3 >8, 4 >32, 5 sum of levels (rebuilt pixels), 6 plain copy >8.
[numthreads(16, 16, 1)] void Resolve(uint3 id : SV_DispatchThreadID, uint gi : SV_GroupIndex) {
    if (gi < 16) gs[gi] = 0;
    GroupMemoryBarrierWithGroupSync();
    uint w, h;
    outColor.GetDimensions(w, h);
    if (id.x < w && id.y < h) {
        float2 uv = (id.xy + 0.5) / float2(w, h);
        int2 size = int2(dp.z, dp.w);
        int2 at = clamp(int2(uv * size), int2(0, 0), size - 1);
        int2 kAt;
        uint key = KeyAt(map[at], at, size, false, kAt);
        float4 real = realColor[id.xy];
        float4 hole = misc.z >= 0.5 ? float4(1, 0, 1, 1) : float4(0, 0, 0, 1);
        float4 c = hole;
        uint kind = 1;
        if (key != 0) kind = Try(key, Ray(uv, dTan), size, false, kAt, sOff, sR, sU, sF, sTan, c) ? 0 : 2;
        if (kind != 0) c = hole;
        outColor[id.xy] = c;
        if (Diff(srcColor.SampleLevel(lin, uv, 0).rgb, real.rgb) > 8) Count(6, 1);
        if (kind != 0) Count(kind, 1);
        else {
            float d = Diff(c.rgb, real.rgb);
            Count(0, 1);
            if (d > 8) Count(3, 1);
            if (d > 32) Count(4, 1);
            Count(5, (uint)d);
        }
    }
    Flush(gi);
}
)"  // split: MSVC caps one string literal piece at 16 KB
R"(
// Build 187 gap fill (REBUILT_STEREO.md "A pixel with no valid source"): walk out in 8 directions to the first depth texel whose
// own output pixel has a confirmed source (own picture first, then the drawn eye). Of what is found, leave out the nearest
// (the outline that uncovered this place) and stretch the colour of the closest of the rest over the gap. Steps of 1 texel to
// 8, then 2 to 32, then 4, up to opt3.w (from the eye geometry, set on the CPU). False when nothing valid is in reach.
bool GapWalk(int2 at, int2 size, out float4 c) {
    c = 0;
    float zs[8], ds[8];
    float4 cs[8];
    int n = 0;
    int reach = (int)opt3.w;
    [loop] for (int k = 0; k < 8; ++k) {
        int2 d = int2(k == 0 || k == 1 || k == 7 ? 1 : k == 3 || k == 4 || k == 5 ? -1 : 0,
                      k == 1 || k == 2 || k == 3 ? 1 : k == 5 || k == 6 || k == 7 ? -1 : 0);
        zs[k] = 0; ds[k] = 1e9; cs[k] = 0;
        [loop] for (int st = 1; st <= reach; st += st < 8 ? 1 : st < 32 ? 2 : 4) {
            int2 q = at + d * st;
            if (any(q < 0) || any(q >= size)) break;
            uint ko = ownMap[q], kd = map[q];
            if (ko == 0 && kd == 0) continue;
            float3 rq = Ray((q + 0.5) / float2(size), dTan);
            float4 cc;
            if (ko != 0 && TryM(ko, rq, size, true, q, hOff, hR, hU, hF, hTan, cc) < 1e8) { zs[k] = 1.0 / asfloat(ko); }
            else if (kd != 0 && TryM(kd, rq, size, false, q, sOff, sR, sU, sF, sTan, cc) < 1e8) { zs[k] = 1.0 / asfloat(kd); }
            else continue;
            ds[k] = length(float2(d * st));
            cs[k] = cc;
            ++n;
            break;
        }
    }
    if (n < 2) return false;
    // HLSL does not short-circuit ||: keep the values, never index with -1.
    int nearest = -1; float nz = 3.0e38;
    for (int a = 0; a < 8; ++a) if (zs[a] > 0 && zs[a] < nz) { nz = zs[a]; nearest = a; }
    int best = -1; float bd = 3.0e38;
    for (int b = 0; b < 8; ++b) if (b != nearest && zs[b] > 0 && ds[b] < bd) { bd = ds[b]; best = b; }
    if (best < 0) return false;
    c = cs[best];
    return true;
}
float4 Tint(float4 c, float3 t) { return float4(lerp(c.rgb, t, 0.5), c.a); }

// Step 5 and 6. Stats: 0 from the own picture, 1 from the drawn eye, 2 last resort (background stretch included), 3 >8 (all
// pixels), 4 >32, 5 sum of levels, 6 from the drawn eye because moving, 7 own last picture as is >8. Scores only when misc.w
// is set (native). Build 187: 8 gap walk (not in 2), 9 sky, 10 from the drawn eye because nearer.
[numthreads(16, 16, 1)] void ResolveOwn(uint3 id : SV_DispatchThreadID, uint gi : SV_GroupIndex) {
    if (gi < 16) gs[gi] = 0;
    GroupMemoryBarrierWithGroupSync();
    uint w, h;
    outColor.GetDimensions(w, h);
    if (id.x < w && id.y < h) {
        float2 uv = (id.xy + 0.5) / float2(w, h);
        int2 size = int2(dp.z, dp.w);
        int2 at = clamp(int2(uv * size), int2(0, 0), size - 1);
        int2 coAt, cdAt;
        uint ko = KeyAt(ownMap[at], at, size, true, coAt), kd = KeyAt(map[at], at, size, false, cdAt);
        float3 ray = Ray(uv, dTan);
        float4 own, other;
        bool ownOk = Try(ko, ray, size, true, coAt, hOff, hR, hU, hF, hTan, own);
        bool otherOk = Try(kd, ray, size, false, cdAt, sOff, sR, sU, sF, sTan, other);
        if (fill.w >= 0.5) {
            // Edges: depth maps are at render size, the output 1.5 times that. Try the four texels around this pixel and keep
            // the one whose surface its picture agrees with best, so outlines follow the picture (Rift Apart 1.05).
            float2 fp = uv * size - 0.5;
            int2 b0 = int2(floor(fp));
            float bo = 1e9, bd = 1e9;
            for (int k = 0; k < 4; ++k) {
                int2 q = clamp(b0 + int2(k & 1, k >> 1), int2(0, 0), size - 1);
                float4 cc;
                uint o = ownMap[q];
                float m = TryM(o, ray, size, true, q, hOff, hR, hU, hF, hTan, cc);
                if (m < bo) { bo = m; own = cc; ko = o; coAt = q; }
                uint t = map[q];
                m = TryM(t, ray, size, false, q, sOff, sR, sU, sF, sTan, cc);
                if (m < bd) { bd = m; other = cc; kd = t; }
            }
            if (bo < 1e8) ownOk = true;
            if (bd < 1e8) otherOk = true;
        }
        // The drawn eye wins where it sees something clearly nearer than the own picture's surface there.
        bool nearer = otherOk && ownOk && ko != 0 && kd != 0 && asfloat(kd) > asfloat(ko) * misc2.x;
        // Step 6: things that move by themselves come from the drawn eye (it has their pose now) where both see the same
        // surface, and a band of texels around them (the own picture's soft outline of them). Rift Apart 1.03 and 1.06.
        bool moving = false;
        if (fill.z > 0 && otherOk && ko != 0 && kd != 0) {
            float zo = 1.0 / asfloat(ko);
            bool same = asfloat(kd) < asfloat(ko) * 1.1 && asfloat(kd) * 1.1 > asfloat(ko);
            moving = same && length(ownMove[coAt].xyz) > fill.z * zo;
            int r = (int)fill.y;
            for (int y = -r; y <= r && !moving; ++y) for (int x = -r; x <= r && !moving; ++x) {
                int2 q = clamp(coAt + int2(x, y), int2(0, 0), size - 1);
                uint o = ownMap[q];
                if (o != 0 && length(ownMove[q].xyz) > fill.z / asfloat(o)) moving = true;
            }
        }
        float4 c;
        uint kind;
        if (otherOk && (nearer || moving)) { c = other; kind = 1; }
        else if (ownOk) { c = own; kind = 0; }
        else if (otherOk) { c = other; kind = 1; }
        else {
            kind = 2;
            c = misc.z >= 0.5 ? float4(1, 0, 1, 1) : histColor.SampleLevel(lin, uv, 0);
            float4 gc;
            if (opt3.y >= 0.5 && misc.z < 0.5) { if (GapWalk(at, size, gc)) { c = gc; kind = 4; } }
            else if (fill.x >= 1 && misc.z < 0.5) {
                // Seen by neither picture (uncovered behind something that moved): the nearest background of the own picture,
                // looked up as if it were here. Rings of 2, 4, ... texels, farthest surface wins.
                uint bk = 0;
                int2 bAt = at;
                for (int ring = 2; ring <= (int)fill.x && bk == 0; ring += 2)
                    for (int k = 0; k < 8; ++k) {
                        int2 d = int2(k == 0 || k == 1 || k == 7 ? ring : k == 3 || k == 4 || k == 5 ? -ring : 0,
                                      k == 1 || k == 2 || k == 3 ? ring : k == 5 || k == 6 || k == 7 ? -ring : 0);
                        int2 q = clamp(at + d, int2(0, 0), size - 1);
                        uint o = ownMap[q];
                        if (o != 0 && (bk == 0 || o < bk)) { bk = o; bAt = q; }
                    }
                if (bk != 0) {
                    float3 p = ToWorld(ray / asfloat(bk), dR, dU, dF) - hOff.xyz - ownMove[bAt].xyz;
                    float3 v = ToView(p, hR, hU, hF);
                    float2 s2 = ToUv(v, hTan);
                    if (v.z > 0 && all(s2 >= 0) && all(s2 <= 1)) { c = histColor.SampleLevel(lin, s2, 0); kind = 3; }
                }
            }
        }
        const bool skyPx = (kind == 0 && ko != 0 && IsSky(1.0 / asfloat(ko))) || (kind == 1 && kd != 0 && IsSky(1.0 / asfloat(kd)));
        if (opt3.x >= 0.5) {
            // Source tint (lab rbopt viz 1): own picture as is, drawn eye because moving red, because nearer green, other drawn
            // eye cyan, sky blue, gap walk yellow, old ring stretch orange, last resort magenta.
            if (skyPx) c = Tint(c, float3(0, 0, 1));
            else if (kind == 1) c = Tint(c, moving ? float3(1, 0, 0) : nearer ? float3(0, 1, 0) : float3(0, 1, 1));
            else if (kind == 4) c = Tint(c, float3(1, 1, 0));
            else if (kind == 3) c = Tint(c, float3(1, 0.5, 0));
            else if (kind == 2) c = Tint(c, float3(1, 0, 1));
        }
        outColor[id.xy] = c;
        Count(kind == 3 ? 2 : kind == 4 ? 8 : kind, 1);
        if (kind == 1 && moving) Count(6, 1);
        if (kind == 1 && nearer && !moving) Count(10, 1);
        if (skyPx) Count(9, 1);
        if (misc.w >= 0.5) {
            float4 real = realColor[id.xy];
            float d = Diff(c.rgb, real.rgb);
            if (d > 8) Count(3, 1);
            if (d > 32) Count(4, 1);
            Count(5, (uint)d);
            if (Diff(histColor.SampleLevel(lin, uv, 0).rgb, real.rgb) > 8) Count(7, 1);
        }
    }
    Flush(gi);
}

// Step 7. Drawn eye = d (current camera); s = the camera the game's vectors point to; h = the eye's own camera two ticks back.
// motion.xy: vector to uv; motion.z: object factor. sOff.w: x offset of this eye in the depth and vectors. misc.w: write.
// Stats: 0 texels, 1 sum |game - our camera part| (1/16 px), 2 count of that > 0.5 px, 3 sum |object part| (1/16 px),
// 4 sum |new - game| (1/16 px).
float2 CamMv(float3 w, float2 uv, float4 off, float4 r, float4 u, float4 f, float4 t, out bool ok) {
    float3 v = ToView(w - off.xyz, r, u, f);
    ok = v.z > 0.001;
    if (!ok) return 0;
    return (ToUv(v, t) - uv) / motion.xy;
}
float Px(float2 m) { return length(m * motion.xy * dp.zw); }
[numthreads(16, 16, 1)] void MvFix(uint3 id : SV_DispatchThreadID, uint gi : SV_GroupIndex) {
    if (gi < 16) gs[gi] = 0;
    GroupMemoryBarrierWithGroupSync();
    if (id.x < (uint)dp.z && id.y < (uint)dp.w) {
        uint2 at = uint2(id.x + (uint)sOff.w, id.y);
        float z = ViewZ(srcDepth[at]);
        float2 uv = (id.xy + 0.5) / dp.zw;
        float3 w = ToWorld(Ray(uv, dTan) * z, dR, dU, dF);
        float2 m = heldMv[at];
        bool okG, okO;
        float2 camG = CamMv(w, uv, sOff, sR, sU, sF, sTan, okG);
        float2 camO = CamMv(w, uv, hOff, hR, hU, hF, hTan, okO);
        float2 obj = okG ? m - camG : 0;
        float2 o = okO ? camO + motion.z * obj : m;
        if (misc.w >= 0.5) outMv[at] = o;
        Count(0, 1);
        float e = Px(m - camG);
        Count(1, (uint)min(e * 16, 65535));
        if (e > 0.5) Count(2, 1);
        Count(3, (uint)min(Px(obj) * 16, 65535));
        Count(4, (uint)min(Px(o - m) * 16, 65535));
    }
    Flush(gi);
}
)";

static bool Pipelines() {
    if (g_root) return true;
    if (g_failed) return false;
    g_failed = true;
    const CompileFn compile = Compiler();
    const HMODULE d12 = GetModuleHandleW(L"d3d12.dll");
    const auto serialize = d12 ? reinterpret_cast<PFN_D3D12_SERIALIZE_ROOT_SIGNATURE>(GetProcAddress(d12, "D3D12SerializeRootSignature")) : nullptr;
    if (!compile || !serialize) { Log("RBTEST no shader compiler"); return false; }
    D3D12_DESCRIPTOR_RANGE r[2]{};
    r[0].RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV; r[0].NumDescriptors = 6; r[0].OffsetInDescriptorsFromTableStart = 0;
    r[1].RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_UAV; r[1].NumDescriptors = 6; r[1].OffsetInDescriptorsFromTableStart = 6;
    D3D12_ROOT_PARAMETER params[2]{};
    params[0].ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV;
    params[1].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
    params[1].DescriptorTable.NumDescriptorRanges = 2;
    params[1].DescriptorTable.pDescriptorRanges = r;
    D3D12_STATIC_SAMPLER_DESC sampler{};
    sampler.Filter = D3D12_FILTER_MIN_MAG_MIP_LINEAR;
    sampler.AddressU = sampler.AddressV = sampler.AddressW = D3D12_TEXTURE_ADDRESS_MODE_CLAMP;
    sampler.MaxLOD = D3D12_FLOAT32_MAX;
    D3D12_ROOT_SIGNATURE_DESC rs{};
    rs.NumParameters = 2; rs.pParameters = params; rs.NumStaticSamplers = 1; rs.pStaticSamplers = &sampler;
    ID3DBlob* blob = nullptr, *err = nullptr;
    if (FAILED(serialize(&rs, D3D_ROOT_SIGNATURE_VERSION_1, &blob, &err)) || FAILED(g_dev->CreateRootSignature(0, blob->GetBufferPointer(), blob->GetBufferSize(), IID_PPV_ARGS(&g_root)))) {
        Log("RBTEST root signature failed");
        g_root = nullptr;
        return false;
    }
    const char* entry[7] = {"Clear", "Splat", "Resolve", "SplatOwn", "ResolveOwn", "SplatOwnMove", "MvFix"};
    ID3D12PipelineState** pso[7] = {&g_psoClear, &g_psoSplat, &g_psoResolve, &g_psoSplatOwn, &g_psoResolveOwn, &g_psoSplatOwnMove, &g_psoMvFix};
    for (int i = 0; i < 7; ++i) {
        ID3DBlob* cs = nullptr, *e = nullptr;
        if (FAILED(compile(kHlsl, sizeof(kHlsl) - 1, "rebuild", nullptr, nullptr, entry[i], "cs_5_0", 0, 0, &cs, &e))) {
            Log("RBTEST shader %s: %s", entry[i], e ? static_cast<const char*>(e->GetBufferPointer()) : "");
            g_root = nullptr;
            return false;
        }
        D3D12_COMPUTE_PIPELINE_STATE_DESC pd{};
        pd.pRootSignature = g_root;
        pd.CS.pShaderBytecode = cs->GetBufferPointer();
        pd.CS.BytecodeLength = cs->GetBufferSize();
        if (FAILED(g_dev->CreateComputePipelineState(&pd, IID_PPV_ARGS(pso[i])))) { Log("RBTEST pipeline %s failed", entry[i]); g_root = nullptr; return false; }
    }
    D3D12_DESCRIPTOR_HEAP_DESC hd{};
    hd.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
    hd.NumDescriptors = (kSlots + kMvSets) * kDescPerSlot;
    hd.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;
    if (FAILED(g_dev->CreateDescriptorHeap(&hd, IID_PPV_ARGS(&g_heap)))) { g_root = nullptr; return false; }
    g_inc = g_dev->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
    D3D12_HEAP_PROPERTIES hp{}; hp.Type = D3D12_HEAP_TYPE_DEFAULT;
    D3D12_RESOURCE_DESC bd{}; bd.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER; bd.Width = kStatSlots * kStatWords * 4; bd.Height = 1;
    bd.DepthOrArraySize = 1; bd.MipLevels = 1; bd.SampleDesc.Count = 1; bd.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
    bd.Flags = D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS;
    if (FAILED(g_dev->CreateCommittedResource(&hp, D3D12_HEAP_FLAG_NONE, &bd, D3D12_RESOURCE_STATE_UNORDERED_ACCESS, nullptr, IID_PPV_ARGS(&g_stats)))) { g_root = nullptr; return false; }
    if (FAILED(g_dev->CreateCommittedResource(&hp, D3D12_HEAP_FLAG_NONE, &bd, D3D12_RESOURCE_STATE_UNORDERED_ACCESS, nullptr, IID_PPV_ARGS(&g_stats2)))) { g_root = nullptr; return false; }
    hp.Type = D3D12_HEAP_TYPE_READBACK; bd.Flags = D3D12_RESOURCE_FLAG_NONE;
    if (FAILED(g_dev->CreateCommittedResource(&hp, D3D12_HEAP_FLAG_NONE, &bd, D3D12_RESOURCE_STATE_COPY_DEST, nullptr, IID_PPV_ARGS(&g_read)))) { g_root = nullptr; return false; }
    D3D12_RANGE rg{0, (SIZE_T)bd.Width};
    if (FAILED(g_read->Map(0, &rg, reinterpret_cast<void**>(&g_readMapped)))) { g_root = nullptr; return false; }
    // Constants: one block per slot (the slot is idle on the GPU when XrSubmitFrame writes it).
    if (FAILED(g_dev->CreateCommittedResource(&hp, D3D12_HEAP_FLAG_NONE, &bd, D3D12_RESOURCE_STATE_COPY_DEST, nullptr, IID_PPV_ARGS(&g_read2)))) { g_root = nullptr; return false; }
    if (FAILED(g_read2->Map(0, &rg, reinterpret_cast<void**>(&g_read2Mapped)))) { g_root = nullptr; return false; }
    hp.Type = D3D12_HEAP_TYPE_UPLOAD; bd.Width = (kSlots + kMvSets) * kCbStride;
    if (FAILED(g_dev->CreateCommittedResource(&hp, D3D12_HEAP_FLAG_NONE, &bd, D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, IID_PPV_ARGS(&g_cb)))) { g_root = nullptr; return false; }
    D3D12_RANGE none{0, 0};
    if (FAILED(g_cb->Map(0, &none, reinterpret_cast<void**>(&g_cbMapped)))) { g_root = nullptr; return false; }
    {
        D3D12_QUERY_HEAP_DESC qd{};
        qd.Type = D3D12_QUERY_HEAP_TYPE_TIMESTAMP;
        qd.Count = 2 * (kSlots + kMvSets);
        D3D12_HEAP_PROPERTIES rp{}; rp.Type = D3D12_HEAP_TYPE_READBACK;
        D3D12_RESOURCE_DESC td = bd; td.Width = 8 * qd.Count; td.Flags = D3D12_RESOURCE_FLAG_NONE;
        UINT64 freq = 0;
        if (g_queue && SUCCEEDED(g_queue->GetTimestampFrequency(&freq)) && freq && SUCCEEDED(g_dev->CreateQueryHeap(&qd, IID_PPV_ARGS(&g_tsHeap))) &&
            SUCCEEDED(g_dev->CreateCommittedResource(&rp, D3D12_HEAP_FLAG_NONE, &td, D3D12_RESOURCE_STATE_COPY_DEST, nullptr, IID_PPV_ARGS(&g_tsRead)))) {
            D3D12_RANGE tr{0, (SIZE_T)td.Width};
            if (FAILED(g_tsRead->Map(0, &tr, reinterpret_cast<void**>(&g_tsMapped)))) g_tsMapped = nullptr;
            g_tsFreq = double(freq);
        }
        if (!g_tsMapped) { g_tsHeap = nullptr; Log("RBTIME timestamps not available (rebuild runs without them)"); }
    }
    g_failed = false;
    Log("RBTEST pipelines ready");
    return true;
}

static void UavBarrier(ID3D12GraphicsCommandList* l) {
    D3D12_RESOURCE_BARRIER b{};
    b.Type = D3D12_RESOURCE_BARRIER_TYPE_UAV;
    l->ResourceBarrier(1, &b);
}

static bool FindCam(int eye, uint64_t serial, Cam& out) {
    std::lock_guard<std::mutex> g(g_camLock);
    const Cam& c = g_cams[serial % kRing][eye];
    if (c.serial != serial) return false;
    out = c;
    return true;
}

static void LogStats() {
    const uint64_t now = GetTickCount64();
    if (now - g_lastLogMs < 5000) return;
    g_lastLogMs = now;
    const int mode = g_test.load();
    const double all = double(s_sum[0] + s_sum[1] + s_sum[2] + s_sum[8]) > 0 ? double(s_sum[0] + s_sum[1] + s_sum[2] + s_sum[8]) : 1.0;
    if (mode <= 2) {
        const double rb = s_sum[0] ? double(s_sum[0]) : 1.0;
        Log("RBTEST mode %d src %d lag %d far %s tol %.2f | frames %llu, scored %llu (no camera %llu, no depth %llu, camera serial not the frame's %llu) | per frame: rebuilt %.2f %%, holes %.2f %%, hidden in drawn eye %.2f %% | rebuilt vs real eye: >8 levels %.2f %%, >32 %.2f %%, mean %.2f levels | drawn eye copied as is vs real: >8 %.2f %%",
            mode, g_src.load(), g_lag.load(), g_farMode.load() ? "camera" : "infinite", g_tol.load(), (unsigned long long)c_frames, (unsigned long long)s_n, (unsigned long long)c_noCam, (unsigned long long)c_noDepth, (unsigned long long)c_camAge,
            100.0 * s_sum[0] / all, 100.0 * s_sum[1] / all, 100.0 * s_sum[2] / all, 100.0 * s_sum[3] / rb, 100.0 * s_sum[4] / rb, double(s_sum[5]) / rb, 100.0 * s_sum[6] / all);
    } else {
        Log("RBTEST mode %d (step 5/6) src %d tol %.2f nearer %.2f | opts move %d mvx %.2f mvy %.2f ticks %.2f movingfrom %.4f band %d edge %d back %d | frames %llu, scored %llu (no camera %llu, no depth %llu, no own picture %llu, no motion %llu) | from own picture %.2f %%, from drawn eye %.2f %%, last resort %.2f %% | rebuilt vs real (all pixels): >8 %.2f %%, >32 %.2f %%, mean %.2f levels | from drawn eye because moving %.2f %%, own last picture as is >8 %.2f %%",
            mode, g_src.load(), g_tol.load(), g_nearer.load(), g_optMove.load(), g_optMvX.load(), g_optMvY.load(), g_optTicks.load(), g_optMovingFrom.load(), g_optBand.load(), g_optEdge.load(), g_optBack.load(),
            (unsigned long long)c_frames, (unsigned long long)s_n, (unsigned long long)c_noCam, (unsigned long long)c_noDepth, (unsigned long long)c_noHist, (unsigned long long)c_noMotion,
            100.0 * s_sum[0] / all, 100.0 * s_sum[1] / all, 100.0 * s_sum[2] / all, 100.0 * s_sum[3] / all, 100.0 * s_sum[4] / all, double(s_sum[5]) / all, 100.0 * s_sum[6] / all, 100.0 * s_sum[7] / all);
        Log("RBTEST b187 | gap walk %.2f %%, sky %.2f %%, from drawn eye because nearer %.2f %% | twoway %.3f sky %d gap %d (reach %.0f)",
            100.0 * s_sum[8] / all, 100.0 * s_sum[9] / all, 100.0 * s_sum[10] / all, g_optTwoWay.load(), g_optSky.load(), g_optGap.load(), g_gapReach);
    }
    memset(s_sum, 0, sizeof(s_sum)); s_n = 0;
    c_frames = c_noCam = c_noDepth = c_camAge = c_noHist = c_noMotion = 0;
}

static void TsLog() {
    const uint64_t now = GetTickCount64();
    if (now - g_lastTsLogMs < 5000 || (!g_tsN[0] && !g_tsN[1])) return;
    g_lastTsLogMs = now;
    Log("RBTIME GPU per rebuild: mean %.3f ms, max %.3f ms (%llu runs) | DLSS vector fix: mean %.3f ms, max %.3f ms (%llu runs)",
        g_tsN[0] ? g_tsSum[0] / g_tsN[0] : 0.0, g_tsMax[0], (unsigned long long)g_tsN[0], g_tsN[1] ? g_tsSum[1] / g_tsN[1] : 0.0, g_tsMax[1], (unsigned long long)g_tsN[1]);
    g_tsSum[0] = g_tsSum[1] = g_tsMax[0] = g_tsMax[1] = 0; g_tsN[0] = g_tsN[1] = 0;
}
// set: the slot (rebuild) or kSlots + vector set (DLSS vector fix). Its last pair is read first (the set is idle by now).
static void TsBegin(ID3D12GraphicsCommandList* l, int set) {
    if (!g_tsHeap || set < 0 || set >= kSlots + kMvSets) return;
    if (g_tsUsed[set]) {
        const uint64_t a = g_tsMapped[2 * set], b = g_tsMapped[2 * set + 1];
        const double ms = b >= a ? double(b - a) * 1000.0 / g_tsFreq : -1.0;
        const int k = set < kSlots ? 0 : 1;
        if (ms >= 0 && ms < 100) { g_tsSum[k] += ms; g_tsMax[k] = std::max(g_tsMax[k], ms); ++g_tsN[k]; }
    }
    TsLog();
    l->EndQuery(g_tsHeap, D3D12_QUERY_TYPE_TIMESTAMP, UINT(2 * set));
}
static void TsEnd(ID3D12GraphicsCommandList* l, int set) {
    if (!g_tsHeap || set < 0 || set >= kSlots + kMvSets) return;
    l->EndQuery(g_tsHeap, D3D12_QUERY_TYPE_TIMESTAMP, UINT(2 * set + 1));
    l->ResolveQueryData(g_tsHeap, D3D12_QUERY_TYPE_TIMESTAMP, UINT(2 * set), 2, g_tsRead, UINT64(2 * set) * 8);
    g_tsUsed[set] = true;
}

static void Put3(float* d, const float* s) { d[0] = s[0]; d[1] = s[1]; d[2] = s[2]; }
static void Off(float* d, const Cam& a, const Cam& b, uint32_t offX) {
    for (int k = 0; k < 3; ++k) d[k] = float(a.pos[k] - b.pos[k]);
    d[3] = float(offX);
}

// One rebuild. src = drawn eye picture and depth; hist/heldDepth (step 5 only) = the rebuilt eye's own last picture and
// depth; real = the real eye to score against (or any valid texture when not scoring). Leaves g_out in UNORDERED_ACCESS.
struct Job {
    ID3D12Resource* src, *real, *srcDepth, *hist, *heldDepth, *heldMv;
    uint32_t srcOffX, heldOffX;
    Cam cs, cd, ch, cp;   // cp: the own picture's previous camera (where its motion vectors point)
    bool own, score, magenta, motion;
    int statSlot;
};
static void Dispatch(ID3D12GraphicsCommandList* l, int slot, const Job& j, int eyeW, int eyeH) {
    const int base = slot * kDescPerSlot;
    auto cpu = [&](int i) { D3D12_CPU_DESCRIPTOR_HANDLE h = g_heap->GetCPUDescriptorHandleForHeapStart(); h.ptr += SIZE_T(base + i) * g_inc; return h; };
    D3D12_SHADER_RESOURCE_VIEW_DESC sv{};
    sv.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
    sv.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
    sv.Texture2D.MipLevels = 1;
    sv.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    g_dev->CreateShaderResourceView(j.src, &sv, cpu(0));
    g_dev->CreateShaderResourceView(j.real, &sv, cpu(1));
    g_dev->CreateShaderResourceView(j.hist ? j.hist : j.src, &sv, cpu(3));
    sv.Format = DXGI_FORMAT_R32_FLOAT_X8X24_TYPELESS;  // plane 0 of the D32_FLOAT_S8X24 depth
    g_dev->CreateShaderResourceView(j.srcDepth, &sv, cpu(2));
    g_dev->CreateShaderResourceView(j.heldDepth ? j.heldDepth : j.srcDepth, &sv, cpu(4));
    sv.Format = DXGI_FORMAT_R16G16_FLOAT;
    g_dev->CreateShaderResourceView(j.heldMv, &sv, cpu(5));  // null descriptor when there is none (motion off then)
    D3D12_UNORDERED_ACCESS_VIEW_DESC uv{};
    uv.ViewDimension = D3D12_UAV_DIMENSION_TEXTURE2D;
    uv.Format = DXGI_FORMAT_R32_UINT;
    g_dev->CreateUnorderedAccessView(g_map, nullptr, &uv, cpu(6));
    g_dev->CreateUnorderedAccessView(g_ownMap, nullptr, &uv, cpu(9));
    uv.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    g_dev->CreateUnorderedAccessView(g_out, nullptr, &uv, cpu(7));
    uv.Format = DXGI_FORMAT_R32G32B32A32_FLOAT;
    g_dev->CreateUnorderedAccessView(g_ownMove, nullptr, &uv, cpu(10));
    uv.Format = DXGI_FORMAT_R16G16_FLOAT;
    g_dev->CreateUnorderedAccessView(nullptr, nullptr, &uv, cpu(11));  // MvFix output, not used here
    D3D12_UNORDERED_ACCESS_VIEW_DESC ub{};
    ub.ViewDimension = D3D12_UAV_DIMENSION_BUFFER;
    ub.Format = DXGI_FORMAT_R32_TYPELESS;
    ub.Buffer.NumElements = kStatSlots * kStatWords;
    ub.Buffer.Flags = D3D12_BUFFER_UAV_FLAG_RAW;
    g_dev->CreateUnorderedAccessView(g_stats, nullptr, &ub, cpu(8));

    // Positions relative to the rebuilt eye, in double on the CPU (world coordinates are large).
    Cb c{};
    Off(c.sOff, j.cs, j.cd, j.srcOffX);
    Put3(c.sR, j.cs.R); Put3(c.sU, j.cs.U); Put3(c.sF, j.cs.F);
    Put3(c.dR, j.cd.R); Put3(c.dU, j.cd.U); Put3(c.dF, j.cd.F);
    if (j.own) { Off(c.hOff, j.ch, j.cd, j.heldOffX); Put3(c.hR, j.ch.R); Put3(c.hU, j.ch.U); Put3(c.hF, j.ch.F); }
    const Cam* t[3] = {&j.cs, &j.cd, &j.ch};
    float* tt[3] = {c.sTan, c.dTan, c.hTan};
    for (int k = 0; k < 3; ++k) { tt[k][0] = t[k]->tl; tt[k][1] = t[k]->tr; tt[k][2] = t[k]->tu; tt[k][3] = t[k]->td; }
    c.dp[0] = j.cs.n; c.dp[1] = g_farMode.load() ? j.cs.f : 0.0f; c.dp[2] = float(g_mapW); c.dp[3] = float(g_mapH);
    c.misc[0] = g_tol.load(); c.misc[1] = float(j.statSlot); c.misc[2] = j.magenta ? 1.0f : 0.0f; c.misc[3] = j.score ? 1.0f : 0.0f;
    c.misc2[0] = g_nearer.load();
    if (j.own && j.motion && j.heldMv && g_mvScale[0] != 0.0f && g_optMove.load()) {
        Off(c.pOff, j.cp, j.cd, j.heldOffX);
        Put3(c.pR, j.cp.R); Put3(c.pU, j.cp.U); Put3(c.pF, j.cp.F);
        c.pTan[0] = j.cp.tl; c.pTan[1] = j.cp.tr; c.pTan[2] = j.cp.tu; c.pTan[3] = j.cp.td;
        // Motion vector to the own eye's uv: the game's scale gives render pixels; the eye is g_mapW x g_mapH of them.
        c.motion[0] = g_mvScale[0] * g_optMvX.load() / float(g_mapW);
        c.motion[1] = g_mvScale[1] * g_optMvY.load() / float(g_mapH);
        c.motion[2] = g_optTicks.load();
        c.motion[3] = 1.0f;
        c.fill[2] = g_optMovingFrom.load();
        c.fill[1] = float(g_optBand.load());
    } else if (j.own && g_optMove.load()) ++c_noMotion;
    c.fill[0] = float(g_optBack.load());
    c.fill[3] = float(g_optEdge.load());
    // Build 187. Gap reach from the eye geometry (REBUILT_STEREO.md): focal length in depth texels x distance between the
    // drawn and the rebuilt eye / 1 m (a near depth), x 1.25 + 4, clamped 8 to 192.
    c.misc2[1] = g_optTwoWay.load();
    {
        const double dx = j.cs.pos[0] - j.cd.pos[0], dy = j.cs.pos[1] - j.cd.pos[1], dz = j.cs.pos[2] - j.cd.pos[2];
        const float span = j.cd.tr - j.cd.tl;
        g_gapFocal = span > 1e-4f ? float(g_mapW) / span : 0.0f;
        g_gapEyeDist = float(sqrt(dx * dx + dy * dy + dz * dz));
        g_gapReach = std::clamp(g_gapFocal * g_gapEyeDist / 1.0f * 1.25f + 4.0f, 8.0f, 192.0f);
        g_gapMin = std::min(g_gapMin, g_gapReach); g_gapMax = std::max(g_gapMax, g_gapReach);
        const uint64_t now = GetTickCount64();
        if (j.own && now - g_lastGapLogMs >= 5000) {
            g_lastGapLogMs = now;
            Log("RBGAP gap walk %s: reach %.0f texels (min %.0f, max %.0f in the last 5 s), focal %.0f texels, eye distance %.4f m | twoway %.3f sky %d viz %d",
                g_optGap.load() ? "on" : "off (old rings)", g_gapReach, g_gapMin, g_gapMax, g_gapFocal, g_gapEyeDist, g_optTwoWay.load(), g_optSky.load(), g_optViz.load());
            g_gapMin = 1e9f; g_gapMax = 0;
        }
    }
    c.opt3[0] = float(g_optViz.load());
    c.opt3[1] = float(g_optGap.load());
    c.opt3[2] = float(g_optSky.load());
    c.opt3[3] = g_gapReach;
    memcpy(g_cbMapped + slot * kCbStride, &c, sizeof(c));

    l->SetDescriptorHeaps(1, &g_heap);
    l->SetComputeRootSignature(g_root);
    l->SetComputeRootConstantBufferView(0, g_cb->GetGPUVirtualAddress() + UINT64(slot) * kCbStride);
    D3D12_GPU_DESCRIPTOR_HANDLE gh = g_heap->GetGPUDescriptorHandleForHeapStart();
    gh.ptr += UINT64(base) * g_inc;
    l->SetComputeRootDescriptorTable(1, gh);
    const UINT mx = (g_mapW + 15) / 16, my = (g_mapH + 15) / 16;
    TsBegin(l, slot);
    l->SetPipelineState(g_psoClear);
    l->Dispatch(mx, my, 1);
    UavBarrier(l);
    l->SetPipelineState(g_psoSplat);
    l->Dispatch(mx, my, 1);
    if (j.own) {
        l->SetPipelineState(g_psoSplatOwn);
        l->Dispatch(mx, my, 1);
        UavBarrier(l);
        l->SetPipelineState(g_psoSplatOwnMove);
        l->Dispatch(mx, my, 1);
    }
    UavBarrier(l);
    l->SetPipelineState(j.own ? g_psoResolveOwn : g_psoResolve);
    l->Dispatch((eyeW + 15) / 16, (eyeH + 15) / 16, 1);
    UavBarrier(l);
    TsEnd(l, slot);
}

static bool Targets(int eyeW, int eyeH, bool hist) {
    if (!g_out || g_outW != eyeW || g_outH != eyeH) {
        g_out = MakeTex(eyeW, eyeH, DXGI_FORMAT_R8G8B8A8_UNORM, D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS, D3D12_RESOURCE_STATE_UNORDERED_ACCESS);  // old one leaked: lab only
        g_hist = nullptr;  // leaked too: made again at this size below
        g_outW = eyeW; g_outH = eyeH;
        g_histValid = false;
    }
    if (hist && !g_hist) { g_hist = MakeTex(eyeW, eyeH, DXGI_FORMAT_R8G8B8A8_UNORM, D3D12_RESOURCE_FLAG_NONE, D3D12_RESOURCE_STATE_COPY_DEST); g_histValid = false; }
    if (!g_map || g_map->GetDesc().Width != g_mapW || g_map->GetDesc().Height != g_mapH) {
        g_map = MakeTex((int)g_mapW, (int)g_mapH, DXGI_FORMAT_R32_UINT, D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS, D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
        g_ownMap = MakeTex((int)g_mapW, (int)g_mapH, DXGI_FORMAT_R32_UINT, D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS, D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
        g_ownMove = MakeTex((int)g_mapW, (int)g_mapH, DXGI_FORMAT_R32G32B32A32_FLOAT, D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS, D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
    }
    return g_out && g_map && g_ownMap && g_ownMove && (!hist || g_hist);
}

// Native, both eyes in the slot in COPY_SOURCE (left in it).
static void Run(ID3D12GraphicsCommandList* l, int slot, ID3D12Resource* eye[2], int eyeW, int eyeH, uint64_t serial, int altEye) {
    const int mode = g_test.load();
    if (!mode || altEye >= 0 || !serial) { g_histValid = false; return; }
    if (!Pipelines()) return;
    LogStats();
    const bool step5 = mode >= 3, show = mode == 2 || mode == 4;
    const int src = g_src.load() & 1, dst = 1 - src;
    ID3D12Resource* depth = g_depth[src], *dstDepth = g_depth[dst];
    if (!depth || !dstDepth || !g_mapW || !g_mapH) { ++c_noDepth; return; }
    Job j{};
    const uint64_t want = serial - (uint64_t)std::max(0, g_lag.load());
    if (!FindCam(src, want, j.cs) || !FindCam(dst, want, j.cd)) { ++c_noCam; g_histValid = false; return; }
    if (!Targets(eyeW, eyeH, step5)) return;
    if (step5) {
        const D3D12_RESOURCE_DESC dd = dstDepth->GetDesc();
        if (g_histDepth && (g_histDepth->GetDesc().Width != dd.Width || g_histDepth->GetDesc().Height != dd.Height)) g_histDepth = g_histMv = nullptr;  // leaked: lab only
        if (!g_histDepth) {
            g_histDepth = MakeTex((int)dd.Width, (int)dd.Height, dd.Format, D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL, D3D12_RESOURCE_STATE_COPY_DEST);
            g_histMv = g_mv[dst] ? MakeTex((int)dd.Width, (int)dd.Height, g_mv[dst]->GetDesc().Format, D3D12_RESOURCE_FLAG_NONE, D3D12_RESOURCE_STATE_COPY_DEST) : nullptr;
            g_histValid = false;
            if (!g_histDepth) return;
        }
    }
    ++c_frames;
    const bool runNow = !step5 || g_histValid;
    if (step5 && !g_histValid) ++c_noHist;
    if (runNow) {
        // The stats of the frame run kStatSlots/2 runs ago (its slot is not written again until kStatSlots/2 runs from now).
        if (g_frame >= kStatSlots) {
            const uint32_t* r = g_readMapped + ((g_frame + kStatSlots / 2) % kStatSlots) * kStatWords;
            for (int k = 0; k < 11; ++k) s_sum[k] += r[k];
            ++s_n;
        }
        j.statSlot = int(g_frame % kStatSlots);
        ++g_frame;
        j.src = eye[src]; j.real = eye[dst]; j.srcDepth = depth; j.srcOffX = g_offX[src];
        j.own = step5; j.score = true; j.magenta = show;
        if (step5) {
            j.hist = g_hist; j.heldDepth = g_histDepth; j.heldOffX = g_histOffX; j.ch = g_histCam;
            j.heldMv = g_histMv; j.cp = g_histPrevCam; j.motion = g_histPrevValid && g_histMv;
        }
        for (int e = 0; e < 2; ++e) Barrier(l, eye[e], D3D12_RESOURCE_STATE_COPY_SOURCE, D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE);
        if (step5) {
            Barrier(l, g_hist, D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE);
            Barrier(l, g_histDepth, D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE);
            if (g_histMv) Barrier(l, g_histMv, D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE);
        }
        Dispatch(l, slot, j, eyeW, eyeH);
        for (int e = 0; e < 2; ++e) Barrier(l, eye[e], D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE, D3D12_RESOURCE_STATE_COPY_SOURCE);
        if (step5) {
            Barrier(l, g_hist, D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE, D3D12_RESOURCE_STATE_COPY_DEST);
            Barrier(l, g_histDepth, D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE, D3D12_RESOURCE_STATE_COPY_DEST);
            if (g_histMv) Barrier(l, g_histMv, D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE, D3D12_RESOURCE_STATE_COPY_DEST);
        }
        Barrier(l, g_stats, D3D12_RESOURCE_STATE_UNORDERED_ACCESS, D3D12_RESOURCE_STATE_COPY_SOURCE);
        l->CopyResource(g_read, g_stats);
        Barrier(l, g_stats, D3D12_RESOURCE_STATE_COPY_SOURCE, D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
    }
    if (step5) {
        // This frame's real eye becomes the own picture for the next frame (one tick old, as in alternate eye).
        l->CopyResource(g_hist, eye[dst]);
        Barrier(l, dstDepth, D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE, D3D12_RESOURCE_STATE_COPY_SOURCE);
        l->CopyResource(g_histDepth, dstDepth);
        Barrier(l, dstDepth, D3D12_RESOURCE_STATE_COPY_SOURCE, D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE);
        if (g_histMv && g_mv[dst]) {
            Barrier(l, g_mv[dst], D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE, D3D12_RESOURCE_STATE_COPY_SOURCE);
            l->CopyResource(g_histMv, g_mv[dst]);
            Barrier(l, g_mv[dst], D3D12_RESOURCE_STATE_COPY_SOURCE, D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE);
        }
        g_histCam = j.cd;
        // Native: that eye's vectors point to its own camera one tick before.
        g_histPrevValid = FindCam(dst, want - 1, g_histPrevCam);
        g_histOffX = g_offX[dst];
        g_histValid = true;
    }
    if (runNow && show) {
        Barrier(l, g_out, D3D12_RESOURCE_STATE_UNORDERED_ACCESS, D3D12_RESOURCE_STATE_COPY_SOURCE);
        Barrier(l, eye[dst], D3D12_RESOURCE_STATE_COPY_SOURCE, D3D12_RESOURCE_STATE_COPY_DEST);
        l->CopyResource(eye[dst], g_out);
        Barrier(l, eye[dst], D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_COPY_SOURCE);
        Barrier(l, g_out, D3D12_RESOURCE_STATE_COPY_SOURCE, D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
    }
}

// Alternate eye: eye[altEye] drawn this tick, eye[o] holds o's last picture (copied from held, which stays valid); the
// rebuilt o replaces it. held is o's own last picture (COPY_SOURCE), heldSerial its pose serial. True when o was rebuilt
// for this tick (its pose is then this frame's).
static bool RunAlt(ID3D12GraphicsCommandList* l, int slot, ID3D12Resource* eye[2], int eyeW, int eyeH, uint64_t serial, int altEye, ID3D12Resource* held, uint64_t heldSerial) {
    if (!g_alt.load() || altEye < 0 || altEye > 1 || !serial) return false;
    if (!Pipelines()) return false;
    const uint64_t now = GetTickCount64();
    if (now - g_lastAltLogMs >= 5000) {
        g_lastAltLogMs = now;
        const double all = double(s_alt[0] + s_alt[1] + s_alt[2] + s_alt[8]) > 0 ? double(s_alt[0] + s_alt[1] + s_alt[2] + s_alt[8]) : 1.0;
        Log("RBALT rebuilt %llu (no camera %llu, no own picture %llu) | %llu read: own picture %.2f %%, drawn eye %.2f %% (moving %.2f %%, nearer %.2f %%), gap walk %.2f %%, last resort %.2f %%, sky %.2f %%",
            (unsigned long long)c_altRuns, (unsigned long long)c_altNoCam, (unsigned long long)c_altNoHeld, (unsigned long long)s_altN,
            100.0 * s_alt[0] / all, 100.0 * s_alt[1] / all, 100.0 * s_alt[6] / all, 100.0 * s_alt[10] / all, 100.0 * s_alt[8] / all, 100.0 * s_alt[2] / all, 100.0 * s_alt[9] / all);
        c_altRuns = c_altNoCam = c_altNoHeld = 0;
        memset(s_alt, 0, sizeof(s_alt)); s_altN = 0;
    }
    const int o = 1 - altEye;
    if (!held || !heldSerial || !g_depth[altEye] || !g_depth[o] || !g_mapW) { ++c_altNoHeld; return false; }
    Job j{};
    if (!FindCam(altEye, serial, j.cs) || !FindCam(o, serial, j.cd) || !FindCam(o, heldSerial, j.ch)) { ++c_altNoCam; return false; }
    if (!Targets(eyeW, eyeH, false)) return false;
    j.src = eye[altEye]; j.real = eye[altEye]; j.srcDepth = g_depth[altEye]; j.srcOffX = g_offX[altEye];
    j.hist = held; j.heldDepth = g_depth[o]; j.heldOffX = g_offX[o]; j.heldMv = g_mv[o];
    // Alternate eye: the game's one view swaps eyes every tick, so the held picture's vectors point to the OTHER eye's camera
    // one tick before it (RE_NOTES 2026-11-30 step 3). rbopt prevother 0: its own camera two ticks before (lab).
    j.motion = j.heldMv && (g_optPrevOther.load() ? FindCam(altEye, heldSerial - 1, j.cp) : FindCam(o, heldSerial - 2, j.cp));
    j.own = true; j.score = false; j.magenta = false;
    // Source shares (no score: there is no real eye to compare with), from the run kStatSlots/2 runs ago.
    if (g_frame >= kStatSlots) {
        const uint32_t* r = g_readMapped + ((g_frame + kStatSlots / 2) % kStatSlots) * kStatWords;
        for (int k = 0; k < 11; ++k) s_alt[k] += r[k];
        ++s_altN;
    }
    j.statSlot = int(g_frame % kStatSlots);
    ++g_frame;
    Barrier(l, eye[altEye], D3D12_RESOURCE_STATE_COPY_SOURCE, D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE);
    Barrier(l, held, D3D12_RESOURCE_STATE_COPY_SOURCE, D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE);
    Dispatch(l, slot, j, eyeW, eyeH);
    Barrier(l, eye[altEye], D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE, D3D12_RESOURCE_STATE_COPY_SOURCE);
    Barrier(l, held, D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE, D3D12_RESOURCE_STATE_COPY_SOURCE);
    Barrier(l, g_out, D3D12_RESOURCE_STATE_UNORDERED_ACCESS, D3D12_RESOURCE_STATE_COPY_SOURCE);
    Barrier(l, eye[o], D3D12_RESOURCE_STATE_COPY_SOURCE, D3D12_RESOURCE_STATE_COPY_DEST);
    l->CopyResource(eye[o], g_out);
    Barrier(l, eye[o], D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_COPY_SOURCE);
    Barrier(l, g_out, D3D12_RESOURCE_STATE_COPY_SOURCE, D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
    Barrier(l, g_stats, D3D12_RESOURCE_STATE_UNORDERED_ACCESS, D3D12_RESOURCE_STATE_COPY_SOURCE);
    l->CopyResource(g_read, g_stats);
    Barrier(l, g_stats, D3D12_RESOURCE_STATE_COPY_SOURCE, D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
    ++c_altRuns;
    return true;
}

// Step 7: on the game's list cl, right before eye `eye`'s DLSS evaluate. alt: alternate eye (the game's vectors point to the
// other eye one tick back; the eye's own history is its camera two ticks back); otherwise native check (both = same eye one
// tick back). write: returns the rebuilt vectors (NON_PIXEL_SHADER_RESOURCE, full size, this eye at its x offset), else null.
static ID3D12Resource* FixMv(ID3D12GraphicsCommandList* l, int eye, uint64_t serial, bool alt, bool write) {
    if (eye < 0 || eye > 1 || !serial || !g_depth[eye] || !g_mv[eye] || !g_mapW || g_mvScale[0] == 0.0f) return nullptr;
    if (!Pipelines()) return nullptr;
    const uint64_t now = GetTickCount64();
    if (now - g_lastMvLogMs >= 5000) {
        g_lastMvLogMs = now;
        const double n = s_mv[0] ? double(s_mv[0]) : 1.0;
        Log("RBMV mode %d obj %.2f | runs so far %llu, scored %llu, no camera %llu | game vs our camera part: mean %.3f px, >0.5 px %.2f %% | object part mean %.3f px | change mean %.3f px",
            g_mvFix, g_optObj.load(), (unsigned long long)g_mvRuns, (unsigned long long)s_mvN, (unsigned long long)c_mvNoCam,
            s_mv[1] / 16.0 / n, 100.0 * s_mv[2] / n, s_mv[3] / 16.0 / n, s_mv[4] / 16.0 / n);
        memset(s_mv, 0, sizeof(s_mv)); s_mvN = 0; c_mvNoCam = 0;
    }
    Job j{};
    const bool okD = FindCam(eye, serial, j.cd);
    const bool okG = alt ? FindCam(1 - eye, serial - 1, j.cs) : FindCam(eye, serial - 1, j.cs);
    const bool okO = alt ? FindCam(eye, serial - 2, j.ch) : FindCam(eye, serial - 1, j.ch);
    if (!okD || !okG || !okO) { ++c_mvNoCam; return nullptr; }
    const D3D12_RESOURCE_DESC md = g_mv[eye]->GetDesc();
    if (write && (!g_fixMv || g_fixMv->GetDesc().Width != md.Width || g_fixMv->GetDesc().Height != md.Height)) {
        g_fixMv = MakeTex((int)md.Width, (int)md.Height, md.Format, D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS, D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE);  // old leaked: lab only
        if (!g_fixMv) return nullptr;
    }
    // Stats of a run kStatSlots/2 runs ago.
    if (g_mvRuns >= kStatSlots) {
        const uint32_t* r = g_read2Mapped + ((g_mvRuns + kStatSlots / 2) % kStatSlots) * kStatWords;
        for (int k = 0; k < 5; ++k) s_mv[k] += r[k];
        ++s_mvN;
    }
    const int statSlot = int(g_mvRuns % kStatSlots);
    const int set = kSlots + int(g_mvRuns % kMvSets);
    ++g_mvRuns;
    const int base = set * kDescPerSlot;
    auto cpu = [&](int i) { D3D12_CPU_DESCRIPTOR_HANDLE h = g_heap->GetCPUDescriptorHandleForHeapStart(); h.ptr += SIZE_T(base + i) * g_inc; return h; };
    D3D12_SHADER_RESOURCE_VIEW_DESC sv{};
    sv.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
    sv.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
    sv.Texture2D.MipLevels = 1;
    sv.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    for (int i : {0, 1, 3}) g_dev->CreateShaderResourceView(nullptr, &sv, cpu(i));
    sv.Format = DXGI_FORMAT_R32_FLOAT_X8X24_TYPELESS;
    g_dev->CreateShaderResourceView(g_depth[eye], &sv, cpu(2));
    g_dev->CreateShaderResourceView(nullptr, &sv, cpu(4));
    sv.Format = DXGI_FORMAT_R16G16_FLOAT;
    g_dev->CreateShaderResourceView(g_mv[eye], &sv, cpu(5));
    D3D12_UNORDERED_ACCESS_VIEW_DESC uv{};
    uv.ViewDimension = D3D12_UAV_DIMENSION_TEXTURE2D;
    uv.Format = DXGI_FORMAT_R32_UINT;
    g_dev->CreateUnorderedAccessView(nullptr, nullptr, &uv, cpu(6));
    g_dev->CreateUnorderedAccessView(nullptr, nullptr, &uv, cpu(9));
    uv.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    g_dev->CreateUnorderedAccessView(nullptr, nullptr, &uv, cpu(7));
    uv.Format = DXGI_FORMAT_R32G32B32A32_FLOAT;
    g_dev->CreateUnorderedAccessView(nullptr, nullptr, &uv, cpu(10));
    uv.Format = DXGI_FORMAT_R16G16_FLOAT;
    g_dev->CreateUnorderedAccessView(write ? g_fixMv : nullptr, nullptr, &uv, cpu(11));
    D3D12_UNORDERED_ACCESS_VIEW_DESC ub{};
    ub.ViewDimension = D3D12_UAV_DIMENSION_BUFFER;
    ub.Format = DXGI_FORMAT_R32_TYPELESS;
    ub.Buffer.NumElements = kStatSlots * kStatWords;
    ub.Buffer.Flags = D3D12_BUFFER_UAV_FLAG_RAW;
    g_dev->CreateUnorderedAccessView(g_stats2, nullptr, &ub, cpu(8));

    Cb c{};
    Off(c.sOff, j.cs, j.cd, g_offX[eye]);
    Put3(c.sR, j.cs.R); Put3(c.sU, j.cs.U); Put3(c.sF, j.cs.F);
    Put3(c.dR, j.cd.R); Put3(c.dU, j.cd.U); Put3(c.dF, j.cd.F);
    Off(c.hOff, j.ch, j.cd, 0); Put3(c.hR, j.ch.R); Put3(c.hU, j.ch.U); Put3(c.hF, j.ch.F);
    const Cam* t[3] = {&j.cs, &j.cd, &j.ch};
    float* tt[3] = {c.sTan, c.dTan, c.hTan};
    for (int k = 0; k < 3; ++k) { tt[k][0] = t[k]->tl; tt[k][1] = t[k]->tr; tt[k][2] = t[k]->tu; tt[k][3] = t[k]->td; }
    c.dp[0] = j.cd.n; c.dp[1] = g_farMode.load() ? j.cd.f : 0.0f; c.dp[2] = float(g_mapW); c.dp[3] = float(g_mapH);
    c.misc[1] = float(statSlot); c.misc[3] = write ? 1.0f : 0.0f;
    c.motion[0] = g_mvScale[0] * g_optMvX.load() / float(g_mapW);
    c.motion[1] = g_mvScale[1] * g_optMvY.load() / float(g_mapH);
    c.motion[2] = g_optObj.load();
    memcpy(g_cbMapped + set * kCbStride, &c, sizeof(c));

    if (write) Barrier(l, g_fixMv, D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE, D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
    l->SetDescriptorHeaps(1, &g_heap);
    l->SetComputeRootSignature(g_root);
    l->SetComputeRootConstantBufferView(0, g_cb->GetGPUVirtualAddress() + UINT64(set) * kCbStride);
    D3D12_GPU_DESCRIPTOR_HANDLE gh = g_heap->GetGPUDescriptorHandleForHeapStart();
    gh.ptr += UINT64(base) * g_inc;
    l->SetComputeRootDescriptorTable(1, gh);
    TsBegin(l, set);
    l->SetPipelineState(g_psoClear);  // one group: clears this run's stats slot (its other writes go to null views)
    l->Dispatch(1, 1, 1);
    UavBarrier(l);
    l->SetPipelineState(g_psoMvFix);
    l->Dispatch((g_mapW + 15) / 16, (g_mapH + 15) / 16, 1);
    UavBarrier(l);
    TsEnd(l, set);
    if (write) Barrier(l, g_fixMv, D3D12_RESOURCE_STATE_UNORDERED_ACCESS, D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE);
    Barrier(l, g_stats2, D3D12_RESOURCE_STATE_UNORDERED_ACCESS, D3D12_RESOURCE_STATE_COPY_SOURCE);
    l->CopyResource(g_read2, g_stats2);
    Barrier(l, g_stats2, D3D12_RESOURCE_STATE_COPY_SOURCE, D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
    return write ? g_fixMv : nullptr;
}

}  // namespace rbx

ID3D12Resource* XrRbFixMv(ID3D12GraphicsCommandList* l, int eye, uint64_t serial, bool alt, bool write) { return rbx::FixMv(l, eye, serial, alt, write); }
void XrRbSetMvFix(int mode) { rbx::g_mvFix = mode; rbx::g_lastMvLogMs = 0; }

void XrRbSetCam(int eye, const double pos[3], const float R[3], const float F[3], const float U[3], const float e[6], uint64_t serial) {
    if (eye < 0 || eye > 1 || !serial) return;
    rbx::Cam c{};
    memcpy(c.pos, pos, 24); memcpy(c.R, R, 12); memcpy(c.F, F, 12); memcpy(c.U, U, 12);
    // e: near, far, top, bottom, left, right edges at the near plane
    const float n = e[0] > 1e-6f ? e[0] : 1e-6f;
    c.n = e[0]; c.f = e[1]; c.tu = e[2] / n; c.td = e[3] / n; c.tl = e[4] / n; c.tr = e[5] / n;
    c.serial = serial;
    std::lock_guard<std::mutex> g(rbx::g_camLock);
    rbx::g_cams[serial % rbx::kRing][eye] = c;
}
void XrRbSetDepth(ID3D12Resource* const depth[2], ID3D12Resource* const mv[2], const uint32_t offX[2], uint32_t eyeW, uint32_t h, float mvScaleX, float mvScaleY) {
    rbx::g_depth[0] = depth[0]; rbx::g_depth[1] = depth[1];
    rbx::g_mv[0] = mv[0]; rbx::g_mv[1] = mv[1];
    rbx::g_mvScale[0] = mvScaleX; rbx::g_mvScale[1] = mvScaleY;
    rbx::g_offX[0] = offX[0]; rbx::g_offX[1] = offX[1];
    rbx::g_mapW = eyeW; rbx::g_mapH = h;
}
void XrRbSetTest(int mode, int src, int lag, int farMode, float tol) {
    rbx::g_test = mode; rbx::g_src = src; rbx::g_lag = lag; rbx::g_farMode = farMode; rbx::g_tol = tol;
    rbx::g_lastLogMs = 0;
}
void XrRbSetAlt(int on, float nearer) {
    rbx::g_alt = on; rbx::g_nearer = nearer;
    rbx::g_lastAltLogMs = 0;
}
// Step 6 lab options: move (0/1), mvx, mvy (factors on the game's motion vector scale; x 0.5 because the game's scale is for
// both eyes, RE_NOTES DlssMotionFix), ticks (vector intervals ahead), movingfrom (movement / distance / tick), band (texels),
// edge (0/1), back (background stretch radius in texels, 0 off), prevother (alternate eye: vectors point to the other eye),
// obj (step 7: object part factor, 2). Build 187: twoway (depth check factor both ways, 1.075; 0 = one way as before), sky
// (nearest-pixel sky, 1), gap (8-direction gap walk, 1; 0 = old rings), viz (source tint, 0).
bool XrRbOption(const char* name, float v) {
    const std::string n = name;
    if (n == "move") rbx::g_optMove = int(v);
    else if (n == "obj") rbx::g_optObj = v;
    else if (n == "mvx") rbx::g_optMvX = v;
    else if (n == "mvy") rbx::g_optMvY = v;
    else if (n == "ticks") rbx::g_optTicks = v;
    else if (n == "movingfrom") rbx::g_optMovingFrom = v;
    else if (n == "band") rbx::g_optBand = std::clamp(int(v), 0, 6);
    else if (n == "edge") rbx::g_optEdge = int(v);
    else if (n == "back") rbx::g_optBack = std::clamp(int(v), 0, 32);
    else if (n == "prevother") rbx::g_optPrevOther = int(v);
    else if (n == "twoway") rbx::g_optTwoWay = v;
    else if (n == "sky") rbx::g_optSky = int(v);
    else if (n == "gap") rbx::g_optGap = int(v);
    else if (n == "viz") rbx::g_optViz = int(v);
    else return false;
    rbx::g_lastGapLogMs = 0;
    rbx::g_lastLogMs = 0;
    return true;
}
