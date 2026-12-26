// Markers in the 3D world (build 295 lab, 296 menu row "Markers in the world", [HUD] WorldMarkers).
// [Lab] Markers3D=0 leaves the hooks out altogether. The game projects its in-world HUD icons (DSUIMarkerHUDLogic, 256 slots)
// with the flat game camera onto the 16:9 HUD canvas; the mod shows that canvas on a panel in the room, so an icon sits in the
// wrong direction. Here: the icons in view are left out of the left (shown) HUD copy, each is drawn into its own cell of the
// right (unused) HUD copy, and XrSubmitFrame puts each cell into both eyes at the marker's world position with that frame's eye
// cameras. Icons out of view keep the game's edge arrows on the panel.
// Modes: 0 pass through, 1 on, 2 control (everything wired, positions moved and put back, nothing left out or added),
// 3 cells drawn but not put into the eyes.
static volatile int g_mkMode = 0;
static bool g_mkInstalled = false;
static float g_mkScale = 1.0f;          // icon size, 1 = as large as on the default HUD panel
static volatile LONG g_mkProbe = 0;     // log the next N updates
static uint8_t* g_mkLogic = nullptr;
static uint64_t g_mkUpdSerial = 0;      // pose serial at the last marker update: older than 3 frames = the HUD logic may be gone
static volatile LONG c_mkUpd = 0, c_mkProj = 0, c_mkLeft = 0, c_mkRight = 0, c_mkCells = 0, c_mkFault = 0;
static uint8_t* g_mkRet1 = nullptr, *g_mkRet2 = nullptr;
struct MkGameCam { double pos[3]; float R[3], F[3], U[3], e[6]; float hp[7]; uint64_t serial; };
static MkGameCam g_mkGame;              // the game's own camera of the tick, before the mod's eye camera, and the left eye pose
static XrMarkers g_mkFrame;             // this frame's cells
static uint64_t g_mkSerial = 0;
static bool g_mkDrawn = false;
// The HUD elements drawn into the cells: every icon of a place (badge, ring, symbol) and its name label go into one cell.
struct MkMember { uint8_t* root; uint8_t* strand; float canvas[2]; int cell; };
static const int kMkMembers = 96;
static MkMember g_mkMem[kMkMembers];
static int g_mkMemN = 0;
static float g_mkCanvasW = 1920.0f;     // canvas width: 1080 times the output's shape (2484 with two eyes side by side)
static thread_local int t_mkPass = 0;   // 1 left copy, 2 right copy (cells still to draw), 3 inside one cell, 4 right copy done
static const int kMkCols = 5, kMkRows = 5;  // XrMarkers::kMax cells

using FnMkUpdate = void*(__fastcall*)(uint8_t*, uint8_t*, void*, void*);
using FnMkProj = float*(__fastcall*)(float*, uint8_t*, const float*);
using FnMkRect = void*(__fastcall*)(uint8_t*, void*, uint8_t*, float);
using FnMkElem = void*(__fastcall*)(uint8_t*, void*, float, uint8_t);
using FnMkHalf = float*(__fastcall*)(float*);
static FnMkUpdate o_mkUpdate;
static FnMkProj o_mkProj;
static FnMkRect o_mkRect;
static FnMkElem o_mkElem;
static FnMkHalf g_mkHalf;

// Build 296: a menu laid out over the whole UI target covers the free cells of the right half, where the mod draws nothing
// (XrMarksOver). The icons then go back to the panel, both halves are the plain HUD again, and the held-menu layout check
// decides as in build 294.
static volatile bool g_mkHold = false;
static bool MkLive() {
    const int m = g_mkMode;
    return m && !(m == 1 && (g_set.hudMode == 2 || g_mkHold)) && !(g_uiFull && m != 3) && !g_heldMenuOn;
}
static void MkGuard(double now, bool menuLikely) {
    static uint64_t s_reads = 0;
    static int s_run = 0, s_false = 0;
    static double s_until = 0, s_since = 0, s_quiet = 0;
    static bool s_real = false;
    uint32_t over = 0;
    uint64_t reads = 0;
    XrMarksOver(&over, &reads);
    if (reads != s_reads) { s_reads = reads; s_run = over >= 50 ? s_run + 1 : 0; }
    if (!g_mkHold) {
        if (g_mkMode != 1 || s_run < 2 || now < s_quiet) return;
        g_mkHold = true;
        s_real = false;
        s_since = now;
        s_until = now + 1.6;  // the slow layout rule needs 1 s
        Log("MARK icons back on the panel: UI over the free cells (%u points), the layout check decides", over);
        return;
    }
    if (menuLikely) { s_real = true; s_until = std::max(s_until, now + 0.5); }
    if (now < s_until && g_mkMode == 1) return;
    g_mkHold = false;
    s_run = 0;
    s_false = s_real ? 0 : std::min(s_false + 1, 4);
    s_quiet = s_real ? now : now + 0.5 * (1 << s_false);  // nothing found: 1, 2, 4, 8 s before the next try
    Log("MARK icons in the world again after %.1f s (%s)", now - s_since, s_real ? "a menu was there" : "no menu found");
}

template <class T> static T& MkAt(uint8_t* p, size_t o) { return *reinterpret_cast<T*>(p + o); }

static bool MkHead(double pos[3], float R[3], float F[3], float U[3]) {
    const EyeCamRec &a = g_eyeCam[0], &b = g_eyeCam[1];
    if (!a.serial || a.serial != b.serial) return false;
    for (int k = 0; k < 3; ++k) { pos[k] = (a.pos[k] + b.pos[k]) * 0.5; R[k] = a.R[k] + b.R[k]; F[k] = a.F[k] + b.F[k]; U[k] = a.U[k] + b.U[k]; }
    for (float* v : {R, F, U}) {
        const float l = std::sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
        if (l < 1e-3f) return false;
        for (int k = 0; k < 3; ++k) v[k] /= l;
    }
    return true;
}

// The game's projector, for the marker update's two calls only: with the head's camera, so "in view" means in the player's view.
static float* __fastcall H_MkProj(float* out, uint8_t* view, const float* wpos) {
    const void* ret = _ReturnAddress();
    if (g_mkMode == 2 || !MkLive()) return o_mkProj(out, view, wpos);
    if (ret != g_mkRet1 && ret != g_mkRet2) return o_mkProj(out, view, wpos);
    double p[3]; float R[3], F[3], U[3];
    if (!g_mkHalf || g_eyeCam[0].serial + 4 < g_poseSerial || !MkHead(p, R, F, U)) return o_mkProj(out, view, wpos);
    InterlockedIncrement(&c_mkProj);
    float d[3], half[4] = {};
    for (int k = 0; k < 3; ++k) d[k] = static_cast<float>(wpos[k] - p[k]);
    g_mkHalf(half);
    const float x = d[0] * R[0] + d[1] * R[1] + d[2] * R[2], y = d[0] * U[0] + d[1] * U[1] + d[2] * U[2], z = d[0] * F[0] + d[1] * F[1] + d[2] * F[2];
    // The canvas edge is 85 % of the smaller outer half angle of the two eyes.
    const EyeCamRec &a = g_eyeCam[0], &b = g_eyeCam[1];
    const float tx = 0.85f * std::min(std::fabs(a.e[4] / a.e[0]), std::fabs(b.e[5] / b.e[0]));
    const float ty = 0.85f * std::min(std::fabs(a.e[2] / a.e[0]), std::fabs(a.e[3] / a.e[0]));
    const float az = std::max(std::fabs(z), 0.01f);
    out[0] = std::clamp(x / az / tx, -20.0f, 20.0f) * half[0];
    out[1] = z > 0.01f ? std::clamp(-y / az / ty, -20.0f, 20.0f) * half[1] : 2.0f * half[1];
    out[2] = out[3] = 0.0f;
    return out;
}

// The point the icon is drawn at: slot+0xf0 is the ground point, +0x100 is half way up to the icon.
static void MkIconPoint(uint8_t* s, float w[3]) { for (int k = 0; k < 3; ++k) w[k] = 2.0f * MkAt<float>(s, 0x100 + k * 4) - MkAt<float>(s, 0xf0 + k * 4); }

static void MkProbeLog(uint8_t* lg) {
    float half[4] = {};
    if (g_mkHalf) g_mkHalf(half);
    const MkGameCam& c = g_mkGame;
    Log("MARK cam serial %llu pos %.3f %.3f %.3f R %.5f %.5f %.5f F %.5f %.5f %.5f U %.5f %.5f %.5f near %.4f top %.5f right %.5f",
        (unsigned long long)c.serial, c.pos[0], c.pos[1], c.pos[2], c.R[0], c.R[1], c.R[2], c.F[0], c.F[1], c.F[2], c.U[0], c.U[1], c.U[2], c.e[0], c.e[2], c.e[5]);
    Log("MARK head pos %.4f %.4f %.4f quat %.5f %.5f %.5f %.5f canvas half %.1f %.1f player %.3f %.3f %.3f",
        c.hp[0], c.hp[1], c.hp[2], c.hp[3], c.hp[4], c.hp[5], c.hp[6], half[0], half[1], MkAt<float>(lg, 0x1a4c0), MkAt<float>(lg, 0x1a4c4), MkAt<float>(lg, 0x1a4c8));
    int used = 0;
    for (int i = 0; i < 256; ++i) {
        uint8_t* s = lg + 0x80 + size_t(i) * 0x130;
        if (!s[0xc4]) continue;
        ++used;
        const float* b = &MkAt<float>(s, 0xf0), *q = &MkAt<float>(s, 0xd0);
        float w[4] = {};
        MkIconPoint(s, w);
        float g[4] = {};
        o_mkProj(g, MkAt<uint8_t*>(lg, 0x18), w);
        Log("MARK slot %d type %d id %llx state %d outside %d dist %.1f world %.3f %.3f %.3f base %.3f %.3f %.3f canvas %.1f %.1f game %.1f %.1f", i, int(MkAt<uint8_t>(s, 0xac)),
            (unsigned long long)MkAt<uint64_t>(s, 0xb0), int(s[0xca]), int(s[0xc5]), float(MkAt<int32_t>(s, 0x120)), w[0], w[1], w[2], b[0], b[1], b[2], q[0], q[1], g[0], g[1]);
    }
    Log("MARK end: %d slots used, requests %d, calls: update %ld, head projections %ld, left %ld, right %ld, cells %ld, faults %ld", used, MkAt<int32_t>(lg, 0x1a3c8), c_mkUpd, c_mkProj, c_mkLeft, c_mkRight, c_mkCells,
        c_mkFault);
}

static void* __fastcall H_MkUpdate(uint8_t* lg, uint8_t* info, void* a, void* b) {
    void* r = o_mkUpdate(lg, info, a, b);
    g_mkLogic = lg;
    g_mkUpdSerial = g_poseSerial;
    InterlockedIncrement(&c_mkUpd);
    if (g_mkProbe > 0 && InterlockedDecrement(&g_mkProbe) >= 0) {
        __try { MkProbeLog(lg); } __except (EXCEPTION_EXECUTE_HANDLER) { InterlockedIncrement(&c_mkFault); }
    }
    return r;
}

static bool MkInEye(const EyeCamRec& c, const float* w) {
    const float d[3] = {float(w[0] - c.pos[0]), float(w[1] - c.pos[1]), float(w[2] - c.pos[2])};
    const float x = d[0] * c.R[0] + d[1] * c.R[1] + d[2] * c.R[2], y = d[0] * c.U[0] + d[1] * c.U[1] + d[2] * c.U[2], z = d[0] * c.F[0] + d[1] * c.F[1] + d[2] * c.F[2];
    if (z < 0.3f) return false;
    const float sx = x / z * c.e[0], sy = y / z * c.e[0];
    return sx > c.e[4] && sx < c.e[5] && sy < c.e[2] && sy > c.e[3];
}

// Choose the icons that go into cells this frame.
static void MkBuild() {
    XrMarkers& f = g_mkFrame;
    f.n = 0;
    g_mkMemN = 0;
    g_mkDrawn = false;
    g_mkSerial = g_poseSerial;
    if (g_eyeCam[0].serial != g_poseSerial || g_eyeCam[1].serial != g_poseSerial) return;
    float half[4] = {};
    g_mkHalf(half);
    g_mkCanvasW = 2.0f * half[0];
    __try {
        for (int i = 0; i < 256; ++i) {
            uint8_t* s = g_mkLogic + 0x80 + size_t(i) * 0x130;
            uint8_t* root = MkAt<uint8_t*>(s, 0);
            if (!s[0xc4] || !root || !s[0xca] || s[0xc5] || g_mkMemN >= kMkMembers) continue;
            float w[3];
            MkIconPoint(s, w);
            if (!MkInEye(g_eyeCam[0], w) && !MkInEye(g_eyeCam[1], w)) continue;
            int at = 0;
            for (; at < f.n; ++at) if (std::fabs(f.it[at].pos[0] - w[0]) + std::fabs(f.it[at].pos[1] - w[1]) + std::fabs(f.it[at].pos[2] - w[2]) < 0.05) break;
            if (at == f.n) {
                if (f.n == XrMarkers::kMax) continue;  // more places than cells: the rest stay on the panel
                ++f.n;
                for (int k = 0; k < 3; ++k) { f.it[at].pos[k] = w[k]; f.it[at].base[k] = MkAt<float>(s, 0xf0 + k * 4); }
                f.it[at].line = 0.0f;
            }
            uint8_t* strand = MkAt<uint8_t*>(s, 0x28);
            if (strand && s[0xc9] && strand[0x70]) f.it[at].line = std::max(f.it[at].line, std::clamp(MkAt<float>(strand, 0x8c), 0.0f, 1.0f));
            const float cx = MkAt<float>(s, 0xd0), cy = MkAt<float>(s, 0xd4);
            g_mkMem[g_mkMemN++] = {root, strand, {cx, cy}, at};
            for (int k = 0; k < 16 && g_mkMemN < kMkMembers; ++k) {  // its name label
                uint8_t* d = g_mkLogic + 0x13080 + size_t(k) * 0x490;
                uint8_t* dr = MkAt<uint8_t*>(d, 0);
                if (!d[0x374] || d[0x375] != s[0xac] || MkAt<uint64_t>(d, 0x378) != MkAt<uint64_t>(s, 0xb0) || !dr) continue;
                if (std::fabs(MkAt<float>(dr, 0xf0) - cx) > 60.0f || std::fabs(MkAt<float>(dr, 0xf4) - cy) > 60.0f) continue;
                g_mkMem[g_mkMemN++] = {dr, nullptr, {cx, cy}, at};
            }
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) { f.n = 0; g_mkMemN = 0; InterlockedIncrement(&c_mkFault); }
    for (int i = 0; i < f.n; ++i) {
        f.it[i].cell[0] = (i % kMkCols + 0.5f) / kMkCols; f.it[i].cell[1] = (i / kMkCols + 0.5f) / kMkRows;
        f.it[i].cell[2] = 0.5f / kMkCols; f.it[i].cell[3] = 0.5f / kMkRows;
    }
    // One canvas unit is as high as on the default panel: 1080 units over 0.9 m at 1.8 m.
    const float unit = 0.9f / 1080.0f / 1.8f * g_mkScale;
    f.tanHalf[0] = 0.5f * g_mkCanvasW / kMkCols * unit;
    f.tanHalf[1] = 0.5f * 1080.0f / kMkRows * unit;
    for (int e = 0; e < 2; ++e) {
        memcpy(f.cam[e].pos, g_eyeCam[e].pos, 24); memcpy(f.cam[e].R, g_eyeCam[e].R, 12); memcpy(f.cam[e].F, g_eyeCam[e].F, 12);
        memcpy(f.cam[e].U, g_eyeCam[e].U, 12); memcpy(f.cam[e].e, g_eyeCam[e].e, 24);
    }
}

// One element drawn in its cell; its place and the ground strand are put back after and it is marked dirty.
static void MkDrawMember(const MkMember& m, void* ctx, float dt, bool control) {
    uint8_t* el = m.root;
    float pos[4], np[4];
    memcpy(pos, el + 0xf0, 16);
    memcpy(np, pos, 16);
    np[0] += (g_mkFrame.it[m.cell].cell[0] - 0.5f) * g_mkCanvasW - m.canvas[0];
    np[1] += (g_mkFrame.it[m.cell].cell[1] - 0.5f) * 1080.0f - m.canvas[1];
    memcpy(el + 0xf0, np, 16);
    el[0xd0] = 1;
    if (!control) {
        const float sa = m.strand ? MkAt<float>(m.strand, 0x8c) : 0.0f;
        if (m.strand) MkAt<float>(m.strand, 0x8c) = 0.0f;
        o_mkElem(el, ctx, dt, 0);
        if (m.strand) MkAt<float>(m.strand, 0x8c) = sa;
        InterlockedIncrement(&c_mkCells);
    }
    memcpy(el + 0xf0, pos, 16);
    el[0xd0] = 1;
}

static void MkCells(void* ctx, float dt, bool control) {
    __try {
        for (int i = 0; i < g_mkMemN; ++i) MkDrawMember(g_mkMem[i], ctx, dt, control);
    } __except (EXCEPTION_EXECUTE_HANDLER) { InterlockedIncrement(&c_mkFault); }
}

// Doubled subtitles (build 297). The game draws a second HUD layer, the subtitles, after the
// menus: exe+0x36189b0, once per view into that view's half of the UI target (the first layer is H_MkRect's). A held menu shows
// the whole target on the flat panel, so the line came twice, each copy squeezed to half width. While such a panel is held that
// layer is drawn once over the whole target (the HUD canvas already has its shape) and the right copy is left out.
// The layout check that ends a held menu compares the two halves, which then always differ: while the layer has something visible,
// every kHeldTest s one frame is drawn the plain way for that check only and not shown (XrSubmitFrame uiPass 2).
// [Fix] HeldHudOnce (default 1), live `heldhud 0|1`.
using FnOvRect = void*(__fastcall*)(uint8_t*, void*, float, uint8_t*);
static FnOvRect o_ovRect;
static volatile int g_heldHudOnce = 1;
static const double kHeldTest = 0.2;
static bool g_onceNow = false, g_onceTest = false;   // this frame: layer drawn once / drawn plain for the check
static bool g_onceSkip = false;                      // this frame: right copy left out
static int g_heldLeaves = 0;                         // visible end pieces of the layer in the last held frame
static double g_onceT = 0;                           // last held frame with something visible in the layer
static volatile LONG c_heldOnce = 0, c_heldTest = 0;
static bool MkVisible(uint8_t* el) {  // the element draw's own test (exe+0x36fdd98)
    return MkAt<float>(el, 0x8c) > 0.0f && MkAt<float>(el, 0xa0) > 0.0f && ((el[0x70] && el[0x71]) || MkAt<float>(el, 0xa8) > 1e-6f);
}
static int OvLeaves(uint8_t* el, int depth) {
    if (!el || depth > 12 || !MkVisible(el)) return 0;
    int n = 0;
    const int32_t c1 = MkAt<int32_t>(el, 0x60), c2 = MkAt<int32_t>(el, 0x50);
    if (c1 <= 0 && c2 <= 0) return 1;
    if (c1 > 0 && c1 < 4096) for (int i = 0; i < c1; ++i) n += OvLeaves(MkAt<uint8_t**>(el, 0x68)[i], depth + 1);
    if (c2 > 0 && c2 < 4096) for (int i = 0; i < c2; ++i) n += OvLeaves(MkAt<uint8_t**>(el, 0x58)[i], depth + 1);
    return n;
}
static int OvCount(uint8_t* vp) {
    __try {
        uint8_t* hud = MkAt<uint8_t*>(vp, 0x610);
        if (!hud) return 0;
        const int32_t c = MkAt<int32_t>(hud, 0x1e68);
        uint8_t** list = MkAt<uint8_t**>(hud, 0x1e70);
        int n = 0;
        if (list && c > 0 && c < 4096) for (int i = 0; i < c; ++i) n += OvLeaves(list[i], 0);
        return n;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return 1; }  // unknown: keep the check frames going
}

static void* __fastcall H_OvRect(uint8_t* vp, void* ctx, float dt, uint8_t* view) {
    int32_t* rc = reinterpret_cast<int32_t*>(view + 0x1f0);
    const int half = g_renderW / 2;
    if (rc[0] == half && rc[2] == 2 * half) {
        const bool skip = g_onceSkip;
        g_onceSkip = false;
        return skip ? nullptr : o_ovRect(vp, ctx, dt, view);
    }
    g_onceNow = g_onceTest = g_onceSkip = false;
    if (!g_heldHudOnce || !g_heldMenuOn || !g_heldMenuWhole || g_uiFull || g_rectsFor != 2 || rc[0] != 0 || rc[2] != half) {
        g_heldLeaves = 0;
        return o_ovRect(vp, ctx, dt, view);
    }
    static double s_test = 0;
    const double now = Now();
    if (g_heldLeaves > 0 && now - g_onceT > 0.5) s_test = now;
    if (g_heldLeaves > 0 && now - s_test >= kHeldTest) {
        s_test = now;
        g_onceTest = true;
        InterlockedIncrement(&c_heldTest);
        void* r = o_ovRect(vp, ctx, dt, view);
        g_heldLeaves = OvCount(vp);
        g_onceT = now;
        return r;
    }
    rc[2] = 2 * half;
    void* r = o_ovRect(vp, ctx, dt, view);
    rc[2] = half;
    g_onceSkip = true;
    const int was = g_heldLeaves;
    g_heldLeaves = OvCount(vp);
    if (g_heldLeaves > 0) {
        if (!was) { s_test = now; Log("HELDHUD subtitle layer drawn once over the whole panel (%d visible pieces; frames %ld, check frames %ld)", g_heldLeaves, c_heldOnce, c_heldTest); }
        g_onceNow = true;  // the halves differ by design: no layout check on this frame
        g_onceT = now;
        InterlockedIncrement(&c_heldOnce);
    }
    return r;
}

static void* __fastcall H_MkElem(uint8_t* el, void* ctx, float dt, uint8_t dirty) {
    const int pass = t_mkPass;
    if (pass == 0 || pass == 3) return o_mkElem(el, ctx, dt, dirty);
    if (pass == 1) {
        for (int i = 0; i < g_mkMemN; ++i)
            if (g_mkMem[i].root == el) { if (dirty) el[0xd0] = 1; return nullptr; }  // as the game does for a hidden element
        return o_mkElem(el, ctx, dt, dirty);
    }
    if (pass == 2) {
        t_mkPass = 3;
        MkCells(ctx, dt, false);
        t_mkPass = 4;
    }
    return nullptr;
}

static void* __fastcall H_MkRect(uint8_t* vp, void* ctx, uint8_t* view, float dt) {
    const int mode = g_mkMode;
    if (!MkLive() || !g_mkLogic || !g_poseValid || g_mkUpdSerial + 3 < g_poseSerial) return o_mkRect(vp, ctx, view, dt);
    int32_t* rc = reinterpret_cast<int32_t*>(view + 0x1f0);
    const int half = g_renderW / 2;
    const bool left = rc[0] == 0 && rc[2] == half, right = rc[0] == half && rc[2] == 2 * half;
    static int s_logged = 0;
    if (s_logged < 6) { ++s_logged; Log("MARK hud pass rect %d,%d..%d,%d on thread %lu, rects for %d", rc[0], rc[1], rc[2], rc[3], GetCurrentThreadId(), int(g_rectsFor)); }
    if (left) {
        InterlockedIncrement(&c_mkLeft);
        MkBuild();
        if (mode == 2) { MkCells(ctx, dt, true); return o_mkRect(vp, ctx, view, dt); }
        t_mkPass = g_mkFrame.n ? 1 : 0;
        void* r = o_mkRect(vp, ctx, view, dt);
        t_mkPass = 0;
        if (g_rectsFor == 3 && g_mkFrame.n) {  // one view drawn (Rebuilt Stereo, alternate eye): the right copy is an extra pass
            int32_t keep[4];
            memcpy(keep, rc, 16);
            rc[0] = half; rc[2] = 2 * half;
            t_mkPass = 2;
            o_mkRect(vp, ctx, view, dt);
            g_mkDrawn = t_mkPass == 4;
            t_mkPass = 0;
            memcpy(rc, keep, 16);
        }
        return r;
    }
    if (right && mode != 2 && g_mkFrame.n && g_mkSerial == g_poseSerial) {
        InterlockedIncrement(&c_mkRight);
        t_mkPass = 2;
        void* r = o_mkRect(vp, ctx, view, dt);
        g_mkDrawn = t_mkPass == 4;
        t_mkPass = 0;
        return r;
    }
    return o_mkRect(vp, ctx, view, dt);
}

static void MkInstall() {
    g_heldHudOnce = IniInt(L"Fix", L"HeldHudOnce", 1);
    Hook(S_HUDOVER, H_OvRect, &o_ovRect);
    const int m = IniInt(L"Lab", L"Markers3D", -1);
    if (!m) return;
    uint8_t* u = g_sigs[S_MKUPDATE].at;
    if (!u || !g_sigs[S_MKPROJ].at || !g_sigs[S_MKRECT].at || !g_sigs[S_MKELEM].at || !g_sigs[S_MKHALF].at || u[0x4b4] != 0xE8 || u[0xc98] != 0xE8) {
        Log("MARK not installed: a signature or call site is missing");
        return;
    }
    g_mkRet1 = u + 0x4b9;
    g_mkRet2 = u + 0xc9d;
    g_mkHalf = reinterpret_cast<FnMkHalf>(g_sigs[S_MKHALF].at);
    const bool ok = Hook(S_MKPROJ, H_MkProj, &o_mkProj) && Hook(S_MKUPDATE, H_MkUpdate, &o_mkUpdate) && Hook(S_MKELEM, H_MkElem, &o_mkElem) && Hook(S_MKRECT, H_MkRect, &o_mkRect);
    g_mkInstalled = ok;
    g_mkMode = !ok ? 0 : m < 0 ? g_set.worldMarkers : std::clamp(m - 1, 0, 3);  // [Lab] Markers3D: 1 = hooks in, mode 0; 2, 3, 4 = mode 1, 2, 3 from the start
    Log("MARK markers in the world: hooks %s, mode %d", ok ? "in" : "FAILED", int(g_mkMode));
}

static bool MkCommand(const std::string& c, double v) {
    if (c == "heldhud") { g_heldHudOnce = int(v); Log("LAB held panel subtitle layer drawn once %d (frames %ld, check frames %ld, visible pieces %d)", g_heldHudOnce, c_heldOnce, c_heldTest, g_heldLeaves); return true; }
    if (c == "markers3d") {
        g_mkMode = g_mkInstalled ? std::clamp(int(v), 0, 3) : 0;
        Log("LAB markers in the world mode %d (0 off, 1 on, 2 control, 3 cells only)%s", int(g_mkMode), g_mkInstalled ? "" : ", hooks not in ([Lab] Markers3D=1)");
        return true;
    }
    if (c == "markscale") { g_mkScale = std::clamp(float(v), 0.2f, 5.0f); Log("LAB marker size %.2f", g_mkScale); return true; }
    if (c == "markprobe") { InterlockedExchange(&g_mkProbe, LONG(v)); Log("LAB marker probe: the next %d updates", int(v)); return true; }
    return false;
}
