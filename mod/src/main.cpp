// Death Stranding VR, build 1 (Phase 1: native stereo plus the basic mod menu).
// winhttp.dll proxy. Hooks from HOOK_MAP.md by signature. Both eyes are drawn from the same game tick through the engine's
// own two-rectangle path (viewport_set_rects, two views side by side in one target, HOOK_MAP 8.4 and 10), each eye with its
// own camera and frustum from the headset, and copied out of the scene texture before the UI is laid over it.
// MIT licence, scubasteve2365. MinHook (BSD 2-clause) by Tsuda Kageyu. OpenXR loader (Apache 2.0) by the Khronos Group.
#include <winsock2.h>
#include <windows.h>
#include <intrin.h>
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cstdarg>
#include <string>
#include <vector>
#include <unordered_map>
#include <ws2tcpip.h>
#include <d3d12.h>
#include <dxgi1_4.h>
#include "MinHook.h"
#include <psapi.h>
#include <tlhelp32.h>
#include "nvsdk_ngx_defs.h"
#include "nvsdk_ngx_params.h"
#include "xr.h"
#include <roapi.h>
#include <windows.gaming.input.h>
#include <wrl/client.h>
#include <wrl/wrappers/corewrappers.h>
#include <setupapi.h>
#include <hidsdi.h>

#define BUILD_NUMBER 297  // 297: release 1.2 = 296 + subtitles once on flat panels ([Fix] HeldHudOnce). 296: 295 + HUD row Markers in the world ([HUD] WorldMarkers, default on). 295: lab markers in the 3D world. 294: release 1.1.1 = 293 + PS5 DualSense for the mod menu (dualsense.inc, not tested with a real pad) and the menu key alone works whichever window is in front (logged). 293: release 1.1 = 292 with the version set to 1.1, nothing else. 292: 291 + LightVolumeEye only with two eye views and no sink mirror (Steve's shade line down the middle at the sink and in cutscenes before the snap to 3D). 291: 290 + mist per eye leaves whole-width views alone (sink mirror reflection, MirrorMono 2: Steve's shade line down the middle). 290: 289 + [Fix] PivotPitch default 2 (GitHub issue 1: in the private room the view follows the game's pitch while the camera turns in place, so every option prompt can be aimed at). 289: combined: 288 (MirrorStereo default 2: sink mirror in 3D; DlssOddWidth default 1: per-eye DLSS on odd render widths, Steve's Rebuilt Stereo blur) + HUD thread's 285 ([Fix] HeldMenuLayoutSlow). 285: 284 + UI layout slow rules ([Fix] HeldMenuLayoutSlow: window on a full-screen dimmer, small window; Steve's cut-off mission complete window on build 284). 288: 287 + lab MirrorStereo (mirrormono 2/3: sink mirror in 3D, view 1 alternates eyes in the right half, other eye held; per-eye DLSS on the right half; off, default stays 1 = flat). 287: 286 + per-eye DLSS refusal logged, lab [Lab] DlssOddWidth / live dlssodd (Rebuilt Stereo on an odd render width, Steve's L/M blur; off). 286: 284 + [Fix] MirrorMono default on (private room sink mirror: the game draws the reflection with view 0, mode 2, both rectangles whole width; view 0 left to the game, view 1 drawn in the right half, both eyes get it; GitHub issue 2) + lab mode0fix, rectfix, vpdump (probes, off). 284: 283 + [Fix] ChiralBothViews default on (BTs in both eyes; RigB: both eyes equal with samepoint, parallax right, GPU cost 0). 283: lab [Lab] TagSites / live tagsites (two more last-view tag effect groups; off) + crash thread's 281 (EffectViewTables bit 8, BT tar crash) merged with lab 282 (281 + lab [Lab] ChiralBothViews / live chiral (BTs' particle draw for every view, BT_ONE_EYE_ANSWER 1a+1b; off). lab 281: lab 280 + lab [Lab] MainOnlyGates / live mainonly (bits 1/2/4 NOP three main-view-only branches, for the BT in one eye; off).; lab 280 = 279 + lab 277b BT replay). 281: 280 + [Fix] EffectViewTables bit 8 = shared entry at the line effect update (exe+0x29a5d5b), split from bit 4 (effect table update, exe+0x365f7fd); BT tar crash split. 280: 279 + the failure line lists the stream's subobject types and the input layout pointer (empty vertex layout hunt). 279: 278 + lab [Lab] PsoFailDump=1 writes the shaders of a refused pipeline beside the game (DeathStrandingVR_pso_<vs|ps>_<hash>.dxbc). 278: 277 + [Fix] PipelineRescue=2 (default): when every rescue try is refused, the game gets a pipeline that draws nothing (same root signature, targets and depth format, the mod's empty shaders), so a refused effect is missing instead of the game stopping (Steve's BT capture crash); lab psofailall. 277: 276 + pipeline rescue first tries the game's own root signature (High-res textures rewrites static samplers; Steve's BT capture crash), failure line names the root signature and DXBC parts, lab psofail. 276: 275 + 271 (ParticleLightingOneEye) + 272 (held menu by UI layout), combined. 272: 270 + held menu by UI layout ([Fix] HeldMenuLayout, UI target halves compared on the GPU; Steve's cut-off morphine delivery terminal, 2026-12-21). 275: 273 + [Fix] EffectViewTables bit 4, shared entry (both views use the first entry: scan wave and route line in both eyes; default 7; 274 tried entry order, left wave weaker). 273: 270 + [Fix] EffectViewTables (scan wave, route line, holograms with two views; SCAN_HOLO_ANSWER F1+F2, lab effviews), build 269 probes behind [Lab] ScanProbes. 271: 270 + [Fix] ParticleLightingOneEye (default 1: right view skips LightSampling, uses the left view's particle light samples; one-eye dust/smoke), live lsoneeye. 270: 269 + lab save switch ([Lab] SaveAccountId) hooked from DllMain, its calls logged (stopped working under veearelab with the Dec 2026 Steam client). 269: 268 + lab fsprobe (ForwardSorter input per view) and iaprobe (render item add sites), scan wave lead. 268: 267 + lab: [Fix] HeldUiOneRect (heldrectsui from the ini, doubled Codec subtitles), LSFIX two-view log lines and lab modes 4/5 (skip one view's LightSampling) for Steve's one-eye smoke, BTs, water (2026-12-20). 267: 266 + GPU breadcrumbs per render job ([Fix] GpuBreadcrumbs), lab gpumark/gpumarkreport. 266: 265 + GPU crash record (DRED, [Fix] GpuCrashLog), GPU names logged, lab removedevice. 265: 264 + upload pool kind 0 raised 124 -> 256 MB ([VR] UploadPoolMB) and UPLOAD log line (Steve RigA crash 2026-12-20). 264: 263 + pipeline watch: failed pipeline creations logged with their desc, [Fix] PipelineRescue (player crash with the scanner in Native, Dx12-ErrorCode 0x80070057), psolog, draw census stacks. 263: 262 + a log line for every stick click with where the mod saw it (GitHub issue 1 follow-up). 262: 1.0.1 test: menu combo from the game's own pad reads when the mod's own XInput read sees no pad (GitHub issue 1). Before: 261 = release candidate 2: 260 + menu text (DEVELOPER tab name fits, Stereo row reads Native while DLSS is off); release candidate 1 for version 1.0 = build 253 (251 + 252 truck straps + 255 LightSamplingPerEye off) merged with main; history in git and HANDOFF.md
static bool MovieOnScreen();
static double MovieClosedAgo();          // seconds since the last full-size movie closed (1e9 if none)
static volatile int g_afterMovieMs = 4000;  // [Fix] AfterMovieStereoMs
static volatile int g_movieOneView = 1;     // [Fix] MovieOneView
#define MOD_VERSION "1.2"
#define MOD_VERSION_W L"1.2"

static const char* const kNames[] = {
#include "winhttp_names.inc"
};
extern "C" void* g_realWinhttp[sizeof(kNames) / sizeof(kNames[0])] = {};

static FILE* g_log = nullptr;
static CRITICAL_SECTION g_logCs;
static std::wstring g_dir, g_ini;
static uint8_t* g_base = nullptr;
static size_t g_textBeg = 0, g_textEnd = 0;
static LARGE_INTEGER g_qpf;

void Log(_In_z_ _Printf_format_string_ const char* fmt, ...) {
    if (!g_log) return;
    char buf[2048];
    va_list a;
    va_start(a, fmt);
    vsnprintf(buf, sizeof(buf), fmt, a);
    va_end(a);
    EnterCriticalSection(&g_logCs);
    SYSTEMTIME st;
    GetLocalTime(&st);
    fprintf(g_log, "%02d:%02d:%02d.%03d %s\n", st.wHour, st.wMinute, st.wSecond, st.wMilliseconds, buf);
    fflush(g_log);
    LeaveCriticalSection(&g_logCs);
}

static double Now() {
    LARGE_INTEGER t;
    QueryPerformanceCounter(&t);
    return double(t.QuadPart) / double(g_qpf.QuadPart);
}

// ---------------------------------------------------------------- settings file (DeathStrandingVR.ini, every change saved at once)
struct Settings {
    int resolution = 100;    // percent of the size OpenXR recommends, per eye (next launch)
    int hudMode = 0;         // 0 Fixed, 1 Follows head, 2 Hidden
    int worldMarkers = 1;    // 1: marker icons stand at their place in the world (build 296), 0: on the HUD panel as the game draws them
    int hudSize = 160, hudX = 0, hudY = -10, hudDist = 180;   // centimetres
    int menuSize = 110, menuX = 0, menuY = -10, menuDist = 140;
    int menuKey = VK_INSERT;
    int decoupledPitch = 1;  // 1: the game camera's up/down tilt does not tilt the VR view (Steve, 2026-11-26: On by default)
    int worldScale = 100;    // percent, third person value; scales the eye separation and head movement handed to the game (build 57)
    int view = 0;            // 0 third person (default), 1 first person; first person always runs at world scale 100 (Steve, 2026-11-30)
};
static Settings g_set;
static int g_resolutionNow = 100;  // the one this launch runs at
static int IniInt(const wchar_t* sec, const wchar_t* key, int def) { return static_cast<int>(GetPrivateProfileIntW(sec, key, def, g_ini.c_str())); }
static void IniPut(const wchar_t* sec, const wchar_t* key, int v) {
    wchar_t b[32];
    swprintf_s(b, L"%d", v);
    WritePrivateProfileStringW(sec, key, b, g_ini.c_str());
}
static void LoadSettings() {
    g_set.resolution = std::clamp(IniInt(L"VR", L"Resolution", 100), 50, 200);
    g_set.hudMode = std::clamp(IniInt(L"HUD", L"Mode", 0), 0, 2);
    g_set.worldMarkers = IniInt(L"HUD", L"WorldMarkers", 1) ? 1 : 0;
    g_set.hudSize = std::clamp(IniInt(L"HUD", L"Size", 160), 40, 400);
    g_set.hudX = std::clamp(IniInt(L"HUD", L"Left", 0), -150, 150);
    g_set.hudY = std::clamp(IniInt(L"HUD", L"Up", -10), -150, 150);
    g_set.hudDist = std::clamp(IniInt(L"HUD", L"Distance", 180), 50, 500);
    g_set.menuSize = std::clamp(IniInt(L"Menu", L"Size", 110), 40, 300);
    g_set.menuX = std::clamp(IniInt(L"Menu", L"Left", 0), -150, 150);
    g_set.menuY = std::clamp(IniInt(L"Menu", L"Up", -10), -150, 150);
    g_set.menuDist = std::clamp(IniInt(L"Menu", L"Distance", 140), 50, 500);
    g_set.menuKey = std::clamp(IniInt(L"Menu", L"Key", VK_INSERT), 1, 254);
    g_set.decoupledPitch = IniInt(L"VR", L"DecoupledPitch", 1) ? 1 : 0;
    g_set.worldScale = std::clamp(IniInt(L"VR", L"WorldScale", 100), 50, 200);
    g_set.view = IniInt(L"VR", L"View", 0) == 1 ? 1 : 0;
    g_resolutionNow = g_set.resolution;
}
static void SaveSettings() {
    IniPut(L"VR", L"Resolution", g_set.resolution);
    IniPut(L"HUD", L"Mode", g_set.hudMode);
    IniPut(L"HUD", L"WorldMarkers", g_set.worldMarkers);
    IniPut(L"HUD", L"Size", g_set.hudSize);
    IniPut(L"HUD", L"Left", g_set.hudX);
    IniPut(L"HUD", L"Up", g_set.hudY);
    IniPut(L"HUD", L"Distance", g_set.hudDist);
    IniPut(L"Menu", L"Size", g_set.menuSize);
    IniPut(L"Menu", L"Left", g_set.menuX);
    IniPut(L"Menu", L"Up", g_set.menuY);
    IniPut(L"Menu", L"Distance", g_set.menuDist);
    IniPut(L"Menu", L"Key", g_set.menuKey);
    IniPut(L"VR", L"DecoupledPitch", g_set.decoupledPitch);
    IniPut(L"VR", L"WorldScale", g_set.worldScale);
    IniPut(L"VR", L"View", g_set.view);
}
// World scale in use: first person always runs at 100 percent; the stored third person value comes back when the view switches back.
static float EffectiveWorldScale() { return g_set.view == 1 ? 1.0f : g_set.worldScale / 100.0f; }
static void ApplyPanels() {
    XrSetHud(g_set.hudMode, g_set.hudSize / 100.0f, g_set.hudX / 100.0f, g_set.hudY / 100.0f, g_set.hudDist / 100.0f);
    XrSetMenuPlace(g_set.menuSize / 100.0f, g_set.menuX / 100.0f, g_set.menuY / 100.0f, g_set.menuDist / 100.0f);
}

// ---------------------------------------------------------------- signature scan (fast: first fixed run located with memchr)
static uint8_t* Scan(const char* pat, int* count) {
    std::vector<int> b;
    for (const char* p = pat; *p;) {
        if (*p == ' ') { ++p; continue; }
        if (p[0] == '?') { b.push_back(-1); p += (p[1] == '?') ? 2 : 1; continue; }
        b.push_back(int(strtoul(std::string(p, 2).c_str(), nullptr, 16)));
        p += 2;
    }
    uint8_t* found = nullptr;
    int n = 0;
    const size_t len = b.size();
    size_t anchor = 0;
    while (anchor < len && b[anchor] < 0) ++anchor;
    const uint8_t first = static_cast<uint8_t>(b[anchor]);
    const uint8_t* beg = g_base + g_textBeg;
    const uint8_t* end = g_base + g_textEnd;
    for (const uint8_t* q = beg + anchor; q + (len - anchor) <= end;) {
        q = static_cast<const uint8_t*>(memchr(q, first, size_t(end - q)));
        if (!q || q + (len - anchor) > end) break;
        const uint8_t* m = q - anchor;
        size_t k = 0;
        for (; k < len; ++k) if (b[k] >= 0 && m[k] != b[k]) break;
        if (k == len) { if (!found) found = const_cast<uint8_t*>(m); ++n; }
        ++q;
    }
    *count = n;
    return found;
}

struct Sig { const char* name; const char* pat; int adj; uint8_t* at; };
static Sig g_sigs[] = {
    {"camera_state_set", "48 81 EC ?? ?? ?? ?? C5 F8 10 02 C5 F8 11 01 C5 FB 10 4A 10 C5 FB 11 49 10 48 8B D9", -16},
    {"camera_state_set_call_viewport", "49 8B D4 89 BC 24 ?? ?? ?? ?? 48 8D 8C 24 ?? ?? ?? ?? E8 ?? ?? ?? ?? E8", 18},
    {"camera_state_set_call_single", "48 8B D7 44 89 AD ?? ?? ?? ?? 48 8D 8D ?? ?? ?? ?? E8 ?? ?? ?? ?? 48 8B 15", 17},
    {"game_view_update", "48 2B E0 C5 F8 29 B4 24 ?? ?? ?? ?? C5 F8 29 BC 24 ?? ?? ?? ?? 48 8B 05 ?? ?? ?? ?? 48 33 C4 48 89 85 ?? ?? ?? ?? 48 89 9C 24", -20},
    {"swapchain_present", "45 84 C9 74 1D 8B 90 ?? ?? ?? ?? 83 FA 01 73 06 41 8D 52 01 EB 0F B8 ?? ?? ?? ?? 3B D0", -23},
    {"frame_limiter", "48 8B 05 ?? ?? ?? ?? 8B 1D ?? ?? ?? ?? 44 0F B6 05 ?? ?? ?? ?? 8B 88 ?? ?? ?? ?? C7 80 ?? ?? ?? ?? ?? ?? ?? ?? 48 8B 15 ?? ?? ?? ?? 8D 41 C5 44 0F B6 8A", -6},
    {"game_module_update", "48 33 C4 48 89 45 00 48 8B F9 48 8B 0D ?? ?? ?? ?? 48 8B 01 FF 90 ?? ?? ?? ?? 84 C0", -22},
    {"viewport_set_rects", "48 8B F9 48 81 C1 ?? ?? ?? ?? 41 8B F0 48 8B DA 39 01 74 0C 45 33 C0 8B D0 E8", -17},
    {"main_view_index_set_call", "43 8D 04 1A 03 F8 89 7C 24 40 8D 4F FF E8 ?? ?? ?? ?? 33 D2 48 8D 8D ?? ?? ?? ?? E8", 13},
    {"view_manager_get_main_rect", "48 8D 54 24 20 48 8B D9 FF 90 ?? ?? ?? ?? 83 38 00 7E 42 48 8B 03 48 8D 54 24 20 48 8B CB", -16},
    {"view_modes_init", "66 C7 44 24 30 00 03 48 63 D3 33 C9 E8 ?? ?? ?? ?? 4C 8B C8 48 85 C0 74 06 89 1D ?? ?? ?? ?? 48 8D 4C 24 30 49 8B D1 4C 8B C2 48 FF C2 4D 85 C0 74 06 0F B6 01 41 88 00 48 FF C1 4C 8D 44 24 30 48 8B C1 49 2B C0 48 3B C3 75 DC 48 8D 0D ?? ?? ?? ?? 89 1D ?? ?? ?? ?? 4C 89 0D", 0},
    {"wndproc", "48 8D 6C 24 40 48 8B 05 ?? ?? ?? ?? 48 33 C5 48 89 85 ?? ?? ?? ?? 48 8B 3D", -20},
    {"final_composite", "48 8B 05 ?? ?? ?? ?? 48 33 C4 48 89 45 60 49 89 5B 18 4C 8B E9 48 8B 8D", -22},
    {"video_settings_apply_call_poll", "4C 8D 05 ?? ?? ?? ?? 40 88 3D ?? ?? ?? ?? 49 8B D5 48 8B CE E8 ?? ?? ?? ?? C5 FE 6F 05", 0},
    {"game_render_call", "48 8B 15 ?? ?? ?? ?? 45 32 FF 48 8B 01 48 81 C2 ?? ?? ?? ?? FF 90 ?? ?? ?? ?? EB 28", 0},
    {"ppcn_compose_optical", "F7 05 ?? ?? ?? ?? 00 00 01 00 74 1D 80 BB 24 07 00 00 00 74 14 BA 20 00 00 00 C7 81 F0 21 00 00 1C 00 00 00 8D 4A FF EB 08 BA 1E 00 00 00 8D 4A FF F7 05 ?? ?? ?? ?? 00 00 02 00 74 38 80 BB 3D 07 00 00 00 74 2F C5 FA 10 83 44 07 00 00 C4 C1 78 2F C0 76 20 8B 83 40 07 00 00", 0},
    {"deferred_view_cull_mask", "BB 30 88 EC 00 E8 ?? ?? ?? ?? 44 3B F8 75 1B 8B 8E 50 05 00 00 85 C9 74 0C 83 E9 01 75 0C BB 30 08 EE 00 EB 05 BB 30 08 ED 00", 0},
    {"scratch_fatal", "83 B9 84 00 00 00 00 41 8B F9 41 8B D8 88 54 24 38 0F 85", -0x19},
    {"scratch_reset", "48 85 C9 74 16 48 8B 01 FF 50 08 C7 83 ?? ?? ?? ?? ?? ?? ?? ?? 48 83 C4 20 5B C3 8B 43 40 C7 83 ?? ?? ?? ?? ?? ?? ?? ?? 89 83 ?? ?? ?? ?? 8B 43 40 2B 83 ?? ?? ?? ?? 89 83 ?? ?? ?? ?? 48 83 C4 20 5B C3 CC CC CC CC CC CC CC CC CC CC CC CC", -16},
    {"halfres_composite_gate", "48 8B 45 98 48 89 44 24 28 48 8B 45 A0 48 89 44 24 20 E8 ?? ?? ?? ?? 41 8B 87 ?? ?? ?? ?? 83 E0 03 0F BD D8 E8 ?? ?? ?? ?? 3B D8 75 46", 36},
    {"clouds_view0_pick", "C5 FC 28 05 ?? ?? ?? ?? C5 F8 10 0D ?? ?? ?? ?? 4C 8B 63 50 4C 8D 44 24 60 C5 FC 11 44 24 70", 16},
    {"light_history_main_gate", "48 8B 87 ?? ?? ?? ?? 49 89 86 ?? ?? ?? ?? 48 8B 87 ?? ?? ?? ?? 49 89 86 ?? ?? ?? ?? 4D 85 FF 7E 6E 49 8D 9E ?? ?? ?? ?? 4D 8B E7 66 0F 1F 44 00 00 E8 ?? ?? ?? ?? 3B C5 0F 94 C2 75 20 40 38 B7 ?? ?? ?? ?? 74 17 8B 87 ?? ?? ?? ?? 83 E0 01 48 8B 84 C7 ?? ?? ?? ?? 48 8B 48 10 EB 03", 49},
    {"geom_projparams_width", "E8 ?? ?? ?? ?? C5 F8 57 C0 C5 D0 57 ED C7 44 24 20 ?? ?? ?? ?? 41 B9 ?? ?? ?? ?? 8B 40 08 99 2B C2 D1 F8", 27},
    {"clouds_job_run", "48 33 C4 48 89 84 24 ?? ?? ?? ?? 33 FF 48 8B D9 39 79 48 0F 8E ?? ?? ?? ?? 4D 89 6B E8", -19},
    {"cloud_render", "48 81 EC ?? ?? ?? ?? 48 8B 05 ?? ?? ?? ?? 48 33 C4 48 89 85 ?? ?? ?? ?? 48 8B 42 30 4C 8B F1 C5 F8 10 05 ?? ?? ?? ?? C5 FA 11 5D E0 48 8B CA 4D 8B E0 44 8B A8 ?? ?? ?? ?? 4C 8B FA C5 F8 11 45 F0 E8 ?? ?? ?? ?? 41 8B CD 48 89 44 24 40 81 E1 ?? ?? ?? ?? 7D 07 FF C9 83 C9 FE FF C1 41 80 BE ?? ?? ?? ?? 03", -19},
    {"fullscreen_rect_draw", "C5 F8 29 70 E8 C5 F8 29 78 D8 C5 78 29 40 C8 C5 78 29 48 B8 C5 78 29 50 A8 C5 78 29 58 98 48 8B 05 ?? ?? ?? ?? 48 33 C4 48 89 45 D7", -19},
    {"pixel_to_view_build", "C5 F8 29 78 D8 48 8B 05 ?? ?? ?? ?? 48 33 C4 48 89 84 24 ?? ?? ?? ?? 44 8B 84 24", -20},
    {"cloud_march_draw_call", "44 8B 0B 48 89 44 24 28 8B 43 04 45 33 C0 89 44 24 20 33 D2 49 8B CF E8", 23},
    {"cloud_resolve_draw_call", "48 8D 4D F0 8B 43 04 44 8B 0B 48 89 4C 24 28 49 8B CF 89 44 24 20 E8 ?? ?? ?? ?? 49 8D 9E", 22},
    {"cloud_copy_draw_call", "48 8D 45 F0 44 8B 0B 48 89 44 24 28 41 8B 86 ?? ?? ?? ?? 89 44 24 20 E8", 23},
    {"cloud_pixel_rect_call", "8B 17 4C 8D 4D 10 8B 47 04 4C 8D 45 90 33 C9 89 55 90 48 89 4C 24 30 89 4C 24 20 48 8D 4D 50 89 54 24 38 48 8D 54 24 30 89 45 94 89 44 24 3C E8", 47},
    {"cloud_compute_run", "80 B9 ?? ?? ?? ?? 03 4D 8B E1 4D 8B F0 48 8B FA 48 8B D9 0F 84 ?? ?? ?? ?? 48 89 68 08", -19},
    {"cloud_compute_dispatch_call", "8B 45 8C 41 B9 ?? ?? ?? ?? 83 C0 07 C6 44 24 20 03 99 49 8B CF 83 E2 07 44 8D 04 02 8B 45 88 83 C0 07 41 C1 F8 03 99 83 E2 07 03 D0 C1 FA 03 E8", 47},
    {"lightcompose_compute_gate", "44 38 25 ?? ?? ?? ?? 49 8B CD 49 8B 3E 0F 84 ?? ?? ?? ?? E8 ?? ?? ?? ?? 33 D2 48 8B C8", 0},
    {"occlusion_switch_reads", "80 3D ?? ?? ?? ?? 00 48 8B 46 10 48 89 44 24 60 0F 84 66 02 00 00 80 3D ?? ?? ?? ?? 00 0F 84 59 02 00 00 80 3D ?? ?? ?? ?? 00", 0},
    {"cmd_set_viewport_depth", "C5 F8 2E C2 48 8B FA 48 8B D9 7A 02 74 07 83 89 ?? ?? ?? ?? 02 C5 FA 11 91", -18},
    {"cmd_set_scissor", "8B 42 04 39 81 ?? ?? ?? ?? 75 16 8B 42 08 39 81 ?? ?? ?? ?? 75 0B 8B 42 0C 39 81", -10},
    {"geometry_batch_draw_call", "41 3B C6 74 14 48 8D 8D ?? ?? ?? ?? E8 ?? ?? ?? ?? 45 8B 77 04 41 C1 EE 1D 49 8D 55 D8 44 8B C7 48 8D 8D ?? ?? ?? ?? E8", 39},
    {"forward_copy_bounds_test", "C5 C8 C6 C6 AA C5 F8 2F C1 C5 E0 57 DB C5 E2 2A 98 ?? ?? ?? ?? C5 E8 57 D2 C5 EA 2A 90 ?? ?? ?? ?? C5 D8 57 E4 C5 DA 2A A0 ?? ?? ?? ?? 0F 82 ?? ?? ?? ?? C5 F8 2F D6 0F 82 ?? ?? ?? ?? C5 C8 C6 C6 FF C5 F8 2F C3 0F 82 ?? ?? ?? ?? C5 C8 C6 C6 55 C5 F8 2F E0 0F 82", 45},
    {"lightshaft_enable_gate", "C5 F8 2F C6 0F 92 C0 41 38 1C 24 0F 84 ?? ?? ?? ?? 84 C0 0F 84 ?? ?? ?? ?? 33 D2 48 8D 4D 60", 11},
    {"lightshaft_rsb_store", "8B 48 0C 41 B9 ?? ?? ?? ?? 2B 48 04 C5 F0 57 C9 C5 F2 2A C9 49 8B 0E C5 FA 2A C3 C4 E3 69 21 D0 00 C4 E3 69 21 D1 10 C5 F8 11 55 C0 48 8B 01 C7 44 24 20 ?? ?? ?? ?? FF 90", 55},
    {"inscatter_compute_run", "48 33 C4 48 89 84 24 ?? ?? ?? ?? 80 79 09 00 48 8B FA 48 8B D9 75 1D 48 8D 0D", -17},
    {"inscatter_dispatch_call", "C6 44 24 20 03 41 C1 E8 0F 81 E2 ?? ?? ?? ?? 41 81 E0 ?? ?? ?? ?? 83 C2 07 41 83 C0 07 C1 EA 03 41 C1 E8 03 48 8B CD E8 ?? ?? ?? ?? 48 8B B4 24", 39},
    {"lightshaft_ortho_rect_call", "41 8B 87 ?? ?? ?? ?? 99 F7 F9 48 8D 8D ?? ?? ?? ?? 89 45 E8 41 8B 87 ?? ?? ?? ?? 99 F7 FE 48 8D 55 E0 89 45 EC E8", 37},
    {"lightshaft_projtoworld_set", "E8 ?? ?? ?? ?? 49 8B 0E 4C 8D 85 ?? ?? ?? ?? 49 8B 56 60 48 8B 01 FF 90", 22},
    {"lightshaft_blur_lightpos_set", "C5 FA 10 05 ?? ?? ?? ?? C5 A2 C2 C9 01 C4 C3 79 4A CC 10 C5 FA 11 4D C8 C5 7A 11 55 C0 C5 7A 11 4D C4 48 8B 01 C7 44 24 20 ?? ?? ?? ?? FF 90", 45},
    {"fullrect_triangle_draw", "C5 F8 29 70 E8 C5 F8 29 78 D8 48 8B 05 ?? ?? ?? ?? 48 33 C4 48 89 45 2F 48 8D 55 F7", -19},
    {"clouds_job_sort_key", "E8 ?? ?? ?? ?? 3B C7 0F 85 ?? ?? ?? ?? 8B CF 83 E1 03 C1 E1 19 81 C9 02 30 01 00", 17},
    {"rt_desc_fixup_call", "48 8D 4D F0 8B 85 ?? ?? ?? ?? F7 F3 41 8B D7 89 85 ?? ?? ?? ?? C5 F8 77 E8", 24},
    {"cloud_reproj_matrix_set", "45 33 C0 48 8D 55 50 48 8D 8D ?? ?? ?? ?? E8 ?? ?? ?? ?? 48 8B 03 4C 8D 45 50 49 8B 96 ?? ?? ?? ?? 48 8B CB FF 90", 36},
    {"lc_index_gate_load", "0F B6 1D ?? ?? ?? ?? 4D 8B E9 4C 89 8C 24 D0 00 00 00 48 8B F2 4C 89 84 24 C0 00 00 00", 0},
    {"cubemap_index_gate_clear", "45 38 2F 74 1B 66 44 89 AC 24 E1 00 00 00 44 88 AC 24 E0 00 00 00 44 88 AC 24 E3 00 00 00", 0},
    {"cubemap_index_gate_skip", "45 38 2F 0F 84 ?? ?? ?? ?? 44 39 AC 24 10 02 00 00 0F 8E ?? ?? ?? ?? 41 8B 9E 40 04 00 00", 0},
    {"view_constants_build", "48 81 EC ?? ?? ?? ?? C5 F8 29 70 A8 C5 F8 29 78 98 C5 78 29 40 88 C5 78 29 88 ?? ?? ?? ?? C5 78 29 90 ?? ?? ?? ?? C5 78 29 98 ?? ?? ?? ?? 48 8B 05 ?? ?? ?? ?? 48 33 C4 48 89 45 E0", -20},
    {"video_settings_effect_bytes", "C6 05 ?? ?? ?? ?? 01 0F 95 05 ?? ?? ?? ?? 8B 43 30 83 F8 FF 74 10 85 C0 C6 05 ?? ?? ?? ?? 01", 0},
    {"view_cb_upload", "41 B9 40 03 00 00 C6 44 24 20 01 4C 8B C6 48 8D 4C 24 30 48 8B D3 E8", -0x79},
    {"inscatter_cb_build", "41 57 48 8D 68 C8 48 81 EC ?? ?? ?? ?? C5 F8 10 42 30 C5 F8 5C 62 20 C5 F8 10 4A 20", -17},
    {"tile_visible_callback", "4C 8B DC 55 53 57 41 55 49 8D AB 18 FF FF FF 48 81 EC C8 01 00 00 48 8B 05 ?? ?? ?? ?? 48 33 C4 48 89 45 00 48 63 81 90 00 00 00 4C 8B EA 48 8B 99 98 00 00 00", 0},
    // First person (HOOK_MAP 20): the script function DSCameraInterface.SetEnableForceSubjectiveCameraMode (exe+0x26e6130), whole body.
    {"force_subjective_set", "48 8B 05 ?? ?? ?? ?? C0 E1 07 80 A0 9C 02 00 00 7F 08 88 9C 02 00 00 C5 FA 11 88 08 02 00 00 C3", 0},
    // The Subjective camera module's stay check (vtable 0x3d6f6d0 slot 3, exe+0x26a7470); probe hook only, counts and passes through.
    // DSGameState.GetGameState2 script function (exe+0x2dd36c0): [g_game_state]+8 is the EDSGameStateForScript2 bit set (HUDHideImmediately
    // 0x2000, HUDHideFadeout 0x4000, ...). HOOK_MAP 22.2.
    {"game_state2_get", "48 8B 05 ?? ?? ?? ?? 48 85 C0 74 05 48 8B 40 08 C3", 0},
    {"subjective_stay_check", "4C 8D 81 88 00 00 00 48 8D 51 70 48 8B 0D ?? ?? ?? ?? E8 ?? ?? ?? ?? 0F B6 8B F8 00 00 00", -15},
    // Camera mode event sender (exe+0x26a62b0, HOOK_MAP 22.3): (camera mode, event id) -> entity event [camera mode+0x510]+0x318[id];
    // entering the Subjective module sends id 2. Entries stay in the same order as the S_ enum.
    {"camera_event_send", "40 57 48 83 EC 50 48 8B 81 10 05 00 00 48 63 D2 48 8B 80 18 03 00 00", 0},
    // Light tile index per eye (HOOK_MAP 20.3 B, builds 80+): the two index passes, their box draw call sites, and the context
    // viewport and scissor setter.
    {"lc_index_pass", "C5 78 29 8C 24 A0 04 00 00 48 8B 05 ?? ?? ?? ?? 48 33 C4 48 89 84 24 30 04 00 00 0F B6 1D ?? ?? ?? ?? 4D 8B E9 4C 89 8C 24 D0 00 00 00 48 8B F2 4C 89 84 24 C0 00 00 00 4C 8B F1 84 DB 74 09 80 3D ?? ?? ?? ?? 00 75 09 80 3D ?? ?? ?? ?? 00 74 08 32 DB 88 1D ?? ?? ?? ?? 49 8B 80 90 00 00 00 45 33 FF C4 41 30 57 C9 44 39 38 7F 09 45 39 39 0F 86 ?? ?? ?? ?? 48 89 BC 24 E8 04 00 00 4C 89 A4 24 E0 04 00 00 4C 8D A1 C0 02 00 00", -16},
    {"cubemap_index_pass", "C5 F8 29 70 B8 C5 F8 29 78 A8 C5 78 29 40 98 48 8B 05 ?? ?? ?? ?? 48 33 C4 48 89 84 24 60 03 00 00", -19},
    {"lc_index_box_draw_call_a", "C7 44 24 20 01 00 00 00 C5 F8 11 4C 24 60 41 FF D2 4C 8D 84 24 50 02 00 00 48 8B CE 48 8D 94 24 30 02 00 00 E8", 36},
    {"cubemap_index_box_draw_call", "8B 46 20 89 84 24 88 01 00 00 4C 8D 84 24 50 01 00 00 49 8B CE 48 8D 94 24 20 01 00 00 C5 F8 77 E8", 32},
    {"ctx_set_viewport_scissor", "E8 ?? ?? ?? ?? 8B 07 39 83 F0 04 00 00 75 21 8B 47 04 39 83 F4 04 00 00 75 16 8B 47 08 39 83 F8 04 00 00 75 0B 8B 47 0C 39 83 FC 04 00 00 74 07 83 8B 20 05 00 00 01 C5 F8 10 07 C5 F9 7F 83 F0 04 00 00 48 8B 5C 24 30 48 83 C4 20 5F C3 CC CC CC CC CC CC CC CC CC CC CC CC", -16},
    // Volume light per eye (build 110, Steve's waterfall mist): the VolumeLightAmountPass view loop (exe+0x1cfa7b0) and its call to the
    // bind-clear-unbind of the amount targets (exe+0x1d29cc0, only caller exe+0x1cfaa0f).
    {"volume_light_view_pass", "48 2B E0 48 8B 05 ?? ?? ?? ?? 48 33 C4 48 89 84 24 ?? ?? ?? ?? 48 8B 84 24 ?? ?? ?? ?? 4C 8B F9 48 8B 8C 24", -19},
    // Mist per eye (build 111): the HalfDepthOnly (technique 14) mesh pass exe+0x1c66cd0, called once per view j from the view loop of
    // volume_light_view_pass at exe+0x1cfa980 with the whole two-eye half-res rectangle (WATERFALL_MIST_ANSWER.md round 2).
    {"halfdepth_mesh_pass", "48 8D AC 24 80 E6 FF FF B8 80 1A 00 00 E8 ?? ?? ?? ?? 48 2B E0 48 8B 05 ?? ?? ?? ?? 48 33 C4 48 89 85 70 19 00 00 4C 8B B5 F8 19 00 00", -11},
    {"volume_light_clear_call", "48 8B AC 24 ?? ?? ?? ?? 48 8B D6 48 8B CD E8 ?? ?? ?? ?? 48 8B 54 24 78", 14},
    // Start-up logo sequence state set (build 113): exe+0x3277790, rcx = logo sequence, dl = state (1 SIE logo, 6 Decima logo),
    // show timers at +0xE8..+0xF4. Found by Lyall's DeathStrandingDCFix (MIT, codeberg.org/BPplays/DeathStrandingDCFix,
    // commit ed1431e "Intro Skip"); same idea, MinHook on the function start instead of a mid hook.
    {"intro_logo_state_set", "40 53 48 83 EC 20 44 0F B6 C2 48 8B D9 88 91 A0 00 00 00 41 83 E8 03 74", 0},
    // Entity update interval (build 131): exe+0x23fc44a, the je that skips an entity's update until a whole interval (1/60 s for
    // the cutscene actors and camera) has built up. At 72 fps that skips one frame in six: 12 held frames a second in cutscenes.
    // Patched to jmp (update every frame) by Lyall's DeathStrandingDCFix "Force Entity Updates" (MIT, commit ed1431e); same byte.
    {"entity_update_interval", "41 F7 F1 85 C0 74 ?? 41 8B D1 0F AF D0 8B C1 2B C2 41 89 40 14", 5},
    // Start-up logo sequence tick (build 170, static only): exe+0x3278770, vtable slot 6 of the logo sequence class (vtable
    // exe+0x3e949c8), rcx = sequence, xmm1 = frame time. Adds the frame time to the elapsed time +0xF8 (reset to 0 by every state
    // set), then for logo states 3/5/6/7 compares it with that logo's show time +0xE8/+0xEC/+0xF0/+0xF4 and, once reached, pushes
    // the fade screen +0xA8, which moves to the next logo. Found from the four callers of intro_logo_state_set (RE_NOTES.md).
    {"intro_logo_tick", "48 89 5C 24 10 57 48 83 EC 30 C5 F8 29 74 24 20 48 8B D9 C5 F8 28 F1 E8 ?? ?? ?? ?? C5 CA 58 83 F8 00 00 00", 0},
    // Texture streaming budget (build 156, RE_NOTES "High-res textures round 2"): exe+0x199e870, rcx = render device, returns
    // bytes = min(device +0x5ba694 MB << 20, free video memory), at least 1.5 GB, rounded down to 128 MB. Unique (re\mksig.py).
    {"stream_budget", "4C 8B DC 49 89 5B 10 49 89 6B 18 49 89 73 20 57 48 83 EC 70 48 8B 05 ?? ?? ?? ?? 48 33 C4 48 89 44 24 60 33 C0", 0},
    // Sun shadow render per view (HOOK_MAP 15.3 sun_view_shadow_render_call): the E8 at exe+0x1cec089 in sun_light_view_draw calls
    // exe+0x1d0da10 once per view (7th argument = view index). Build 161 lab probe only ([Lab] SunShadowProbe).
    {"sun_view_shadow_render_call", "44 8B 44 24 64 48 8B 8F ?? ?? ?? ?? 89 44 24 38 48 8D 84 24 ?? ?? ?? ?? 89 5C 24 30 4C 89 7C 24 28 48 89 44 24 20 E8", 38},
    // Local (spot) light shadow renders, per view (RE_NOTES 2026-12-05 "spot light shadows are rendered per view"): called from the
    // per-light draw exe+0x1ced8d0 ("Render Spot-Directed Shadow" / "Spot Cone Shadow") and exe+0x1cef200, each with the view index
    // and reading that view's light record (renderer +0x10 + view x 0x16f0). Function starts, unique (re\mksig.py). Build 162 lab probe.
    {"spot_shadow_render_a", "48 89 5C 24 20 55 56 57 41 54 41 55 41 56 41 57 48 8D AC 24 C0 D8 FF FF", 0},
    {"spot_shadow_render_b", "40 55 53 56 57 41 54 41 55 41 56 41 57 48 8D AC 24 28 DD FF FF", 0},
    // Forward pass scene copy (HOOK_MAP 15.9): the job body and its copy call. Build 163 lab probe ([Lab] ForwardCopyProbe) and copy mode.
    {"fullres_forward_views", "48 33 C4 48 89 84 24 ?? ?? ?? ?? 48 8B 84 24 ?? ?? ?? ?? 4D 8B F1 48 89 84 24", -22},
    {"forward_scene_copy_call", "48 8B CE 48 89 44 24 30 4C 8D 8C 24 ?? ?? ?? ?? 33 C0 4C 8D 84 24 ?? ?? ?? ?? 89 44 24 28 89 44 24 20 E8", 34},
    // Type 1 local light draw, per view (called from the light worker exe+0x1ce9620 at exe+0x1ce98b1; 5th argument = view index).
    // Its light volume draw (exe+0x1cf21d8 -> draw wrapper) runs with the whole two-eye viewport: Sam's pale patch (build 166-168).
    {"light_type1_draw", "4C 8B DC 56 41 54 41 56 48 81 EC 50 0E 00 00 48 8B 05 ?? ?? ?? ?? 48 33 C4 48 89 84 24 80 0D 00 00 C4 C1 7A 10 80 F4 02", 0},
    // Rider judder probe (build 240, re\RIDER_JUDDER_STATIC.md): Sequence update exe+0x24acc60 (rcx = Sequence, frame counter +0x37c),
    // AttachToSequenceLocatorMover update exe+0x247a730 (rcx = mover, entity at +0x48), Player::GetLocalPlayer exe+0x23ca2e0 (ecx = index,
    // entity at Player +0x70), and the PhysicsWorld::AdvanceTime call block exe+0x263e53a (mov rcx,[world global exe+0x578c140]).
    {"sequence_update", "48 89 5C 24 18 55 56 57 41 54 41 55 41 56 41 57 48 81 EC ?? ?? ?? ?? C5 F8 29 74 24 70 48 8B F2", 0},
    {"seq_locator_mover_update", "4C 8B DC 57 41 57 48 81 EC ?? ?? ?? ?? C4 41 78 29 A3", 0},
    {"get_local_player", "48 89 5C 24 10 57 48 83 EC 40 48 8B 05 ?? ?? ?? ?? 48 33 C4 48 89 44 24 30 48 63 D9", 0},
    {"physics_advance_call", "48 8B 0D ?? ?? ?? ?? C5 F8 28 CE E8 ?? ?? ?? ?? 48 8B 05", 0},
    // Build 242 SequenceCarrySmooth (re\RIDER_JUDDER_STATIC.md "Render-side smoothing"): EntityRep::Update exe+0x23753b0 (rcx = EntityRep,
    // entity at rep +0x80; shows lerp(entity +0x108 previous, entity +0xc8 current, t = rep +0x178) in rep +0xa0, previous shown in rep +0xe0,
    // then MsgUpdateBlending / MsgEntityRepUpdate to the component reps). The other three only check the layout the hook relies on:
    // t forced from rep +0x17c when rep +0x1a4 bit 22 is set (exe+0x2375594), the interpolation call on entity +0x108 / +0xc8 (exe+0x23755bd),
    // and Entity::PreUpdate copying +0xc8 to +0x108 (exe+0x2356b70).
    {"entityrep_update", "4C 8B DC 53 48 81 EC 50 01 00 00 48 8B 05 ?? ?? ?? ?? 48 33 C4 48 89 84 24 30 01 00 00", 0},
    {"entityrep_blend_override", "8B C1 C1 E8 16 C5 FA 11 9B 78 01 00 00 A8 01 74 10 C5 FA 10 9B 7C 01 00 00 C5 FA 11 9B 78 01 00 00", 0},
    {"entityrep_interp_call", "4D 8D 81 C8 00 00 00 49 8D 89 08 01 00 00 48 8D 54 24 20 C5 F8 77 E8", 0},
    {"entity_preupdate", "48 8B 81 88 00 00 00 48 C1 E8 1B A8 01 75 41 C5 F8 10 81 C8 00 00 00 C5 F8 11 81 08 01 00 00", 0},
    // Build 244 SequenceCarryAttached (RE_NOTES "rider judder", 2026-12-13 evening): ModelRep MsgUpdateBlending exe+0x23a6780 (rcx = ModelRep,
    // Model at +0x20, EntityRep at +0x28, shown pose WorldTransform at +0x88, previous shown at +0xc8; SkinnedModelRep's blend exe+0x23a68f0
    // calls it at its end) and Model::GetCurrentTransform exe+0x2390b10 (rcx = Model, rdx = out; Model +0xa8 = the game-side matrix provider
    // a Model hung on another entity's helper takes its pose from, sim pose, not the entity's +0xc8).
    {"modelrep_update_blending", "40 57 48 81 EC F0 00 00 00 83 7A 38 00 48 8B F9 75 24 48 8B 41 28 48 8B 88 80 00 00 00", 0},
    {"model_get_current", "48 89 5C 24 18 56 57 41 56 48 81 EC E0 00 00 00 48 83 B9 A8 00 00 00 00 48 8B FA 48 8B F1", 0},
    // MenuModule::Render (HOOK_MAP menu_module_render, exe+0x3665b30): the UI pass into the UI target (build 197 lab probe).
    {"menu_module_render", "48 2B E0 48 8B 05 ?? ?? ?? ?? 48 33 C4 48 89 84 24 ?? ?? ?? ?? 48 8B F9 48 8B DA 48 81 C1", -19},
    // Build 251 CutsceneSmoothAll (RE_NOTES 2026-12-13 "general cutscene judder"): SkinnedModelRep MsgUpdateBlending exe+0x23a68f0 (rcx = rep,
    // animation at +0x20, EntityRep at +0x28, own buffer flip +0x260), the layout check inside it (anim +0x250 picks one of two 0x70 pose
    // records at anim +0x170, t from EntityRep +0x178), and the pose blend exe+0x1d89290 it calls first (rcx out, rdx previous, r8 current,
    // xmm3 t; bones from record +0x30 to +0x38, 0x30 bytes each).
    {"skinnedmodelrep_update_blending", "40 55 53 41 54 48 8D 6C 24 B9 48 81 EC E0 00 00 00 48 8B 05 ?? ?? ?? ?? 48 33 C4 48 89 45 FF", 0},
    {"skinnedmodelrep_pose_records", "49 63 8D 50 02 00 00 4D 8D 85 70 01 00 00 48 6B C1 70 C4 C1 7A 10 9E 78 01 00 00 4C 03 C0 44 88 7D A7 48 83 F1 01 49 8D 95 70 01 00 00", 0},
    {"pose_blend", "40 55 53 57 41 55 41 57 48 8D 6C 24 B0 48 81 EC 50 01 00 00 C5 78 29 8C 24 00 01 00 00", 0},
    // LightSampling (technique 15) for one view and its render context set-up call (HOOK_MAP 15.8 item 4, lightsampling_view,
    // lightsampling_context_call): build 255 lab fix for soft lit effects in one eye only.
    {"lightsampling_view", "48 8D AC 24 ?? ?? ?? ?? B8 ?? ?? ?? ?? E8 ?? ?? ?? ?? 48 2B E0 48 8B 05 ?? ?? ?? ?? 48 33 C4 48 89 85 ?? ?? ?? ?? 48 8B 85 ?? ?? ?? ?? 83 E1 03", -16},
    {"lightsampling_context_call", "C5 F9 7F 85 20 15 00 00 4C 89 B5 ?? ?? ?? ?? C5 F8 11 95 ?? ?? ?? ?? C5 F9 7F 8D D0 14 00 00 C5 F8 77 E8", 34},
    // The game's stop on a failed D3D12 call (exe+0x18f7ce0, ecx = HRESULT, "Dx12-ErrorCode : 0x%x"): build 266 logs the GPU crash record here.
    {"d3d_fatal", "40 53 48 83 EC 40 48 8B 05 ?? ?? ?? ?? 48 33 C4 48 89 44 24 30 48 8D 05 ?? ?? ?? ?? 44 8B C9 48 8D 4C 24 28", 0},
    // ForwardSorter (exe+0x1cf8eb0, called by the job exe+0x1cf60b0): per view, sorts the view's culling result items into the
    // forward technique lists. Build 269 lab probe for the scan wave missing with two views.
    // Effect per-view tables (SCAN_HOLO_ANSWER.md, build 273): the table init sizes each effect's per-view table once, popcount of the
    // view mask (1 while the game loads with one view), and the per-frame lookup wants an exact tag match with view +0x748, so with two
    // views the scan wave, route line and holograms clear their own draw bits. F2: count always 2 (and r8d,3; popcnt ebp,r8d -> mov ebp,2).
    // F1: the lookup accepts an entry that includes the view (xor -> and, je -> jne).
    {"effect_view_count", "80 79 10 00 41 8B D9 48 8B F2 4C 8B F9 74 0B 41 83 E0 03 F3 41 0F B8 E8 EB 05 BD 01 00 00 00", 15},
    {"effect_view_update", "41 38 7C 24 10 74 09 41 8B 87 48 07 00 00 EB 08 48 8B 44 24 40 8B 40 10 24 03 88 41 50", 5},
    {"effect_view_update2", "41 38 7D 20 74 09 41 8B 86 48 07 00 00 EB 08 48 8B 44 24 30 8B 40 10 24 03 88 41 50", 4},
    {"effect_view_match", "C5 F8 10 40 48 C5 F8 11 44 24 38 0F B6 44 24 40 33 C3 A8 03 74 48 48 8B 44 24 28 48 FF C6 49 83 C6 18", 16},
    {"forward_sorter", "44 89 4C 24 20 55 41 55 48 8D AC 24 ?? ?? ?? ?? B8 ?? ?? ?? ?? E8", 0},
    // The per-thread "add one render item to a view's culling result" (exe+0x1d53bb0; rcx = collector, rdx = 0x30-byte item,
    // item +0x20 = part data, +0x28 x +0x2c = its size). Found by a write watch on the result's item count (build 269).
    {"view_item_add", "48 89 5C 24 08 48 89 6C 24 10 48 89 74 24 18 57 41 56 41 57 48 83 EC 30 8B 72 2C 48 8D B9 18 10 00 00", 0},
    // Per visible object per view: tests each render part (pass mask, frustum, size, occlusion) and adds it (exe+0x1c9ae70,
    // only caller object_seen_update exe+0x1d5cc04; rcx = culling query, 5th argument = object + 0x34).
    // object_seen_update (HOOK_MAP 12.5, exe+0x1d5ca70): per visible object per view, before the draw-flag test (+0x28 bit 23 always,
    // bit 24 only when +0x2c == the query's frame +0x590).
    {"object_seen_update", "8B AA ?? ?? ?? ?? 45 33 D2 4C 8B F1 8B 8A ?? ?? ?? ?? 4D 8B E1 4D 8B E8 4C 8B FA 0F BA E5 15", -17},
    // The visibility walk over a range of scene nodes for one culling query (exe+0x1d58690, only caller exe+0x1d5a33f): node flags
    // against the query's masks, bounds against its planes, the occluder test, then object_seen_update.
    {"visibility_walk", "48 89 5C 24 20 55 56 57 41 54 41 55 41 56 41 57 48 8D 6C 24 F0 48 81 EC 10 01 00 00 48 8B 05 ?? ?? ?? ?? 48 33 C4 48 89 45 C8 48 8B 01 45 8B F8", 0},
    {"object_parts_submit", "48 89 5C 24 20 56 57 41 55 41 56 41 57 48 81 EC 20 05 00 00 48 8B 05 ?? ?? ?? ?? 48 33 C4 48 89 84 24 90 04 00 00 C5 F8 10 81 30 0C 00 00", 0},
    // Build 281 lab (RE_NOTES 2026-12-21 "BT static read"): three main-view-only branches (call main view index getter exe+0x1d06c50,
    // cmp, jne) that the BT draw may need for the left view. Each points at the jne; [Lab] MainOnlyGates / live mainonly NOPs it.
    // A exe+0x1d04aea: per view render contexts get list data (main) or identity, 0.0 and a default texture (side views).
    {"main_only_ctxdata", "C5 F8 77 E8 ?? ?? ?? ?? 4C 8D 4C 24 60 3B F8 75 15 49 8B 45 08 49 8B 56 08 48 8B 4E 08 C5 FA 10 10", 15},
    // B exe+0x1cf551e: the main view only calls exe+0x1cb8330 (args job +0xc8, +0xd0).
    {"main_only_call", "45 33 FF EB 06 41 BF 01 00 00 00 E8 ?? ?? ?? ?? 3B C7 75 19 4C 8B 8B D0 00 00 00", 18},
    // C exe+0x1ce8d0a: last frame's texture (view +0x7138) for the main view only.
    {"main_only_history", "4D 8B E7 66 0F 1F 44 00 00 E8 ?? ?? ?? ?? 3B C5 0F 94 C2 75 20 40 38 B7 30 71 00 00 74 17", 19},
    // Build 282 lab (BT_ONE_EYE_ANSWER.md): DSChiralParticleInstance (the BTs' particle draw) keeps one view tag, written per view in
    // its prepare (last view wins) and compared exactly. 1a exe+0x32dfc55 je -> jmp (tag = list mask), 1b exe+0x32df654 xor -> and,
    // exe+0x32df659 jne -> je (tag includes the view). Same shape as EffectViewTables F1.
    {"chiral_tag_write", "41 38 9E ?? ?? ?? ?? 74 0A 43 8B 84 2C ?? ?? ?? ?? EB 08 48 8B 44 24 38 8B 40 10 24 03 88 41 50", 0},
    {"chiral_tag_match", "0F B6 44 24 70 33 C3 A8 03 0F 85 ?? ?? ?? ?? 49 8B 86 ?? ?? ?? ?? 48 85 C0 0F 84 ?? ?? ?? ?? 39 B8", 0},
    // Build 283 lab: the same last-view tag write / exact match in two more effect classes (BT_ONE_EYE_ANSWER leads; which effects is
    // not known). Group A: write exe+0x1c9dea8 (in 1c9dd60), match exe+0x1c9da72 (in 1c9d950). Group B: writes exe+0x331f8f9 and
    // exe+0x331fbd4 (331f740, 331fa70), match exe+0x33239be (33238d0, sete).
    {"tag_a_write", "38 98 D0 00 00 00 74 09 41 8B 87 48 07 00 00 EB 08 48 8B 44 24 30 8B 40 10 24 03 88 41 50", 0},
    {"tag_a_match", "0F B6 44 24 40 33 C3 A8 03 74 48 48 8B 44 24 28 48 FF C6 49 83 C6 20", 0},
    {"tag_b_write1", "41 80 BF 80 00 00 00 00 74 0D 48 8B 44 24 28 8B 80 48 07 00 00 EB 08 48 8B 44 24 40 8B 40 10 24 03 88 41 50", 0},
    {"tag_b_write2", "41 80 BD 80 00 00 00 00 74 0D 48 8B 44 24 28 8B 80 48 07 00 00 EB 08 48 8B 44 24 40 8B 40 10 24 03 88 41 50", 0},
    {"tag_b_match", "0F B6 44 24 28 33 C3 A8 03 0F 94 C0 48 8B 8C 24 E0 00 00 00", 0},
    // Build 295 lab (markers.inc): marker HUD update exe+0x3096960, world to HUD exe+0x329dd60, HUD pass per rectangle exe+0x36170b0,
    // HUD element draw exe+0x36fdd90, canvas half size exe+0x329e9c0.
    {"marker_update", "4C 8B DC 55 41 54 49 8D AB ?? ?? ?? ?? 48 81 EC ?? ?? ?? ?? 48 8B 05 ?? ?? ?? ?? 48 33 C4 48 89 85 ?? ?? ?? ?? 49 89 5B 18 4C 8B E1", 0},
    {"ui_world_to_hud", "40 53 55 56 48 81 EC ?? ?? ?? ?? 48 8B 05 ?? ?? ?? ?? 48 33 C4 48 89 84 24 ?? ?? ?? ?? 48 8B F1", 0},
    {"hud_pass_rect", "48 89 5C 24 08 48 89 74 24 10 57 48 83 EC 30 48 83 B9 ?? ?? ?? ?? 00 49 8B F8", 0},
    {"hud_element_draw", "40 53 41 57 48 83 EC 58 C5 FA 10 81 ?? ?? ?? ?? C5 F8 29 74 24 30", 0},
    {"hud_canvas_half", "4C 8B 05 ?? ?? ?? ?? 49 8B 90 ?? ?? ?? ?? 48 85 D2 74 0A 8B 42 34", 0},
    {"hud_over_rect", "48 89 5C 24 08 48 89 74 24 10 57 48 83 EC 30 48 83 B9 ?? ?? ?? ?? 00 49 8B F9", 0},  // build 297: second HUD layer (subtitles) per rectangle, exe+0x36189b0
};
enum { S_CSS, S_CSS_VP, S_CSS_SINGLE, S_GVU, S_PRESENT, S_LIMITER, S_GMU, S_SETRECTS, S_MVI, S_MAINRECT, S_VIEWMODES, S_WNDPROC, S_FINAL, S_VSPOLL, S_GRCALL, S_PPOPT,
       S_CULLMASK, S_SCRATCH, S_SCRATCHRESET, S_HALFRES, S_CLOUDPICK, S_LIGHTHIST, S_GEOMW, S_CLOUDJOB, S_CLOUDRENDER, S_RECTDRAW, S_PIX2VIEW,
       S_CLOUDMARCH, S_CLOUDRESOLVE, S_CLOUDCOPY, S_CLOUDPIXRECT, S_CLOUDCS, S_CLOUDDISPATCH, S_LCGATE, S_OCCLUSION, S_VPSET, S_SCISSOR, S_BATCHCALL, S_FWDCOPY, S_SHAFTGATE, S_SHAFTRSB, S_INSCATTER, S_INSCATTERDISP, S_SHAFTORTHO, S_SHAFTP2W, S_SHAFTLIGHT, S_FULLRECT, S_CLOUDKEY, S_RTDESC, S_CLOUDREPROJ, S_TILEGATE1, S_TILEGATE2, S_TILEGATE3, S_VIEWCONST, S_FXBYTES, S_VIEWCB, S_INSCB, S_TILEVIS, S_FORCESUBJ, S_GAMESTATE2, S_SUBJCHECK, S_CAMEVENT, S_LCIDXPASS, S_CUBEIDXPASS, S_LCIDXBOX, S_CUBEIDXBOX, S_SETVPSC, S_VOLPASS, S_HALFDEPTHMESH, S_VOLCLEAR, S_INTROLOGO, S_ENTITYUPD, S_INTROTICK, S_STREAMBUDGET, S_SUNVIEWCALL, S_SPOTSHA, S_SPOTSHB, S_FWDVIEWS, S_FWDCOPYCALL, S_LIGHT1, S_SEQUPD, S_SEQLOCMOVER, S_GETPLAYER, S_PHYSCALL, S_REPUPD, S_REPBLEND, S_REPINTERP, S_ENTPRE, S_MRBLEND, S_MODELCUR, S_MENURENDER, S_SKINBLEND, S_SKINLAYOUT, S_POSEBLEND, S_LSVIEW, S_LSCTX, S_D3DFATAL, S_EFFCOUNT, S_EFFUPD, S_EFFUPD2, S_EFFMATCH, S_FWDSORT, S_ITEMADD, S_PARTSUB, S_SEENUPD, S_VISWALK, S_MAINONLYA, S_MAINONLYB, S_MAINONLYC, S_CHIRALW, S_CHIRALM, S_TAGAW, S_TAGAM, S_TAGBW1, S_TAGBW2, S_TAGBM, S_MKUPDATE, S_MKPROJ, S_MKRECT, S_MKELEM, S_MKHALF, S_HUDOVER, S_COUNT };
static uint8_t* Rip(uint8_t* ins, int dispOff, int insLen) { return ins + insLen + *reinterpret_cast<int32_t*>(ins + dispOff); }

// Globals resolved from the signatures (HOOK_MAP sections 2, 6, 8 and 10).
static uint8_t** g_pDevice = nullptr;
static int32_t* g_pFpsLimit = nullptr;
static uint8_t* g_pCap60 = nullptr;
static volatile int g_cap60Force = -1;  // lab: -1 leave the game's cutscene 60 flag alone, 0 or 1 write it every frame
static uint8_t** g_pApp = nullptr;
static uint8_t* g_pPendingSettings = nullptr;   // 0x88 byte request record
static uint8_t* g_pSettingsDirty = nullptr;
static uint8_t** g_pRenderSystem = nullptr;
static uint32_t* g_pPpMask = nullptr;
static int32_t* g_pMainViewIndex = nullptr;
static uint8_t** g_pViewModes = nullptr;
static int g_mode0Fix = 0, g_mode0Seen = 0; static volatile LONG c_mode0Fixed = 0;  // build 286 lab
static volatile LONG g_vpDump = 0;
static int g_mirrorMono = 0; static volatile LONG g_mirrorActive = 0, c_mirrorScenes = 0;  // build 286 lab
// Build 288 lab, mirrormono 2 or 3 (MirrorStereo): while the sink mirror owns view 0, view 1 draws the left and right eye in turn
// (one eye per tick, in the right half); the other eye keeps its last picture and pose (alternate eye, no rebuild). 2: view 0
// (the reflection) gets the same eye's camera as view 1; 3: view 0 keeps the left eye's camera. Per-eye DLSS on the right half.
static int g_mirParity = 0;
static int g_pivotPitch = 2;  // build 290 [Fix] PivotPitch, see PivotDetect
static volatile LONG g_pivotOn = 0, c_pivotOn = 0;
static volatile LONG c_mirEye[2] = {};
static bool MirStereo();
static int32_t g_mirrorRects[8] = {};
static int g_rectFix = 0; static volatile LONG c_rectFixed = 0;  // build 286 lab: the game put its own two rectangles back (private room sink: both full width)  // build 286 lab: log every viewport and its rectangles once per request
static uint8_t* g_pFxDirty = nullptr;
static uint8_t* g_pFxAo = nullptr;  // four bytes: AO, SSR, DoF, motion blur

// ---------------------------------------------------------------- live switches (command file and menu)
static volatile double g_sep = 0.064;   // eye separation for the flat fallback (no headset pose)
static volatile int g_vrEyes = 1;       // 1 = two eyes through the engine's two-rectangle path
static volatile int g_modeFix = 1;      // g_view_modes[1] = 0 every frame (HOOK_MAP 10)
static volatile int g_fullRect = 1;     // final pass gets a rectangle from (0, 0) (HOOK_MAP 9.5)
static volatile int g_limiter = 1;      // 1 = the game's limiter runs; set to 0 when VR runs (the mod paces the game)
static volatile int g_cap = 0;          // lab: forced cap in fps (0 = headset rate)
static volatile int g_copy = 1;         // copy the eyes to the headset
static volatile int g_headPose = 1;
static volatile int g_swapEyes = 0;
static volatile int g_symFov = 0;
static volatile int g_cloudReuse = 0;  // lab: 1 keep the cloud upsample's frame reuse, 2 keep the march's reprojection
static volatile int g_devSamePoint = 0;  // Developer tab test: both eyes from one point (no stereo), each keeps its own rotation and view shape
static volatile float g_fovShift = 0.0f;  // lab: off-centre like a real headset: left eye's edges move left by this tangent, right eye's right  // lab: 1 = horizontal edges centred, 2 = vertical edges centred (headset frustum)
static volatile int g_squarePx = 0;  // lab: square pixels for the headset frustum
static volatile int g_cloudFix = 0;
static volatile int g_cloudCs = 0;    // cloud ray march (compute) per view: 0 the game's (view 0 only), 1 per view (fix), 2 view 1 only (lab)   // clouds drawn per view into each view's part of the cloud picture: 0 off, 1 view 0 only (lab), 2 both
static volatile int g_swapRects = 0;  // lab: the main view (view 1) on the left half, the side view on the right  // lab: view 0 gets the right eye's camera, view 1 the left's
static volatile float g_fovScale = 1.0f;  // lab: the headset's frustum edges times this
static volatile int g_fovViews = 3;       // lab: which views get the headset frustum (bit 0 = view 0, bit 1 = view 1)     // use the headset's pose for the eye cameras
static volatile int g_mainMask = 0;     // give view 0 the main view's object mask
static volatile int g_forceFocus = 1;   // keep the game's "active app" flag at 1 while VR runs
static volatile int g_freeze = 0;
static uint8_t* g_module = nullptr;  // the game module (clocks, pause count)
static int g_rectsFor = -1;               // views the rectangles are set for (2 = stereo, 3 = alternate eye: one view in the left half)
static bool MirStereo() { return g_rectsFor == 2 && g_mirrorActive && g_mirrorMono >= 2; }  // build 288 lab
// Alternate eye (Phase 3 step 2, RESTEREO_PLAN.md, lab only): one view per tick, drawn in the left half with the left and right
// eye's camera in turn; the other eye goes to the headset with its last picture and the pose it was drawn with. Lab alteye 0|1.
static volatile int g_altEye = 0;
static int g_altParity = 0;                // eye drawn this tick in alternate eye
static volatile LONG c_altEye[2] = {};
static volatile int g_dump = 0;

// ---------------------------------------------------------------- counters
static volatile LONG64 c_draw = 0, c_drawIdx = 0, c_dispatch = 0, c_execInd = 0;
static volatile LONG64 c_css = 0, c_cssMain = 0, c_gvu = 0, c_present = 0, c_limiter = 0, c_gmu = 0, c_final = 0, c_submitFail = 0, c_fifoEmpty = 0;
static volatile LONG c_order[4] = {};
static thread_local int t_dummy;
static volatile int g_mainCallsThisFrame = 0;
// Lab: order of the frame's events (`seqlog`): which camera write, view reset, cloud and sky compute, composite and present
// come first, with the thread, for about three frames.
struct SeqEv { uint64_t us; DWORD tid; char what; int arg; };
static SeqEv g_seq[256];
static volatile LONG g_seqN = 0, g_seqOn = 0;
static void Seq(char what, int arg) {
    if (!g_seqOn) return;
    const LONG i = InterlockedIncrement(&g_seqN) - 1;
    if (i < 256) { LARGE_INTEGER q; QueryPerformanceCounter(&q); g_seq[i].us = uint64_t(q.QuadPart); g_seq[i].tid = GetCurrentThreadId(); g_seq[i].what = what; g_seq[i].arg = arg; }
    else g_seqOn = 0;
}
static uint8_t* g_retCssVp = nullptr;
static uint8_t* g_retCssSingle = nullptr;
static uint8_t* g_retCssExtra = nullptr;  // exe+0x364d4f1 + 5: the optional extra view object's loop (not hooked for stereo)
// Cutscene stereo probe (Issue #2, read only): the game's own camera record of every main call, the two eyes compared each
// frame. Live command `csprobe 1/0`.
static volatile int g_csProbe = 0;  // lab: on with `csprobe 1`
// Fix (Issue #2): both eyes start from the game camera of the frame's first main call. In story scenes the game hands the
// second call a different camera (probe build 70); in play the two are identical, so this changes nothing there.
// [Fix] SameGameCamera, live `samecam 1/0`.
static volatile int g_sameCam = 0;
static double s_csDetailT = 0;
static double g_csOut[4][3];     // the eye position the mod handed the game, per main call
static LONG c_csViewOff[2] = {}, c_csViewChk = 0;  // render view records whose camera is not the one the mod handed in (after the view build)
static double s_csViewMax[2] = {};
static double s_csViewDetailT = 0;
static float CsAng(const float* a, const float* b);
static float g_csOutAx[4][9];      // the eye axes (right, forward, up) the mod handed the game
static LONG c_csRecOff[2][2] = {}, c_csRecChk[2] = {};  // [when][view]: 0 = right after the view build, 1 = at the next frame's start
static double s_csRecPos[2][2] = {}, s_csRecAng[2][2] = {};
static void CsCheckRecords(uint8_t* mgr, int when) {
    if (!g_csProbe || g_rectsFor != 2 || !mgr) return;
    __try {
        if (*reinterpret_cast<int32_t*>(mgr + 0x1c0) < 2) return;
        ++c_csRecChk[when];
        for (int i = 0; i < 2; ++i) {
            const uint8_t* fi = mgr + 0x1d0 + i * 0xf40 + 0x20;
            const double* vp = reinterpret_cast<const double*>(fi);
            const float* ax = reinterpret_cast<const float*>(fi + 0x18);
            double d = 0;
            for (int k = 0; k < 3; ++k) d += (vp[k] - g_csOut[i][k]) * (vp[k] - g_csOut[i][k]);
            d = std::sqrt(d);
            const double a = std::max({double(CsAng(ax, g_csOutAx[i])), double(CsAng(ax + 3, g_csOutAx[i] + 3)), double(CsAng(ax + 6, g_csOutAx[i] + 6))});
            s_csRecPos[when][i] = std::max(s_csRecPos[when][i], d); s_csRecAng[when][i] = std::max(s_csRecAng[when][i], a);
            if (d > 1e-4 || a > 0.01) {
                ++c_csRecOff[when][i];
                const double now = Now();
                if (now - s_csViewDetailT > 1.0) {
                    s_csViewDetailT = now;
                    Log("CSVIEW %s view %d record: pos %.3f %.3f %.3f F %.4f %.4f %.4f U %.4f %.4f %.4f; mod handed pos %.3f %.3f %.3f F %.4f %.4f %.4f U %.4f %.4f %.4f",
                        when ? "next frame start" : "after view build", i, vp[0], vp[1], vp[2], ax[3], ax[4], ax[5], ax[6], ax[7], ax[8],
                        g_csOut[i][0], g_csOut[i][1], g_csOut[i][2], g_csOutAx[i][3], g_csOutAx[i][4], g_csOutAx[i][5], g_csOutAx[i][6], g_csOutAx[i][7], g_csOutAx[i][8]);
                }
            }
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {}
}
struct CsRaw { double pos[3]; float R[3], F[3], U[3]; float e[6]; };
static CsRaw g_csRaw[4], g_csPrev1;
static bool g_csPrevOk = false;
static volatile LONG c_csRet[4] = {};       // main calls by caller: viewport, single, extra loop, any other caller
static volatile LONG c_csPerFrame[4] = {};  // frames with 0, 1, 2, 3+ main calls
static double s_csPosMax = 0, s_csAngMax = 0, s_csEdgeMax = 0, s_csMoveMax = 0, s_csTurnMax = 0, s_csLenMax = 0;
static LONG c_csDiffer = 0, c_csFramesCmp = 0;
static float g_csTan[4] = {}, g_csNear = 0;
static double g_csLastPos = 0, g_csLastAng = 0;
static float CsAng(const float* a, const float* b) {
    const float la = std::sqrt(a[0] * a[0] + a[1] * a[1] + a[2] * a[2]), lb = std::sqrt(b[0] * b[0] + b[1] * b[1] + b[2] * b[2]);
    if (la < 1e-6f || lb < 1e-6f) return 180.0f;
    float c = (a[0] * b[0] + a[1] * b[1] + a[2] * b[2]) / (la * lb);
    c = std::clamp(c, -1.0f, 1.0f);
    return std::acos(c) * 57.29578f;
}
// Called at the start of each frame's view build, for the frame before.
static void CsProbeFrame(int calls) {
    InterlockedIncrement(&c_csPerFrame[calls > 3 ? 3 : calls]);
    if (!g_csProbe || calls < 2) return;
    const CsRaw& a = g_csRaw[0]; const CsRaw& b = g_csRaw[1];
    const double dp = std::sqrt((a.pos[0] - b.pos[0]) * (a.pos[0] - b.pos[0]) + (a.pos[1] - b.pos[1]) * (a.pos[1] - b.pos[1]) + (a.pos[2] - b.pos[2]) * (a.pos[2] - b.pos[2]));
    const double da = std::max({CsAng(a.R, b.R), CsAng(a.F, b.F), CsAng(a.U, b.U)});
    double de = 0;
    for (int k = 0; k < 6; ++k) de = std::max(de, double(std::fabs(a.e[k] - b.e[k])));
    ++c_csFramesCmp;
    if (dp > 1e-4 || da > 0.01 || de > 1e-6) {
        ++c_csDiffer;
        const double now = Now();
        if (now - s_csDetailT > 1.0) {
            s_csDetailT = now;
            Log("CSDIFF pos %.3f %.3f %.3f vs %.3f %.3f %.3f | F %.4f %.4f %.4f vs %.4f %.4f %.4f | U %.4f %.4f %.4f vs %.4f %.4f %.4f | near %.5f vs %.5f far %.1f vs %.1f | edges %.5f %.5f %.5f %.5f vs %.5f %.5f %.5f %.5f",
                a.pos[0], a.pos[1], a.pos[2], b.pos[0], b.pos[1], b.pos[2], a.F[0], a.F[1], a.F[2], b.F[0], b.F[1], b.F[2], a.U[0], a.U[1], a.U[2], b.U[0], b.U[1], b.U[2],
                a.e[0], b.e[0], a.e[1], b.e[1], a.e[2], a.e[3], a.e[4], a.e[5], b.e[2], b.e[3], b.e[4], b.e[5]);
        }
    }
    s_csPosMax = std::max(s_csPosMax, dp); s_csAngMax = std::max(s_csAngMax, da); s_csEdgeMax = std::max(s_csEdgeMax, de);
    g_csLastPos = dp; g_csLastAng = da;
    for (const float* v : {a.R, a.F, a.U}) s_csLenMax = std::max(s_csLenMax, std::fabs(double(std::sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2])) - 1.0));
    if (g_csPrevOk) {  // how far the game camera moves and turns from one frame's right eye to the next frame's right eye
        const CsRaw& p = g_csPrev1;
        const double mv = std::sqrt((p.pos[0] - b.pos[0]) * (p.pos[0] - b.pos[0]) + (p.pos[1] - b.pos[1]) * (p.pos[1] - b.pos[1]) + (p.pos[2] - b.pos[2]) * (p.pos[2] - b.pos[2]));
        s_csMoveMax = std::max(s_csMoveMax, mv); s_csTurnMax = std::max(s_csTurnMax, double(CsAng(p.F, b.F)));
    }
    g_csPrev1 = b; g_csPrevOk = true;
    if (a.e[0] > 0) { g_csNear = a.e[0]; for (int k = 0; k < 4; ++k) g_csTan[k] = a.e[2 + k] / a.e[0]; }
}
// CPU timing (microseconds): game thread frame, cap wait, mod work on the game thread; Present thread: copy, Present.
static std::atomic<uint64_t> t_capUs{0}, t_capMax{0}, t_modUs{0}, t_modMax{0}, t_frameUs{0}, t_frameMax{0}, t_presUs{0}, t_presMax{0}, t_subUs{0}, t_subMax{0}, t_frames{0}, t_longFrames{0};
static void MaxU(std::atomic<uint64_t>& m, uint64_t v) {
    uint64_t o = m.load();
    while (v > o && !m.compare_exchange_weak(o, v)) {}
}
static uint64_t UsNow() { return static_cast<uint64_t>(Now() * 1e6); }

// ---------------------------------------------------------------- D3D12: resource barriers, queue, draws, GPU time
// The scene and UI pictures' D3D12 states are read from the game's own barriers (the last one recorded for each).
static std::atomic<ID3D12Resource*> g_watch[4];   // 0 scene, 1 UI, 2 DLSS depth, 3 DLSS motion vectors (build 63)
static std::atomic<uint32_t> g_watchState[4];
static std::atomic<uint32_t> g_watchSeen[4];
// GPU breadcrumbs (build 267, Steve's RigA DEVICE_HUNG on build 265; DRED makes the game quit at start, build 266). At the first
// command each of the frame's 28 render jobs records into a command list (and every 64th draw or dispatch after that), the mod
// writes a running number into a small readback buffer with WriteBufferImmediate: one value when the GPU reaches the command
// (MARKER_IN) and one when everything before it has finished (MARKER_OUT), one pair per queue type (direct, compute). A table on
// the CPU says which job, frame and command list each number belongs to. When the game stops on a failed D3D12 call, the last
// numbers the GPU wrote say which job it was in. [Fix] GpuBreadcrumbs: 0 off, 1 in and out (default), 2 in only.
static ID3D12Device* volatile g_gameDev = nullptr;   // build 266: the game's device (first one seen making pipelines)
static int g_bcMode = 1;
static ID3D12Resource* g_bcBuf = nullptr;
static volatile uint32_t* g_bcCpu = nullptr;
static D3D12_GPU_VIRTUAL_ADDRESS g_bcVa = 0;
static volatile LONG g_bcState = 0;                   // 0 not made, 1 making, 2 ready, 3 failed
static std::atomic<uint32_t> g_bcId{0};
static std::atomic<uint64_t> c_bcMarks{0};
static std::atomic<uint64_t> g_bcFrame{0};
struct BcRec { uint32_t id; uint16_t job; uint8_t type; uint8_t why; uint32_t draws; uint32_t frame; void* list; };
static const uint32_t kBcRecs = 1u << 16;
static BcRec g_bcRecs[kBcRecs];
static thread_local int t_bcJob = 0;                  // job number + 1 while a hooked job runs on this thread
static thread_local uint32_t t_bcJobSerial = 0;
static thread_local void* t_bcList = nullptr;
static thread_local ID3D12GraphicsCommandList2* t_bcList2 = nullptr;
static thread_local uint32_t t_bcListSerial = 0, t_bcDraws = 0;
static thread_local uint8_t t_bcType = 0xff;
static std::atomic<uint32_t> g_bcJobSerial{0};
static const char* const kBcJobNames[28] = {"PrepareLightRendering", "IndirectLightingPrepare", "ShadowPrepare", "SunRender", "ClearGBuffer",
    "ForwardSorter", "PrioritizeLights", "LightSampling", "VolumeLightAmountPass", "DeferredLightProbesPass", "RenderLights", "BlurVolumeLightBuffer",
    "ApplyEnvironmentInteraction", "BlendCubemaps", "RenderReflection", "LightCompose", "ApplyColorize", "RenderDistantCubemap",
    "FullResCustomForwardPass", "FullResForwardPass", "FullResForwardBackgroundPass", "DrawDownscaledForward", "FullResForwardForegroundPass",
    "RenderLightShafts", "RenderCloudsAndAurora", "ViewportRenderTextureStoreJob", "MeshPaintRender", "WaterSurfaceRefRender"};
static const uint32_t kBcJobRva[28] = {0x1cf69a0, 0x1cf67f0, 0x1cf7730, 0x1cf78a0, 0x1cf58b0, 0x1cf60b0, 0x1cf6af0, 0x1cf6a00, 0x1cf7c10, 0x1cf5ac0,
    0x1cf7430, 0x1cf5810, 0x1cf5650, 0x1cf56c0, 0x1cf7500, 0x1cf7030, 0x1cf5480, 0x1cf6f50, 0x1cf6100, 0x1cf67c0, 0x1cf6130, 0x1cf5d50, 0x1cf64b0,
    0x1cf72d0, 0x1cf6cf0, 0x1cf7a20, 0x1cf6a90, 0x1cf7c70};
static void BcMake() {
    ID3D12Device* d = g_gameDev;
    if (!d || InterlockedCompareExchange(&g_bcState, 1, 0) != 0) return;
    D3D12_HEAP_PROPERTIES hp{}; hp.Type = D3D12_HEAP_TYPE_READBACK;
    D3D12_RESOURCE_DESC rd{}; rd.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER; rd.Width = 4096; rd.Height = 1; rd.DepthOrArraySize = 1; rd.MipLevels = 1;
    rd.SampleDesc.Count = 1; rd.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
    ID3D12Resource* r = nullptr;
    void* cpu = nullptr;
    if (SUCCEEDED(d->CreateCommittedResource(&hp, D3D12_HEAP_FLAG_NONE, &rd, D3D12_RESOURCE_STATE_COPY_DEST, nullptr, __uuidof(ID3D12Resource), reinterpret_cast<void**>(&r))) && r &&
        SUCCEEDED(r->Map(0, nullptr, &cpu)) && cpu) {
        g_bcBuf = r; g_bcCpu = static_cast<volatile uint32_t*>(cpu); g_bcVa = r->GetGPUVirtualAddress();
        InterlockedExchange(&g_bcState, 2);
        Log("GPUMARK breadcrumb buffer made (mode %d, readback, GPU address 0x%llx)", g_bcMode, (unsigned long long)g_bcVa);
    } else { if (r) r->Release(); InterlockedExchange(&g_bcState, 3); Log("GPUMARK could not make the breadcrumb buffer: off"); }
}
static void BcMark(ID3D12GraphicsCommandList* l, uint8_t why) {
    if (!t_bcJob || !g_bcMode) return;
    const bool newSeg = l != t_bcList || t_bcListSerial != t_bcJobSerial;
    if (newSeg) {
        if (t_bcList2 && l != t_bcList) { t_bcList2->Release(); t_bcList2 = nullptr; }
        if (l != t_bcList) {
            t_bcList = l;
            const D3D12_COMMAND_LIST_TYPE ty = l->GetType();
            t_bcType = ty == D3D12_COMMAND_LIST_TYPE_DIRECT ? 0 : ty == D3D12_COMMAND_LIST_TYPE_COMPUTE ? 1 : 0xff;
            if (t_bcType != 0xff && FAILED(l->QueryInterface(__uuidof(ID3D12GraphicsCommandList2), reinterpret_cast<void**>(&t_bcList2)))) t_bcList2 = nullptr;
        }
        t_bcListSerial = t_bcJobSerial; t_bcDraws = 0;
    } else if (why == 0 || (++t_bcDraws & 63) != 0) return;
    if (!t_bcList2 || t_bcType == 0xff) return;
    if (g_bcState != 2) { if (g_bcState == 0) BcMake(); if (g_bcState != 2) return; }
    const uint32_t id = g_bcId.fetch_add(1) + 1;
    BcRec& rc = g_bcRecs[id & (kBcRecs - 1)];
    rc.job = uint16_t(t_bcJob - 1); rc.type = t_bcType; rc.why = newSeg ? 0 : 1; rc.draws = t_bcDraws; rc.frame = uint32_t(g_bcFrame.load(std::memory_order_relaxed)); rc.list = l;
    rc.id = id;
    D3D12_WRITEBUFFERIMMEDIATE_PARAMETER prm[2];
    D3D12_WRITEBUFFERIMMEDIATE_MODE md[2];
    prm[0].Dest = g_bcVa + t_bcType * 8; prm[0].Value = id; md[0] = D3D12_WRITEBUFFERIMMEDIATE_MODE_MARKER_IN;
    prm[1].Dest = g_bcVa + t_bcType * 8 + 4; prm[1].Value = id; md[1] = D3D12_WRITEBUFFERIMMEDIATE_MODE_MARKER_OUT;
    t_bcList2->WriteBufferImmediate(g_bcMode == 2 ? 1 : 2, prm, md);
    c_bcMarks.fetch_add(1, std::memory_order_relaxed);
}
static void BcLogRec(const char* what, uint32_t id) {
    const BcRec& r = g_bcRecs[id & (kBcRecs - 1)];
    if (!id) { Log("GPUMARK   %s: none", what); return; }
    if (r.id != id) { Log("GPUMARK   %s: number %u (no longer in the table)", what, id); return; }
    Log("GPUMARK   %s: number %u = job %s, %s, frame %u, list %p, after %u draws/dispatches", what, id, r.job < 28 ? kBcJobNames[r.job] : "?",
        r.why == 0 ? "job's first command" : "mid job", r.frame, r.list, r.draws);
}
static void BcReport() {
    if (g_bcState != 2 || !g_bcCpu) { Log("GPUMARK no breadcrumbs (mode %d, state %ld)", g_bcMode, g_bcState); return; }
    const uint32_t newest = g_bcId.load();
    Log("GPUMARK breadcrumbs at the stop: CPU frame %llu, newest number recorded %u", (unsigned long long)g_bcFrame.load(), newest);
    for (int t = 0; t < 2; ++t) {
        const uint32_t in = g_bcCpu[t * 2], out = g_bcCpu[t * 2 + 1];
        Log("GPUMARK %s queue: GPU reached %u, finished everything before %u", t ? "compute" : "direct", in, out);
        BcLogRec("reached (MARKER_IN)", in);
        BcLogRec("finished before (MARKER_OUT)", out);
        // what the GPU was in: the records after the finished marker, same list, up to a few
        if (out && g_bcRecs[out & (kBcRecs - 1)].id == out) {
            void* lst = g_bcRecs[out & (kBcRecs - 1)].list;
            int shown = 0;
            for (uint32_t k = out + 1; k <= newest && k < out + 4096 && shown < 3; ++k) {
                const BcRec& r = g_bcRecs[k & (kBcRecs - 1)];
                if (r.id == k && r.list == lst && r.type == t) { BcLogRec("next on that list", k); ++shown; }
            }
        }
    }
}
// The clouds job (RenderCloudsAndAurora, exe+0x1cf6cf0) is also the cloud fix's clouds_job_run hook. The breadcrumb hook goes in
// first, so that hook failed (MH_ERROR_ALREADY_CREATED) in builds 267 and 268 and the cloud march per eye never ran (CLOUDS
// "no view" every frame, a different sky in each eye). The breadcrumb hook now records the job for the cloud fix too.
static uint8_t* g_cloudJob = nullptr;
template <int I> struct BcJob {
    static void* (__fastcall* orig)(void*, void*, void*, void*);
    static void* __fastcall Run(void* a, void* b, void* c, void* d) {
        const int saved = t_bcJob; const uint32_t savedSerial = t_bcJobSerial;
        t_bcJob = I + 1; t_bcJobSerial = g_bcJobSerial.fetch_add(1) + 1;
        if constexpr (I == 24) g_cloudJob = static_cast<uint8_t*>(a);
        void* r = orig(a, b, c, d);
        t_bcJob = saved; t_bcJobSerial = savedSerial;
        return r;
    }
};
template <int I> void* (__fastcall* BcJob<I>::orig)(void*, void*, void*, void*) = nullptr;
template <int... Is> static void BcHookAll(std::integer_sequence<int, Is...>, int& ok) {
    ((ok += (MH_CreateHook(g_base + kBcJobRva[Is], reinterpret_cast<void*>(&BcJob<Is>::Run), reinterpret_cast<void**>(&BcJob<Is>::orig)) == MH_OK &&
             MH_EnableHook(g_base + kBcJobRva[Is]) == MH_OK) ? 1 : 0), ...);
}
static void BcInstall() {
    g_bcMode = IniInt(L"Fix", L"GpuBreadcrumbs", 1);
    if (!g_bcMode) { Log("GPUMARK breadcrumbs off ([Fix] GpuBreadcrumbs 0)"); return; }
    auto* nt = reinterpret_cast<IMAGE_NT_HEADERS*>(g_base + reinterpret_cast<IMAGE_DOS_HEADER*>(g_base)->e_lfanew);
    if (nt->FileHeader.TimeDateStamp != 0x65b642b2) { g_bcMode = 0; Log("GPUMARK exe time stamp %08lx is not 1.0.0.4's: breadcrumbs off", nt->FileHeader.TimeDateStamp); return; }
    for (uint32_t rva : kBcJobRva) if (g_base[rva - 1] != 0xCC && g_base[rva - 1] != 0xC3 && g_base[rva - 1] != 0x90) { g_bcMode = 0; Log("GPUMARK job at exe+0x%x does not look like a function start: off", rva); return; }
    int ok = 0;
    BcHookAll(std::make_integer_sequence<int, 28>{}, ok);
    Log("GPUMARK breadcrumbs mode %d (1 in and out, 2 in only): %d of 28 render jobs hooked", g_bcMode, ok);
}

static std::atomic<int> g_watchLogged{0};
using FnBarrier = void(STDMETHODCALLTYPE*)(ID3D12GraphicsCommandList*, UINT, const D3D12_RESOURCE_BARRIER*);
static FnBarrier o_barrier;
static void STDMETHODCALLTYPE H_Barrier(ID3D12GraphicsCommandList* l, UINT n, const D3D12_RESOURCE_BARRIER* b) {
    if (t_bcJob) BcMark(l, 0);
    ID3D12Resource* w0 = g_watch[0].load(std::memory_order_relaxed), *w1 = g_watch[1].load(std::memory_order_relaxed);
    ID3D12Resource* w2 = g_watch[2].load(std::memory_order_relaxed), *w3 = g_watch[3].load(std::memory_order_relaxed);
    if (w0 || w1 || w2 || w3) {
        for (UINT i = 0; i < n; ++i) {
            if (b[i].Type != D3D12_RESOURCE_BARRIER_TYPE_TRANSITION || (b[i].Flags & D3D12_RESOURCE_BARRIER_FLAG_BEGIN_ONLY)) continue;
            ID3D12Resource* r = b[i].Transition.pResource;
            const int k = r == w0 ? 0 : r == w1 ? 1 : r == w2 ? 2 : r == w3 ? 3 : -1;
            if (k < 0) continue;
            g_watchState[k] = b[i].Transition.StateAfter;
            ++g_watchSeen[k];
            if (k >= 2) {
                static std::atomic<int> logged23{0};
                if (logged23.fetch_add(1) < 12) Log("BARRIER %s %p sub %u: %#x -> %#x (thread %lu)", k == 2 ? "DLSS depth" : "DLSS motion", r, b[i].Transition.Subresource, b[i].Transition.StateBefore, b[i].Transition.StateAfter, GetCurrentThreadId());
                continue;
            }
            if (g_watchLogged.load() < 24) {
                ++g_watchLogged;
                Log("BARRIER %s %p sub %u: %#x -> %#x (thread %lu)", k == 0 ? "scene" : "ui", r, b[i].Transition.Subresource, b[i].Transition.StateBefore, b[i].Transition.StateAfter, GetCurrentThreadId());
            }
        }
    }
    o_barrier(l, n, b);
}

using FnDraw = void(STDMETHODCALLTYPE*)(ID3D12GraphicsCommandList*, UINT, UINT, UINT, UINT);
using FnDrawIdx = void(STDMETHODCALLTYPE*)(ID3D12GraphicsCommandList*, UINT, UINT, UINT, INT, UINT);
using FnDispatch = void(STDMETHODCALLTYPE*)(ID3D12GraphicsCommandList*, UINT, UINT, UINT);
using FnExecInd = void(STDMETHODCALLTYPE*)(ID3D12GraphicsCommandList*, ID3D12CommandSignature*, UINT, ID3D12Resource*, UINT64, ID3D12Resource*, UINT64);
static FnDraw o_draw; static FnDrawIdx o_drawIdx; static FnDispatch o_dispatch; static FnExecInd o_execInd;
// Lab (build 165): [Lab] DrawProbe=1. `drawlog N` lists every draw of at most N vertices (or indices) for about 4 frames
// (engine call site, pipeline, pixel shader hash, viewport, scissor, render target, which eye); `drawskip <key> <0 left|1 right|2 both>`
// skips draws whose call site (exe offset) or pipeline pointer is the key. Off by default, no per-draw cost when off.
static int g_drawProbe = 0;
static void** g_clVt = nullptr;  // command list vtable (draw probe hooks at first use)
static volatile LONG g_drawCap = 0, g_drawSkipN = 0;
static bool DrawProbeHit(void* ret, UINT verts, UINT inst, bool idx);
static volatile LONG g_wholeVp = 0;  // lab (build 166): small indexed draws with a whole two-eye viewport -> 1 the eye of the last eye-sized viewport, 2 skipped
static bool WholeVpDraw(ID3D12GraphicsCommandList* l, UINT a, UINT b, UINT c, INT d, UINT e);
static volatile LONG g_rootOn = 0;  // build 280: root binding probe / BT fix active (lab rootlog, [Fix] BtBothEyes)
static void RootDrawSeen(ID3D12GraphicsCommandList* l, void* ret, int kind);
static bool BtExecInd(ID3D12GraphicsCommandList* l, ID3D12CommandSignature* s, UINT n, ID3D12Resource* a, UINT64 b, ID3D12Resource* c, UINT64 d, void* ret);
static void STDMETHODCALLTYPE H_Draw(ID3D12GraphicsCommandList* l, UINT a, UINT b, UINT c, UINT d) {
    InterlockedIncrement64(&c_draw);
    if (t_bcJob) BcMark(l, 1);
    if ((g_drawCap | g_drawSkipN) && DrawProbeHit(_ReturnAddress(), a, b, false)) return;
    if (g_rootOn) RootDrawSeen(l, _ReturnAddress(), 0);
    o_draw(l, a, b, c, d);
}
static void STDMETHODCALLTYPE H_DrawIdx(ID3D12GraphicsCommandList* l, UINT a, UINT b, UINT c, INT d, UINT e) {
    InterlockedIncrement64(&c_drawIdx);
    if (t_bcJob) BcMark(l, 1);
    if ((g_drawCap | g_drawSkipN) && DrawProbeHit(_ReturnAddress(), a, b, true)) return;
    if (g_rootOn) RootDrawSeen(l, _ReturnAddress(), 1);
    if (g_wholeVp && WholeVpDraw(l, a, b, c, d, e)) return;
    o_drawIdx(l, a, b, c, d, e);
}
// Lab: one frame's census of every compute dispatch (group counts and the engine call stack), for the face hunt (HOOK_MAP 14.6).
struct DispatchRec { UINT x, y, z; void* ret[4]; };
static DispatchRec g_census[2048];
static std::atomic<int> g_censusN{0};
static std::atomic<int> g_censusState{0};  // 0 off, 1 armed (starts at the next Present), 2 recording, 3 done
static void STDMETHODCALLTYPE H_Dispatch(ID3D12GraphicsCommandList* l, UINT a, UINT b, UINT c) {
    InterlockedIncrement64(&c_dispatch);
    if (t_bcJob) BcMark(l, 1);
    if (g_censusState.load(std::memory_order_relaxed) == 2) {
        const int i = g_censusN.fetch_add(1);
        if (i < 2048) {
            g_census[i] = {a, b, c, {}};
            CaptureStackBackTrace(1, 4, g_census[i].ret, nullptr);
        }
    }
    o_dispatch(l, a, b, c);
}
// Lab (build 277b): ExecuteIndirect in the draw census and drawskip (recorded as verts 0, inst = max command count; Steve's BTs are in no plain draw).
static void STDMETHODCALLTYPE H_ExecInd(ID3D12GraphicsCommandList* l, ID3D12CommandSignature* s, UINT n, ID3D12Resource* a, UINT64 b, ID3D12Resource* c, UINT64 d) {
    InterlockedIncrement64(&c_execInd); if (t_bcJob) BcMark(l, 1);
    if ((g_drawCap | g_drawSkipN) && DrawProbeHit(_ReturnAddress(), 0, n, false)) return;
    if (g_rootOn) { RootDrawSeen(l, _ReturnAddress(), 2); if (BtExecInd(l, s, n, a, b, c, d, _ReturnAddress())) return; }
    o_execInd(l, s, n, a, b, c, d);
}

// GPU time per frame: a timestamp either side of each submission on the game's queue, read back a few frames later, never waited on.
static std::atomic<ID3D12CommandQueue*> g_gameQueue{nullptr};
static const UINT kStampPairs = 512;
static ID3D12QueryHeap* g_stampHeap;
static ID3D12Resource* g_stampRead;
static const UINT64* g_stampData;
static ID3D12GraphicsCommandList* g_stampLists[kStampPairs * 2];
static uint64_t g_stampFrame[kStampPairs];
static std::atomic<uint64_t> g_stampHead{0};
static uint64_t g_stampTail = 0;
static UINT64 g_stampFreq = 0;
static std::atomic<int> g_stampState{0};
static std::atomic<uint64_t> g_presentCount{0};
using FnExecute = void(STDMETHODCALLTYPE*)(ID3D12CommandQueue*, UINT, ID3D12CommandList* const*);
static FnExecute o_execute;
static bool StampSetup(ID3D12CommandQueue* q) {
    ID3D12Device* d = nullptr;
    if (FAILED(q->GetDevice(IID_PPV_ARGS(&d))) || !d) return false;
    D3D12_QUERY_HEAP_DESC qd{};
    qd.Type = D3D12_QUERY_HEAP_TYPE_TIMESTAMP;
    qd.Count = kStampPairs * 2;
    D3D12_HEAP_PROPERTIES hp{};
    hp.Type = D3D12_HEAP_TYPE_READBACK;
    D3D12_RESOURCE_DESC rd{};
    rd.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
    rd.Width = qd.Count * 8;
    rd.Height = 1;
    rd.DepthOrArraySize = 1;
    rd.MipLevels = 1;
    rd.SampleDesc.Count = 1;
    rd.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
    if (FAILED(d->CreateQueryHeap(&qd, IID_PPV_ARGS(&g_stampHeap))) ||
        FAILED(d->CreateCommittedResource(&hp, D3D12_HEAP_FLAG_NONE, &rd, D3D12_RESOURCE_STATE_COPY_DEST, nullptr, IID_PPV_ARGS(&g_stampRead))))
        return false;
    void* p = nullptr;
    g_stampRead->Map(0, nullptr, &p);
    g_stampData = static_cast<const UINT64*>(p);
    q->GetTimestampFrequency(&g_stampFreq);
    for (UINT i = 0; i < kStampPairs * 2; ++i) {
        ID3D12CommandAllocator* a = nullptr;
        d->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&a));
        d->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, a, nullptr, IID_PPV_ARGS(&g_stampLists[i]));
        g_stampLists[i]->EndQuery(g_stampHeap, D3D12_QUERY_TYPE_TIMESTAMP, i);
        g_stampLists[i]->ResolveQueryData(g_stampHeap, D3D12_QUERY_TYPE_TIMESTAMP, i, 1, g_stampRead, static_cast<UINT64>(i) * 8);
        g_stampLists[i]->Close();
    }
    return true;
}
static void STDMETHODCALLTYPE H_Execute(ID3D12CommandQueue* q, UINT n, ID3D12CommandList* const* lists) {
    if (!g_gameQueue.load() && q->GetDesc().Type == D3D12_COMMAND_LIST_TYPE_DIRECT) {
        g_gameQueue = q;
        Log("D3D game direct queue %p", q);
    }
    if (q == g_gameQueue.load()) {
        if (g_stampState.load() == 0) {
            int expect = 0;
            if (g_stampState.compare_exchange_strong(expect, 3)) g_stampState = StampSetup(q) ? 1 : 2;
        }
        if (g_stampState.load() == 1) {
            const uint64_t h = g_stampHead.fetch_add(1);
            const UINT i = static_cast<UINT>(h % kStampPairs);
            g_stampFrame[i] = g_presentCount.load();
            ID3D12CommandList* before[1] = {g_stampLists[i * 2]};
            ID3D12CommandList* after[1] = {g_stampLists[i * 2 + 1]};
            o_execute(q, 1, before);
            o_execute(q, n, lists);
            o_execute(q, 1, after);
            return;
        }
    }
    o_execute(q, n, lists);
}
// GPU busy ms per frame, average and maximum, over the submissions finished since the last call (on the stats thread).
static void GpuTimes(double* avgMs, double* maxMs) {
    *avgMs = *maxMs = 0;
    if (g_stampState.load() != 1 || !g_stampFreq) return;
    const uint64_t head = g_stampHead.load();
    const uint64_t safe = head > 16 ? head - 16 : 0;  // leave the newest ones: they may still be on the GPU
    if (g_stampTail + kStampPairs < safe) g_stampTail = safe - kStampPairs + 32;
    double sum = 0, cur = 0, best = 0;
    uint64_t frames = 0, curFrame = UINT64_MAX;
    for (; g_stampTail < safe; ++g_stampTail) {
        const UINT i = static_cast<UINT>(g_stampTail % kStampPairs);
        const UINT64 a = g_stampData[i * 2], b = g_stampData[i * 2 + 1];
        const double ms = b > a ? double(b - a) * 1000.0 / double(g_stampFreq) : 0.0;
        if (g_stampFrame[i] != curFrame) {
            if (curFrame != UINT64_MAX) { best = std::max(best, cur); ++frames; }
            curFrame = g_stampFrame[i];
            cur = 0;
        }
        cur += ms;
        sum += ms;
    }
    if (frames) {
        *avgMs = sum / double(frames + 1);
        *maxMs = best;
    }
}

// Lab (HOOK_MAP 17.8 item 4): pixel shader dump for the light shafts. [Lab] DumpShaders=1 writes every graphics pipeline's
// pixel shader to evidence\DeathStrandingVR\<date>\shaders\ps_<pipeline>.bin; the pipeline set last on this thread is logged
// at the two light shaft draws.
static bool g_dumpShaders = false;
static std::wstring g_shaderDir;
static volatile LONG c_psoGfx = 0, c_psoStream = 0, c_psoDumped = 0;
static thread_local void* t_lastPso = nullptr;
using FnCreateGfxPso = HRESULT(STDMETHODCALLTYPE*)(ID3D12Device*, const D3D12_GRAPHICS_PIPELINE_STATE_DESC*, REFIID, void**);
using FnCreatePso = HRESULT(STDMETHODCALLTYPE*)(ID3D12Device*, const void*, REFIID, void**);
using FnSetPso = void(STDMETHODCALLTYPE*)(ID3D12GraphicsCommandList*, ID3D12PipelineState*);
static FnCreateGfxPso o_createGfxPso;
static FnCreatePso o_createPso;
static FnSetPso o_setPso;
static SRWLOCK g_psHashLock = SRWLOCK_INIT;
static std::unordered_map<void*, uint32_t> g_psHash;  // pipeline -> FNV-1a of its pixel shader (draw probe, build 165)
static uint32_t PsHashOf(const void* bytes, size_t n) {
    uint32_t h = 2166136261u;
    __try { for (size_t i = 0; i < n; ++i) h = (h ^ static_cast<const uint8_t*>(bytes)[i]) * 16777619u; } __except (EXCEPTION_EXECUTE_HANDLER) { h = 0; }
    return h;
}
static void DumpPs(void* pso, const void* bytes, size_t n) {
    if (!pso || !bytes || !n) return;
    if (g_drawProbe) {
        const uint32_t h = PsHashOf(bytes, n);
        AcquireSRWLockExclusive(&g_psHashLock);
        if (g_psHash.size() < 200000) g_psHash[pso] = h;
        ReleaseSRWLockExclusive(&g_psHashLock);
    }
    if (!g_dumpShaders) return;
    wchar_t path[600];
    swprintf_s(path, L"%sps_%p.bin", g_shaderDir.c_str(), pso);
    HANDLE f = CreateFileW(path, GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr);
    if (f == INVALID_HANDLE_VALUE) return;
    DWORD w = 0;
    WriteFile(f, bytes, DWORD(n), &w, nullptr);
    CloseHandle(f);
    InterlockedIncrement(&c_psoDumped);
}
// Build 264: pipeline watch. The game makes its pipelines at draw time (exe+0x1955fb0 -> exe+0x1993060, ID3D12Device2::
// CreatePipelineState, stream desc 0x308 bytes) and stops with "Dx12-ErrorCode 0x80070057" (exe+0x18f7ce0 writes to address 0)
// when one fails twice. A player's Native crash with the scanner is exactly that (error.txt stack, RE_NOTES 2026-12-20). The
// creation hooks are in at start (cost only at pipeline creation): every failure is logged with what the pipeline asked for,
// and with [Fix] PipelineRescue=1 (live `psorescue 0|1`) the mod tries a few plain variants and hands the game the first one
// the driver accepts, so a bad pipeline draws something instead of ending the game. `psolog N` logs the next N creations.
// Build 277: the mod rewrites root signatures' static samplers for High-res textures (H_CreateRootSig). Steve's BT capture crash
// on 276 (RigA 2026-12-21 12:34) was a stream pipeline refused with E_INVALIDARG for every plain variant. So the game's own root
// signature is also made beside each rewritten one, and the first rescue try puts it back into a refused pipeline. The failure
// line now says whether the root signature was the mod's and lists the shaders' DXBC parts (an embedded RTS0 must match it).
struct RootPair { void* mine; void* game; uint32_t ver; };
static SRWLOCK g_rootLock = SRWLOCK_INIT;
static std::vector<RootPair> g_rootPairs;
#include "nothing_shaders.inc"
static volatile LONG g_psoFailAll = 0;  // lab `psofailall N`: like psofail, and the rescue goes straight to the last resort (draw nothing)
static thread_local bool t_psoForcedAll = false;
static volatile LONG g_psoFailForce = 0;  // lab `psofail N`: the next N pipelines with a rewritten root signature are refused on purpose (rescue test)
static bool RootGame(void* mine, void** game, uint32_t* ver) {
    bool ok = false;
    AcquireSRWLockShared(&g_rootLock);
    for (auto& r : g_rootPairs) if (r.mine == mine) { if (game) *game = r.game; if (ver) *ver = r.ver; ok = true; break; }
    ReleaseSRWLockShared(&g_rootLock);
    return ok;
}
static void DxbcParts(const D3D12_SHADER_BYTECODE& b, char* o, size_t n) {
    o[0] = 0;
    __try {
        const uint8_t* p = static_cast<const uint8_t*>(b.pShaderBytecode);
        if (!p || b.BytecodeLength < 32 || memcmp(p, "DXBC", 4) != 0) { strcpy_s(o, n, p ? "not DXBC" : "none"); return; }
        const uint32_t cnt = *reinterpret_cast<const uint32_t*>(p + 28);
        int k = 0;
        for (uint32_t i = 0; i < cnt && i < 16 && 32 + i * 4 + 4 <= b.BytecodeLength; ++i) {
            const uint32_t off = *reinterpret_cast<const uint32_t*>(p + 32 + i * 4);
            if (off + 8 > b.BytecodeLength) break;
            k += sprintf_s(o + k, n - k, "%s%.4s", i ? "," : "", reinterpret_cast<const char*>(p + off));
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) { strcpy_s(o, n, "faulted"); }
}
struct PsoInfo {
    void* root = nullptr; uint32_t vs = 0, ps = 0, gs = 0, hs = 0, ds = 0; UINT numRt = 0; DXGI_FORMAT rt[8] = {}; DXGI_FORMAT dsv = DXGI_FORMAT_UNKNOWN;
    UINT samples = 0, quality = 0; bool blend[8] = {}; bool alphaToCov = false, indepBlend = false, logicOp = false; UINT writeMask[8] = {};
    BOOL depth = 0; UINT depthWrite = 0; BOOL stencil = 0; UINT viewInst = 0; size_t cached = 0; UINT flags = 0; UINT topo = 0; UINT cons = 0; UINT forcedSamples = 0;
    UINT inputs = 0; UINT unknownTypes = 0; int lastType = -1;
    char vsParts[80] = {}, psParts[80] = {};
    char types[96] = {}; int nTypes = 0; const void* ilPtr = nullptr; bool hasIl = false;
};
static volatile LONG c_psoFail = 0, c_psoRescued = 0, g_psoLogLeft = 0;
static int g_psoRescue = 2;
static uint32_t BcHash(const D3D12_SHADER_BYTECODE& b) { return b.pShaderBytecode && b.BytecodeLength ? PsHashOf(b.pShaderBytecode, b.BytecodeLength) : 0; }
// Walks a pipeline state stream. Each subobject is { type; inner } aligned to a pointer; inner sits at its own alignment.
template <class F> static bool PsoWalk(const D3D12_PIPELINE_STATE_STREAM_DESC* sd, F&& f) {
    uint8_t* p = static_cast<uint8_t*>(sd->pPipelineStateSubobjectStream);
    uint8_t* end = p + sd->SizeInBytes;
    while (p + 4 <= end) {
        const uint32_t type = *reinterpret_cast<uint32_t*>(p);
        size_t sz = 0, al = 4;
        switch (type) {
        case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_ROOT_SIGNATURE: sz = 8; al = 8; break;
        case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_VS: case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_PS: case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_DS:
        case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_HS: case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_GS: case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_CS:
        case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_AS: case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_MS: sz = sizeof(D3D12_SHADER_BYTECODE); al = 8; break;
        case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_STREAM_OUTPUT: sz = sizeof(D3D12_STREAM_OUTPUT_DESC); al = 8; break;
        case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_BLEND: sz = sizeof(D3D12_BLEND_DESC); break;
        case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_SAMPLE_MASK: sz = 4; break;
        case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_RASTERIZER: sz = sizeof(D3D12_RASTERIZER_DESC); break;
        case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_DEPTH_STENCIL: sz = sizeof(D3D12_DEPTH_STENCIL_DESC); break;
        case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_INPUT_LAYOUT: sz = sizeof(D3D12_INPUT_LAYOUT_DESC); al = 8; break;
        case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_IB_STRIP_CUT_VALUE: sz = 4; break;
        case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_PRIMITIVE_TOPOLOGY: sz = 4; break;
        case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_RENDER_TARGET_FORMATS: sz = sizeof(D3D12_RT_FORMAT_ARRAY); break;
        case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_DEPTH_STENCIL_FORMAT: sz = 4; break;
        case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_SAMPLE_DESC: sz = sizeof(DXGI_SAMPLE_DESC); break;
        case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_NODE_MASK: sz = 4; break;
        case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_CACHED_PSO: sz = sizeof(D3D12_CACHED_PIPELINE_STATE); al = 8; break;
        case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_FLAGS: sz = 4; break;
        case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_DEPTH_STENCIL1: sz = sizeof(D3D12_DEPTH_STENCIL_DESC1); break;
        case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_VIEW_INSTANCING: sz = sizeof(D3D12_VIEW_INSTANCING_DESC); al = 8; break;
        default: return false;  // unknown type: sizes after it are unknown
        }
        uint8_t* inner = p + ((4 + al - 1) & ~(al - 1));
        if (inner + sz > end) return false;
        f(type, inner);
        p += ((inner - p) + sz + 7) & ~size_t(7);
    }
    return true;
}
static void PsoReadInner(const D3D12_PIPELINE_STATE_STREAM_DESC* sd, PsoInfo& o) {
    const bool ok = PsoWalk(sd, [&](uint32_t t, uint8_t* x) {
        o.lastType = int(t);
        if (o.nTypes < 30) o.nTypes += sprintf_s(o.types + o.nTypes, sizeof(o.types) - o.nTypes, "%s%u", o.nTypes ? "," : "", t);
        switch (t) {
        case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_ROOT_SIGNATURE: o.root = *reinterpret_cast<void**>(x); break;
        case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_VS: o.vs = BcHash(*reinterpret_cast<D3D12_SHADER_BYTECODE*>(x)); DxbcParts(*reinterpret_cast<D3D12_SHADER_BYTECODE*>(x), o.vsParts, sizeof(o.vsParts)); break;
        case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_PS: o.ps = BcHash(*reinterpret_cast<D3D12_SHADER_BYTECODE*>(x)); DxbcParts(*reinterpret_cast<D3D12_SHADER_BYTECODE*>(x), o.psParts, sizeof(o.psParts)); break;
        case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_GS: o.gs = BcHash(*reinterpret_cast<D3D12_SHADER_BYTECODE*>(x)); break;
        case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_HS: o.hs = BcHash(*reinterpret_cast<D3D12_SHADER_BYTECODE*>(x)); break;
        case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_DS: o.ds = BcHash(*reinterpret_cast<D3D12_SHADER_BYTECODE*>(x)); break;
        case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_BLEND: {
            const auto* b = reinterpret_cast<D3D12_BLEND_DESC*>(x);
            o.alphaToCov = b->AlphaToCoverageEnable; o.indepBlend = b->IndependentBlendEnable;
            for (int i = 0; i < 8; ++i) { o.blend[i] = b->RenderTarget[i].BlendEnable != 0; o.writeMask[i] = b->RenderTarget[i].RenderTargetWriteMask; if (b->RenderTarget[i].LogicOpEnable) o.logicOp = true; }
            break;
        }
        case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_RASTERIZER: { const auto* r = reinterpret_cast<D3D12_RASTERIZER_DESC*>(x); o.cons = r->ConservativeRaster; o.forcedSamples = r->ForcedSampleCount; break; }
        case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_DEPTH_STENCIL: { const auto* d = reinterpret_cast<D3D12_DEPTH_STENCIL_DESC*>(x); o.depth = d->DepthEnable; o.depthWrite = d->DepthWriteMask; o.stencil = d->StencilEnable; break; }
        case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_DEPTH_STENCIL1: { const auto* d = reinterpret_cast<D3D12_DEPTH_STENCIL_DESC1*>(x); o.depth = d->DepthEnable; o.depthWrite = d->DepthWriteMask; o.stencil = d->StencilEnable; break; }
        case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_INPUT_LAYOUT: o.inputs = reinterpret_cast<D3D12_INPUT_LAYOUT_DESC*>(x)->NumElements; o.ilPtr = reinterpret_cast<D3D12_INPUT_LAYOUT_DESC*>(x)->pInputElementDescs; o.hasIl = true; break;
        case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_PRIMITIVE_TOPOLOGY: o.topo = *reinterpret_cast<UINT*>(x); break;
        case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_RENDER_TARGET_FORMATS: { const auto* a = reinterpret_cast<D3D12_RT_FORMAT_ARRAY*>(x); o.numRt = a->NumRenderTargets; for (int i = 0; i < 8; ++i) o.rt[i] = a->RTFormats[i]; break; }
        case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_DEPTH_STENCIL_FORMAT: o.dsv = *reinterpret_cast<DXGI_FORMAT*>(x); break;
        case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_SAMPLE_DESC: { const auto* s = reinterpret_cast<DXGI_SAMPLE_DESC*>(x); o.samples = s->Count; o.quality = s->Quality; break; }
        case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_CACHED_PSO: o.cached = reinterpret_cast<D3D12_CACHED_PIPELINE_STATE*>(x)->CachedBlobSizeInBytes; break;
        case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_FLAGS: o.flags = *reinterpret_cast<UINT*>(x); break;
        case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_VIEW_INSTANCING: o.viewInst = reinterpret_cast<D3D12_VIEW_INSTANCING_DESC*>(x)->ViewInstanceCount; break;
        }
    });
    if (!ok) o.unknownTypes = 1;
}
static void PsoRead(const D3D12_PIPELINE_STATE_STREAM_DESC* sd, PsoInfo& o) {
    __try { PsoReadInner(sd, o); } __except (EXCEPTION_EXECUTE_HANDLER) { o.unknownTypes = 2; }
}
static void PsoStack(char* st, size_t n, int skip) {
    void* fr[16] = {};
    const USHORT nf = RtlCaptureStackBackTrace(skip, 16, fr, nullptr);
    int o = 0; st[0] = 0;
    for (USHORT i = 0; i < nf && o < int(n) - 20; ++i) {
        const uintptr_t a = uintptr_t(fr[i]), b = uintptr_t(g_base);
        if (a > b && a < b + 0x9000000) o += sprintf_s(st + o, n - o, " %llx", (unsigned long long)(a - b));
    }
}
static void PsoLogInfo(const char* what, HRESULT hr, const PsoInfo& i, const char* st) {
    char rts[160]; int o = 0; rts[0] = 0;
    for (UINT k = 0; k < i.numRt && k < 8; ++k) o += sprintf_s(rts + o, sizeof(rts) - o, " %u%s/%x", unsigned(i.rt[k]), i.blend[k] ? "b" : "", i.writeMask[k]);
    Log("PSO %s hr %08lx: vs %08x ps %08x gs %08x hs %08x ds %08x root %p | rt %u:%s | dsv %u depth %d write %u stencil %d | samples %u q %u forced %u | a2c %d indep %d logic %d cons %u | inputs %u topo %u flags %#x viewinst %u cached %zu | parse %s",
        what, (unsigned long)hr, i.vs, i.ps, i.gs, i.hs, i.ds, i.root, i.numRt, rts, unsigned(i.dsv), i.depth, i.depthWrite, i.stencil, i.samples, i.quality, i.forcedSamples,
        int(i.alphaToCov), int(i.indepBlend), int(i.logicOp), i.cons, i.inputs, i.topo, i.flags, i.viewInst, i.cached, i.unknownTypes ? (i.unknownTypes == 2 ? "faulted" : "stopped at an unknown type") : "ok");
    if (st && *st) Log("PSO %s stack:%s", what, st);
    uint32_t ver = 0;
    const bool mine = i.root && RootGame(i.root, nullptr, &ver);
    Log("PSO %s stream types %s | input layout %s (elements %p)", what, i.types, i.hasIl ? "present" : "missing", i.ilPtr);
    Log("PSO %s root signature %s%d | vs parts %s | ps parts %s", what, mine ? "rewritten by the mod (High-res textures), game's own version code " : "the game's own ",
        mine ? int(ver) : -1, i.vsParts, i.psParts);
}
// One variant of the stream: v picks the change (9 = all of them). Returns whether anything was changed.
static bool PsoVariantInner(D3D12_PIPELINE_STATE_STREAM_DESC* nd, int v) {
    bool touched = false;
    PsoWalk(nd, [&](uint32_t t, uint8_t* x) {
        const bool all = v == 9;
        if (v == 11) {  // last resort: the mod's empty shaders, nothing the game's shaders needed
            switch (t) {
            case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_ROOT_SIGNATURE: { void* g = nullptr; if (RootGame(*reinterpret_cast<void**>(x), &g, nullptr) && g) *reinterpret_cast<void**>(x) = g; break; }
            case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_VS: *reinterpret_cast<D3D12_SHADER_BYTECODE*>(x) = {kNothingVs, sizeof(kNothingVs)}; touched = true; break;
            case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_PS: *reinterpret_cast<D3D12_SHADER_BYTECODE*>(x) = {kNothingPs, sizeof(kNothingPs)}; touched = true; break;
            case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_GS: case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_HS: case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_DS:
                *reinterpret_cast<D3D12_SHADER_BYTECODE*>(x) = {nullptr, 0}; break;
            case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_INPUT_LAYOUT: *reinterpret_cast<D3D12_INPUT_LAYOUT_DESC*>(x) = {nullptr, 0}; break;
            case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_STREAM_OUTPUT: *reinterpret_cast<D3D12_STREAM_OUTPUT_DESC*>(x) = {}; break;
            case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_PRIMITIVE_TOPOLOGY: *reinterpret_cast<UINT*>(x) = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE; break;
            case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_CACHED_PSO: *reinterpret_cast<D3D12_CACHED_PIPELINE_STATE*>(x) = {nullptr, 0}; break;
            case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_VIEW_INSTANCING: { auto* vi = reinterpret_cast<D3D12_VIEW_INSTANCING_DESC*>(x); vi->ViewInstanceCount = 0; vi->pViewInstanceLocations = nullptr; break; }
            case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_BLEND: { auto* bl = reinterpret_cast<D3D12_BLEND_DESC*>(x); bl->AlphaToCoverageEnable = FALSE; for (auto& r : bl->RenderTarget) { r.BlendEnable = FALSE; r.LogicOpEnable = FALSE; } break; }
            case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_RASTERIZER: { auto* r = reinterpret_cast<D3D12_RASTERIZER_DESC*>(x); r->ConservativeRaster = D3D12_CONSERVATIVE_RASTERIZATION_MODE_OFF; r->ForcedSampleCount = 0; break; }
            case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_DEPTH_STENCIL: { auto* ds = reinterpret_cast<D3D12_DEPTH_STENCIL_DESC*>(x); ds->DepthWriteMask = D3D12_DEPTH_WRITE_MASK_ZERO; ds->StencilEnable = FALSE; break; }
            case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_DEPTH_STENCIL1: { auto* ds = reinterpret_cast<D3D12_DEPTH_STENCIL_DESC1*>(x); ds->DepthWriteMask = D3D12_DEPTH_WRITE_MASK_ZERO; ds->StencilEnable = FALSE; break; }
            }
            return;
        }
        if (v == 10 && t == D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_ROOT_SIGNATURE) { void* g = nullptr; if (RootGame(*reinterpret_cast<void**>(x), &g, nullptr) && g) { *reinterpret_cast<void**>(x) = g; touched = true; } }
        if ((v == 0 || all) && t == D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_CACHED_PSO) { auto* c = reinterpret_cast<D3D12_CACHED_PIPELINE_STATE*>(x); if (c->CachedBlobSizeInBytes) { c->pCachedBlob = nullptr; c->CachedBlobSizeInBytes = 0; touched = true; } }
        if ((v == 1 || v == 2 || all) && t == D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_BLEND) {
            auto* bl = reinterpret_cast<D3D12_BLEND_DESC*>(x);
            for (auto& r : bl->RenderTarget) { if (r.BlendEnable) touched = true; r.BlendEnable = FALSE; if (v != 1) { if (r.LogicOpEnable) touched = true; r.LogicOpEnable = FALSE; } }
            if (v != 1 && bl->AlphaToCoverageEnable) { bl->AlphaToCoverageEnable = FALSE; touched = true; }
        }
        if ((v == 3 || all) && t == D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_RASTERIZER) { auto* r = reinterpret_cast<D3D12_RASTERIZER_DESC*>(x); if (r->ConservativeRaster || r->ForcedSampleCount) touched = true; r->ConservativeRaster = D3D12_CONSERVATIVE_RASTERIZATION_MODE_OFF; r->ForcedSampleCount = 0; }
        if ((v == 4 || v == 5 || all) && t == D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_DEPTH_STENCIL) { auto* ds = reinterpret_cast<D3D12_DEPTH_STENCIL_DESC*>(x); if (ds->DepthEnable || ds->StencilEnable) touched = true; ds->DepthEnable = FALSE; ds->DepthWriteMask = D3D12_DEPTH_WRITE_MASK_ZERO; ds->StencilEnable = FALSE; }
        if ((v == 4 || v == 5 || all) && t == D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_DEPTH_STENCIL1) { auto* ds = reinterpret_cast<D3D12_DEPTH_STENCIL_DESC1*>(x); if (ds->DepthEnable || ds->StencilEnable) touched = true; ds->DepthEnable = FALSE; ds->DepthWriteMask = D3D12_DEPTH_WRITE_MASK_ZERO; ds->StencilEnable = FALSE; ds->DepthBoundsTestEnable = FALSE; }
        if ((v == 5 || all) && t == D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_DEPTH_STENCIL_FORMAT) { auto* f = reinterpret_cast<DXGI_FORMAT*>(x); if (*f) touched = true; *f = DXGI_FORMAT_UNKNOWN; }
        if ((v == 6 || all) && t == D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_SAMPLE_DESC) { auto* s = reinterpret_cast<DXGI_SAMPLE_DESC*>(x); if (s->Count != 1 || s->Quality) touched = true; s->Count = 1; s->Quality = 0; }
        if ((v == 7 || all) && t == D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_FLAGS) { auto* f = reinterpret_cast<UINT*>(x); if (*f) touched = true; *f = 0; }
        if ((v == 8 || all) && t == D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_VIEW_INSTANCING) { auto* vi = reinterpret_cast<D3D12_VIEW_INSTANCING_DESC*>(x); if (vi->ViewInstanceCount) touched = true; vi->ViewInstanceCount = 0; vi->pViewInstanceLocations = nullptr; }
    });
    return touched;
}
static bool PsoVariant(D3D12_PIPELINE_STATE_STREAM_DESC* nd, int v) {
    __try { return PsoVariantInner(nd, v); } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
// On a failure: the same stream with one plain change at a time; the first the driver accepts is logged (and returned with rescue on).
static HRESULT PsoRescue(ID3D12Device* d, const D3D12_PIPELINE_STATE_STREAM_DESC* sd, REFIID id, void** out, const PsoInfo& info) {
    static const char* kNames[] = {"no cached blob", "blend off", "blend off + logic op off + alpha to coverage off", "rasterizer plain (no conservative, no forced samples)",
                                    "depth test off, depth write off, stencil off", "no depth format", "sample count 1", "flags 0", "no view instancing", "all of these",
                                    "the game's own root signature (static samplers as the game made them)",
                                    "draw nothing (last resort: the mod's empty shaders, the effect is missing)"};
    static const int kOrder[] = {10, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 11};
    const bool forcedAll = t_psoForcedAll;
    t_psoForcedAll = false;
    const uint8_t* src = static_cast<const uint8_t*>(sd->pPipelineStateSubobjectStream);
    for (int v : kOrder) {
        if (v == 11 && g_psoRescue < 2) continue;
        if (forcedAll && v != 11) continue;
        std::vector<uint8_t> b(src, src + sd->SizeInBytes);
        D3D12_PIPELINE_STATE_STREAM_DESC nd{b.size(), b.data()};
        if (!PsoVariant(&nd, v)) continue;
        void* p = nullptr;
        const HRESULT hr = o_createPso(d, &nd, id, &p);
        Log("PSO rescue try \"%s\": hr %08lx", kNames[v], (unsigned long)hr);
        if (SUCCEEDED(hr) && p) {
            if (g_psoRescue && out) { *out = p; InterlockedIncrement(&c_psoRescued); Log("PSO rescued with \"%s\" (ps %08x): the game gets this pipeline instead of stopping", kNames[v], info.ps); return hr; }
            static_cast<IUnknown*>(p)->Release();
            return E_INVALIDARG;
        }
    }
    return E_INVALIDARG;
}
static int g_psoFailDump = 0;  // [Lab] PsoFailDump (build 279)
static void PsoFailDumpInner(const D3D12_PIPELINE_STATE_STREAM_DESC* sd) {
    PsoWalk(sd, [&](uint32_t t, uint8_t* x) {
        if (t != D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_VS && t != D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_PS) return;
        const auto* bc = reinterpret_cast<D3D12_SHADER_BYTECODE*>(x);
        if (!bc->pShaderBytecode || !bc->BytecodeLength) return;
        wchar_t name[96];
        swprintf_s(name, L"DeathStrandingVR_pso_%s_%08x.dxbc", t == D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_VS ? L"vs" : L"ps", BcHash(*bc));
        if (FILE* f = _wfopen((g_dir + name).c_str(), L"wb")) { fwrite(bc->pShaderBytecode, 1, bc->BytecodeLength, f); fclose(f); Log("PSO failed shader written: %ls (%zu bytes)", name, size_t(bc->BytecodeLength)); }
    });
}
static void PsoFailDump(const D3D12_PIPELINE_STATE_STREAM_DESC* sd) { __try { PsoFailDumpInner(sd); } __except (EXCEPTION_EXECUTE_HANDLER) {} }
static void PsoDumpStream(const D3D12_PIPELINE_STATE_STREAM_DESC* sd, void* pso) {
    __try {
        PsoWalk(sd, [&](uint32_t t, uint8_t* x) { if (t == D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_PS) { const auto* bc = reinterpret_cast<D3D12_SHADER_BYTECODE*>(x); DumpPs(pso, bc->pShaderBytecode, bc->BytecodeLength); } });
    } __except (EXCEPTION_EXECUTE_HANDLER) {}
}
static HRESULT STDMETHODCALLTYPE H_CreateGfxPso(ID3D12Device* d, const D3D12_GRAPHICS_PIPELINE_STATE_DESC* desc, REFIID id, void** out) {
    const HRESULT hr = o_createGfxPso(d, desc, id, out);
    InterlockedIncrement(&c_psoGfx);
    if (FAILED(hr) && InterlockedIncrement(&c_psoFail) <= 40 && desc)
        Log("PSO CreateGraphicsPipelineState failed hr %08lx: ps %08x rt %u (%u %u) dsv %u samples %u cached %zu", (unsigned long)hr, BcHash(desc->PS), desc->NumRenderTargets,
            unsigned(desc->RTVFormats[0]), unsigned(desc->RTVFormats[1]), unsigned(desc->DSVFormat), desc->SampleDesc.Count, desc->CachedPSO.CachedBlobSizeInBytes);
    if ((g_dumpShaders || g_drawProbe) && SUCCEEDED(hr) && out && *out && desc) DumpPs(*out, desc->PS.pShaderBytecode, desc->PS.BytecodeLength);
    return hr;
}
static HRESULT STDMETHODCALLTYPE H_CreatePso(ID3D12Device* d, const void* desc, REFIID id, void** out) {
    if (!g_gameDev) g_gameDev = d;
    HRESULT hr = o_createPso(d, desc, id, out);
    InterlockedIncrement(&c_psoStream);
    const D3D12_PIPELINE_STATE_STREAM_DESC* sd = static_cast<const D3D12_PIPELINE_STATE_STREAM_DESC*>(desc);
    if (g_psoFailForce > 0 && sd && SUCCEEDED(hr) && out && *out) {  // lab rescue test: refuse a pipeline whose root signature the mod rewrote
        PsoInfo fi; PsoRead(sd, fi);
        if (!fi.cached && fi.root && RootGame(fi.root, nullptr, nullptr) && InterlockedDecrement(&g_psoFailForce) >= 0) {
            static_cast<IUnknown*>(*out)->Release(); *out = nullptr; hr = E_INVALIDARG;
            t_psoForcedAll = g_psoFailAll != 0;
            Log("LAB psofail: pipeline ps %08x refused on purpose (left %ld%s)", fi.ps, g_psoFailForce, t_psoForcedAll ? ", rescue goes straight to draw nothing" : "");
        }
    }
    const bool logIt = g_psoLogLeft > 0 && InterlockedDecrement(&g_psoLogLeft) >= 0;
    if (sd && (FAILED(hr) || logIt)) {
        PsoInfo info;
        PsoRead(sd, info);
        char st[300]; PsoStack(st, sizeof(st), 1);
        if (FAILED(hr)) {
            const LONG n = InterlockedIncrement(&c_psoFail);
            if (n <= 40) PsoLogInfo(info.cached ? "failed (with the game's cached blob)" : "failed", hr, info, st);
            if (n <= 40 && g_psoFailDump) PsoFailDump(sd);
            // The game's first try carries a cached blob and it retries without one: rescue only a try without one, so its own retry runs first.
            if (!info.cached && n <= 200) hr = PsoRescue(d, sd, id, out, info);
        } else {
            PsoLogInfo("made", hr, info, st);
        }
    }
    if (sd && SUCCEEDED(hr) && out && *out && (g_dumpShaders || g_drawProbe)) PsoDumpStream(sd, *out);
    return hr;
}
static void STDMETHODCALLTYPE H_SetPso(ID3D12GraphicsCommandList* cl, ID3D12PipelineState* pso) { t_lastPso = pso; o_setPso(cl, pso); }
// Draw probe state per recording thread (build 165).
static thread_local D3D12_VIEWPORT t_vp{};
static thread_local D3D12_RECT t_sc{};
static thread_local UINT64 t_rtv = 0;
using FnSetVps = void(STDMETHODCALLTYPE*)(ID3D12GraphicsCommandList*, UINT, const D3D12_VIEWPORT*);
using FnSetScs = void(STDMETHODCALLTYPE*)(ID3D12GraphicsCommandList*, UINT, const D3D12_RECT*);
using FnSetRts = void(STDMETHODCALLTYPE*)(ID3D12GraphicsCommandList*, UINT, const D3D12_CPU_DESCRIPTOR_HANDLE*, BOOL, const D3D12_CPU_DESCRIPTOR_HANDLE*);
static FnSetVps o_setVps; static FnSetScs o_setScs; static FnSetRts o_setRts;
static thread_local float t_eyeX = -1.0f, t_eyeW = 0.0f;  // last viewport that is one eye of the two-eye target (build 166)
// Build 167: the same per command list (the light draws can come on a list that set no eye viewport on this thread).
struct ListEye { void* l; float x, w; uint32_t order; };
static SRWLOCK g_listEyeLock = SRWLOCK_INIT;
static ListEye g_listEye[256];
static uint32_t g_listEyeOrder = 0;
static void ListEyeSet(void* l, float x, float w) {
    AcquireSRWLockExclusive(&g_listEyeLock);
    int k = -1, old = 0;
    for (int i = 0; i < 256; ++i) {
        if (g_listEye[i].l == l) { k = i; break; }
        if (g_listEye[i].order < g_listEye[old].order) old = i;
    }
    if (k < 0) k = old;
    g_listEye[k] = {l, x, w, ++g_listEyeOrder};
    ReleaseSRWLockExclusive(&g_listEyeLock);
}
static bool ListEyeGet(void* l, float& x, float& w) {
    bool ok = false;
    AcquireSRWLockShared(&g_listEyeLock);
    for (auto& e : g_listEye) if (e.l == l) { x = e.x; w = e.w; ok = true; break; }
    ReleaseSRWLockShared(&g_listEyeLock);
    return ok;
}
static void STDMETHODCALLTYPE H_SetVps(ID3D12GraphicsCommandList* l, UINT n, const D3D12_VIEWPORT* v) {
    if (n && v) {
        t_vp = v[0];
        if (v[0].Width > 1000.0f && v[0].Width < v[0].Height * 1.5f && (v[0].TopLeftX == 0.0f || v[0].TopLeftX == v[0].Width)) {
            t_eyeX = v[0].TopLeftX; t_eyeW = v[0].Width;
            ListEyeSet(l, v[0].TopLeftX, v[0].Width);
        }
    }
    o_setVps(l, n, v);
}
static void STDMETHODCALLTYPE H_SetScs(ID3D12GraphicsCommandList* l, UINT n, const D3D12_RECT* r) { if (n && r) t_sc = r[0]; o_setScs(l, n, r); }

// Build 280: the BT draw (Steve's BTs in the right eye only, 2026-12-21). The BTs are one ExecuteIndirect from the geometry pass
// (call site exe+0x19a0e30, engine stack ... 1c65be4 <- 1c62c98) that the game records for the main view (view 1) only.
// Root binding probe (lab `rootlog N`): per command list, the graphics root parameters set (tables, CBV, SRV), logged for eye-sized
// draws with their view. [Fix] BtBothEyes (live `btfix`): after the BT indirect draw in view 1, draw it again into view 0's rectangle
// with view 0's value of the view constants root parameter ([Fix] BtViewParam, live `btparam`), captured from view 0's draws.
struct RootState { ID3D12GraphicsCommandList* l; UINT64 v[16]; uint8_t k[16]; };
static thread_local RootState t_root{};
using FnSetRootSig = void(STDMETHODCALLTYPE*)(ID3D12GraphicsCommandList*, ID3D12RootSignature*);
using FnSetRootTable = void(STDMETHODCALLTYPE*)(ID3D12GraphicsCommandList*, UINT, D3D12_GPU_DESCRIPTOR_HANDLE);
using FnSetRootAddr = void(STDMETHODCALLTYPE*)(ID3D12GraphicsCommandList*, UINT, D3D12_GPU_VIRTUAL_ADDRESS);
static FnSetRootSig o_setRootSig; static FnSetRootTable o_setRootTable; static FnSetRootAddr o_setRootCbv, o_setRootSrv;
static inline void RootRec(ID3D12GraphicsCommandList* l, UINT i, UINT64 v, uint8_t k) {
    if (t_root.l != l) { t_root = RootState{}; t_root.l = l; }
    if (i < 16) { t_root.v[i] = v; t_root.k[i] = k; }
}
static void STDMETHODCALLTYPE H_SetRootSig(ID3D12GraphicsCommandList* l, ID3D12RootSignature* r) { t_root = RootState{}; t_root.l = l; o_setRootSig(l, r); }
static void STDMETHODCALLTYPE H_SetRootTable(ID3D12GraphicsCommandList* l, UINT i, D3D12_GPU_DESCRIPTOR_HANDLE h) { RootRec(l, i, h.ptr, 1); o_setRootTable(l, i, h); }
static void STDMETHODCALLTYPE H_SetRootCbv(ID3D12GraphicsCommandList* l, UINT i, D3D12_GPU_VIRTUAL_ADDRESS a) { RootRec(l, i, a, 2); o_setRootCbv(l, i, a); }
static void STDMETHODCALLTYPE H_SetRootSrv(ID3D12GraphicsCommandList* l, UINT i, D3D12_GPU_VIRTUAL_ADDRESS a) { RootRec(l, i, a, 3); o_setRootSrv(l, i, a); }
static volatile LONG g_rootLog = 0;
static volatile int g_btFix = 1, g_btParam = -1, g_btMode = 0;  // lab btmode: 0 swap + left rect, 1 no swap + left rect, 2 swap + same rect, 3 left viewport, scissor over both halves
static std::atomic<UINT64> g_btV0{0};
static std::atomic<uint64_t> g_btV0Frame{0};
static volatile LONG c_btDrawn = 0, c_btNoV0 = 0, c_btSeen = 0;
static const uintptr_t kBtCall = 0x19a0e30;
static int RootView() {  // eye-sized scissor: 0 left, 1 right; -1 other
    const LONG w = t_sc.right - t_sc.left, h = t_sc.bottom - t_sc.top;
    if (w < 800 || h < 600 || w > h * 2) return -1;
    return t_sc.left > 0 ? 1 : 0;
}
static void RootDrawSeen(ID3D12GraphicsCommandList* l, void* ret, int kind) {
    const int view = RootView();
    if (view < 0 || t_root.l != l) return;
    // View 0's view constants: geometry pass draws (call exe+0x19a105b) set root table 2 = the list's block + 0x40 (table 0 = block + 0x60);
    // the BT draw's root signature has that same block + 0x40 table as parameter 0 (RigB 2026-12-21, ROOT log).
    if (view == 0 && g_btParam >= 0 && uintptr_t(static_cast<uint8_t*>(ret) - g_base) == 0x19a105b && t_root.k[2] == 1 && t_root.k[0] == 1 && t_root.v[0] == t_root.v[2] + 0x20) {
        g_btV0 = t_root.v[2]; g_btV0Frame = g_presentCount.load();
    }
    if (g_rootLog > 0 && InterlockedDecrement(&g_rootLog) >= 0) {
        char b[700]; int o = 0;
        for (int i = 0; i < 16 && o < 640; ++i)
            if (t_root.k[i]) o += sprintf_s(b + o, sizeof(b) - o, " %d:%c%llx", i, " TCS"[t_root.k[i]], (unsigned long long)t_root.v[i]);
        if (kind == 2) { char st[200]; int q = 0; void* fr[10] = {}; const USHORT nf = RtlCaptureStackBackTrace(1, 10, fr, nullptr);
            for (USHORT j = 0; j < nf && q < 180; ++j) { const uintptr_t a = uintptr_t(fr[j]), b0 = uintptr_t(g_base); if (a > b0 && a < b0 + 0x9000000) q += sprintf_s(st + q, sizeof(st) - q, " %llx", (unsigned long long)(a - b0)); }
            Log("ROOT indirect vp %.0f %.0f %.0f %.0f sc %ld %ld %ld %ld rtv %llx stack%s", t_vp.TopLeftX, t_vp.TopLeftY, t_vp.Width, t_vp.Height, t_sc.left, t_sc.top, t_sc.right, t_sc.bottom, (unsigned long long)t_rtv, st); }
        Log("ROOT frame %llu view %d %s call exe+0x%llx pso %p list %p:%s", (unsigned long long)g_presentCount.load(), view, kind == 2 ? "indirect" : kind ? "indexed" : "draw",
            (unsigned long long)(static_cast<uint8_t*>(ret) - g_base), t_lastPso, l, b);
    }
}
static bool BtExecInd(ID3D12GraphicsCommandList* l, ID3D12CommandSignature* s, UINT n, ID3D12Resource* a, UINT64 b, ID3D12Resource* c, UINT64 d, void* ret) {
    if (!g_btFix || g_btParam < 0 || g_btParam > 15 || uintptr_t(static_cast<uint8_t*>(ret) - g_base) != kBtCall || RootView() != 1 || t_root.l != l) return false;
    InterlockedIncrement(&c_btSeen);
    const UINT p = UINT(g_btParam);
    const UINT64 v0 = g_btV0.load(), v1 = t_root.v[p];
    const uint8_t k = t_root.k[p];
    if (!v0 || !k || k == 3 || g_presentCount.load() - g_btV0Frame.load() > 2) { InterlockedIncrement(&c_btNoV0); return false; }
    o_execInd(l, s, n, a, b, c, d);
    const D3D12_VIEWPORT vp1 = t_vp;
    const D3D12_RECT sc1 = t_sc;
    const LONG w = sc1.right - sc1.left;
    const int mode = g_btMode;
    D3D12_VIEWPORT vp0 = vp1; if (mode != 2) vp0.TopLeftX -= float(w);
    D3D12_RECT sc0 = sc1; if (mode == 3) sc0.left -= w; else if (mode != 2) { sc0.left -= w; sc0.right -= w; }
    if (mode != 1) { if (k == 1) o_setRootTable(l, p, D3D12_GPU_DESCRIPTOR_HANDLE{v0}); else o_setRootCbv(l, p, v0); }
    o_setVps(l, 1, &vp0); o_setScs(l, 1, &sc0);
    o_execInd(l, s, n, a, b, c, d);
    o_setVps(l, 1, &vp1); o_setScs(l, 1, &sc1);
    if (k == 1) o_setRootTable(l, p, D3D12_GPU_DESCRIPTOR_HANDLE{v1}); else o_setRootCbv(l, p, v1);
    InterlockedIncrement(&c_btDrawn);
    return true;
}
static void RootProbeInstall() {
    static bool done = false;
    if (done || !g_clVt) return;
    done = true;
    struct { int slot; void* det; void** orig; const char* n; } e[] = {
        {30, reinterpret_cast<void*>(&H_SetRootSig), reinterpret_cast<void**>(&o_setRootSig), "SetGraphicsRootSignature"},
        {32, reinterpret_cast<void*>(&H_SetRootTable), reinterpret_cast<void**>(&o_setRootTable), "SetGraphicsRootDescriptorTable"},
        {38, reinterpret_cast<void*>(&H_SetRootCbv), reinterpret_cast<void**>(&o_setRootCbv), "SetGraphicsRootConstantBufferView"},
        {40, reinterpret_cast<void*>(&H_SetRootSrv), reinterpret_cast<void**>(&o_setRootSrv), "SetGraphicsRootShaderResourceView"},
        {21, reinterpret_cast<void*>(&H_SetVps), reinterpret_cast<void**>(&o_setVps), "RSSetViewports"},
        {22, reinterpret_cast<void*>(&H_SetScs), reinterpret_cast<void**>(&o_setScs), "RSSetScissorRects"},
        {25, reinterpret_cast<void*>(&H_SetPso), reinterpret_cast<void**>(&o_setPso), "SetPipelineState"}};
    for (auto& x : e) {
        if (*x.orig) continue;  // already in (draw probe or DumpShaders)
        MH_STATUS st = MH_CreateHook(g_clVt[x.slot], x.det, x.orig);
        if (st == MH_OK) st = MH_EnableHook(g_clVt[x.slot]);
        Log("BTFIX hook %s: %s", x.n, st == MH_OK ? "in place" : MH_StatusToString(st));
    }
    Sleep(50);
    g_rootOn = 1;
}
static DWORD WINAPI RootProbeThread(void*) { RootProbeInstall(); return 0; }
static void BtReport() {
    if (!g_rootOn) return;
    Log("BTFIX %d, view parameter %d: BT indirect draws seen in the right view %ld, drawn again for the left %ld, skipped (no left value this frame) %ld",
        int(g_btFix), int(g_btParam), InterlockedExchange(&c_btSeen, 0), InterlockedExchange(&c_btDrawn, 0), InterlockedExchange(&c_btNoV0, 0));
}
static void STDMETHODCALLTYPE H_SetRts(ID3D12GraphicsCommandList* l, UINT n, const D3D12_CPU_DESCRIPTOR_HANDLE* r, BOOL one, const D3D12_CPU_DESCRIPTOR_HANDLE* d) {
    t_rtv = (n && r) ? r[0].ptr : 0;
    o_setRts(l, n, r, one, d);
}
using FnFullRect = void*(__fastcall*)(void*, void*, void*, void*, uintptr_t, uintptr_t);
static FnFullRect o_fullRect;
static void* __fastcall H_FullRect(void* a, void* b, void* c, void* d, uintptr_t e, uintptr_t f) {
    const uintptr_t ret = uintptr_t(static_cast<uint8_t*>(_ReturnAddress()) - g_base);
    if (ret == 0x1c933f8 + 5 || ret == 0x1cb731b + 5) {
        static volatile LONG n1 = 0, n2 = 0;
        if (InterlockedIncrement(ret == 0x1c933fd ? &n1 : &n2) <= 2)
            Log("SHADERS light shaft stage %d draw: pipeline %p (pipelines made %ld graphics, %ld stream, %ld pixel shaders dumped)", ret == 0x1c933fd ? 1 : 2, t_lastPso, c_psoGfx, c_psoStream, c_psoDumped);
    }
    return o_fullRect(a, b, c, d, e, f);
}

// ---------------------------------------------------------------- DLSS probe (lab): how the game calls NGX
// The game links the NGX SDK statically and resolves the driver's functions by name; hook the driver module's exports.
using FnNgxEval = NVSDK_NGX_Result(NVSDK_CONV*)(ID3D12GraphicsCommandList*, const NVSDK_NGX_Handle*, const NVSDK_NGX_Parameter*, PFN_NVSDK_NGX_ProgressCallback);
using FnNgxCreate = NVSDK_NGX_Result(NVSDK_CONV*)(ID3D12GraphicsCommandList*, NVSDK_NGX_Feature, NVSDK_NGX_Parameter*, NVSDK_NGX_Handle**);
static FnNgxEval o_ngxEval;
static FnNgxCreate o_ngxCreate;
static volatile LONG c_ngxEval = 0;
static volatile ULONGLONG g_lastNgxMs = 0;  // last DLSS evaluate (Rebuilt Stereo needs DLSS: its depth and vectors)
static unsigned NgxUI(const NVSDK_NGX_Parameter* p, const char* n) { unsigned v = 0xffffffff; p->Get(n, &v); return v; }
static float NgxF(const NVSDK_NGX_Parameter* p, const char* n) { float v = -999.0f; p->Get(n, &v); return v; }
static int NgxI(const NVSDK_NGX_Parameter* p, const char* n) { int v = -999; p->Get(n, &v); return v; }
static void NgxRes(const NVSDK_NGX_Parameter* p, const char* n, char* out, size_t m) {
    ID3D12Resource* r = nullptr;
    if (p->Get(n, &r) == NVSDK_NGX_Result_Success && r) { const D3D12_RESOURCE_DESC d = r->GetDesc(); sprintf_s(out, m, "%p %llux%u f%d", r, (unsigned long long)d.Width, d.Height, int(d.Format)); }
    else sprintf_s(out, m, "none");
}
static volatile LONG g_dlssTrace = 0, c_dlssResets = 0;
static volatile LONG g_dlssForceReset = 0;  // lab (build 164): `dlssreset N` sets Reset on the next N evaluates, -1 on every one, 0 off
// DLSS motion vectors (Steve, build 44: a slow "breathing" pulse only with DLSS). The game hands DLSS one MV scale for the whole
// two-eye picture (-W/2, H/2: NDC of the whole width), but each view's vectors are in its own view's NDC, half as wide, so
// horizontal motion reaches DLSS doubled. Fix: halve MV scale x in stereo. [Fix] DlssMotionFix, menu Developer row.
static volatile int g_dlssMvFix = 1;
static float g_mvOrig = 0.0f, g_mvWritten = -12345.0f;
static void DlssMvFix(const NVSDK_NGX_Parameter* cp) {
    NVSDK_NGX_Parameter* p = const_cast<NVSDK_NGX_Parameter*>(cp);
    const float v = NgxF(cp, NVSDK_NGX_Parameter_MV_Scale_X);
    if (v == -999.0f) return;
    if (v != g_mvWritten) g_mvOrig = v;  // the game's own value (it may set it every frame or once)
    const float want = (g_dlssMvFix && g_rectsFor == 2) ? g_mvOrig * 0.5f : g_mvOrig;
    if (want != v) p->Set(NVSDK_NGX_Parameter_MV_Scale_X, want);
    g_mvWritten = want;
}
// ---------------------------------------------------------------- DLSS per eye (Phase 3 step 1, RESTEREO_PLAN.md, build 60)
// The game evaluates one DLSS feature over the whole two-eye picture, so each eye's history and its edges mix with the other
// eye's. Here each eye gets its own feature at one-eye size (mod-owned, created like the game's: same quality and flags, plus
// output subrects), evaluated twice per frame on the game's command list with input and output subrect bases at that eye's
// half, in place of the game's one evaluate. MV scale x is the game's whole-picture value / 2 (each view's vectors are in its
// own view's NDC, the same reasoning as the build 45 fix). [Fix] DlssPerEye (0 by default for now), lab dlsseye 0|1.
using FnNgxRelease = NVSDK_NGX_Result(NVSDK_CONV*)(NVSDK_NGX_Handle*);
using FnNgxAlloc = NVSDK_NGX_Result(NVSDK_CONV*)(NVSDK_NGX_Parameter**);
static FnNgxRelease p_ngxRelease;
static FnNgxAlloc p_ngxAlloc;
static volatile int g_dlssPerEye = 0;
static volatile int g_dlssOddWidth = 0;  // build 287 lab, [Lab] DlssOddWidth / live dlssodd
static bool g_eyeDlssWasAlt = false;
static volatile int g_rbMvFixMode = 0;  // step 7 lab `rbmvfix`
static int g_rbTest = 0, g_rbSrc = 0, g_rbLag = 0, g_rbFar = 1;
static float g_rbTol = 0.93f;
static int g_rbAlt = 0;
static float g_rbNear = 1.07f;

static NVSDK_NGX_Handle* g_eyeDlss[2] = {};
static NVSDK_NGX_Parameter* g_eyeDlssParams = nullptr;
static unsigned g_eyeDlssKey[4] = {};
static bool g_eyeDlssFresh[2] = {};
static bool g_eyeDlssFailed = false, g_eyeDlssWasOn = false, g_gameDlssNeedsReset = false;
static int g_gameDlssQuality = 2, g_gameDlssFlags = 0x2b;
static volatile LONG c_eyeEvals = 0, c_eyeEvalFail = 0, c_eyeCreates = 0;
struct DeadDlss { NVSDK_NGX_Handle* h; double t; };
static std::vector<DeadDlss> g_deadDlss;
static void EyeDlssRetire() {
    for (auto& h : g_eyeDlss) if (h) { g_deadDlss.push_back({h, Now()}); h = nullptr; }
    memset(g_eyeDlssKey, 0, sizeof g_eyeDlssKey);
}
static void EyeDlssReap() {  // release retired features a few seconds later, when the GPU is surely done with them
    for (size_t i = 0; i < g_deadDlss.size();) {
        if (Now() - g_deadDlss[i].t > 3.0) {
            const NVSDK_NGX_Result r = p_ngxRelease ? p_ngxRelease(g_deadDlss[i].h) : NVSDK_NGX_Result_Fail;
            Log("DLSS per eye: released a retired feature, result 0x%x", unsigned(r));
            g_deadDlss.erase(g_deadDlss.begin() + i);
        } else ++i;
    }
}
static unsigned ResW(const NVSDK_NGX_Parameter* p, const char* n, unsigned* h) {
    ID3D12Resource* r = nullptr;
    if (p->Get(n, &r) != NVSDK_NGX_Result_Success || !r) return 0;
    const D3D12_RESOURCE_DESC d = r->GetDesc();
    if (h) *h = d.Height;
    return unsigned(d.Width);
}
// Returns true when it evaluated both eyes (the game's own evaluate is then skipped).
static uint64_t g_poseSerial = 0;  // the pose serial of the frame being drawn (set in the camera hook; declared here for EyeDlssEval)
static bool EyeDlssEval(ID3D12GraphicsCommandList* cl, const NVSDK_NGX_Parameter* cp, PFN_NVSDK_NGX_ProgressCallback cb, NVSDK_NGX_Result* res) {
    // Native: both eyes, each its own feature. Alternate eye (step 7): only the eye drawn this tick, from the left half.
    const bool mir = MirStereo();  // build 288 lab: the mirror's alternate eye, drawn in the right half
    const bool alt = g_rectsFor == 3 || mir;
    const int par = mir ? g_mirParity : g_altParity;
    const bool on = (g_dlssPerEye || mir) && (g_rectsFor == 2 || alt) && !g_eyeDlssFailed && p_ngxAlloc && p_ngxRelease;
    if (!g_deadDlss.empty()) EyeDlssReap();
    if (!on) {
        if (g_eyeDlssWasOn) { g_eyeDlssWasOn = false; g_gameDlssNeedsReset = true; Log("DLSS per eye: off, the game's own DLSS again (reset)"); }
        return false;
    }
    NVSDK_NGX_Parameter* p = const_cast<NVSDK_NGX_Parameter*>(cp);
    unsigned rw = NgxUI(cp, NVSDK_NGX_Parameter_DLSS_Render_Subrect_Dimensions_Width), rh = NgxUI(cp, NVSDK_NGX_Parameter_DLSS_Render_Subrect_Dimensions_Height);
    unsigned ch = 0, oh = 0;
    const unsigned cw = ResW(cp, NVSDK_NGX_Parameter_Color, &ch), ow = ResW(cp, NVSDK_NGX_Parameter_Output, &oh);
    if (rw == 0 || rw == 0xffffffff || rh == 0 || rh == 0xffffffff) { rw = cw; rh = ch; }
    // Build 287: an odd render width (Steve's Pimax: 5563 -> 8344) refused per-eye DLSS without a word, so Rebuilt Stereo ran
    // the game's one DLSS over both eyes in turn (history from the other eye: Steve's L/M blur). Log the refusal once; lab
    // [Lab] DlssOddWidth / live dlssodd 1 accepts it (each eye floor(width / 2), the last column of the right eye unused).
    if (!rw || !rh || !ow || !oh || (ow & 1) || ((rw & 1) && !g_dlssOddWidth)) {
        static LONG s_refused = 0;
        if (InterlockedIncrement(&s_refused) <= 3) Log("DLSS per eye: refused, render %ux%u output %ux%u (odd width needs dlssodd 1)", rw, rh, ow, oh);
        return false;
    }
    const unsigned key[4] = {rw / 2, rh, ow / 2, oh};
    if (memcmp(key, g_eyeDlssKey, sizeof key)) {
        EyeDlssRetire();
        if (!g_eyeDlssParams && p_ngxAlloc(&g_eyeDlssParams) != NVSDK_NGX_Result_Success) g_eyeDlssParams = nullptr;
        if (!g_eyeDlssParams) { g_eyeDlssFailed = true; Log("DLSS per eye: AllocateParameters failed, staying with the game's DLSS"); return false; }
        NVSDK_NGX_Parameter* q = g_eyeDlssParams;
        q->Set(NVSDK_NGX_Parameter_CreationNodeMask, 1u); q->Set(NVSDK_NGX_Parameter_VisibilityNodeMask, 1u);
        q->Set(NVSDK_NGX_Parameter_Width, key[0]); q->Set(NVSDK_NGX_Parameter_Height, key[1]);
        q->Set(NVSDK_NGX_Parameter_OutWidth, key[2]); q->Set(NVSDK_NGX_Parameter_OutHeight, key[3]);
        q->Set(NVSDK_NGX_Parameter_PerfQualityValue, g_gameDlssQuality);
        q->Set(NVSDK_NGX_Parameter_DLSS_Feature_Create_Flags, g_gameDlssFlags);
        q->Set(NVSDK_NGX_Parameter_DLSS_Enable_Output_Subrects, 1);
        for (int e = 0; e < 2; ++e) {
            const NVSDK_NGX_Result r = o_ngxCreate(cl, NVSDK_NGX_Feature_SuperSampling, q, &g_eyeDlss[e]);
            InterlockedIncrement(&c_eyeCreates);
            Log("DLSS per eye: create eye %d %ux%u -> %ux%u, quality %d, flags 0x%x, output subrects 1: result 0x%x handle %u", e, key[0], key[1], key[2], key[3],
                g_gameDlssQuality, g_gameDlssFlags, unsigned(r), g_eyeDlss[e] ? *reinterpret_cast<const unsigned*>(g_eyeDlss[e]) : 0u);
            if (NVSDK_NGX_FAILED(r) || !g_eyeDlss[e]) { g_eyeDlss[e] = nullptr; EyeDlssRetire(); g_eyeDlssFailed = true; Log("DLSS per eye: create failed, staying with the game's DLSS"); return false; }
            g_eyeDlssFresh[e] = true;
        }
        memcpy(g_eyeDlssKey, key, sizeof key);
    }
    if (g_eyeDlssWasAlt != alt) { g_eyeDlssWasAlt = alt; g_eyeDlssFresh[0] = g_eyeDlssFresh[1] = true; Log("DLSS per eye: %s (histories reset)", alt ? "alternate eye, one eye per tick" : "both eyes"); }
    if (!g_eyeDlssWasOn) { g_eyeDlssWasOn = true; g_eyeDlssFresh[0] = g_eyeDlssFresh[1] = true; Log("DLSS per eye: on (render %ux%u per eye, output %ux%u per eye)", key[0], key[1], key[2], key[3]); }
    static const char* const kBase[8] = {NVSDK_NGX_Parameter_DLSS_Input_Color_Subrect_Base_X, NVSDK_NGX_Parameter_DLSS_Input_Color_Subrect_Base_Y,
        NVSDK_NGX_Parameter_DLSS_Input_Depth_Subrect_Base_X, NVSDK_NGX_Parameter_DLSS_Input_Depth_Subrect_Base_Y,
        NVSDK_NGX_Parameter_DLSS_Input_MV_SubrectBase_X, NVSDK_NGX_Parameter_DLSS_Input_MV_SubrectBase_Y,
        NVSDK_NGX_Parameter_DLSS_Output_Subrect_Base_X, NVSDK_NGX_Parameter_DLSS_Output_Subrect_Base_Y};
    unsigned saved[8];  // the game's values, put back after
    for (int i = 0; i < 8; ++i) { saved[i] = NgxUI(cp, kBase[i]); if (saved[i] == 0xffffffff) saved[i] = 0; }
    const unsigned savedW = NgxUI(cp, NVSDK_NGX_Parameter_DLSS_Render_Subrect_Dimensions_Width), savedH = NgxUI(cp, NVSDK_NGX_Parameter_DLSS_Render_Subrect_Dimensions_Height);
    const int savedReset = NgxI(cp, NVSDK_NGX_Parameter_Reset);
    const float v = NgxF(cp, NVSDK_NGX_Parameter_MV_Scale_X);
    if (v != -999.0f) {
        if (v != g_mvWritten) g_mvOrig = v;
        g_mvWritten = g_mvOrig * 0.5f;
        p->Set(NVSDK_NGX_Parameter_MV_Scale_X, g_mvWritten);
    }
    p->Set(NVSDK_NGX_Parameter_DLSS_Render_Subrect_Dimensions_Width, key[0]);
    p->Set(NVSDK_NGX_Parameter_DLSS_Render_Subrect_Dimensions_Height, key[1]);
    NVSDK_NGX_Result r = NVSDK_NGX_Result_Success;
    // Step 7 lab (rbmvfix): 1 = in alternate eye, the drawn eye's DLSS gets rebuilt vectors; 2 = check only, logs how well our
    // camera part matches the game's vectors (native: left eye; alternate eye: the drawn eye).
    ID3D12Resource* gameMv = nullptr, *fixedMv = nullptr;
    if (g_rbMvFixMode && !mir) {
        p->Get(NVSDK_NGX_Parameter_MotionVectors, &gameMv);
        fixedMv = XrRbFixMv(cl, alt ? g_altParity : 0, g_poseSerial, alt, alt && g_rbMvFixMode == 1);
        if (fixedMv) p->Set(NVSDK_NGX_Parameter_MotionVectors, fixedMv);
    }
    for (int e = 0; e < 2; ++e) {
        if (alt && e != par) continue;
        const unsigned bx = mir ? key[0] : alt ? 0 : e * key[0], obx = mir ? key[2] : alt ? 0 : e * key[2];
        p->Set(kBase[0], bx); p->Set(kBase[1], 0u); p->Set(kBase[2], bx); p->Set(kBase[3], 0u);
        p->Set(kBase[4], bx); p->Set(kBase[5], 0u); p->Set(kBase[6], obx); p->Set(kBase[7], 0u);
        p->Set(NVSDK_NGX_Parameter_Reset, (savedReset > 0 || g_eyeDlssFresh[e]) ? 1 : 0);
        const NVSDK_NGX_Result re = o_ngxEval(cl, g_eyeDlss[e], p, cb);
        g_eyeDlssFresh[e] = false;
        if (NVSDK_NGX_FAILED(re)) { r = re; const LONG k = InterlockedIncrement(&c_eyeEvalFail); if (k <= 5) Log("DLSS per eye: evaluate eye %d failed 0x%x", e, unsigned(re)); }
    }
    if (fixedMv && gameMv) p->Set(NVSDK_NGX_Parameter_MotionVectors, gameMv);
    for (int i = 0; i < 8; ++i) p->Set(kBase[i], saved[i]);
    if (savedW != 0xffffffff) p->Set(NVSDK_NGX_Parameter_DLSS_Render_Subrect_Dimensions_Width, savedW);
    if (savedH != 0xffffffff) p->Set(NVSDK_NGX_Parameter_DLSS_Render_Subrect_Dimensions_Height, savedH);
    p->Set(NVSDK_NGX_Parameter_Reset, savedReset > 0 ? 1 : 0);
    const LONG k = InterlockedIncrement(&c_eyeEvals);
    if (k == 1 || k % 3000 == 0) Log("DLSS per eye: %ld frames evaluated per eye, %ld failures, %ld creates", k, c_eyeEvalFail, c_eyeCreates);
    *res = r;
    return true;
}  // lab: dlsstrace <frames> logs one compact line per DLSS evaluate
static void RbAtDlss(ID3D12GraphicsCommandList* cl, const NVSDK_NGX_Parameter* p);  // rebuild.inc, step 3
static NVSDK_NGX_Result NVSDK_CONV H_NgxEval(ID3D12GraphicsCommandList* cl, const NVSDK_NGX_Handle* h, const NVSDK_NGX_Parameter* p, PFN_NVSDK_NGX_ProgressCallback cb) {
    const LONG n = InterlockedIncrement(&c_ngxEval);
    g_lastNgxMs = GetTickCount64();
    if (p && n > 3) { __try { RbAtDlss(cl, p); } __except (EXCEPTION_EXECUTE_HANDLER) { Log("REBUILD copy faulted"); } }
    if (p && n > 3) {
        NVSDK_NGX_Result er = NVSDK_NGX_Result_Fail;
        bool done = false;
        __try { done = EyeDlssEval(cl, p, cb, &er); } __except (EXCEPTION_EXECUTE_HANDLER) { g_eyeDlssFailed = true; Log("DLSS per eye: faulted, staying with the game's DLSS"); }
        if (done) return er;
    }
    if (p) { __try { DlssMvFix(p); } __except (EXCEPTION_EXECUTE_HANDLER) {} }
    if (p && g_gameDlssNeedsReset) { g_gameDlssNeedsReset = false; __try { const_cast<NVSDK_NGX_Parameter*>(p)->Set(NVSDK_NGX_Parameter_Reset, 1); } __except (EXCEPTION_EXECUTE_HANDLER) {} }
    if (p && n > 3) {
        __try {
            const int reset = NgxI(p, NVSDK_NGX_Parameter_Reset);
            if (reset) { const LONG k = InterlockedIncrement(&c_dlssResets); if (k <= 20 || k % 100 == 0) Log("DLSS reset requested by the game (eval %ld, resets so far %ld)", n, k); }
            if (g_dlssTrace > 0) {
                InterlockedDecrement(&g_dlssTrace);
                LARGE_INTEGER t, f; QueryPerformanceCounter(&t); QueryPerformanceFrequency(&f);
                static LONGLONG last = 0;
                const double dt = last ? double(t.QuadPart - last) * 1000.0 / double(f.QuadPart) : 0.0;
                last = t.QuadPart;
                Log("DLSSTRACE %ld dt %.2f ms jitter %.4f %.4f mv %.1f %.1f reset %d render %ux%u", n, dt, NgxF(p, NVSDK_NGX_Parameter_Jitter_Offset_X),
                    NgxF(p, NVSDK_NGX_Parameter_Jitter_Offset_Y), NgxF(p, NVSDK_NGX_Parameter_MV_Scale_X), NgxF(p, NVSDK_NGX_Parameter_MV_Scale_Y), reset,
                    NgxUI(p, NVSDK_NGX_Parameter_DLSS_Render_Subrect_Dimensions_Width), NgxUI(p, NVSDK_NGX_Parameter_DLSS_Render_Subrect_Dimensions_Height));
            }
        } __except (EXCEPTION_EXECUTE_HANDLER) {}
    }
    if (p && (n <= 3 || n % 600 == 0)) {
        __try {
            char col[96], out[96], dep[96], mv[96];
            NgxRes(p, NVSDK_NGX_Parameter_Color, col, sizeof(col)); NgxRes(p, NVSDK_NGX_Parameter_Output, out, sizeof(out));
            NgxRes(p, NVSDK_NGX_Parameter_Depth, dep, sizeof(dep)); NgxRes(p, NVSDK_NGX_Parameter_MotionVectors, mv, sizeof(mv));
            Log("DLSS eval %ld handle %u: color %s, output %s, depth %s, mv %s; color base %u,%u depth base %u,%u mv base %u,%u out base %u,%u; render %ux%u; jitter %.3f %.3f; mv scale %.3f %.3f; reset %d",
                n, h ? *reinterpret_cast<const unsigned*>(h) : 0u, col, out, dep, mv,
                NgxUI(p, NVSDK_NGX_Parameter_DLSS_Input_Color_Subrect_Base_X), NgxUI(p, NVSDK_NGX_Parameter_DLSS_Input_Color_Subrect_Base_Y),
                NgxUI(p, NVSDK_NGX_Parameter_DLSS_Input_Depth_Subrect_Base_X), NgxUI(p, NVSDK_NGX_Parameter_DLSS_Input_Depth_Subrect_Base_Y),
                NgxUI(p, NVSDK_NGX_Parameter_DLSS_Input_MV_SubrectBase_X), NgxUI(p, NVSDK_NGX_Parameter_DLSS_Input_MV_SubrectBase_Y),
                NgxUI(p, NVSDK_NGX_Parameter_DLSS_Output_Subrect_Base_X), NgxUI(p, NVSDK_NGX_Parameter_DLSS_Output_Subrect_Base_Y),
                NgxUI(p, NVSDK_NGX_Parameter_DLSS_Render_Subrect_Dimensions_Width), NgxUI(p, NVSDK_NGX_Parameter_DLSS_Render_Subrect_Dimensions_Height),
                NgxF(p, NVSDK_NGX_Parameter_Jitter_Offset_X), NgxF(p, NVSDK_NGX_Parameter_Jitter_Offset_Y),
                NgxF(p, NVSDK_NGX_Parameter_MV_Scale_X), NgxF(p, NVSDK_NGX_Parameter_MV_Scale_Y), NgxI(p, NVSDK_NGX_Parameter_Reset));
        } __except (EXCEPTION_EXECUTE_HANDLER) { Log("DLSS eval log faulted"); }
    }
    if (p && g_dlssForceReset != 0) {
        __try { const_cast<NVSDK_NGX_Parameter*>(p)->Set(NVSDK_NGX_Parameter_Reset, 1); } __except (EXCEPTION_EXECUTE_HANDLER) {}
        if (g_dlssForceReset > 0) InterlockedDecrement(&g_dlssForceReset);
    }
    return o_ngxEval(cl, h, p, cb);
}
static NVSDK_NGX_Result NVSDK_CONV H_NgxCreate(ID3D12GraphicsCommandList* cl, NVSDK_NGX_Feature f, NVSDK_NGX_Parameter* p, NVSDK_NGX_Handle** h) {
    const NVSDK_NGX_Result r = o_ngxCreate(cl, f, p, h);
    if (p && f == NVSDK_NGX_Feature_SuperSampling && !NVSDK_NGX_FAILED(r)) {
        __try {
            const int q = NgxI(p, NVSDK_NGX_Parameter_PerfQualityValue), fl = NgxI(p, NVSDK_NGX_Parameter_DLSS_Feature_Create_Flags);
            if (q != -999) g_gameDlssQuality = q;
            if (fl != -999) g_gameDlssFlags = fl;
        } __except (EXCEPTION_EXECUTE_HANDLER) {}
    }
    __try {
        Log("DLSS create feature %d: result 0x%x handle %u; size %ux%u out %ux%u, quality %d, flags 0x%x",
            int(f), unsigned(r), (h && *h) ? *reinterpret_cast<const unsigned*>(*h) : 0u, NgxUI(p, NVSDK_NGX_Parameter_Width), NgxUI(p, NVSDK_NGX_Parameter_Height),
            NgxUI(p, NVSDK_NGX_Parameter_OutWidth), NgxUI(p, NVSDK_NGX_Parameter_OutHeight), NgxI(p, NVSDK_NGX_Parameter_PerfQualityValue),
            NgxI(p, NVSDK_NGX_Parameter_DLSS_Feature_Create_Flags));
    } __except (EXCEPTION_EXECUTE_HANDLER) {}
    return r;
}
static DWORD WINAPI NgxWatch(void*) {
    for (int t = 0; t < 600; ++t) {  // ten minutes
        HMODULE mods[1024]; DWORD need = 0;
        if (EnumProcessModules(GetCurrentProcess(), mods, sizeof(mods), &need)) {
            for (DWORD i = 0; i < need / sizeof(HMODULE); ++i) {
                void* ev = reinterpret_cast<void*>(GetProcAddress(mods[i], "NVSDK_NGX_D3D12_EvaluateFeature"));
                void* cr = reinterpret_cast<void*>(GetProcAddress(mods[i], "NVSDK_NGX_D3D12_CreateFeature"));
                if (ev && cr && mods[i] != GetModuleHandleW(nullptr)) {
                    p_ngxRelease = reinterpret_cast<FnNgxRelease>(GetProcAddress(mods[i], "NVSDK_NGX_D3D12_ReleaseFeature"));
                    p_ngxAlloc = reinterpret_cast<FnNgxAlloc>(GetProcAddress(mods[i], "NVSDK_NGX_D3D12_AllocateParameters"));
                    wchar_t name[MAX_PATH]; GetModuleFileNameW(mods[i], name, MAX_PATH);
                    MH_STATUS a = MH_CreateHook(ev, reinterpret_cast<void*>(&H_NgxEval), reinterpret_cast<void**>(&o_ngxEval));
                    if (a == MH_OK) a = MH_EnableHook(ev);
                    MH_STATUS b = MH_CreateHook(cr, reinterpret_cast<void*>(&H_NgxCreate), reinterpret_cast<void**>(&o_ngxCreate));
                    if (b == MH_OK) b = MH_EnableHook(cr);
                    Log("DLSS NGX module %ls: evaluate hook %s, create hook %s", name, MH_StatusToString(a), MH_StatusToString(b));
                    return 0;
                }
            }
        }
        Sleep(1000);
    }
    Log("DLSS NGX module not seen in ten minutes");
    return 0;
}

// ---------------------------------------------------------------- sampler probe (lab, build 150: low-res textures)
// [Lab] SamplerProbe=1 hooks ID3D12Device::CreateSampler (slot 22) and CreateRootSignature (slot 16, static samplers) and logs
// each different sampler the game makes (filter, anisotropy, mip bias, LOD range). Descriptor samplers are remembered with their
// CPU handle so the lab command `sampbias F` can write them again with F added to the mip bias (static samplers cannot change).
typedef void(STDMETHODCALLTYPE* FnCreateSampler)(ID3D12Device*, const D3D12_SAMPLER_DESC*, D3D12_CPU_DESCRIPTOR_HANDLE);
typedef HRESULT(STDMETHODCALLTYPE* FnCreateRootSig)(ID3D12Device*, UINT, const void*, SIZE_T, REFIID, void**);
static FnCreateSampler o_createSampler;
static FnCreateRootSig o_createRootSig;
struct SampRec { D3D12_SAMPLER_DESC d; D3D12_CPU_DESCRIPTOR_HANDLE h; };
static SRWLOCK g_sampLock = SRWLOCK_INIT;
static std::vector<SampRec> g_samps;                 // descriptor samplers, newest per handle
static std::vector<D3D12_SAMPLER_DESC> g_sampKinds;  // different descriptor sampler kinds seen
static std::vector<D3D12_STATIC_SAMPLER_DESC> g_staticKinds;
static ID3D12Device* g_sampDev = nullptr;
static float g_sampBias = 0.0f;  // added to the mip bias of every descriptor sampler (lab)
static int g_sampProbe = 0;      // [Lab] SamplerProbe
static int g_hiResTex = 0;           // [Fix] HighResTextures, menu row "High-res textures"
static int g_sampAniso = 0;       // build 151: anisotropic samplers get this MaxAnisotropy (0 = the game's; lab `aniso N`, [Lab] Aniso)
static int g_texClamp = 0;        // build 156: [Lab] TexClamp=1: positive mip bias -> 0 and MinLOD -> 0 before the DLSS bias
static std::atomic<uint32_t> c_clampBias{0}, c_clampMinLod{0};
static void SampAdjust(D3D12_SAMPLER_DESC& m) {
    if (g_texClamp && m.MaxLOD > 0.0f) {
        if (m.MipLODBias > 0.0f) { m.MipLODBias = 0.0f; c_clampBias.fetch_add(1); }
        if (m.MinLOD > 0.0f) { m.MinLOD = 0.0f; c_clampMinLod.fetch_add(1); }
    }
    if (g_sampBias != 0.0f) m.MipLODBias = std::clamp(m.MipLODBias + g_sampBias, -16.0f, 15.99f);
    if (g_sampAniso > 0 && (m.Filter == D3D12_FILTER_ANISOTROPIC || m.Filter == D3D12_FILTER_COMPARISON_ANISOTROPIC)) m.MaxAnisotropy = UINT(std::clamp(g_sampAniso, 1, 16));
}
static std::atomic<uint32_t> c_sampCalls{0}, c_rootSigs{0}, c_rootSigChanged{0};
static bool SameSamp(const D3D12_SAMPLER_DESC& a, const D3D12_SAMPLER_DESC& b) {
    return a.Filter == b.Filter && a.MaxAnisotropy == b.MaxAnisotropy && a.MipLODBias == b.MipLODBias && a.MinLOD == b.MinLOD && a.MaxLOD == b.MaxLOD &&
           a.AddressU == b.AddressU && a.ComparisonFunc == b.ComparisonFunc;
}
static void STDMETHODCALLTYPE H_CreateSampler(ID3D12Device* dev, const D3D12_SAMPLER_DESC* d, D3D12_CPU_DESCRIPTOR_HANDLE h) {
    c_sampCalls.fetch_add(1);
    D3D12_SAMPLER_DESC m = *d;
    bool fresh = false;
    if (g_sampProbe) {
    AcquireSRWLockExclusive(&g_sampLock);
    g_sampDev = dev;
    bool known = false;
    for (auto& r : g_samps)
        if (r.h.ptr == h.ptr) { r.d = *d; known = true; break; }
    if (!known && g_samps.size() < 20000) g_samps.push_back({*d, h});
    bool kind = false;
    for (auto& k : g_sampKinds)
        if (SameSamp(k, *d)) { kind = true; break; }
    if (!kind && g_sampKinds.size() < 256) { g_sampKinds.push_back(*d); fresh = true; }
    ReleaseSRWLockExclusive(&g_sampLock);
    }
    if (fresh)
        Log("SAMPLER new kind: filter %#x aniso %u mip bias %.2f LOD %.1f..%.1f address %d %d %d compare %d (handle %#llx)", d->Filter, d->MaxAnisotropy, d->MipLODBias, d->MinLOD,
            d->MaxLOD, d->AddressU, d->AddressV, d->AddressW, d->ComparisonFunc, (unsigned long long)h.ptr);
    SampAdjust(m);
    o_createSampler(dev, &m, h);
}
static void SamplersRewrite(float bias, int aniso) {
    g_sampBias = bias;
    g_sampAniso = aniso;
    AcquireSRWLockShared(&g_sampLock);
    int n = 0;
    if (g_sampDev && o_createSampler)
        for (auto& r : g_samps) {
            D3D12_SAMPLER_DESC m = r.d;
            SampAdjust(m);
            o_createSampler(g_sampDev, &m, r.h);
            ++n;
        }
    ReleaseSRWLockShared(&g_sampLock);
    Log("LAB sampler mip bias %+.2f, anisotropy %d (0 = game's) written to %d descriptor samplers (static samplers unchanged)", bias, aniso, n);
}
static HRESULT STDMETHODCALLTYPE H_CreateRootSig(ID3D12Device* dev, UINT mask, const void* blob, SIZE_T size, REFIID riid, void** out) {
    c_rootSigs.fetch_add(1);
    static PFN_D3D12_CREATE_VERSIONED_ROOT_SIGNATURE_DESERIALIZER des = reinterpret_cast<PFN_D3D12_CREATE_VERSIONED_ROOT_SIGNATURE_DESERIALIZER>(
        GetProcAddress(GetModuleHandleW(L"d3d12.dll"), "D3D12CreateVersionedRootSignatureDeserializer"));
    ID3D12VersionedRootSignatureDeserializer* rd = nullptr;
    if (IniInt(L"Lab", L"SamplerProbe", 0) >= 2 && des && SUCCEEDED(des(blob, size, __uuidof(ID3D12VersionedRootSignatureDeserializer), reinterpret_cast<void**>(&rd))) && rd) {
        const D3D12_VERSIONED_ROOT_SIGNATURE_DESC* v = nullptr;
        if (SUCCEEDED(rd->GetRootSignatureDescAtVersion(D3D_ROOT_SIGNATURE_VERSION_1_1, &v)) && v) {
            for (UINT i = 0; i < v->Desc_1_1.NumStaticSamplers; ++i) {
                const D3D12_STATIC_SAMPLER_DESC& d = v->Desc_1_1.pStaticSamplers[i];
                bool fresh = false;
                AcquireSRWLockExclusive(&g_sampLock);
                bool kind = false;
                for (auto& k : g_staticKinds)
                    if (k.Filter == d.Filter && k.MaxAnisotropy == d.MaxAnisotropy && k.MipLODBias == d.MipLODBias && k.MaxLOD == d.MaxLOD && k.AddressU == d.AddressU) { kind = true; break; }
                if (!kind && g_staticKinds.size() < 128) { g_staticKinds.push_back(d); fresh = true; }
                ReleaseSRWLockExclusive(&g_sampLock);
                if (fresh)
                    Log("SAMPLER new static kind: filter %#x aniso %u mip bias %.2f LOD %.1f..%.1f address %d register s%u space %u", d.Filter, d.MaxAnisotropy, d.MipLODBias, d.MinLOD,
                        d.MaxLOD, d.AddressU, d.ShaderRegister, d.RegisterSpace);
            }
        }
        rd->Release();
    }
    // Build 153: High-res textures also changes the root signatures' static samplers (filtering 16x for anisotropic ones,
    // the DLSS mip bias for mip-mapped linear and anisotropic ones): rebuilt with D3D12SerializeVersionedRootSignature.
    if (g_hiResTex && des) {
        static PFN_D3D12_SERIALIZE_VERSIONED_ROOT_SIGNATURE ser = reinterpret_cast<PFN_D3D12_SERIALIZE_VERSIONED_ROOT_SIGNATURE>(
            GetProcAddress(GetModuleHandleW(L"d3d12.dll"), "D3D12SerializeVersionedRootSignature"));
        ID3D12VersionedRootSignatureDeserializer* r2 = nullptr;
        if (ser && SUCCEEDED(des(blob, size, __uuidof(ID3D12VersionedRootSignatureDeserializer), reinterpret_cast<void**>(&r2))) && r2) {
            const D3D12_VERSIONED_ROOT_SIGNATURE_DESC* v = nullptr;
            HRESULT hr = E_FAIL;
            bool changed = false;
            if (SUCCEEDED(r2->GetRootSignatureDescAtVersion(D3D_ROOT_SIGNATURE_VERSION_1_1, &v)) && v && v->Desc_1_1.NumStaticSamplers) {
                std::vector<D3D12_STATIC_SAMPLER_DESC> ss(v->Desc_1_1.pStaticSamplers, v->Desc_1_1.pStaticSamplers + v->Desc_1_1.NumStaticSamplers);
                for (auto& d : ss) {
                    const bool aniso = d.Filter == D3D12_FILTER_ANISOTROPIC || d.Filter == D3D12_FILTER_COMPARISON_ANISOTROPIC;
                    const bool mipLinear = aniso || d.Filter == D3D12_FILTER_MIN_MAG_MIP_LINEAR;
                    if (g_texClamp && d.MaxLOD > 0.0f) {
                        if (d.MipLODBias > 0.0f) { d.MipLODBias = 0.0f; changed = true; c_clampBias.fetch_add(1); }
                        if (d.MinLOD > 0.0f) { d.MinLOD = 0.0f; changed = true; c_clampMinLod.fetch_add(1); }
                    }
                    if (aniso && g_sampAniso > 0 && d.MaxAnisotropy != UINT(g_sampAniso)) { d.MaxAnisotropy = UINT(std::clamp(g_sampAniso, 1, 16)); changed = true; }
                    if (mipLinear && d.MaxLOD > 0.0f && g_sampBias != 0.0f) { d.MipLODBias = std::clamp(d.MipLODBias + g_sampBias, -16.0f, 15.99f); changed = true; }
                }
                if (changed) {
                    D3D12_VERSIONED_ROOT_SIGNATURE_DESC nd = *v;
                    nd.Desc_1_1.pStaticSamplers = ss.data();
                    ID3DBlob* nb = nullptr;
                    ID3DBlob* err = nullptr;
                    if (SUCCEEDED(ser(&nd, &nb, &err)) && nb) {
                        hr = o_createRootSig(dev, mask, nb->GetBufferPointer(), nb->GetBufferSize(), riid, out);
                        nb->Release();
                        c_rootSigChanged.fetch_add(1);
                        void* game = nullptr;
                        if (SUCCEEDED(hr) && out && *out && SUCCEEDED(o_createRootSig(dev, mask, blob, size, riid, &game)) && game) {
                            const D3D12_VERSIONED_ROOT_SIGNATURE_DESC* u = r2->GetUnconvertedRootSignatureDesc();
                            const uint32_t ver = u ? uint32_t(u->Version) : 0;
                            AcquireSRWLockExclusive(&g_rootLock);
                            g_rootPairs.push_back({*out, game, ver});
                            ReleaseSRWLockExclusive(&g_rootLock);
                        }
                    }
                    if (err) err->Release();
                }
            }
            r2->Release();
            if (changed && SUCCEEDED(hr)) return hr;
        }
    }
    return o_createRootSig(dev, mask, blob, size, riid, out);
}

// Video memory in use (DXGI, local segment of the adapter with the most video memory), for the high-res textures A/B.
static IDXGIAdapter3* g_vramAdapter = nullptr;
static bool VramMb(double& usedMb, double& budgetMb) {
    static bool tried = false;
    if (!tried) {
        tried = true;
        IDXGIFactory4* f = nullptr;
        typedef HRESULT(WINAPI * FnCdf)(REFIID, void**);
        HMODULE dx = LoadLibraryW(L"dxgi.dll");
        FnCdf cdf = dx ? reinterpret_cast<FnCdf>(GetProcAddress(dx, "CreateDXGIFactory1")) : nullptr;
        if (cdf && SUCCEEDED(cdf(__uuidof(IDXGIFactory4), reinterpret_cast<void**>(&f))) && f) {
            IDXGIAdapter1* a = nullptr;
            SIZE_T best = 0;
            for (UINT i = 0; f->EnumAdapters1(i, &a) != DXGI_ERROR_NOT_FOUND; ++i) {
                DXGI_ADAPTER_DESC1 ad{};
                a->GetDesc1(&ad);
                IDXGIAdapter3* a3 = nullptr;
                if (ad.DedicatedVideoMemory > best && SUCCEEDED(a->QueryInterface(__uuidof(IDXGIAdapter3), reinterpret_cast<void**>(&a3)))) {
                    if (g_vramAdapter) g_vramAdapter->Release();
                    g_vramAdapter = a3;
                    best = ad.DedicatedVideoMemory;
                }
                a->Release();
            }
            f->Release();
        }
    }
    if (!g_vramAdapter) return false;
    DXGI_QUERY_VIDEO_MEMORY_INFO vi{};
    if (FAILED(g_vramAdapter->QueryVideoMemoryInfo(0, DXGI_MEMORY_SEGMENT_GROUP_LOCAL, &vi))) return false;
    usedMb = vi.CurrentUsage / 1048576.0;
    budgetMb = vi.Budget / 1048576.0;
    return true;
}

static void HiResTexInit();
static void HookD3D() {
    g_dumpShaders = IniInt(L"Lab", L"DumpShaders", 0) != 0;
    if (IniInt(L"Lab", L"DlssLog", 1)) if (HANDLE t = CreateThread(nullptr, 0, NgxWatch, nullptr, 0, nullptr)) CloseHandle(t);  // logs DLSS resets (build 43)
    if (g_dumpShaders) {
        SYSTEMTIME t; GetLocalTime(&t);
        wchar_t dir[300];
        swprintf_s(dir, L"C:\\VRLab\\evidence\\DeathStrandingVR\\%04d-%02d-%02d\\", t.wYear, t.wMonth, t.wDay);
        CreateDirectoryW(dir, nullptr);
        g_shaderDir = std::wstring(dir) + L"shaders\\";
        CreateDirectoryW(g_shaderDir.c_str(), nullptr);
    }
    HMODULE d = LoadLibraryW(L"d3d12.dll");
    auto create = d ? reinterpret_cast<PFN_D3D12_CREATE_DEVICE>(GetProcAddress(d, "D3D12CreateDevice")) : nullptr;
    ID3D12Device* dev = nullptr;
    if (!create || FAILED(create(nullptr, D3D_FEATURE_LEVEL_11_0, __uuidof(ID3D12Device), reinterpret_cast<void**>(&dev)))) { Log("D3D hooks: no device"); return; }
    ID3D12CommandAllocator* al = nullptr;
    ID3D12GraphicsCommandList* cl = nullptr;
    ID3D12CommandQueue* q = nullptr;
    D3D12_COMMAND_QUEUE_DESC qd{};
    qd.Type = D3D12_COMMAND_LIST_TYPE_DIRECT;
    dev->CreateCommandQueue(&qd, __uuidof(ID3D12CommandQueue), reinterpret_cast<void**>(&q));
    dev->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, __uuidof(ID3D12CommandAllocator), reinterpret_cast<void**>(&al));
    if (al) dev->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, al, nullptr, __uuidof(ID3D12GraphicsCommandList), reinterpret_cast<void**>(&cl));
    if (!cl || !q) { Log("D3D hooks: no command list or queue"); return; }
    void** vt = *reinterpret_cast<void***>(cl);
    struct { int slot; void* det; void** orig; const char* n; } h[] = {
        {12, H_Draw, reinterpret_cast<void**>(&o_draw), "DrawInstanced"}, {13, H_DrawIdx, reinterpret_cast<void**>(&o_drawIdx), "DrawIndexedInstanced"},
        {14, H_Dispatch, reinterpret_cast<void**>(&o_dispatch), "Dispatch"}, {59, H_ExecInd, reinterpret_cast<void**>(&o_execInd), "ExecuteIndirect"},
        {26, H_Barrier, reinterpret_cast<void**>(&o_barrier), "ResourceBarrier"}};
    for (auto& x : h) {
        MH_STATUS st = MH_CreateHook(vt[x.slot], x.det, x.orig);
        if (st == MH_OK) st = MH_EnableHook(vt[x.slot]);
        Log("D3D hook %s: %s", x.n, st == MH_OK ? "in place" : MH_StatusToString(st));
    }
    // Build 165b: the draw probe's state hooks go in at the first drawlog / drawskip, not at start (installed at start they
    // stopped the start-up logos after the 505 logo, launch 1).
    g_drawProbe = IniInt(L"Lab", L"DrawProbe", 0);
    g_psoFailDump = IniInt(L"Lab", L"PsoFailDump", 0);
    g_clVt = vt;
    // Build 264: the pipeline creation hooks are always in (pipeline watch, `[Fix] PipelineRescue`); SetPipelineState only for the shader dump.
    g_psoRescue = std::clamp(IniInt(L"Fix", L"PipelineRescue", 2), 0, 2);  // 0 log only, 1 plain variants, 2 also draw nothing (build 278)
    if (g_dumpShaders || IniInt(L"Lab", L"PipelineHooks", 1)) {
        MH_STATUS a = MH_UNKNOWN;
        if (g_dumpShaders) {
            a = MH_CreateHook(vt[25], reinterpret_cast<void*>(&H_SetPso), reinterpret_cast<void**>(&o_setPso));
            if (a == MH_OK) a = MH_EnableHook(vt[25]);
        }
        void** dv = *reinterpret_cast<void***>(dev);
        MH_STATUS b = MH_CreateHook(dv[10], reinterpret_cast<void*>(&H_CreateGfxPso), reinterpret_cast<void**>(&o_createGfxPso));
        if (b == MH_OK) b = MH_EnableHook(dv[10]);
        ID3D12Device2* d2 = nullptr;
        MH_STATUS c = MH_ERROR_FUNCTION_NOT_FOUND;
        if (SUCCEEDED(dev->QueryInterface(__uuidof(ID3D12Device2), reinterpret_cast<void**>(&d2))) && d2) {
            void** dv2 = *reinterpret_cast<void***>(d2);
            c = MH_CreateHook(dv2[47], reinterpret_cast<void*>(&H_CreatePso), reinterpret_cast<void**>(&o_createPso));
            if (c == MH_OK) c = MH_EnableHook(dv2[47]);
            d2->Release();
        }
        Log("D3D hook SetPipelineState %s, CreateGraphicsPipelineState %s, CreatePipelineState %s (shader dump %s, pipeline rescue %d)", g_dumpShaders ? MH_StatusToString(a) : "not used",
            MH_StatusToString(b), MH_StatusToString(c), g_dumpShaders ? "on" : "off", g_psoRescue);
    }
    // Build 152: High-res textures = texture filtering at 16x and, with DLSS, the mip bias DLSS needs (log2 of its render scale),
    // set when the game makes each sampler. The game makes its material samplers while loading, so the row takes effect at the
    // next start. [Lab] SamplerProbe=1 adds the sampler log.
    if (g_hiResTex || IniInt(L"Lab", L"SamplerProbe", 0)) {
        void** dv = *reinterpret_cast<void***>(dev);
        MH_STATUS a = MH_CreateHook(dv[22], reinterpret_cast<void*>(&H_CreateSampler), reinterpret_cast<void**>(&o_createSampler));
        if (a == MH_OK) a = MH_EnableHook(dv[22]);
        MH_STATUS b = MH_CreateHook(dv[16], reinterpret_cast<void*>(&H_CreateRootSig), reinterpret_cast<void**>(&o_createRootSig));
        if (b == MH_OK) b = MH_EnableHook(dv[16]);
        g_sampProbe = IniInt(L"Lab", L"SamplerProbe", 0);
        g_sampBias = IniInt(L"Lab", L"SamplerBias100", 0) / 100.0f;
        g_sampAniso = IniInt(L"Lab", L"Aniso", 0);
        g_texClamp = IniInt(L"Lab", L"TexClamp", 0);
        if (g_hiResTex) HiResTexInit();
        if (g_texClamp) Log("TEXTURES lab clamp on: positive mip bias and min LOD set to 0 ([Lab] TexClamp=1)");
        Log("D3D hook CreateSampler %s, CreateRootSignature %s (sampler probe, start bias %+.2f)", MH_StatusToString(a), MH_StatusToString(b), g_sampBias);
    }
    void** qv = *reinterpret_cast<void***>(q);
    MH_STATUS st = MH_CreateHook(qv[10], reinterpret_cast<void*>(&H_Execute), reinterpret_cast<void**>(&o_execute));
    if (st == MH_OK) st = MH_EnableHook(qv[10]);
    Log("D3D hook ExecuteCommandLists: %s", st == MH_OK ? "in place" : MH_StatusToString(st));
    cl->Release(); al->Release(); q->Release(); dev->Release();
}

// ---------------------------------------------------------------- engine texture -> ID3D12Resource (found at run time)
// A texture object is [[g_render_system + 0x110] + entry] + 0x10 (HOOK_MAP 8.2; +0x34 packs its size). Where it keeps its
// ID3D12Resource was not mapped (HOOK_MAP 8.8 item 5), so the mod looks for a pointer whose vtable is a D3D12 resource's and
// whose size matches, one or two pointers deep, and remembers the path.
static std::vector<void*> g_resVtables;
static int g_resOff1 = -1, g_resOff2 = -1;  // texture object +off1 (-> +off2 when off2 >= 0)
static bool Readable(const void* p, size_t n) {
    MEMORY_BASIC_INFORMATION mbi;
    if (!p || !VirtualQuery(p, &mbi, sizeof(mbi))) return false;
    if (mbi.State != MEM_COMMIT || (mbi.Protect & (PAGE_NOACCESS | PAGE_GUARD))) return false;
    return reinterpret_cast<const uint8_t*>(p) + n <= reinterpret_cast<const uint8_t*>(mbi.BaseAddress) + mbi.RegionSize;
}
static void LearnResourceVtables(ID3D12Device* dev) {
    D3D12_HEAP_PROPERTIES hp{};
    hp.Type = D3D12_HEAP_TYPE_DEFAULT;
    D3D12_RESOURCE_DESC td{};
    td.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
    td.Width = 64;
    td.Height = 64;
    td.DepthOrArraySize = 1;
    td.MipLevels = 1;
    td.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    td.SampleDesc.Count = 1;
    td.Flags = D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET;
    ID3D12Resource* r = nullptr;
    if (SUCCEEDED(dev->CreateCommittedResource(&hp, D3D12_HEAP_FLAG_NONE, &td, D3D12_RESOURCE_STATE_COMMON, nullptr, IID_PPV_ARGS(&r)))) {
        g_resVtables.push_back(*reinterpret_cast<void**>(r));
        r->Release();
    }
    D3D12_HEAP_DESC heapd{};
    heapd.SizeInBytes = 1 << 20;
    heapd.Properties.Type = D3D12_HEAP_TYPE_DEFAULT;
    heapd.Flags = D3D12_HEAP_FLAG_ALLOW_ONLY_RT_DS_TEXTURES;
    ID3D12Heap* heap = nullptr;
    if (SUCCEEDED(dev->CreateHeap(&heapd, IID_PPV_ARGS(&heap)))) {
        if (SUCCEEDED(dev->CreatePlacedResource(heap, 0, &td, D3D12_RESOURCE_STATE_COMMON, nullptr, IID_PPV_ARGS(&r)))) {
            void* v = *reinterpret_cast<void**>(r);
            if (std::find(g_resVtables.begin(), g_resVtables.end(), v) == g_resVtables.end()) g_resVtables.push_back(v);
            r->Release();
        }
        heap->Release();
    }
    Log("D3D resource vtables known: %zu", g_resVtables.size());
}
static ID3D12Resource* AsResource(void* p, uint32_t w, uint32_t h) {
    if (!p || (reinterpret_cast<uintptr_t>(p) & 7) || !Readable(p, 8)) return nullptr;
    void* vt = *reinterpret_cast<void**>(p);
    if (std::find(g_resVtables.begin(), g_resVtables.end(), vt) == g_resVtables.end()) return nullptr;
    auto* r = static_cast<ID3D12Resource*>(p);
    const D3D12_RESOURCE_DESC d = r->GetDesc();
    if (d.Dimension != D3D12_RESOURCE_DIMENSION_TEXTURE2D) return nullptr;
    if (w && (d.Width != w || d.Height != h)) return nullptr;
    return r;
}
static uint8_t* TexObj(int entryOff) {
    uint8_t* rs = g_pRenderSystem ? *g_pRenderSystem : nullptr;
    if (!rs) return nullptr;
    uint8_t* table = *reinterpret_cast<uint8_t**>(rs + 0x110);
    if (!table || !Readable(table + entryOff, 8)) return nullptr;
    uint8_t* ref = *reinterpret_cast<uint8_t**>(table + entryOff);
    if (!ref || !Readable(ref + 0x10, 8)) return nullptr;
    uint8_t* tex = *reinterpret_cast<uint8_t**>(ref + 0x10);
    return tex && Readable(tex, 0x200) ? tex : nullptr;
}
// The frame's pictures by render target table entry, cached: the table entry's reference and the texture's packed size only
// change when the game rebuilds its targets, so the memory checks and the search run then, not every frame (2026-11-28:
// they cost Steve's slower CPU up to 3 ms a frame).
static ID3D12Resource* ResourceOf(uint8_t* tex);
static ID3D12Resource* CachedResource(int entryOff) {
    struct Slot { int off; uint8_t* ref; uint8_t* tex; uint32_t packed; ID3D12Resource* res; };
    static Slot slots[4] = {{-1}, {-1}, {-1}, {-1}};
    uint8_t* rs = g_pRenderSystem ? *g_pRenderSystem : nullptr;
    if (!rs) return nullptr;
    uint8_t* table = *reinterpret_cast<uint8_t**>(rs + 0x110);
    if (!table) return nullptr;
    Slot* sl = nullptr;
    for (auto& x : slots) if (x.off == entryOff) { sl = &x; break; }
    if (!sl) for (auto& x : slots) if (x.off < 0) { sl = &x; sl->off = entryOff; sl->ref = nullptr; break; }
    __try {
        uint8_t* ref = *reinterpret_cast<uint8_t**>(table + entryOff);
        if (sl && ref && ref == sl->ref && sl->tex == *reinterpret_cast<uint8_t**>(ref + 0x10) && sl->tex &&
            *reinterpret_cast<uint32_t*>(sl->tex + 0x34) == sl->packed && sl->res)
            return sl->res;
    } __except (EXCEPTION_EXECUTE_HANDLER) {}
    uint8_t* tex = TexObj(entryOff);
    ID3D12Resource* res = ResourceOf(tex);
    if (sl && tex) {
        sl->ref = *reinterpret_cast<uint8_t**>(table + entryOff);
        sl->tex = tex;
        sl->packed = *reinterpret_cast<uint32_t*>(tex + 0x34);
        sl->res = res;
    }
    return res;
}
static ID3D12Resource* ResourceOf(uint8_t* tex) {
    if (!tex) return nullptr;
    const uint32_t packed = *reinterpret_cast<uint32_t*>(tex + 0x34);
    const uint32_t w = packed & 0x3fff, h = (packed >> 15) & 0x3fff;
    __try {
        if (g_resOff1 >= 0) {
            void* p = *reinterpret_cast<void**>(tex + g_resOff1);
            if (g_resOff2 >= 0) p = Readable(p, g_resOff2 + 8) ? *reinterpret_cast<void**>(static_cast<uint8_t*>(p) + g_resOff2) : nullptr;
            if (ID3D12Resource* r = AsResource(p, w, h)) return r;
        }
        for (int o1 = 0; o1 < 0x200; o1 += 8) {
            void* p = *reinterpret_cast<void**>(tex + o1);
            if (ID3D12Resource* r = AsResource(p, w, h)) {
                g_resOff1 = o1;
                g_resOff2 = -1;
                Log("D3D texture object -> resource at +0x%x (size %ux%u)", o1, w, h);
                return r;
            }
        }
        for (int o1 = 0; o1 < 0x200; o1 += 8) {
            uint8_t* p = *reinterpret_cast<uint8_t**>(tex + o1);
            if (!p || (reinterpret_cast<uintptr_t>(p) & 7) || !Readable(p, 0x100)) continue;
            for (int o2 = 0; o2 < 0x100; o2 += 8) {
                if (ID3D12Resource* r = AsResource(*reinterpret_cast<void**>(p + o2), w, h)) {
                    g_resOff1 = o1;
                    g_resOff2 = o2;
                    Log("D3D texture object -> resource at [+0x%x]+0x%x (size %ux%u)", o1, o2, w, h);
                    return r;
                }
            }
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {}
    return nullptr;
}

// ---------------------------------------------------------------- VR state
static std::atomic<bool> g_vr{false};           // session running, eyes go to the headset
static int g_eyeW = 0, g_eyeH = 0, g_recW = 0, g_recH = 0;
static XrEyePose g_pose[2];
static bool g_poseValid = false;
static double g_vrStart = 0;
static bool g_autoRecentered = false;
static int g_renderW = 0, g_renderH = 0;        // what the scene picture really is

// ---------------------------------------------------------------- small draw probe (lab, build 165, Sam's pale patch)
struct DrawRec { uintptr_t ret; void* pso; uint32_t ps; UINT verts, inst; bool idx; int view; D3D12_VIEWPORT vp; D3D12_RECT sc; UINT64 rtv; uint32_t n; uint32_t stk[8]; };  // stk: build 264, engine frames (exe offsets)
static SRWLOCK g_drawLock = SRWLOCK_INIT;
static DrawRec g_drawRecs[2000];
static int g_drawN = 0, g_drawMax = 64;
static uintptr_t g_drawSkipKey[8]; static int g_drawSkipView[8];
static volatile LONG c_drawSkipped = 0;
static int DrawView() {
    const int half = g_renderW > 0 ? g_renderW / 2 : 2296;
    const LONG cx = (t_sc.left + t_sc.right) / 2;
    return cx >= half ? 1 : 0;
}
static bool DrawProbeHit(void* retp, UINT verts, UINT inst, bool idx) {
    const uintptr_t ret = uintptr_t(static_cast<uint8_t*>(retp) - g_base);
    const int view = DrawView();
    if (g_drawSkipN)
        for (int i = 0; i < 8; ++i) {
            const uintptr_t k = g_drawSkipKey[i];
            if (k && (k == ret || k == uintptr_t(t_lastPso)) && (g_drawSkipView[i] == 2 || g_drawSkipView[i] == view)) { InterlockedIncrement(&c_drawSkipped); return true; }
        }
    if (g_drawCap && verts <= UINT(g_drawMax)) {
        AcquireSRWLockExclusive(&g_drawLock);
        int i = 0;
        for (; i < g_drawN; ++i) {
            const DrawRec& r = g_drawRecs[i];
            if (r.ret == ret && r.pso == t_lastPso && r.view == view && r.verts == verts && r.sc.left == t_sc.left && r.sc.top == t_sc.top && r.sc.right == t_sc.right && r.sc.bottom == t_sc.bottom) break;
        }
        if (i < g_drawN) ++g_drawRecs[i].n;
        else if (g_drawN < 2000) {
            DrawRec& r = g_drawRecs[g_drawN++];
            r.ret = ret; r.pso = t_lastPso; r.ps = 0; r.verts = verts; r.inst = inst; r.idx = idx; r.view = view; r.vp = t_vp; r.sc = t_sc; r.rtv = t_rtv; r.n = 1;
            void* fr[20] = {};
            const USHORT nf = RtlCaptureStackBackTrace(2, 20, fr, nullptr);
            int k = 0;
            for (USHORT j = 0; j < nf && k < 8; ++j) { const uintptr_t a = uintptr_t(fr[j]), b0 = uintptr_t(g_base); if (a > b0 && a < b0 + 0x9000000) r.stk[k++] = uint32_t(a - b0); }
            for (; k < 8; ++k) r.stk[k] = 0;
        }
        ReleaseSRWLockExclusive(&g_drawLock);
    }
    return false;
}
static void DrawProbeInstall() {
    static bool done = false;
    if (done || !g_clVt) return;
    done = true;
    struct { int slot; void* det; void** orig; const char* n; } e[] = {
        {25, reinterpret_cast<void*>(&H_SetPso), reinterpret_cast<void**>(&o_setPso), "SetPipelineState"},
        {21, reinterpret_cast<void*>(&H_SetVps), reinterpret_cast<void**>(&o_setVps), "RSSetViewports"},
        {22, reinterpret_cast<void*>(&H_SetScs), reinterpret_cast<void**>(&o_setScs), "RSSetScissorRects"},
        {46, reinterpret_cast<void*>(&H_SetRts), reinterpret_cast<void**>(&o_setRts), "OMSetRenderTargets"}};
    for (auto& x : e) {
        if (x.slot == 25 && o_setPso) continue;  // already there with DumpShaders
        MH_STATUS st = MH_CreateHook(g_clVt[x.slot], x.det, x.orig);
        if (st == MH_OK) st = MH_EnableHook(g_clVt[x.slot]);
        Log("LAB draw probe hook %s: %s", x.n, st == MH_OK ? "in place" : MH_StatusToString(st));
    }
    Sleep(50);  // let a frame record with the state hooks in place
}
static int g_wholeVpMin = 12;
static volatile LONG g_wholeVpLog = 0;  // `wholevplog N`: log the next N such draws with their call stack
static volatile LONG c_wholeSeen = 0, c_wholeFixed[2] = {0, 0}, c_wholeSkipped = 0, c_wholeNoEye = 0, c_wholeLeft = 0;  // c_wholeLeft: build 292, left to the game (one view or sink mirror)
static thread_local int t_lightView = -1;
static DWORD WINAPI DrawProbeInstallThread(void*);
static bool WholeVpDraw(ID3D12GraphicsCommandList* l, UINT a, UINT b, UINT c, INT d, UINT e) {
    if (g_wholeVp == 4) {
        if (t_lightView != 0 && t_lightView != 1) return false;
        // Build 292: only with two eye views. With one view (the flat phase of cutscenes, movies) the whole-target viewport is the
        // game's own and right; at the sink mirror (MirrorMono, view 0 = the whole-width reflection, view 1 = the right half) the
        // halving put view 0's lights over the left half of view 1's eye: Steve's shade line down the middle (proven on RigB 2026-12-22).
        if (g_rectsFor != 2 || g_mirrorActive) { InterlockedIncrement(&c_wholeLeft); return false; }
        if (!o_setVps) {  // state hooks not in yet: put them in from another thread, this frame stays as the game drew it
            static volatile LONG once = 0;
            if (InterlockedExchange(&once, 1) == 0) if (HANDLE h = CreateThread(nullptr, 0, DrawProbeInstallThread, nullptr, 0, nullptr)) CloseHandle(h);
            return false;
        }
    }
    const D3D12_VIEWPORT vp = t_vp;
    if (a < UINT(g_wholeVpMin) || a > 4096 || vp.TopLeftX != 0.0f || vp.Width < 2000.0f || vp.Width < vp.Height * 1.8f) return false;
    float ex = t_eyeX, ew = t_eyeW;
    const bool listKnown = ListEyeGet(l, ex, ew);
    if (g_wholeVp == 4) { ew = vp.Width * 0.5f; ex = t_lightView == 1 ? ew : 0.0f; }
    if (g_wholeVpLog > 0 && InterlockedDecrement(&g_wholeVpLog) >= 0) {
        void* fr[12] = {};
        const USHORT nf = RtlCaptureStackBackTrace(1, 12, fr, nullptr);
        char st[400]; int o = 0;
        for (USHORT i = 0; i < nf && o < 380; ++i) {
            const uintptr_t a2 = uintptr_t(fr[i]), b0 = uintptr_t(g_base);
            o += sprintf_s(st + o, sizeof(st) - o, a2 > b0 && a2 < b0 + 0x9000000 ? " %llx" : " ?", (unsigned long long)(a2 - b0));
        }
        Log("WHOLEVP draw idx %u pso %p list %p thread %lu: thread eye %.0f/%.0f, list eye %s, light view %d, used %.0f/%.0f, stack%s", a, t_lastPso, l, GetCurrentThreadId(), t_eyeX, t_eyeW,
            listKnown ? "yes" : "no", t_lightView, ex, ew, st);
    }
    if (g_wholeVp == 3) return false;
    if (ew <= 0.0f || std::fabs(ew * 2.0f - vp.Width) > 2.0f) { InterlockedIncrement(&c_wholeNoEye); return false; }
    InterlockedIncrement(&c_wholeSeen);
    if (g_wholeVp == 2) { InterlockedIncrement(&c_wholeSkipped); return true; }
    const D3D12_RECT sc0 = t_sc;
    D3D12_VIEWPORT ev = vp; ev.TopLeftX = ex; ev.Width = ew;
    D3D12_RECT es{LONG(ex), 0, LONG(ex + ew), LONG(vp.Height)};
    o_setVps(l, 1, &ev); o_setScs(l, 1, &es);
    o_drawIdx(l, a, b, c, d, e);
    o_setVps(l, 1, &vp); o_setScs(l, 1, &sc0);
    InterlockedIncrement(&c_wholeFixed[ex > 0.0f ? 1 : 0]);
    return true;
}
static void DrawLog(int maxVerts) {
    if (!g_drawProbe) { Log("LAB drawlog: probe off ([Lab] DrawProbe=1)"); return; }
    DrawProbeInstall();
    AcquireSRWLockExclusive(&g_drawLock);
    g_drawN = 0; g_drawMax = maxVerts > 0 ? maxVerts : 64;
    ReleaseSRWLockExclusive(&g_drawLock);
    InterlockedExchange(&g_drawCap, 1);
    Sleep(55);
    InterlockedExchange(&g_drawCap, 0);
    Sleep(10);
    AcquireSRWLockExclusive(&g_drawLock);
    AcquireSRWLockShared(&g_psHashLock);
    for (int i = 0; i < g_drawN; ++i) { auto it = g_psHash.find(g_drawRecs[i].pso); if (it != g_psHash.end()) g_drawRecs[i].ps = it->second; }
    ReleaseSRWLockShared(&g_psHashLock);
    Log("DRAWLOG %d different draws of at most %d vertices or indices in about 4 frames (render %dx%d)", g_drawN, g_drawMax, g_renderW, g_renderH);
    for (int i = 0; i < g_drawN; ++i) {
        const DrawRec& r = g_drawRecs[i];
        Log("DRAW %3d v%d call exe+0x%llx pso %p ps %08x %s %u x%u vp %.0f %.0f %.0f %.0f sc %ld %ld %ld %ld rtv %llx n %u stack %x %x %x %x %x %x %x %x", i, r.view, (unsigned long long)r.ret, r.pso, r.ps,
            r.idx ? "idx" : "vtx", r.verts, r.inst, r.vp.TopLeftX, r.vp.TopLeftY, r.vp.Width, r.vp.Height, r.sc.left, r.sc.top, r.sc.right, r.sc.bottom, (unsigned long long)r.rtv, r.n,
            r.stk[0], r.stk[1], r.stk[2], r.stk[3], r.stk[4], r.stk[5], r.stk[6], r.stk[7]);
    }
    ReleaseSRWLockExclusive(&g_drawLock);
}
static void DrawSkip(uintptr_t key, int view) {
    if (!key) { for (auto& k : g_drawSkipKey) k = 0; InterlockedExchange(&g_drawSkipN, 0); Log("LAB drawskip cleared (%ld draws skipped so far)", c_drawSkipped); return; }
    if (g_drawProbe) DrawProbeInstall();
    int i = 0;
    while (i < 8 && g_drawSkipKey[i] && g_drawSkipKey[i] != key) ++i;
    if (i == 8) { Log("LAB drawskip: list full"); return; }
    g_drawSkipView[i] = view;
    g_drawSkipKey[i] = key;
    InterlockedExchange(&g_drawSkipN, 1);
    Log("LAB drawskip %s %llx view %d (0 left, 1 right, 2 both), probe %s", key < 0x9000000 ? "call exe+0x" : "pipeline", (unsigned long long)key, view, g_drawProbe ? "on" : "off");
}
static void DrawUnskip(uintptr_t key) {
    int left = 0;
    for (auto& k : g_drawSkipKey) { if (k == key) k = 0; if (k) ++left; }
    InterlockedExchange(&g_drawSkipN, left ? 1 : 0);
    Log("LAB drawskip %llx removed (%d left, %ld draws skipped so far)", (unsigned long long)key, left, c_drawSkipped);
}

// Frames between the game thread (final composite) and the Present thread.
struct FrameMsg {
    uint64_t serial;
    ID3D12Resource* scene;
    uint32_t sceneState;
    ID3D12Resource* ui;
    uint32_t uiState;
    int rect[4];
    bool mono;
    int altEye;  // -1 both eyes, 0 or 1: only this eye was drawn (alternate eye), in the left half
    bool leftOnly;  // build 194: a held picture last drawn with one view (left half only): both eyes get the left half
    bool rightOnly;  // build 286: the game uses view 0 itself (private room mirror): both eyes get view 1, drawn in the right half
    XrMarkers marks;  // build 295 lab: marker icons to put into the eyes (n = 0 without)
    int uiPass;       // build 297: 0 plain, 1 per-eye HUD drawn once over the whole UI target, 2 plain frame for the layout check only
};
static const int kFifo = 8;
static FrameMsg g_fifo[kFifo];
static std::atomic<uint64_t> g_fifoHead{0}, g_fifoTail{0};

// ---------------------------------------------------------------- game settings (HOOK_MAP 2 and 3.4)
// The game's own way to change a setting: fill the 0x88 byte request record and set the dirty byte. The record is filled whole
// from the game's settings.cfg, then the mod's values go on top.
static const char* const kVideoKeys[34] = {"rendering_width", "rendering_height", "hdr", "window_mode", "window_top", "window_left", "window_right", "window_bottom",
                                           "wait_vsync", "postprocess_dof", "postprocess_ao", "postprocess_ssr", "postprocess_motionblur", "streaming_memory_mb", "lod_scale",
                                           "limit_fps", "max_shadowmap_size", "anti-aliasing", nullptr, nullptr, "nvidia_dlss", "nvidia_dlss_sharpness", "nvidia_dlss_quality",
                                           "amd_fsr", "amd_fsr_mode", "amd_fsr_sharpness", "amd_fsr2", "amd_fsr2_mode", "amd_fsr2_sharpness_value", "nvidia_nis",
                                           "nvidia_nis_mode", "nvidia_nis_sharpness", "intel_xess", "intel_xess_mode"};
static int32_t g_videoFile[34];
static bool ReadVideoFile() {
    for (int& v : g_videoFile) v = -1;
    FILE* f = _wfopen((g_dir + L"settings.cfg").c_str(), L"rb");
    if (!f) return false;
    char line[256];
    int found = 0;
    while (fgets(line, sizeof(line), f)) {
        char key[64], val[64];
        if (sscanf(line, " \"%63[^\"]\" \"%63[^\"]\"", key, val) != 2) continue;
        for (int i = 0; i < 34; ++i)
            if (kVideoKeys[i] && !strcmp(kVideoKeys[i], key)) { g_videoFile[i] = atoi(val); ++found; }
    }
    fclose(f);
    return found > 20;
}
enum { V_STREAM = 13, V_W = 0, V_H = 1, V_HDR = 2, V_VSYNC = 8, V_DOF = 9, V_AO = 10, V_SSR = 11, V_MB = 12, V_LOD = 14, V_LIMIT = 15, V_SHADOW = 16, V_AA = 17, V_DLSS = 20, V_FSR = 23, V_FSR2 = 26, V_NIS = 29, V_XESS = 32 };
static std::atomic<bool> g_settingsWanted{false};
static int g_forceShadow = -1, g_forceLod = -1;
// High-res textures (build 150, Steve 2026-12-04: low-res textures around the post-delivery scene). The game's "Memory for
// Streaming" (settings key streaming_memory_mb, VideoSettings +0x34) goes through exe+0x19aa910, which clamps it to 1536..4096 MB,
// stores it at device +0x5ba694 and stores min(1, 1 - (MB - 1536) / 1280) at device +0x5ba698 (1 at 1536, 0 at the default 2816,
// -1 at 4096). The streaming budget (exe+0x199e870) is MB << 20, capped by free video memory. On: the request carries 4096.
static const int kHiResStreamMb = 4096;
static int g_streamAsk = 0;          // lab `streammb N`: this value in the settings request (the game clamps it)
static int g_streamPoke = 0;         // lab `streampoke N`: written into device +0x5ba694 each second, no clamp (0 = leave)
static float g_texBiasPoke = 99.0f;  // lab `texbias F`: written into device +0x5ba698 each second (99 = leave)
// Build 156 (round 2: Sam's uniform still low-res on RigA): the streaming budget function, hooked to log what budget the
// streamer really gets and how often it asks. [Lab] StreamMb=N writes N into device +0x5ba694 before every call, past the
// game's 1536..4096 clamp (the budget stays capped by free video memory). [Lab] StreamLevel100=-100 writes the streaming level
// +0x5ba698 (truncated to a whole number by the mip choice, exe+0x1c79b0c: Steve's 3072 MB gives -0.2, which counts as 0,
// the same as the default 2816). Both are also written each second, so they hold from the first load on.
using FnStreamBudget = uint64_t(__fastcall*)(uint8_t*);
static FnStreamBudget o_streamBudget;
static std::atomic<uint32_t> c_budgetCalls{0};
static std::atomic<uint64_t> g_lastBudget{0};
// Build 157: the game shifts the MB value left by 20 in 32 bits (exe+0x199e930), so 4096 MB and up wrap to 0 and the budget
// falls to its 1.5 GB floor (RigB 2026-12-05: 12288 gave 1536 MB; the menu's own top value 4096 does the same). StreamMb of
// 4096 and up is therefore applied to the result: the game's budget is raised to N MB, rounded down to 128 MB.
// Build 159 (textures round 3): with High-res textures on, the budget is at least 3 GB (Steve's RigA run 2026-12-09 sat at the
// game's 1.5 GB floor all session; on RigB 3 GB loads about 0.5 GB more of what the streamer asks for, 4 and 6 GB load nothing
// more, no GPU cost). Capped at a quarter of the card's DXGI budget so small cards keep their room. Applied to the result, so
// the >= 4096 MB wrap (build 157) does not matter.
static uint64_t HiResBudgetFloor() {
    static const uint64_t floorBytes = [] {
        double used = 0, budget = 0;
        uint64_t f = uint64_t(3072) << 20;
        if (VramMb(used, budget) && budget > 0) f = std::min<uint64_t>(f, uint64_t(budget / 4.0) << 20);
        f &= ~uint64_t(0x7ffffff);
        Log("TEXTURES streaming budget floor %llu MB (High-res textures; card budget %.0f MB)", (unsigned long long)(f >> 20), budget);
        return f;
    }();
    return floorBytes;
}
static uint64_t __fastcall H_StreamBudget(uint8_t* dev) {
    if (dev) {
        if (g_streamPoke > 0 && g_streamPoke < 4096) *reinterpret_cast<int32_t*>(dev + 0x5ba694) = g_streamPoke;
        if (g_texBiasPoke < 98.0f) *reinterpret_cast<float*>(dev + 0x5ba698) = g_texBiasPoke;
    }
    uint64_t b = o_streamBudget(dev);
    if (g_streamPoke >= 4096) b = std::max<uint64_t>(b, (uint64_t(g_streamPoke) << 20) & ~uint64_t(0x7ffffff));
    if (g_hiResTex) b = std::max<uint64_t>(b, HiResBudgetFloor());
    c_budgetCalls.fetch_add(1);
    g_lastBudget = b;
    return b;
}
static int g_keepRenderSize = 0;             // lab: leave the game's render size alone
static int g_askW = 0, g_askH = 0;           // lab: a render size asked for by command
static int g_askMode = -1;                   // lab: window mode asked for by command
static double g_lastSettingsSent = 0;
static int g_testShadow = -1;  // TEST tab shadow row: -1 the game's own, else 0 Low, 1 Medium, 2 High
static int g_oneShotW = 0, g_oneShotH = 0, g_oneShotDlss = -1, g_oneShotDlssQ = -1, g_oneShotShadow = -1, g_oneShotLod = -1, g_oneShotLimit = -1;  // lab: one GAMESET as the game menu would send it
static double Now();
static void SendSettings(const char* why) {
    if (!g_pPendingSettings || !g_pSettingsDirty) return;
    if (!ReadVideoFile()) Log("GAMESET settings.cfg not read, only the mod's own values are sent");
    int32_t rec[34];
    memcpy(rec, g_videoFile, sizeof(rec));
    if (g_oneShotW > 0) { rec[V_W] = g_oneShotW; rec[V_H] = g_oneShotH; g_oneShotW = 0; }
    else if (g_askW > 0) { rec[V_W] = g_askW; rec[V_H] = g_askH; }
    else if (g_vr.load() && g_eyeW && !g_keepRenderSize) {
        // HOOK_MAP 11.3: only window mode 0 snaps the render size to a display mode. Window mode 1 keeps the asked size, and when
        // it is larger than the desktop the window keeps the rectangle given here.
        rec[V_W] = 2 * g_eyeW; rec[V_H] = g_eyeH;
        if (rec[3] == 0) rec[3] = 1;
        if (rec[6] - rec[5] <= 0 || rec[7] - rec[4] <= 0 || rec[6] - rec[5] > 1920) { rec[5] = 0; rec[4] = 0; rec[6] = 1920; rec[7] = 1080; }
    }
    rec[V_HDR] = 0; rec[V_VSYNC] = 0; rec[V_AO] = 0; rec[V_SSR] = 0; rec[V_MB] = 0; rec[V_AA] = 0;
    rec[V_DOF] = 0;  // depth of field blurs by the flat camera's focus, wrong in a headset
    // DLSS follows the game's own menu (2026-11-28: one DLSS over the whole two-eye picture, eyes copied from its output);
    // the other upscalers stay off. [Lab] AllowDlss=1 forces it on with DlssQuality.
    rec[V_FSR] = 0; rec[V_FSR2] = 0; rec[V_NIS] = 0; rec[V_XESS] = 0;
    if (IniInt(L"Lab", L"AllowDlss", 0)) { rec[V_DLSS] = 1; rec[V_DLSS + 2] = IniInt(L"Lab", L"DlssQuality", 1); }
    // [Force] values first, so the menu's Load buttons (one-shot values below) win over them.
    if (g_forceShadow >= 0) rec[V_SHADOW] = g_forceShadow;
    if (g_forceLod >= 0) rec[V_LOD] = g_forceLod;
    if (g_oneShotDlss >= 0) { rec[V_DLSS] = g_oneShotDlss; g_oneShotDlss = -1; }
    if (g_oneShotDlssQ >= 0) { rec[V_DLSS + 2] = g_oneShotDlssQ; g_oneShotDlssQ = -1; }
    if (g_oneShotShadow >= 0) { rec[V_SHADOW] = g_oneShotShadow; g_oneShotShadow = -1; }
    if (g_oneShotLod >= 0) { rec[V_LOD] = g_oneShotLod; g_oneShotLod = -1; }
    if (g_oneShotLimit >= 0) { rec[V_LIMIT] = g_oneShotLimit; g_oneShotLimit = -1; }
    {  // High-res textures: the player's own value is kept in the ini while the mod's 4096 is in settings.cfg
        const int own = IniInt(L"Fix", L"GameStreamingMb", 0);
        if (g_streamAsk > 0) rec[V_STREAM] = g_streamAsk;
        else if (own > 0 && rec[V_STREAM] == kHiResStreamMb) {
            rec[V_STREAM] = own;
            IniPut(L"Fix", L"GameStreamingMb", 0);
        }
    }
    if (g_askMode >= 0) { rec[3] = g_askMode; if (g_askW > 0) { rec[4] = 0; rec[5] = 0; rec[6] = g_askW; rec[7] = g_askH; } }
    memcpy(g_pPendingSettings, rec, sizeof(rec));
    *g_pSettingsDirty = 1;
    g_lastSettingsSent = Now();
    Log("GAMESET sent (%s): render %dx%d, hdr %d, vsync %d, AO %d, SSR %d, motion blur %d, DoF %d, anti-aliasing %d (0 = off), DLSS %d, FSR %d, FSR2 %d, NIS %d, XeSS %d, "
        "shadows %d, detail %d, frame limit %d, window mode %d %dx%d, streaming memory %d MB (high-res textures %s)",
        why, rec[V_W], rec[V_H], rec[V_HDR], rec[V_VSYNC], rec[V_AO], rec[V_SSR], rec[V_MB], rec[V_DOF], rec[V_AA], rec[V_DLSS], rec[V_FSR], rec[V_FSR2], rec[V_NIS], rec[V_XESS],
        rec[V_SHADOW], rec[V_LOD], rec[V_LIMIT], rec[3], rec[6] - rec[5], rec[7] - rec[4], rec[V_STREAM], g_hiResTex ? "on" : "off");
}
static void HiResTexInit() {
        ReadVideoFile();
        // nvidia_dlss_quality to render scale per axis: 0 Performance 0.5 and 2 Quality 0.667 seen in logs (RigA, RigB);
        // 1 Balanced 0.58 and 3 Ultra Performance 0.333 assumed (NVIDIA's usual ratios).
        const int q = g_videoFile[V_DLSS + 2];
        const float scale = q == 0 ? 0.5f : q == 1 ? 0.58f : q == 3 ? 0.333f : 0.667f;
        if (g_videoFile[V_DLSS] == 1 && g_sampBias == 0.0f) g_sampBias = log2f(scale);
        if (g_sampAniso == 0) g_sampAniso = 16;
        Log("TEXTURES high-res textures on: filtering %dx, mip bias %+.2f (DLSS %d, quality %d)", g_sampAniso, g_sampBias, g_videoFile[V_DLSS], q);
    }
static void SetHiResTex(bool on, const char* why) {
    g_hiResTex = on ? 1 : 0;
    IniPut(L"Fix", L"HighResTextures", g_hiResTex);
    Log("SETTINGS high-res textures %s (%s): takes effect at the next game start (samplers are made while loading)", on ? "on" : "off", why);
}
// Chromatic aberration (bit 17), bloom (bits 2 and 4) and film grain (bit 3) of g_pp_feature_mask (HOOK_MAP 8.6). The game
// never writes these bits again.
static const uint32_t kPpOff = 0x20000 | 0x10 | 0x8 | 0x4;
static volatile int g_maskOff = 1;  // lab: 0 leaves the game's effect mask alone
static int g_noSettings = 0;          // lab: send no settings request
// Lens distortion (bit 16, HOOK_MAP 8.6): story scenes turn it on through their camera's optical settings. The pass runs once
// over the viewport, which holds both eye rectangles, so it warps around the middle of the two-eye picture: each eye's image
// is pushed outward from the seam (about 100 px of wrong horizontal disparity on RigB, cross-eyed in the headset; Issue #2,
// 2026-11-30). [Fix] LensDistortionOff=1 (default), live `lensoff 1/0`.
static volatile int g_lensOff = 1;
// Cave story scene shading (Steve, 2026-12-05, build 160): vignette (bit 6, state +0x500) and the screen blur (bit 5, state
// +0x440) also run in the compose pass over the whole viewport, which holds both eye rectangles. A vignette there darkens the
// outer side of each eye and leaves the seam bright: a different shading in each eye. Story camera shots can set a strong
// vignette and tint in their post process settings. [Fix] VignetteOff: 0 the game's, 1 vignette off (default), 2 vignette and
// blur off. Live `vigoff 0|1|2`, TEST row "Test: cutscene shading". Lab `fxoff <hex>` clears any other bits as well.
// Not verified live yet (RigB launches on hold, 2026-12-05).
static volatile int g_vignetteOff = 1;
static volatile uint32_t g_fxExtraOff = 0;
static uint32_t g_fxLastWritten = 0;  // the mask as the mod last saw or left it; a change means the game wrote it
static uint32_t FxOffBits() {
    return kPpOff | (g_lensOff ? 0x10000u : 0u) | (g_vignetteOff >= 1 ? 0x40u : 0u) | (g_vignetteOff >= 2 ? 0x20u : 0u) | g_fxExtraOff;
}
static void EffectsOff() {
    if (!g_pPpMask || !g_maskOff) return;
    const uint32_t m = *g_pPpMask;
    if (g_fxLastWritten && m != g_fxLastWritten)
        Log("FXMASK game wrote the effect mask: %#x -> %#x (bits set %#x, cleared %#x) at %.2f s", g_fxLastWritten, m, m & ~g_fxLastWritten, g_fxLastWritten & ~m, Now());
    const uint32_t off = FxOffBits();
    if (m & off) {
        *g_pPpMask = m & ~off;
        Log("GAMESET effect mask %#x -> %#x: chromatic aberration, bloom and film grain off%s%s%s", m, m & ~off, (m & off & 0x10000) ? ", lens distortion off" : "",
            (m & off & 0x40) ? ", vignette off" : "", (m & off & 0x20) ? ", screen blur off" : "");
    }
    g_fxLastWritten = *g_pPpMask;
}
static void SetVignetteOff(int mode, const char* why) {
    g_vignetteOff = std::clamp(mode, 0, 2);
    if (g_pPpMask) {  // the game's default mask (0x77b6f) has both bits; give back what is no longer cleared
        if (g_vignetteOff < 1) *g_pPpMask |= 0x40u;
        if (g_vignetteOff < 2) *g_pPpMask |= 0x20u;
        g_fxLastWritten = *g_pPpMask;
    }
    IniPut(L"Fix", L"VignetteOff", g_vignetteOff);
    Log("SETTINGS cutscene shading %d (%s): %s (mask now %#x)", g_vignetteOff, why,
        g_vignetteOff == 0 ? "game's vignette and blur" : g_vignetteOff == 1 ? "vignette off" : "vignette and screen blur off", g_pPpMask ? *g_pPpMask : 0);
}
static void SetLensOff(bool on) {
    g_lensOff = on ? 1 : 0;
    if (g_pPpMask && !on) *g_pPpMask |= 0x10000u;  // the game sets the bit at start (its default mask); give it back
    if (g_pPpMask) g_fxLastWritten = *g_pPpMask;
    Log("SETTINGS lens distortion %s (mask now %#x)", on ? "off (fix on)" : "allowed (fix off)", g_pPpMask ? *g_pPpMask : 0);
}
// Camera sway off (Steve, 2026-11-20): "CameraVibration" in the profile's game_settings.cfg, set before the game reads it.
static void CameraSwayOff() {
    wchar_t base[MAX_PATH];
    if (!GetEnvironmentVariableW(L"LOCALAPPDATA", base, MAX_PATH)) return;
    const std::wstring root = std::wstring(base) + L"\\KojimaProductions\\DeathStrandingDC\\";
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW((root + L"*").c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return;
    do {
        if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) || fd.cFileName[0] == L'.') continue;
        const std::wstring path = root + fd.cFileName + L"\\profile\\game_settings.cfg";
        FILE* f = _wfopen(path.c_str(), L"rb");
        if (!f) continue;
        std::string text;
        char buf[4096];
        size_t n;
        while ((n = fread(buf, 1, sizeof(buf), f)) > 0) text.append(buf, n);
        fclose(f);
        // Camera sway off (Steve), and Login Upon Launch off: the mod blocks the network, and with it on the game keeps trying and
        // leaves its "connecting" box on screen (Steve's Quest 3 run, 2026-11-20).
        char who[MAX_PATH];
        WideCharToMultiByte(CP_UTF8, 0, fd.cFileName, -1, who, sizeof(who), nullptr, nullptr);
        bool changed = false;
        // Build 51: camera turn acceleration and braking off too (Phase 2 "camera sway and shake off"): the camera turns at a
        // steady speed instead of easing in and out, which is gentler in a headset.
        for (const char* key : {"\"CameraVibration\" \"1\"", "\"AutoLogin\" \"1\"", "\"CameraTurnAccel\" \"1\"", "\"CameraTurnBreak\" \"1\""}) {
            const std::string on = key;
            const size_t at = text.find(on);
            if (at == std::string::npos) continue;
            text[at + on.size() - 2] = '0';
            changed = true;
            Log("GAMESET profile %s: %.*s set to 0", who, int(on.size() - 4), on.c_str() + 1);
        }
        if (!changed) {
            Log("GAMESET profile %s: camera sway, turn easing and Login Upon Launch already off", who);
            continue;
        }
        CopyFileW(path.c_str(), (path + L".vrbak").c_str(), TRUE);
        if (FILE* w = _wfopen(path.c_str(), L"wb")) {
            fwrite(text.data(), 1, text.size(), w);
            fclose(w);
            Log("GAMESET profile %s saved (the old file kept as game_settings.cfg.vrbak)", who);
        }
    } while (FindNextFileW(h, &fd));
    FindClose(h);
}

// ---------------------------------------------------------------- hooks: camera
using FnCss = void*(__fastcall*)(void*, uint8_t*);
using FnGvu = void*(__fastcall*)(uint8_t*, void*);
using FnPresent = void*(__fastcall*)(void*);
using FnLimiter = void*(__fastcall*)(void*);
using FnGmu = void*(__fastcall*)(uint8_t*);
using FnWndproc = LRESULT(CALLBACK*)(HWND, UINT, WPARAM, LPARAM);
using FnFinal = void*(__fastcall*)(void*, void*, void*, void*, void*, void*, void*, void*);
static FnCss o_css; static FnGvu o_gvu; static FnPresent o_present; static FnLimiter o_limiter; static FnGmu o_gmu; static FnWndproc o_wndproc; static FnFinal o_final;

struct V3 { float x, y, z; };
static V3 QRot(const XrEyePose& q, V3 v) {
    const float tx = 2 * (q.qy * v.z - q.qz * v.y), ty = 2 * (q.qz * v.x - q.qx * v.z), tz = 2 * (q.qx * v.y - q.qy * v.x);
    return {v.x + q.qw * tx + (q.qy * tz - q.qz * ty), v.y + q.qw * ty + (q.qz * tx - q.qx * tz), v.z + q.qw * tz + (q.qx * ty - q.qy * tx)};
}
static float g_lastEdges[2][4];
#include "rebuild.inc"
// Step 3: both eyes' cameras every tick, also the one not drawn in alternate eye (camera block as the game's camera_state_set
// takes it: position (double), right, forward, up, then near, far, top, bottom, left, right edges at the near plane).
struct EyeCamRec { double pos[3]; float R[3], F[3], U[3], e[6]; uint64_t serial; int drawn; };
static EyeCamRec g_eyeCam[2];
static int g_rbThreadLogged = 0;
static void RbAtDlss(ID3D12GraphicsCommandList* cl, const NVSDK_NGX_Parameter* p) {
    if (!g_rbMode || (g_rectsFor != 2 && g_rectsFor != 3)) return;
    ID3D12Resource* depth = nullptr, *mv = nullptr;
    p->Get(NVSDK_NGX_Parameter_Depth, &depth);
    p->Get(NVSDK_NGX_Parameter_MotionVectors, &mv);
    if (!depth || !mv) return;
    g_watch[2] = depth;
    g_watch[3] = mv;
    const uint32_t w = (uint32_t)depth->GetDesc().Width, eyeW = w / 2;
    if (g_rbThreadLogged < 6) {
        ++g_rbThreadLogged;
        Log("REBUILD at DLSS evaluate: thread %lu, views %d, eye drawn %d, pose serial %llu, MV scale %.1f %.1f, depth %p mv %p", GetCurrentThreadId(), g_rectsFor, g_altParity,
            (unsigned long long)g_poseSerial, NgxF(p, NVSDK_NGX_Parameter_MV_Scale_X), NgxF(p, NVSDK_NGX_Parameter_MV_Scale_Y), depth, mv);
    }
    for (int k = 0; k < 2; ++k) { const float sc = NgxF(p, k ? NVSDK_NGX_Parameter_MV_Scale_Y : NVSDK_NGX_Parameter_MV_Scale_X); g_rbMvScale[k] = sc == -999.0f ? 0.0f : sc; }
    if (g_rectsFor == 2) { RbCopy(0, cl, depth, mv, 0, eyeW, g_poseSerial); RbCopy(1, cl, depth, mv, eyeW, eyeW, g_poseSerial); }
    else RbCopy(g_altParity, cl, depth, mv, 0, eyeW, g_poseSerial);
}
static double g_lastCam[3];
static float g_lastFwd[3], g_lastUp[3];  // the game camera's own forward and up (view 0), before the headset pose

// ---------------------------------------------------------------- lab: hardware write watch (build 131, cutscene judder hunt)
// `hwwatch <hex address> <bytes 1/2/4/8> <hits>` sets debug register 0 on every thread to break after a write there; each hit logs
// the writing instruction (exe-relative) and a short call stack. `csptr 1` logs the camera block address handed to camera_state_set.
static volatile LONG g_hwHits = 0, g_hwMax = 0;
static uintptr_t g_hwAddr = 0, g_hwSlot[4] = {};
static volatile LONG g_csPtrLog = 0;
static unsigned long long ExeRel(const void* p) {
    const uint8_t* q = static_cast<const uint8_t*>(p);
    return (q >= g_base && q < g_base + 0x9000000) ? (unsigned long long)(q - g_base) : (unsigned long long)(uintptr_t)p;
}
static LONG CALLBACK HwVeh(EXCEPTION_POINTERS* e) {
    if (e->ExceptionRecord->ExceptionCode != EXCEPTION_SINGLE_STEP || !(e->ContextRecord->Dr6 & 0xF)) return EXCEPTION_CONTINUE_SEARCH;
    const int slot = (e->ContextRecord->Dr6 & 1) ? 0 : (e->ContextRecord->Dr6 & 2) ? 1 : (e->ContextRecord->Dr6 & 4) ? 2 : 3;
    e->ContextRecord->Dr6 = 0;
    const LONG n = InterlockedIncrement(&g_hwHits);
    if (n <= g_hwMax) {
        void* st[10] = {};
        const USHORT k = RtlCaptureStackBackTrace(1, 10, st, nullptr);
        double v[3] = {};
        __try { memcpy(v, reinterpret_cast<void*>(g_hwSlot[slot]), 24); } __except (EXCEPTION_EXECUTE_HANDLER) {}
        Log("HWWATCH hit %ld slot %d thread %lu rip exe+0x%llx value %.5f %.5f %.5f serial %llu | stack %llx %llx %llx %llx %llx %llx %llx %llx", n, slot, GetCurrentThreadId(),
            ExeRel(reinterpret_cast<void*>(e->ContextRecord->Rip)), v[0], v[1], v[2], (unsigned long long)g_poseSerial,
            k > 0 ? ExeRel(st[0]) : 0, k > 1 ? ExeRel(st[1]) : 0, k > 2 ? ExeRel(st[2]) : 0, k > 3 ? ExeRel(st[3]) : 0, k > 4 ? ExeRel(st[4]) : 0,
            k > 5 ? ExeRel(st[5]) : 0, k > 6 ? ExeRel(st[6]) : 0, k > 7 ? ExeRel(st[7]) : 0);
    }
    return EXCEPTION_CONTINUE_EXECUTION;
}
static int g_hwRw = 1;
static void HwWatchSet(uintptr_t addr, int len, int hits, int slot = 0) {
    static PVOID veh = nullptr;
    if (!veh) veh = AddVectoredExceptionHandler(1, HwVeh);
    g_hwAddr = addr; g_hwSlot[slot & 3] = addr; g_hwHits = 0; g_hwMax = hits;
    const int sl = slot & 3;
    const DWORD rw = g_hwRw == 3 ? 3 : 1;  // break on write (or read/write with hwrw 3)
    const DWORD ln = len >= 8 ? 2 : len >= 4 ? 3 : len >= 2 ? 1 : 0;
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
    THREADENTRY32 te{sizeof(te)};
    int set = 0;
    for (BOOL ok = Thread32First(snap, &te); ok; ok = Thread32Next(snap, &te)) {
        if (te.th32OwnerProcessID != GetCurrentProcessId() || te.th32ThreadID == GetCurrentThreadId()) continue;
        HANDLE t = OpenThread(THREAD_GET_CONTEXT | THREAD_SET_CONTEXT | THREAD_SUSPEND_RESUME, FALSE, te.th32ThreadID);
        if (!t) continue;
        if (SuspendThread(t) != DWORD(-1)) {
            CONTEXT c{};
            c.ContextFlags = CONTEXT_DEBUG_REGISTERS;
            if (GetThreadContext(t, &c)) {
                (&c.Dr0)[sl] = addr;
                c.Dr7 = (c.Dr7 & ~((3ull << (2 * sl)) | (0xFull << (16 + 4 * sl)))) | (addr ? (1ull << (2 * sl)) : 0ull) | (DWORD64(rw | (ln << 2)) << (16 + 4 * sl));
                if (SetThreadContext(t, &c)) ++set;
            }
            ResumeThread(t);
        }
        CloseHandle(t);
    }
    CloseHandle(snap);
    Log("HWWATCH slot %d %s 0x%llx (%d bytes) on %d threads, %d hits logged", sl, addr ? "set" : "cleared", (unsigned long long)addr, len, set, hits);
}
// Lab: find heap copies of the main camera position (the last camera_state_set input), watch up to four of them.
static void FindCam(int hits) {
    double want[3];
    memcpy(want, g_lastCam, 24);
    uint64_t k0; memcpy(&k0, &want[0], 8);
    uintptr_t found[32]; int nf = 0;
    MEMORY_BASIC_INFORMATION mi{};
    uint8_t* p = nullptr;
    uint64_t scanned = 0;
    const uint8_t* stackLo = reinterpret_cast<const uint8_t*>(&mi) - 0x100000, *stackHi = reinterpret_cast<const uint8_t*>(&mi) + 0x100000;
    while (VirtualQuery(p, &mi, sizeof(mi)) == sizeof(mi) && nf < 32) {
        uint8_t* base = static_cast<uint8_t*>(mi.BaseAddress);
        const bool rw = mi.State == MEM_COMMIT && (mi.Protect & (PAGE_READWRITE | PAGE_WRITECOPY)) && !(mi.Protect & PAGE_GUARD) && mi.Type == MEM_PRIVATE;
        if (rw && mi.RegionSize < (1ull << 33)) {
            __try {
                const uint64_t* q = reinterpret_cast<const uint64_t*>(base);
                const size_t n = mi.RegionSize / 8;
                for (size_t i = 0; i + 2 < n && nf < 32; ++i) {
                    if (q[i] == k0 && memcmp(q + i, want, 24) == 0) {
                        const uint8_t* at = reinterpret_cast<const uint8_t*>(q + i);
                        if (at < stackLo || at > stackHi) found[nf++] = uintptr_t(at);
                    }
                }
                scanned += mi.RegionSize;
            } __except (EXCEPTION_EXECUTE_HANDLER) {}
        }
        p = base + mi.RegionSize;
        if (uintptr_t(p) >= 0x7ff000000000ull) break;
    }
    Log("FINDCAM %.5f %.5f %.5f: %d copies in %.1f GB", want[0], want[1], want[2], nf, scanned / 1e9);
    for (int i = 0; i < nf; ++i) Log("FINDCAM copy %d at %p", i, reinterpret_cast<void*>(found[i]));
    for (int i = 0; i < nf && i < 4 && hits > 0; ++i) HwWatchSet(found[i], 8, hits, i);
}

// Lab (build 264): find heap objects by vtable (exe offset) and watch reads and writes of one field of the first N of them.
// `findvt <vtable exe offset hex> <field offset hex> <objects to watch 0..4> <hits>`: used for the scan wave (DSOdradekEffectInstance
// vtable exe+0x3eb0b58, Enable +0x2be) to find the code that gathers it per view.
static void FindVt(uintptr_t vtOff, uintptr_t field, int watch, int hits) {
    const uint64_t want = uint64_t(g_base + vtOff);
    uintptr_t found[64]; int nf = 0;
    MEMORY_BASIC_INFORMATION mi{};
    uint8_t* p = nullptr;
    while (VirtualQuery(p, &mi, sizeof(mi)) == sizeof(mi) && nf < 64) {
        uint8_t* base = static_cast<uint8_t*>(mi.BaseAddress);
        const bool rw = mi.State == MEM_COMMIT && (mi.Protect & (PAGE_READWRITE | PAGE_WRITECOPY)) && !(mi.Protect & PAGE_GUARD) && mi.Type == MEM_PRIVATE;
        if (rw && mi.RegionSize < (1ull << 33)) {
            __try {
                const uint64_t* q = reinterpret_cast<const uint64_t*>(base);
                const size_t n = mi.RegionSize / 8;
                for (size_t i = 0; i < n && nf < 64; ++i) if (q[i] == want) found[nf++] = uintptr_t(q + i);
            } __except (EXCEPTION_EXECUTE_HANDLER) {}
        }
        p = base + mi.RegionSize;
        if (uintptr_t(p) >= 0x7ff000000000ull) break;
    }
    Log("FINDVT exe+0x%llx: %d objects", (unsigned long long)vtOff, nf);
    for (int i = 0; i < nf && i < 16; ++i) {
        uint8_t v = 0; __try { v = *reinterpret_cast<uint8_t*>(found[i] + field); } __except (EXCEPTION_EXECUTE_HANDLER) {}
        Log("FINDVT object %d at %p, byte +0x%llx = %u", i, reinterpret_cast<void*>(found[i]), (unsigned long long)field, v);
    }
    for (int i = 0; i < nf && i < watch && i < 4; ++i) HwWatchSet(found[i] + field, 1, hits, i);
}

// ---------------------------------------------------------------- cutscene camera smoothing (build 132, RE_NOTES "cutscene judder")
// The cutscene player (Sequence, exe+0x24acc60) moves only in whole 59.94 Hz frames and holds on the other updates
// (CUTSCENE_STEP_ANSWER.md): at 72 fps the cutscene camera stands still one frame in six. While that pattern shows (and the
// game's cutscene flag is on), the mod shows the camera between its last two cutscene poses at the cutscene clock's phase,
// one cutscene frame late (16.7 ms): it then moves every frame. The phase is tracked from real time and corrected by the
// frames on which the game stepped or held. Camera cuts (big jumps) snap. Head pose is applied after this, unchanged.
// [Fix] CutsceneCameraSmooth=1, live `cssmooth 0|1`.
struct CamPose { double p[3]; float r[3], f[3], u[3]; };
static int g_csSmooth = 1;
static CamPose g_csPrev{}, g_csCur{}, g_csSmOut{};
static double g_csPhase = 0.0, g_csLastT = 0.0;
static bool g_csHave = false, g_csActive = false;
static uint8_t g_csHist[72];      // 1 = held after a move, per frame
static int g_csHistI = 0, g_csHolds = 0, g_csMovedPrev = 0;
static volatile LONG c_csSmoothFrames = 0, c_csSnaps = 0, c_csFixUp = 0, c_csFixDown = 0;
static double g_csOutCam[3];
// Build 241 (RE_NOTES 2026-12-13 "rider judder"): in a Sequence-driven ride (the truck in the prologue, Sam's entity has a parent
// entity at +0x70 that the Sequence moves in whole 59.94 Hz frames), smoothing the camera in the world made the riders jump against
// the view (10 cm, 12 times a second at 9 m/s). With RiderSmooth the camera is smoothed in the parent's own frame and put back with
// the parent's current pose: the riders step together with the camera, so they are steady in the view; the ground steps instead.
// [Fix] RiderSmooth=1, live `ridersmooth 0|1|2` (2 = zero-difference control: to the parent frame and back, output unchanged).
static int g_riderSmooth = 1;
static double g_rsParPos[3];
static float g_rsParR[9];  // the parent's rotation, three columns (x, y, z axes in the world)
static uintptr_t g_rsParEnt = 0, g_rsFrameEnt = 0;
static bool g_rsValid = false;
static volatile LONG c_rsFrames = 0, c_rsCtl = 0;
static double g_rsCtlMaxErr = 0;
static void RsToLocal(CamPose& c) {
    double d[3] = {c.p[0] - g_rsParPos[0], c.p[1] - g_rsParPos[1], c.p[2] - g_rsParPos[2]};
    float a[3][3]; memcpy(a[0], c.r, 12); memcpy(a[1], c.f, 12); memcpy(a[2], c.u, 12);
    for (int k = 0; k < 3; ++k) c.p[k] = d[0] * g_rsParR[3 * k] + d[1] * g_rsParR[3 * k + 1] + d[2] * g_rsParR[3 * k + 2];
    float* o[3] = {c.r, c.f, c.u};
    for (int v = 0; v < 3; ++v) for (int k = 0; k < 3; ++k) o[v][k] = a[v][0] * g_rsParR[3 * k] + a[v][1] * g_rsParR[3 * k + 1] + a[v][2] * g_rsParR[3 * k + 2];
}
static void RsToWorld(CamPose& c) {
    double l[3] = {c.p[0], c.p[1], c.p[2]};
    float a[3][3]; memcpy(a[0], c.r, 12); memcpy(a[1], c.f, 12); memcpy(a[2], c.u, 12);
    for (int j = 0; j < 3; ++j) c.p[j] = g_rsParPos[j] + l[0] * g_rsParR[j] + l[1] * g_rsParR[3 + j] + l[2] * g_rsParR[6 + j];
    float* o[3] = {c.r, c.f, c.u};
    for (int v = 0; v < 3; ++v) for (int j = 0; j < 3; ++j) o[v][j] = a[v][0] * g_rsParR[j] + a[v][1] * g_rsParR[3 + j] + a[v][2] * g_rsParR[6 + j];
}
// Build 242 SequenceCarrySmooth (defined after RiderParentUpdate): one shared 59.94 Hz phase for the camera and the carried entities.
static int g_seqSmooth = 0;
static volatile bool g_scRide = false;
static double g_scPhase = 0.0;
static void SeqClockTick();
static void CaFrameTick(bool camHeld);  // build 251 CutsceneSmoothAll
static void CamSmooth(double* pos, float* R, float* F, float* U) {
    const double now = Now();
    double dt = g_csLastT > 0 ? now - g_csLastT : 0.0;
    g_csLastT = now;
    if (dt > 0.1) dt = 0.1;
    CamPose in{};
    memcpy(in.p, pos, 24); memcpy(in.r, R, 12); memcpy(in.f, F, 12); memcpy(in.u, U, 12);
    const CamPose inW = in;
    if (g_seqSmooth == 1) SeqClockTick();
    const bool scRide = g_seqSmooth == 1 && g_scRide;  // entities smoothed too: the camera stays in the world frame (no RiderSmooth)
    const bool rideFrame = !scRide && g_riderSmooth == 1 && g_rsValid;
    const uintptr_t frameEnt = rideFrame ? g_rsParEnt : 0;
    if (frameEnt != g_rsFrameEnt) { g_csHave = false; g_rsFrameEnt = frameEnt; }  // the smoothing's frame changed: start again there
    if (rideFrame) RsToLocal(in);
    else if (g_riderSmooth == 2 && g_rsValid) {  // control: round trip only, the output keeps the world input
        CamPose t = in; RsToLocal(t); RsToWorld(t);
        double e = 0; for (int k = 0; k < 3; ++k) e = std::max(e, std::abs(t.p[k] - in.p[k]));
        for (int k = 0; k < 3; ++k) e = std::max(e, double(std::abs(t.f[k] - in.f[k])));
        if (e > g_rsCtlMaxErr) g_rsCtlMaxErr = e;
        InterlockedIncrement(&c_rsCtl);
    }
    if (!g_csHave) { g_csPrev = g_csCur = in; g_csHave = true; g_csPhase = 0; }
    const bool moved = memcmp(&in, &g_csCur, sizeof(in)) != 0;
    // Held-after-move pattern over the last 72 frames.
    const uint8_t held = (!moved && g_csMovedPrev) ? 1 : 0;
    g_csHolds += held - g_csHist[g_csHistI];
    g_csHist[g_csHistI] = held;
    g_csHistI = (g_csHistI + 1) % 72;
    g_csMovedPrev = moved ? 1 : 0;
    const bool cutscene = g_pCap60 && *g_pCap60;
    g_csActive = (g_csSmooth && cutscene && g_csHolds >= 4) || scRide;
    CaFrameTick(held != 0);
    const double rate = 59.94;
    g_csPhase += dt * rate;
    if (moved) {
        double d2 = 0; for (int k = 0; k < 3; ++k) d2 += (in.p[k] - g_csCur.p[k]) * (in.p[k] - g_csCur.p[k]);
        const float fd = in.f[0] * g_csCur.f[0] + in.f[1] * g_csCur.f[1] + in.f[2] * g_csCur.f[2];
        if (d2 > 0.25 || fd < 0.985f) {  // a cut: more than 0.5 m or about 10 degrees in one cutscene frame
            g_csPrev = g_csCur = in; g_csPhase = 0; InterlockedIncrement(&c_csSnaps);
        } else {
            g_csPrev = g_csCur; g_csCur = in;
            if (g_csPhase < 1.0) { g_csPhase = 1.0; InterlockedIncrement(&c_csFixUp); }   // the game stepped: its clock passed a frame
            g_csPhase -= 1.0;
            if (g_csPhase >= 1.0) g_csPhase = 0.999;
        }
    } else if (g_csPhase >= 1.0) {
        g_csPhase = 0.999;  // the game held: its clock had not reached the next frame yet
        if (held) InterlockedIncrement(&c_csFixDown);
    }
    if (!g_csActive) { g_csSmOut = inW; memcpy(g_csOutCam, inW.p, 24); return; }
    const float u = static_cast<float>(std::clamp(scRide ? g_scPhase : g_csPhase, 0.0, 1.0));
    CamPose o{};
    for (int k = 0; k < 3; ++k) {
        o.p[k] = g_csPrev.p[k] + (g_csCur.p[k] - g_csPrev.p[k]) * u;
        o.f[k] = g_csPrev.f[k] + (g_csCur.f[k] - g_csPrev.f[k]) * u;
        o.u[k] = g_csPrev.u[k] + (g_csCur.u[k] - g_csPrev.u[k]) * u;
    }
    // Orthonormal again: forward, up made perpendicular, right = the game's own sign of forward x up.
    auto norm = [](float* v) { const float l = std::sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]); if (l > 1e-6f) { v[0] /= l; v[1] /= l; v[2] /= l; } };
    norm(o.f);
    const float d = o.u[0] * o.f[0] + o.u[1] * o.f[1] + o.u[2] * o.f[2];
    for (int k = 0; k < 3; ++k) o.u[k] -= d * o.f[k];
    norm(o.u);
    float cr[3] = {o.f[1] * o.u[2] - o.f[2] * o.u[1], o.f[2] * o.u[0] - o.f[0] * o.u[2], o.f[0] * o.u[1] - o.f[1] * o.u[0]};
    if (cr[0] * in.r[0] + cr[1] * in.r[1] + cr[2] * in.r[2] < 0) { cr[0] = -cr[0]; cr[1] = -cr[1]; cr[2] = -cr[2]; }
    memcpy(o.r, cr, 12);
    if (rideFrame) { RsToWorld(o); InterlockedIncrement(&c_rsFrames); }
    g_csSmOut = o;
    memcpy(pos, o.p, 24); memcpy(R, o.r, 12); memcpy(F, o.f, 12); memcpy(U, o.u, 12);
    memcpy(g_csOutCam, o.p, 24);
    InterlockedIncrement(&c_csSmoothFrames);
}

static volatile int g_uiFull = 0;                   // lab: the whole UI target to the slot (both halves), to compare them
static volatile bool g_heldMenuOn = false;
template <class T> static bool Hook(int s, void* det, T* orig);
static volatile int g_heldMenuWhole = 1;
#include "markers.inc"
// The eye camera for one eye from the game's camera block (in place). Also kept in g_eyeCam for the rebuild (step 3).
static void EyeCam(uint8_t* copy, int eyeIdx) {
    if (g_mkInstalled && eyeIdx == 0) {  // build 295 lab: the game's own camera and the head pose, for the marker probe
        MkGameCam& k = g_mkGame;
        memcpy(k.pos, copy, 24); memcpy(k.R, copy + 0x18, 12); memcpy(k.F, copy + 0x24, 12); memcpy(k.U, copy + 0x30, 12); memcpy(k.e, copy + 0x40, 24);
        const XrEyePose& hp = g_pose[0];
        k.hp[0] = hp.px; k.hp[1] = hp.py; k.hp[2] = hp.pz; k.hp[3] = hp.qx; k.hp[4] = hp.qy; k.hp[5] = hp.qz; k.hp[6] = hp.qw;
        k.serial = g_poseSerial;
    }
    double* pos = reinterpret_cast<double*>(copy);
    float* R = reinterpret_cast<float*>(copy + 0x18);  // right
    float* F = reinterpret_cast<float*>(copy + 0x24);  // forward
    float* U = reinterpret_cast<float*>(copy + 0x30);  // up (z up world)
    float* e = reinterpret_cast<float*>(copy + 0x40);  // near, far, top, bottom, left, right
    if (g_headPose && g_poseValid) {
        const XrEyePose& p = g_pose[(g_swapEyes ? 1 - eyeIdx : eyeIdx) ^ (g_swapRects ? 1 : 0)];
        const int parts = g_devSamePoint ? (2 | 4) : g_headPose;  // lab bits: 1 position, 2 rotation, 4 frustum (1 = all three, the normal setting)
        // OpenXR (x right, y up, -z forward) to the game camera's own axes, then to the world.
        float r0[3] = {R[0], R[1], R[2]}, f0[3] = {F[0], F[1], F[2]}, u0[3] = {U[0], U[1], U[2]};
        if (g_set.decoupledPitch && !(g_pivotPitch == 2 && g_pivotOn) && (parts == 1 || (parts & 2))) {
            // Decoupled pitch: keep the game camera's heading, drop its up/down tilt and roll (z is up in the world). The heading
            // comes from forward and up together, so it stays right when the camera looks straight down or up.
            float hx = F[0] * U[2] - U[0] * F[2], hy = F[1] * U[2] - U[1] * F[2];
            float len = std::sqrt(hx * hx + hy * hy);
            if (len < 1e-4f) { hx = F[0]; hy = F[1]; len = std::sqrt(hx * hx + hy * hy); }
            if (len > 1e-4f) {
                hx /= len; hy /= len;
                f0[0] = hx; f0[1] = hy; f0[2] = 0.0f;
                u0[0] = 0.0f; u0[1] = 0.0f; u0[2] = 1.0f;
                // right = forward x up, with the sign the game's own basis uses
                float rx = hy, ry = -hx;
                if (rx * R[0] + ry * R[1] < 0.0f) { rx = -rx; ry = -ry; }
                r0[0] = rx; r0[1] = ry; r0[2] = 0.0f;
            }
        }
        auto toWorld = [&](V3 v, float* o) {
            for (int k = 0; k < 3; ++k) o[k] = r0[k] * v.x + u0[k] * v.y - f0[k] * v.z;
        };
        const bool doPos = parts == 1 || (parts & 8), doRot = parts == 1 || (parts & 2), doFov = parts == 1 || (parts & 4);
        if (doPos) {
            float off[3];
            const float ws = EffectiveWorldScale();  // eye separation and head movement, together
            toWorld({p.px * ws, p.py * ws, p.pz * ws}, off);
            pos[0] += off[0]; pos[1] += off[1]; pos[2] += off[2];
        }
        if (doRot) {
            toWorld(QRot(p, {1, 0, 0}), R);
            toWorld(QRot(p, {0, 0, -1}), F);
            toWorld(QRot(p, {0, 1, 0}), U);
        }
        const float n = e[0];
        if (doFov && (g_fovViews & (1 << eyeIdx))) {
            const float k = n * g_fovScale;
            e[2] = p.tanUp * k;
            e[3] = p.tanDown * k;
            e[4] = p.tanLeft * k;
            e[5] = p.tanRight * k;
            if (g_squarePx && g_renderW > 0 && g_renderH > 0) {  // lab: horizontal edges from the vertical ones at the rectangle's aspect
                const float aspect = (g_renderW * 0.5f) / g_renderH, half = (e[2] - e[3]) * 0.5f * aspect, mid = (e[4] + e[5]) * 0.5f;
                e[4] = mid - half;
                e[5] = mid + half;
            }
            if (g_fovShift != 0.0f) { const float d = g_fovShift * k * (((g_swapEyes ? 1 - eyeIdx : eyeIdx) ^ (g_swapRects ? 1 : 0)) ? 1.0f : -1.0f); e[4] += d; e[5] += d; }
            if (g_symFov & 1) { const float h = (e[5] - e[4]) * 0.5f; e[4] = -h; e[5] = h; }
            if (g_symFov & 2) { const float v = (e[2] - e[3]) * 0.5f; e[2] = v; e[3] = -v; }
        } else {
            const float aspect = g_renderW > 0 && g_renderH > 0 ? (g_renderW * 0.5f) / g_renderH : 1.0f;
            e[4] = -e[2] * aspect;
            e[5] = e[2] * aspect;
        }
    } else {
        // No headset pose: a plain eye pair, each a full symmetric eye at its own half's aspect.
        const double s = ((eyeIdx ^ (g_swapRects ? 1 : 0)) == 1 ? 0.5 : -0.5) * g_sep * EffectiveWorldScale();
        pos[0] += s * R[0]; pos[1] += s * R[1]; pos[2] += s * R[2];
        const float aspect = g_renderW > 0 && g_renderH > 0 ? (g_renderW * 0.5f) / g_renderH : 1.0f;
        e[4] = -e[2] * aspect;
        e[5] = e[2] * aspect;
    }
    EyeCamRec& c = g_eyeCam[eyeIdx];
    memcpy(c.pos, pos, 24); memcpy(c.R, R, 12); memcpy(c.F, F, 12); memcpy(c.U, U, 12); memcpy(c.e, e, 24);
    c.serial = g_poseSerial;
    c.drawn = g_rectsFor == 3 ? (eyeIdx == g_altParity) : 1;
    if (g_rbMode) XrRbSetCam(eyeIdx, c.pos, c.R, c.F, c.U, c.e, c.serial);
}
// The game camera before the eye offsets: view 0 records it and runs the cutscene smoothing (build 133); later views and the
// eye not drawn this tick (alternate eye) take the smoothed result, so both eyes always start from the same camera.
// Build 290 [Fix] PivotPitch (GitHub issue 1: a player stuck in the private room). Decoupled pitch keeps the VR view level, but
// the private room camera only turns in place (it does not orbit Sam), and the game shows an option prompt only when its camera
// looks at it: with the view level the player cannot aim up or down, prompts vanish and the exit is never found. While the game
// camera turns with its position fixed (a pivot camera, not the orbit camera of normal play) and no cutscene runs, the view
// follows the game's pitch. 0 off, 1 detect and log only, 2 follow (default). Ends when the camera gets 2 m from where it began.
static void PivotDetect(const uint8_t* vfi) {
    static double p0[3] = {}; static float f0[3] = {}; static uint64_t t0 = 0; static double still = 0, turned = 0;
    const double* p = reinterpret_cast<const double*>(vfi);
    const float* F = reinterpret_cast<const float*>(vfi + 0x24);
    const uint64_t t = UsNow();
    if (!t0) { memcpy(p0, p, 24); memcpy(f0, F, 12); t0 = t; return; }
    if (t - t0 < 250000) return;  // compare every quarter second
    const double dx = p[0] - p0[0], dy = p[1] - p0[1], dz = p[2] - p0[2];
    const double moved = std::sqrt(dx * dx + dy * dy + dz * dz);
    const double dot = std::clamp(double(F[0]) * f0[0] + double(F[1]) * f0[1] + double(F[2]) * f0[2], -1.0, 1.0);
    const double turn = std::acos(dot) * 57.2958;
    memcpy(p0, p, 24); memcpy(f0, F, 12); t0 = t;
    const bool cutscene = g_pCap60 && *g_pCap60;
    // The private room camera also slides a little while pitching (up to about 0.35 m per quarter second, within about 1 m of
    // where it started), so the end test is the distance from where the pivot began, not the step: Sam walking away or a scene
    // change moves it further at once.
    static double anchor[3] = {};
    const double ax = p[0] - anchor[0], ay = p[1] - anchor[1], az = p[2] - anchor[2];
    const double fromAnchor = std::sqrt(ax * ax + ay * ay + az * az);
    LONG on = g_pivotOn;
    double logDist = fromAnchor;
    if (!on && !cutscene && turn > 3.0 && moved < 0.02) { on = 1; memcpy(anchor, p, 24); logDist = 0; }  // turned in place
    else if (on && (fromAnchor > 2.0 || cutscene)) on = 0;                // left the spot (walking, scene change) or a cutscene
    if (on != g_pivotOn) {
        g_pivotOn = on;
        if (on) InterlockedIncrement(&c_pivotOn);
        Log("PIVOT %s: camera moved %.3f m (%.2f m from the start), turned %.1f deg in 0.25 s, cutscene %d, pos %.2f %.2f %.2f (mode %d: %s)", on ? "camera turns in place" : "camera moves again",
            moved, logDist, turn, cutscene ? 1 : 0, p[0], p[1], p[2], g_pivotPitch, g_pivotPitch == 2 ? (on ? "view follows the game's pitch" : "decoupled pitch again") : "log only");
    }
}
static void BaseCam(uint8_t* copy, bool first) {
    double* pos = reinterpret_cast<double*>(copy);
    float* R = reinterpret_cast<float*>(copy + 0x18);
    float* F = reinterpret_cast<float*>(copy + 0x24);
    float* U = reinterpret_cast<float*>(copy + 0x30);
    if (first) { memcpy(g_lastCam, pos, 24); memcpy(g_lastFwd, F, 12); memcpy(g_lastUp, U, 12); CamSmooth(pos, R, F, U); }
    else if (g_csActive) { memcpy(pos, g_csSmOut.p, 24); memcpy(R, g_csSmOut.r, 12); memcpy(F, g_csSmOut.f, 12); memcpy(U, g_csSmOut.u, 12); }
}
// The main picture's camera, once per view per tick: view 0 = left eye (rectangle at x 0), view 1 = right eye (the main view).
// Alternate eye (g_rectsFor 3): one view per tick, it gets eye g_altParity; the other eye's camera is computed too, not drawn.
static void* __fastcall H_Css(void* out, uint8_t* vfi) {
    InterlockedIncrement64(&c_css);
    uint8_t* ret = static_cast<uint8_t*>(_ReturnAddress());
    if (ret == g_retCssExtra && g_retCssExtra) InterlockedIncrement(&c_csRet[2]);
    if (ret != g_retCssVp && ret != g_retCssSingle) return o_css(out, vfi);
    InterlockedIncrement(&c_csRet[ret == g_retCssVp ? 0 : 1]);
    Seq('C', g_mainCallsThisFrame);
    InterlockedIncrement64(&c_cssMain);
    const int order = g_mainCallsThisFrame++;
    if (order == 0 && g_csPtrLog > 0) {
        InterlockedDecrement(&g_csPtrLog);
        void* st[8] = {};
        const USHORT k = RtlCaptureStackBackTrace(0, 8, st, nullptr);
        Log("CSPTR camera block %p (out %p) pos %.4f %.4f %.4f | stack %llx %llx %llx %llx %llx %llx", vfi, out, reinterpret_cast<double*>(vfi)[0], reinterpret_cast<double*>(vfi)[1],
            reinterpret_cast<double*>(vfi)[2], k > 0 ? ExeRel(st[0]) : 0, k > 1 ? ExeRel(st[1]) : 0, k > 2 ? ExeRel(st[2]) : 0, k > 3 ? ExeRel(st[3]) : 0, k > 4 ? ExeRel(st[4]) : 0, k > 5 ? ExeRel(st[5]) : 0);
    }
    if (order < 4) InterlockedIncrement(&c_order[order]);
    if (order < 4 && g_csProbe) {
        CsRaw& c = g_csRaw[order];
        memcpy(c.pos, vfi, 24); memcpy(c.R, vfi + 0x18, 12); memcpy(c.F, vfi + 0x24, 12); memcpy(c.U, vfi + 0x30, 12); memcpy(c.e, vfi + 0x40, 24);
    }
    if (!g_vrEyes || order > (g_rectsFor == 3 ? 0 : 1) || (g_rectsFor != 2 && g_rectsFor != 3)) return o_css(out, vfi);
    int eyeIdx = g_rectsFor == 3 ? g_altParity : order;  // which eye's camera this view gets
    if (MirStereo() && (order == 1 || g_mirrorMono == 2)) eyeIdx = g_mirParity;  // build 288 lab MirrorStereo
    const uint64_t t0 = UsNow();
    alignas(16) uint8_t copy[0x60];
    memcpy(copy, vfi, 0x60);
    static alignas(16) uint8_t s_firstCam[0x60];
    if (order == 0) { memcpy(s_firstCam, vfi, 0x60); if (g_pivotPitch) PivotDetect(vfi); else g_pivotOn = 0; }
    else if (g_sameCam) memcpy(copy, s_firstCam, 0x48);  // position, axes, near and far of the first call; edges are rewritten below
    BaseCam(copy, order == 0);
    EyeCam(copy, eyeIdx);
    if (g_rectsFor == 3) {  // the eye not drawn this tick: its camera too (not given to the game)
        alignas(16) uint8_t other[0x60];
        memcpy(other, vfi, 0x60);
        BaseCam(other, false);
        EyeCam(other, 1 - eyeIdx);
    }
    const float* e = reinterpret_cast<const float*>(copy + 0x40);
    memcpy(g_lastEdges[eyeIdx], e + 2, 16);
    if (order < 4) { memcpy(g_csOut[order], copy, 24); memcpy(g_csOutAx[order], copy + 0x18, 36); }
    void* r = o_css(out, copy);
    const uint64_t us = UsNow() - t0;
    t_modUs += us;
    return r;
}

alignas(16) static int32_t g_rects[8];
using FnSetRects = void(__fastcall*)(void*, void*, int);
static FnSetRects o_setRects = nullptr;
static uint32_t* g_cullMaskImm = nullptr;
// Lab: give the main view (view 1) the side view's mask instead (both immediates of the main-view branch, HOOK_MAP 8.3.1).
static void SetSideMaskForMain(bool on) {
    if (!g_cullMaskImm) return;
    uint32_t* a = reinterpret_cast<uint32_t*>(reinterpret_cast<uint8_t*>(g_cullMaskImm) + 30);
    uint32_t* b = reinterpret_cast<uint32_t*>(reinterpret_cast<uint8_t*>(g_cullMaskImm) + 37);
    DWORD old;
    if (VirtualProtect(a, 48, PAGE_EXECUTE_READWRITE, &old)) {
        *a = on ? 0xec8830u : 0xee0830u;
        *b = on ? 0xec8830u : 0xed0830u;
        VirtualProtect(a, 48, old, &old);
        FlushInstructionCache(GetCurrentProcess(), a, 48);
        Log("CULL main view object masks %#x %#x", *a, *b);
    }
}
// Small in-memory code patches (HOOK_MAP 12), each checked against the bytes the map expects before writing.
static bool PatchCode(uint8_t* at, const uint8_t* expect, const uint8_t* bytes, int n, const char* what) {
    if (!at) { Log("FIX %s: signature not found, left alone", what); return false; }
    if (memcmp(at, expect, n) != 0 && memcmp(at, bytes, n) != 0) {
        Log("FIX %s: unexpected bytes at exe+0x%llx, left alone", what, (unsigned long long)(at - g_base));
        return false;
    }
    DWORD old;
    if (!VirtualProtect(at, n, PAGE_EXECUTE_READWRITE, &old)) return false;
    memcpy(at, bytes, n);
    VirtualProtect(at, n, old, &old);
    FlushInstructionCache(GetCurrentProcess(), at, n);
    return true;
}
// Cutscene judder (build 131, RE_NOTES 2026-12-03 "cutscene judder"): entities with an update interval (cutscene actors and
// camera at 1/60 s) were held one frame in six at 72 fps. On: the je at the signature becomes jmp, they update every frame.
static int g_entityEveryFrame = 1;
static void SetEntityEveryFrame(bool on) {
    uint8_t* at = g_sigs[S_ENTITYUPD].at;
    static uint8_t orig = 0x74;
    if (at && at[0] == 0x74) orig = 0x74;
    const uint8_t jmp = 0xEB;
    if (PatchCode(at, on ? &orig : &jmp, on ? &jmp : &orig, 1, "entity updates"))
        Log("FIX entity updates %s", on ? "every frame (cutscene actors and camera follow the headset rate)" : "at their own interval (the game's own, 60 per second in cutscenes)");
    g_entityEveryFrame = on ? 1 : 0;
}

// Rain, spray and lens water: the half resolution particle composite ran for the main view only (HOOK_MAP 12.1 item 2).
static void SetRainBoth(bool on) {
    uint8_t* at = g_sigs[S_HALFRES].at ? g_sigs[S_HALFRES].at + 7 : nullptr;
    static const uint8_t orig[2] = {0x75, 0x46}, nops[2] = {0x90, 0x90};
    if (PatchCode(at, on ? orig : nops, on ? nops : orig, 2, "rain")) Log("FIX rain and spray composited in %s", on ? "both eyes" : "the main view only (the game's own)");
}
// Build 281 lab: main-view-only branches NOPed (bit 1 = A list data, 2 = B call, 4 = C history). Off by default; for the BT (right eye only).
static int g_mainOnlyGates = 0;
static void SetMainOnlyGates(int mask) {
    static const int sig[3] = {S_MAINONLYA, S_MAINONLYB, S_MAINONLYC};
    static const uint8_t jo[3] = {0x15, 0x19, 0x20};
    static const char* what[3] = {"main-only A (context list data)", "main-only B (call 1cb8330)", "main-only C (history texture)"};
    for (int i = 0; i < 3; i++) {
        uint8_t* at = g_sigs[sig[i]].at;
        const uint8_t orig[2] = {0x75, jo[i]}, nops[2] = {0x90, 0x90};
        bool on = (mask >> i) & 1;
        if (PatchCode(at, on ? orig : nops, on ? nops : orig, 2, what[i]))
            Log("LAB %s: %s at exe+0x%llx", what[i], on ? "all views" : "main view only (the game's own)", (unsigned long long)(at - g_base));
    }
    g_mainOnlyGates = mask & 7;
}
// BTs in both eyes ([Fix] ChiralBothViews, default 1, live chiral): DSChiralParticleInstance drawn for every view, BT_ONE_EYE_ANSWER.md 1a + 1b (build 284).
static int g_chiralBoth = 0;
static void SetChiralBoth(bool on) {
    uint8_t* w = g_sigs[S_CHIRALW].at; uint8_t* m = g_sigs[S_CHIRALM].at;
    static const uint8_t w0 = 0x74, w1 = 0xEB, x0 = 0x33, x1 = 0x23, j0 = 0x85, j1 = 0x84;
    bool ok = PatchCode(w ? w + 7 : nullptr, on ? &w0 : &w1, on ? &w1 : &w0, 1, "chiral tag write");
    ok = PatchCode(m ? m + 5 : nullptr, on ? &x0 : &x1, on ? &x1 : &x0, 1, "chiral tag match") && ok;
    ok = PatchCode(m ? m + 10 : nullptr, on ? &j0 : &j1, on ? &j1 : &j0, 1, "chiral tag jump") && ok;
    if (ok) Log("FIX BTs (chiral particles) drawn for %s", on ? "both eyes (tag = list mask, match includes)" : "the last view only (the game's own)");
    g_chiralBoth = on ? 1 : 0;
}
// Build 283 lab: [Lab] TagSites / live tagsites <mask>: bit 1 = group A, bit 2 = group B (see the signatures). Off by default.
static void SetTagSites(int mask) {
    struct P { int sig, off; uint8_t a, b; int grp; };
    static const P ps[] = {
        {S_TAGAW, 6, 0x74, 0xEB, 1}, {S_TAGAM, 5, 0x33, 0x23, 1}, {S_TAGAM, 9, 0x74, 0x75, 1},
        {S_TAGBW1, 8, 0x74, 0xEB, 2}, {S_TAGBW2, 8, 0x74, 0xEB, 2}, {S_TAGBM, 5, 0x33, 0x23, 2}, {S_TAGBM, 10, 0x94, 0x95, 2},
    };
    for (auto& p : ps) {
        uint8_t* at = g_sigs[p.sig].at;
        bool on = (mask & p.grp) != 0;
        PatchCode(at ? at + p.off : nullptr, on ? &p.a : &p.b, on ? &p.b : &p.a, 1, "tag site");
    }
    Log("LAB tag sites: group A %s, group B %s", (mask & 1) ? "every view" : "game's own", (mask & 2) ? "every view" : "game's own");
}
// Clouds: the cloud picture is made with view entry 0's camera (+0x50); +0x58 = the main view's (HOOK_MAP 12.6 item 2a, lab).
static void SetCloudCamera(int entry) {
    uint8_t* at = g_sigs[S_CLOUDPICK].at ? g_sigs[S_CLOUDPICK].at + 3 : nullptr;  // match + 19 = hook + 3
    const uint8_t a = 0x50, b = 0x58;
    if (PatchCode(at, entry ? &a : &b, entry ? &b : &a, 1, "cloud camera")) Log("FIX clouds made with view %d's camera", entry);
}
// Last frame's picture for the lighting passes went to the main view only (HOOK_MAP 12.1 item 4b): sete dl -> mov dl,1; jne -> nops.
static void SetLightHistoryBoth(bool on) {
    uint8_t* at = g_sigs[S_LIGHTHIST].at ? g_sigs[S_LIGHTHIST].at + 7 : nullptr;
    static const uint8_t orig[5] = {0x0F, 0x94, 0xC2, 0x75, 0x20}, both[5] = {0xB2, 0x01, 0x90, 0x90, 0x90};
    if (PatchCode(at, on ? orig : both, on ? both : orig, 5, "light history")) Log("FIX last frame's picture for lighting given to %s", on ? "both eyes" : "the main view only (the game's own)");
}
// Sam's face (HOOK_MAP 15.9): the forward pass copies scene colour for its transparent meshes only if the meshes' screen box
// overlaps the view, but compares a 0..1 box with the view's left edge in pixels: the right-half view (x 3444) never got its copy,
// so the transparent layer on Sam's face read stale colour. Six NOPs over that one jb.
static void SetForwardCopyBoth(bool on) {
    uint8_t* at = g_sigs[S_FWDCOPY].at;
    static const uint8_t orig[6] = {0x0F, 0x82, 0xA8, 0x00, 0x00, 0x00}, nops[6] = {0x90, 0x90, 0x90, 0x90, 0x90, 0x90};
    if (PatchCode(at, on ? orig : nops, on ? nops : orig, 6, "forward copy")) Log("FIX transparent layers' scene copy made for %s", on ? "both eyes" : "the left view only (the game's own)");
}
// Light shafts (HOOK_MAP 16): the pass draws each view in its own rectangle but gives the shader RectScaleBias = (w, h, 0, 0),
// so the right view's uv runs 1 to 2 and its sun glow lands in the wrong place (the bright wedge looking up). Probe and fallback:
// the enable gate sends every view down the clear path (shafts off).
static void SetLightShaftsOff(bool off) {
    uint8_t* at = g_sigs[S_SHAFTGATE].at;
    static const uint8_t orig[6] = {0x0F, 0x84, 0xFB, 0x05, 0x00, 0x00}, jmp[6] = {0xE9, 0xFC, 0x05, 0x00, 0x00, 0x90};
    if (PatchCode(at, off ? orig : jmp, off ? jmp : orig, 6, "light shafts gate")) Log("FIX light shafts %s", off ? "off (both eyes)" : "on (the game's own)");
}
// Fix: the 6-byte call [rax+0x98] that hands RectScaleBias to the shader goes through ShaftStub, which writes the view's origin
// into the bias (form picked by g_shaftFix, HOOK_MAP 16.5 variants 1 to 4; 0 = pass through).
static volatile int g_shaftFix = 0;
static volatile LONG c_shaftCalls = 0, c_shaftBiased = 0;
using FnShaftSet = void*(__fastcall*)(void*, void*, float*, uintptr_t, uintptr_t);
static void* __fastcall ShaftStub(void* prog, void* h, float* f, uintptr_t n, uintptr_t five) {
    InterlockedIncrement(&c_shaftCalls);
    const int* vp = reinterpret_cast<const int*>(reinterpret_cast<uint8_t*>(f) + 0x20);
    const int m = g_shaftFix;
    if (m >= 6 && m <= 7 && (vp[0] || vp[1]) && vp[2] > vp[0] && vp[3] > vp[1]) {
        // The two floats are the viewport's right and bottom edges, not its size (RigB log 2026-11-25): give the size, and the origin.
        const float w = float(vp[2] - vp[0]), hh = float(vp[3] - vp[1]);
        f[0] = w; f[1] = hh;
        f[2] = m == 6 ? -float(vp[0]) / w : -float(vp[0]);
        f[3] = m == 6 ? -float(vp[1]) / hh : -float(vp[1]);
        InterlockedIncrement(&c_shaftBiased);
    }
    else if (m == 8 && (vp[0] || vp[1]) && vp[2] > vp[0] && vp[3] > vp[1]) {  // size only, no bias
        f[0] = float(vp[2] - vp[0]); f[1] = float(vp[3] - vp[1]);
        InterlockedIncrement(&c_shaftBiased);
    }
    else if (m >= 1 && m <= 4 && (vp[0] || vp[1]) && vp[2] > vp[0] && vp[3] > vp[1]) {
        float bx = float(vp[0]), by = float(vp[1]);
        if (m == 1 || m == 3) { bx /= float(vp[2] - vp[0]); by /= float(vp[3] - vp[1]); }
        if (m <= 2) { bx = -bx; by = -by; }
        f[2] = bx; f[3] = by;
        InterlockedIncrement(&c_shaftBiased);
        static volatile LONG logged = 0;
        if (InterlockedIncrement(&logged) <= 2) Log("FIX light shafts bias: viewport %d %d %d %d, floats %.1f %.1f -> bias %.4f %.4f (variant %d)", vp[0], vp[1], vp[2], vp[3], f[0], f[1], f[2], f[3], m);
    }
    return reinterpret_cast<FnShaftSet>((*reinterpret_cast<void***>(prog))[0x98 / 8])(prog, h, f, n, five);
}
static uint8_t* NearPage(uint8_t* site) {  // a page within +-2 GB of the exe, for a jump pad
    SYSTEM_INFO si; GetSystemInfo(&si);
    const uintptr_t g = si.dwAllocationGranularity;
    for (uintptr_t d = g; d < 0x70000000; d += g) {
        for (int sgn = -1; sgn <= 1; sgn += 2) {
            const uintptr_t a = (reinterpret_cast<uintptr_t>(site) + sgn * intptr_t(d)) & ~(g - 1);
            if (void* p = VirtualAlloc(reinterpret_cast<void*>(a), 4096, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE)) return static_cast<uint8_t*>(p);
        }
    }
    return nullptr;
}
static void InstallShaftStub() {
    uint8_t* at = g_sigs[S_SHAFTRSB].at;
    static const uint8_t orig[6] = {0xFF, 0x90, 0x98, 0x00, 0x00, 0x00};
    if (!at || memcmp(at, orig, 6) != 0) { Log("FIX light shafts stub: call site not found or unexpected bytes, left alone"); return; }
    uint8_t* pad = NearPage(at);
    if (!pad) { Log("FIX light shafts stub: no page near the exe"); return; }
    pad[0] = 0x48; pad[1] = 0xB8;  // mov rax, ShaftStub; jmp rax
    const uint64_t target = reinterpret_cast<uint64_t>(&ShaftStub);
    memcpy(pad + 2, &target, 8);
    pad[10] = 0xFF; pad[11] = 0xE0;
    FlushInstructionCache(GetCurrentProcess(), pad, 12);
    uint8_t call[6] = {0xE8, 0, 0, 0, 0, 0x90};
    const int32_t rel = int32_t(pad - (at + 5));
    memcpy(call + 1, &rel, 4);
    if (PatchCode(at, orig, call, 6, "light shafts stub")) Log("FIX light shafts stub in place at exe+0x%llx (pad %p)", (unsigned long long)(at - g_base), pad);
}
// Light shafts, HOOK_MAP 17.7: stage 1 builds its screen projection from the view's rectangle while its viewport and triangle
// cover the whole shaft target. g_shaft2 bits: 1 projection from the whole target, 2 ProjToWorld mapped back to the view
// (clip x = 2u - 1 form), 4 stage 2 light position in whole-target u, 8 = bit 2 with the other form (column 3 += -x0/w col 0).
static volatile int g_shaft2 = 0;
static thread_local int t_shaftRect[4] = {0, 0, 0, 0};
static thread_local bool t_shaftRectValid = false;
static volatile LONG c_shaftA = 0, c_shaftB = 0, c_shaftC = 0;
static uint8_t* g_shaftOrthoFn = nullptr;
static int32_t g_shaftP2WSlot = 0, g_shaftLightSlot = 0;
using FnOrtho = void*(__fastcall*)(void*, const int*, uintptr_t, uintptr_t, uintptr_t, uintptr_t);
static void* __fastcall ShaftOrthoStub(void* out, const int* rect, uintptr_t a, uintptr_t b, uintptr_t c, uintptr_t d) {
    if (rect) { memcpy(t_shaftRect, rect, 16); t_shaftRectValid = true; }
    if ((g_shaft2 & 1) && rect && g_rectsFor == 2 && rect[2] > rect[0]) {
        const int w = rect[2] - rect[0];
        const int whole[4] = {0, 0, 2 * w, rect[3]};
        InterlockedIncrement(&c_shaftA);
        return reinterpret_cast<FnOrtho>(g_shaftOrthoFn)(out, whole, a, b, c, d);
    }
    return reinterpret_cast<FnOrtho>(g_shaftOrthoFn)(out, rect, a, b, c, d);
}
static void* __fastcall ShaftP2WStub(void* prog, void* h, float* f, uintptr_t n, uintptr_t five) {
    if ((g_shaft2 & (2 | 8)) && g_rectsFor == 2 && t_shaftRectValid) {
        const int x0 = t_shaftRect[0], w = t_shaftRect[2] - t_shaftRect[0];
        if (w > 0) {
            const float W = 2.0f * w, a = W / w, bb = (g_shaft2 & 8) ? -float(x0) / w : (W - 2.0f * x0 - w) / w;
            for (int k = 0; k < 4; ++k) f[12 + k] += bb * f[k];
            for (int k = 0; k < 4; ++k) f[k] *= a;
            InterlockedIncrement(&c_shaftB);
        }
    }
    return reinterpret_cast<FnShaftSet>((*reinterpret_cast<void***>(prog))[g_shaftP2WSlot / 8])(prog, h, f, n, five);
}
static void* __fastcall ShaftLightStub(void* prog, void* h, float* f, uintptr_t n, uintptr_t five) {
    if ((g_shaft2 & 4) && g_rectsFor == 2 && t_shaftRectValid) {
        const int x0 = t_shaftRect[0], w = t_shaftRect[2] - t_shaftRect[0];
        if (w > 0) { f[0] = (x0 + f[0] * w) / (2.0f * w); InterlockedIncrement(&c_shaftC); }
    }
    return reinterpret_cast<FnShaftSet>((*reinterpret_cast<void***>(prog))[g_shaftLightSlot / 8])(prog, h, f, n, five);
}
// A 5 or 6 byte call site redirected to a stub through a jump pad near the exe.
static bool RedirectCall(uint8_t* at, int len, void* stub, const char* what) {
    uint8_t* pad = NearPage(at);
    if (!pad) { Log("FIX %s: no page near the exe", what); return false; }
    pad[0] = 0x48; pad[1] = 0xB8;
    const uint64_t target = reinterpret_cast<uint64_t>(stub);
    memcpy(pad + 2, &target, 8);
    pad[10] = 0xFF; pad[11] = 0xE0;
    FlushInstructionCache(GetCurrentProcess(), pad, 12);
    uint8_t orig[6], call[6] = {0xE8, 0, 0, 0, 0, 0x90};
    memcpy(orig, at, len);
    const int32_t rel = int32_t(pad - (at + 5));
    memcpy(call + 1, &rel, 4);
    const bool ok = PatchCode(at, orig, call, len, what);
    Log("FIX %s: call at exe+0x%llx redirected: %s", what, (unsigned long long)(at - g_base), ok ? "yes" : "no");
    return ok;
}
static void InstallShaft2() {
    if (uint8_t* at = g_sigs[S_SHAFTORTHO].at) {
        if (at[0] == 0xE8) { g_shaftOrthoFn = Rip(at, 1, 5); RedirectCall(at, 5, reinterpret_cast<void*>(&ShaftOrthoStub), "light shafts projection"); }
    }
    if (uint8_t* at = g_sigs[S_SHAFTP2W].at) {
        if (at[0] == 0xFF && at[1] == 0x90) { memcpy(&g_shaftP2WSlot, at + 2, 4); RedirectCall(at, 6, reinterpret_cast<void*>(&ShaftP2WStub), "light shafts ProjToWorld"); }
    }
    if (uint8_t* at = g_sigs[S_SHAFTLIGHT].at) {
        if (at[0] == 0xFF && at[1] == 0x90) { memcpy(&g_shaftLightSlot, at + 2, 4); RedirectCall(at, 6, reinterpret_cast<void*>(&ShaftLightStub), "light shafts light position"); }
    }
    Log("FIX light shafts slots: ProjToWorld 0x%x, light position 0x%x", g_shaftP2WSlot, g_shaftLightSlot);
}
// Sky lag (HOOK_MAP 18): the clouds job runs only on the main view's turn, and its GPU sort key carries the view index, so with
// view 1 as the main view it ran after view 0's composite: the left eye showed last frame's clouds. "and ecx,3" -> "and ecx,0"
// puts the job back at the flat game's place (key 0x13002), before both views' composites.
static void SetCloudsEarly(bool on) {
    uint8_t* at = g_sigs[S_CLOUDKEY].at;
    static const uint8_t orig = 0x03, early = 0x00;
    if (at && at[-2] == 0x83 && at[-1] == 0xE1 && PatchCode(at, on ? &orig : &early, on ? &early : &orig, 1, "clouds job order"))
        Log("FIX clouds job %s", on ? "before both eyes' composites (no left-eye lag)" : "on the main view's turn (the game's own)");
    else if (!at) Log("FIX clouds job order: signature not found");
}
// Cloud reuse gate (clouds_job_run, exe+0x1cf6e45..0x1cf6e87): UseReprojection is 1 only when the frame moved on, two
// weather floats are 0 and the flag exe+0x48d03cb is set. Lab test: "xor al, al" at exe+0x1cf6e85 becomes "mov al, 1".
static void SetCloudReuseForced(bool on) {
    uint8_t* at = g_base + 0x1cf6e85;
    static const uint8_t orig[2] = {0x32, 0xC0}, forced[2] = {0xB0, 0x01};
    if (PatchCode(at, on ? orig : forced, on ? forced : orig, 2, "cloud reuse gate")) Log("LAB cloud reuse gate %s", on ? "forced on" : "the game's");
}
// Full resolution clouds (CLOUD_SHARPNESS_ANSWER.md, 2026-11-29): byte exe+0x57a7770 is a developer flag the game never
// writes; at 1 the cloud march writes straight into the W/2 output every frame (the path the game uses on reset frames),
// so no low resolution texture is stretched. About +1.7 ms GPU on RigB at 6888x2994. The old per-eye reuse (mode 3) stays lab-only.
static bool g_cloudFullRes = false;
static void SetCloudFullRes(bool on) {
    uint8_t* at = g_base + 0x57a7770;
    __try {
        if (*at > 1) { Log("FIX full resolution clouds: unexpected flag value %u, left alone", *at); return; }
        *at = on ? 1 : 0;
        g_cloudFullRes = on;
        Log("FIX full resolution clouds %s", on ? "on" : "off");
    } __except (EXCEPTION_EXECUTE_HANDLER) { Log("FIX full resolution clouds: flag not writable"); }
}
// Sharper clouds (HOOK_MAP 19): the render target builder hands all its descriptors (0x60 bytes each, width +0, height +4) to
// one call before anything is created. Descriptor 56 is the cloud march texture (W/8 x H/8), 53 to 55 the cloud outputs
// (W/2 x H/2). g_cloudDetail: 0 the game's sizes, 1 march at W/4, 2 march at W/4 and outputs at W x H, 3 march at W/2.
// Takes effect at the next render size change (the mod sends one at VR start).
static int g_cloudDetail = 0;
static volatile int g_sceneW = 0;  // scene width of the last render target table (pre-upscale with DLSS)
static uint8_t* g_rtDescFn = nullptr;
using FnRtDesc = void*(__fastcall*)(uint8_t*, uintptr_t, uintptr_t, uintptr_t, uintptr_t, uintptr_t);
static void* __fastcall RtDescStub(uint8_t* desc, uintptr_t a, uintptr_t b, uintptr_t c, uintptr_t d, uintptr_t e) {
    __try {
        int* d1 = reinterpret_cast<int*>(desc + 1 * 0x60);
        int* d53 = reinterpret_cast<int*>(desc + 53 * 0x60);
        int* d56 = reinterpret_cast<int*>(desc + 56 * 0x60);
        const int W = d1[0], H = d1[1];
        g_sceneW = W;
        Log("CLOUDS descriptors: scene %dx%d, outputs %dx%d %dx%d %dx%d, march %dx%d (detail %d, count %llu)", W, H, d53[0], d53[1],
            d53[24], d53[25], d53[48], d53[49], d56[0], d56[1], g_cloudDetail, (unsigned long long)a);
        // only when the layout is the one the map describes: outputs about W/2, march about W/8
        const bool sane = W > 0 && H > 0 && std::abs(d53[0] - W / 2) <= 2 && std::abs(d56[0] - W / 8) <= 2 && a == 157;
        if (g_cloudDetail && sane) {
            const int div = g_cloudDetail == 3 ? 2 : 4;
            d56[0] = (W + div - 1) / div; d56[1] = (H + div - 1) / div;
            if (g_cloudDetail == 2)
                for (int k = 53; k <= 55; ++k) { int* o = reinterpret_cast<int*>(desc + k * 0x60); o[0] = W; o[1] = H; }
            Log("CLOUDS detail %d: march %dx%d, outputs %dx%d", g_cloudDetail, d56[0], d56[1], d53[0], d53[1]);
        } else if (g_cloudDetail) Log("CLOUDS detail %d: descriptor layout not as expected, left alone", g_cloudDetail);
    } __except (EXCEPTION_EXECUTE_HANDLER) { Log("CLOUDS descriptor read faulted"); }
    return reinterpret_cast<FnRtDesc>(g_rtDescFn)(desc, a, b, c, d, e);
}
// Sky haze / distant fog (CLOUD_SHARPNESS_ANSWER.md 1.4): its compute takes pixel = thread id x 8 (a literal), while its texture
// follows descriptor 56. With a bigger descriptor 56 (CloudDetail 1) the fog would be drawn for a 2W screen; scale the pixel
// rows of its DepthReconstructionMatrix (constants +0x40, +0x50) by k = (scene width / fog width) / 8 so it covers the screen.
using FnInsCb = void*(__fastcall*)(uint8_t*, uint8_t*, uint8_t*);
static FnInsCb o_insCb;
static volatile LONG c_insCbScaled = 0;
static float g_insK = 1.0f;
static void* __fastcall H_InsCb(uint8_t* obj, uint8_t* block, uint8_t* out) {
    void* r = o_insCb(obj, block, out);
    if (!g_cloudDetail || !obj || !out || g_sceneW <= 0) return r;
    __try {
        const int idx = *reinterpret_cast<int*>(g_base + 0x6d098e8);
        uint8_t* tex = *reinterpret_cast<uint8_t**>(obj + 0x20 + 8 * idx);
        const uint32_t packed = tex ? *reinterpret_cast<uint32_t*>(tex + 0x34) : 0;
        const int texW = int(packed & 0x3fff);
        if (texW <= 0) return r;
        const float k = float(g_sceneW) / float(texW) / 8.0f;
        if (std::fabs(k - 1.0f) < 0.01f) return r;
        float* m = reinterpret_cast<float*>(out + 0x40);
        for (int c = 0; c < 8; ++c) m[c] *= k;  // rows +0x40 and +0x50
        g_insK = k;
        InterlockedIncrement(&c_insCbScaled);
    } __except (EXCEPTION_EXECUTE_HANDLER) {}
    return r;
}
// Crash fix (CRASH_VISWALK_ANSWER.md, 2026-11-29): with two views, both eyes' visibility walks can be inside the terrain tile's
// "visible in this view" callback (TerrainTileGeometryObject +0x60 vtable slot +0x18, exe+0x1aab4a0) for the same tile at once.
// One worker's flush zeroes the bucket count while the other is mid-loop, and the other copies on past the matrix array
// (Steve's crash at exe+0x19c011e). A striped lock per tile makes the two views take turns; no work is skipped.
using FnTileVis = void*(__fastcall*)(uint8_t*, void*, void*, void*);
static FnTileVis o_tileVis;
static SRWLOCK g_tileLocks[64];
static std::atomic<int> g_tileInFlight[64];
static volatile int g_tileLock = 1;
static std::atomic<uint32_t> c_tileCalls{0}, c_tileOverlap{0}, c_tilePending{0};
static void* __fastcall H_TileVis(uint8_t* self, void* a, void* b, void* c) {
    const unsigned k = unsigned((reinterpret_cast<uintptr_t>(self) >> 4) * 0x9E3779B1u) >> 26;
    ++c_tileCalls;
    if (g_tileInFlight[k].fetch_add(1) > 0) ++c_tileOverlap;
    const bool lock = g_tileLock != 0;
    if (lock) AcquireSRWLockExclusive(&g_tileLocks[k]);
    __try { if (*reinterpret_cast<int32_t*>(self + 0x104) != 0) ++c_tilePending; } __except (EXCEPTION_EXECUTE_HANDLER) {}
    void* r = o_tileVis(self, a, b, c);
    if (lock) ReleaseSRWLockExclusive(&g_tileLocks[k]);
    g_tileInFlight[k].fetch_sub(1);
    return r;
}
// Ground per eye (HOOK_MAP 20): light compose's tile index maps (64 px tiles) are drawn once per eye but over the whole
// texture, so with off-centre eyes the tiles list the wrong lights and cubemaps for one eye. Bypass (20.3 A): turn the tile lists
// off, so every tile lists every volume (the game's own path when its gates are 0).
static bool g_tileListsOff = false;
static void SetTileListsOff(bool off) {
    g_tileListsOff = off;
    static uint8_t orig1[7]; static bool have1 = false;
    if (uint8_t* a = g_sigs[S_TILEGATE1].at) {
        static const uint8_t x[7] = {0x33, 0xDB, 0x90, 0x90, 0x90, 0x90, 0x90};
        if (!have1 && a[0] == 0x0F && a[1] == 0xB6 && a[2] == 0x1D) { memcpy(orig1, a, 7); have1 = true; }
        if (have1) PatchCode(a, off ? orig1 : x, off ? x : orig1, 7, "tile lists gate");
    }
    if (uint8_t* a = g_sigs[S_TILEGATE2].at) {
        const uint8_t je = 0x74, jmp = 0xEB;
        PatchCode(a + 3, off ? &je : &jmp, off ? &jmp : &je, 1, "cubemap tile clear");
    }
    if (uint8_t* a = g_sigs[S_TILEGATE3].at) {
        static const uint8_t jz[2] = {0x0F, 0x84}, jmp[2] = {0x90, 0xE9};
        PatchCode(a + 3, off ? jz : jmp, off ? jmp : jz, 2, "cubemap tile skip");
    }
    Log("FIX tile lists %s", off ? "off (every tile lists every light and cubemap, both eyes)" : "on (the game's own)");
}
// Light tile index per eye (HOOK_MAP 20.3 B; Steve's cave patches, 2026-11-30). Both index passes bind the 1/64 size index
// target, which sets the viewport to the whole texture, and draw each view's light volume boxes into it. With two views side
// by side each eye's boxes land stretched over both halves, so the 64 px tiles list the wrong lights (dark blocks in caves).
// Fix: before each box draw, set viewport and scissor to the view's own tiles. The game binds the target again before every
// box, which resets both, so nothing needs restoring.
// g_idxVp: 0 off, 1 fix, 2 probe only (logs what the fix would set, changes nothing).
static volatile int g_idxVp = 0;
static thread_local uint8_t* t_idxView = nullptr;
using FnIdxPass = void*(__fastcall*)(uint8_t*, uint8_t*, uint8_t**, void*);
static FnIdxPass o_lcIdxPass, o_cubeIdxPass;
using FnBoxDraw = void*(__fastcall*)(uint8_t*, void*, void*, void*);
static FnBoxDraw o_lcBox, o_cubeBox;
using FnSetVpSc = void(__fastcall*)(uint8_t*, const int*);
static FnSetVpSc g_setVpSc;
static std::atomic<uint32_t> c_idxBoxes{0}, c_idxSet{0}, c_idxSkip{0};
static volatile LONG c_idxLogged = 0;
static void IdxViewport(uint8_t* ctx, int which) {
    ++c_idxBoxes;
    const int mode = g_idxVp;
    uint8_t* view = t_idxView;
    if (!mode || !ctx || !view || g_rectsFor != 2) return;
    __try {
        const int* vr = reinterpret_cast<const int*>(view + 0x1f0);
        const int* set = *reinterpret_cast<int* const*>(ctx + 0x140);
        const int* vp = reinterpret_cast<const int*>(ctx + 0x500);
        const int W = g_sceneW;
        if (!set || W <= 0) { ++c_idxSkip; return; }
        const int tw = set[0], th = set[1];
        // Only the 1/64 size index target, and only when the view covers part of the width.
        if (tw != (W + 63) / 64 || th <= 0 || vr[0] < 0 || vr[2] <= vr[0] || vr[2] > W || (vr[0] == 0 && vr[2] == W)) { ++c_idxSkip; return; }
        // Whole tiles that hold any of this view's pixels (light compose reads tile = pixel x tw / W). A tile shared at the seam
        // gets both views' boxes in turn; each view's compose reads it right after its own pass, so each sees its own lists.
        const int rect[4] = {int((int64_t(vr[0]) * tw) / W), 0, int((int64_t(vr[2]) * tw + W - 1) / W), th};
        if (InterlockedIncrement(&c_idxLogged) <= 8)
            Log("IDXVP %s box: view rect %d %d %d %d, target %dx%d, scene width %d, viewport now %d %d %d %d -> tiles %d..%d%s",
                which ? "cubemap" : "light", vr[0], vr[1], vr[2], vr[3], tw, th, W, vp[0], vp[1], vp[2], vp[3], rect[0], rect[2], mode == 2 ? " (probe, not set)" : "");
        if (mode == 1 && g_setVpSc && rect[2] > rect[0]) { g_setVpSc(ctx, rect); ++c_idxSet; }
    } __except (EXCEPTION_EXECUTE_HANDLER) { ++c_idxSkip; }
}
static uint8_t* IdxViewOf(uint8_t** job) {
    __try { return job ? job[0] : nullptr; } __except (EXCEPTION_EXECUTE_HANDLER) { return nullptr; }
}
static void* __fastcall H_LcIdxPass(uint8_t* a, uint8_t* ctx, uint8_t** job, void* d) {
    uint8_t* prev = t_idxView; t_idxView = IdxViewOf(job);
    void* r = o_lcIdxPass(a, ctx, job, d);
    t_idxView = prev; return r;
}
static void* __fastcall H_CubeIdxPass(uint8_t* a, uint8_t* ctx, uint8_t** job, void* d) {
    uint8_t* prev = t_idxView; t_idxView = IdxViewOf(job);
    void* r = o_cubeIdxPass(a, ctx, job, d);
    t_idxView = prev; return r;
}
static void* __fastcall H_LcBox(uint8_t* ctx, void* box, void* xf, void* d) { IdxViewport(ctx, 0); return o_lcBox(ctx, box, xf, d); }
static void* __fastcall H_CubeBox(uint8_t* ctx, void* box, void* xf, void* d) { IdxViewport(ctx, 1); return o_cubeBox(ctx, box, xf, d); }
static void InstallIdxVp() {
    uint8_t* ca = g_sigs[S_LCIDXBOX].at; uint8_t* cc = g_sigs[S_CUBEIDXBOX].at;
    if (!g_sigs[S_SETVPSC].at || !ca || !cc || ca[0] != 0xE8 || cc[0] != 0xE8) { Log("FIX tile index per eye: signatures missing, not installed"); return; }
    g_setVpSc = reinterpret_cast<FnSetVpSc>(g_sigs[S_SETVPSC].at);
    uint8_t* fa = Rip(ca, 1, 5); uint8_t* fc = Rip(cc, 1, 5);
    MH_STATUS a = MH_CreateHook(fa, reinterpret_cast<void*>(&H_LcBox), reinterpret_cast<void**>(&o_lcBox));
    if (a == MH_OK) a = MH_EnableHook(fa);
    MH_STATUS b = MH_CreateHook(fc, reinterpret_cast<void*>(&H_CubeBox), reinterpret_cast<void**>(&o_cubeBox));
    if (b == MH_OK) b = MH_EnableHook(fc);
    Log("hook light index box draw at exe+0x%llx: %s; cubemap index box draw at exe+0x%llx: %s", (unsigned long long)(fa - g_base), MH_StatusToString(a),
        (unsigned long long)(fc - g_base), MH_StatusToString(b));
    struct { int s; void* d; void** o; } ps[2] = {{S_LCIDXPASS, reinterpret_cast<void*>(&H_LcIdxPass), reinterpret_cast<void**>(&o_lcIdxPass)},
                                                  {S_CUBEIDXPASS, reinterpret_cast<void*>(&H_CubeIdxPass), reinterpret_cast<void**>(&o_cubeIdxPass)}};
    for (auto& x : ps) {
        uint8_t* at = g_sigs[x.s].at;
        MH_STATUS st = at ? MH_CreateHook(at, x.d, x.o) : MH_ERROR_FUNCTION_NOT_FOUND;
        if (st == MH_OK) st = MH_EnableHook(at);
        Log("hook %s: %s", g_sigs[x.s].name, MH_StatusToString(st));
    }
}
// Volume light per eye (build 110; Steve's item 4, waterfall mist thicker in the right eye). VolumeLightAmountPass (exe+0x1cfa7b0)
// loops over the views; for each it binds and clears the whole amount buffer (exe+0x1d29cc0: bind, clear colour mask 0xf, no
// rectangle, unbind), draws that view's technique 24 fog volumes in the view's own rectangle, then builds the volume texture from
// the whole buffer (exe+0x1d29f10). With two views the right view's clear wipes the left view's part, so the left eye loses its local
// fog volumes (waterfall mist, spray). Fix: clear only for the first view of each pass; later views draw on top in their own
// rectangle, and the texture built after the last view holds both. HOOK_MAP 17.3, RE_NOTES 2026-12-01.
// g_volClear: 0 off (the game's), 1 fix, 2 probe (counts, changes nothing).
static volatile int g_volClear = 0;
static thread_local int t_volView = -1;
static thread_local const int* t_volViewList = nullptr;  // {count, pad, view pointers...} of the running volume light view pass
static thread_local int t_hdmCall = 0;
using FnVolPass = void*(__fastcall*)(void*, void*, void*, void*, void*, void*, void*, void*);
static FnVolPass o_volPass;
using FnVolClear = void(__fastcall*)(void*, void*);
static FnVolClear o_volClear;
static std::atomic<uint32_t> c_volPasses{0}, c_volClears{0}, c_volSkipped{0};
static void* __fastcall H_VolPass(void* a, void* b, void* c, void* d, void* e, void* f, void* g, void* h) {
    const int prev = t_volView; t_volView = 0; ++c_volPasses;
    const int* pl = t_volViewList; t_volViewList = static_cast<const int*>(a); t_hdmCall = 0;
    void* r = o_volPass(a, b, c, d, e, f, g, h);
    t_volView = prev; t_volViewList = pl; return r;
}
static void __fastcall H_VolClear(void* obj, void* ctx) {
    ++c_volClears;
    const int v = t_volView >= 0 ? t_volView++ : -1;
    if (g_volClear == 1 && v > 0) { ++c_volSkipped; return; }
    o_volClear(obj, ctx);
}
// Lab (build 110): per-view skips of the half resolution depth steps inside the volume light view loop, to find which view's run
// leaves the waterfall mist wrong in one eye. lab `hdskip <mask>`: 1 view 0 compute (exe+0x1c73280), 2 view 1 compute,
// 4 view 0 full screen draw (exe+0x1c737d0), 8 view 1 draw.
static volatile int g_hdSkip = 0;
using FnHd4 = void*(__fastcall*)(void*, void*, void*, void*);
static FnHd4 o_hdCopy, o_hdPrep;
static void* __fastcall H_HdCopy(void* a, void* b, void* c, void* d) {
    const int v = t_volView; const int m = g_hdSkip;
    if ((v == 0 && (m & 1)) || (v == 1 && (m & 2))) return nullptr;
    return o_hdCopy(a, b, c, d);
}
static void* __fastcall H_HdPrep(void* a, void* b, void* c, void* d) {
    const int v = t_volView; const int m = g_hdSkip;
    if ((v == 0 && (m & 4)) || (v == 1 && (m & 8))) return nullptr;
    return o_hdPrep(a, b, c, d);
}
// Lab (build 110): the half resolution composite (exe+0x1ce4f60, called at the rain gate + 0x4a). Logs, per call, the source
// rectangle it reads (object +0x1980, ints) against the pixel rectangle it draws (r8) and the view's own rectangle (+0x1f0).
// lab `hrprobe <n>`: log the next n calls.
static volatile LONG g_hrProbe = 0;
using FnHrComp = void*(__fastcall*)(uint8_t*, void*, int*, void*, uint8_t*, void*, void*);
static FnHrComp o_hrComp;
static void* __fastcall H_HrComp(uint8_t* obj, void* b, int* rect, void* ctx, uint8_t* view, void* f, void* g) {
    if (g_hrProbe > 0 && InterlockedDecrement(&g_hrProbe) >= 0) {
        __try {
            const int* src = reinterpret_cast<const int*>(obj + 0x1980);
            const int* vr = view ? reinterpret_cast<const int*>(view + 0x1f0) : nullptr;
            {
                uint8_t* g = *reinterpret_cast<uint8_t**>(g_base + 0x578c148);
                uint8_t* t = g ? *reinterpret_cast<uint8_t**>(*reinterpret_cast<uint8_t**>(*reinterpret_cast<uint8_t**>(g + 0x110) + 0x240) + 0x10) : nullptr;
                const uint32_t d = t ? *reinterpret_cast<uint32_t*>(t + 0x34) : 0;
                Log("HRPROBE flag-0 mesh target size %u x %u (texture %p)", d & 0x3fff, (d >> 15) & 0x3fff, t);
            }
            Log("HRPROBE composite obj %p view %p: source rect %d %d %d %d, draw rect %d %d %d %d, view rect %d %d %d %d, volume view index %d",
                obj, view, src[0], src[1], src[2], src[3], rect ? rect[0] : -1, rect ? rect[1] : -1, rect ? rect[2] : -1, rect ? rect[3] : -1,
                vr ? vr[0] : -1, vr ? vr[1] : -1, vr ? vr[2] : -1, vr ? vr[3] : -1, t_volView);
        } __except (EXCEPTION_EXECUTE_HANDLER) { Log("HRPROBE read failed"); }
    }
    return o_hrComp(obj, b, rect, ctx, view, f, g);
}
// Lab (build 110): per-view skip of the volume light blur (exe+0x1d29540, called per view by the BlurVolumeLightBuffer job
// exe+0x1cf5810). lab `blurskip <mask>`: 1 view 0, 2 view 1. Logs the view rectangle (view +0x1150 +0x230) it uses.
static volatile int g_blurSkip = 0;
static thread_local int t_blurView = -1;
static volatile LONG g_blurLog = 0;
using FnBlurJob = void*(__fastcall*)(void*);
static FnBlurJob o_blurJob;
using FnBlur = void*(__fastcall*)(void*, void*, uint8_t*, uint8_t*, void*, void*, void*, void*);
static FnBlur o_blur;
static void* __fastcall H_BlurJob(void* j) { t_blurView = 0; void* r = o_blurJob(j); t_blurView = -1; return r; }
static void* __fastcall H_Blur(void* a, void* ctx, uint8_t* vc, uint8_t* view, void* e, void* f, void* g, void* h) {
    const int v = t_blurView >= 0 ? t_blurView++ : -1;
    if (g_blurLog > 0 && InterlockedDecrement(&g_blurLog) >= 0) {
        __try { const float* r = reinterpret_cast<const float*>(vc + 0x230);
            Log("BLURPROBE view %d (%p): rect %.0f %.0f %.0f %.0f, args e %p f %p g %p", v, view, r[0], r[1], r[2], r[3], e, f, g); } __except (EXCEPTION_EXECUTE_HANDLER) {}
    }
    if ((v == 0 && (g_blurSkip & 1)) || (v == 1 && (g_blurSkip & 2))) return nullptr;
    return o_blur(a, ctx, vc, view, e, f, g, h);
}
// Lab (build 110): the half-res forward pass builds a context for "flag 0" meshes over a whole small texture (exe+0x1ce627c ->
// exe+0x1cfe420 with rect {0, 0, texture size}), once per view. lab `mistrect <mode>`: 1 = that view's part (left, top, right,
// bottom), 3 = that view's part as (x, y, width, height), 0 = the game's. Logs the first few.
static volatile int g_mistRect = 0;
static volatile LONG g_mistLog = 0;
using FnCtxRect = void*(__fastcall*)(uint8_t*, int*, void*, void*, void*, void*, void*, void*);
static FnCtxRect o_ctxRect;
static uint8_t* g_ctxRectRet = nullptr;
static void* __fastcall H_CtxRect(uint8_t* view, int* rect, void* c, void* d, void* e, void* f, void* g, void* h) {
    const int mode = g_mistRect;
    if (rect && view && reinterpret_cast<uint8_t*>(_ReturnAddress()) == g_ctxRectRet) {
        __try {
            const int* vr = reinterpret_cast<const int*>(view + 0x1f0);
            const int W = g_sceneW;
            int r[4] = {rect[0], rect[1], rect[2], rect[3]};
            if (mode && W > 0 && g_rectsFor == 2 && rect[0] == 0 && rect[1] == 0 && !(vr[0] == 0 && vr[2] == W)) {
                const int tw = rect[2];
                const int x0 = int((int64_t(vr[0]) * tw) / W), x1 = int((int64_t(vr[2]) * tw + W - 1) / W);
                r[0] = x0; r[2] = mode == 3 ? x1 - x0 : x1;
            }
            if (g_mistLog > 0 && InterlockedDecrement(&g_mistLog) >= 0)
                Log("MISTRECT view rect %d %d %d %d, scene width %d, game rect %d %d %d %d -> %d %d %d %d (mode %d)", vr[0], vr[1], vr[2], vr[3], W,
                    rect[0], rect[1], rect[2], rect[3], r[0], r[1], r[2], r[3], mode);
            if (mode) { int* rr = r; return o_ctxRect(view, rr, c, d, e, f, g, h); }
        } __except (EXCEPTION_EXECUTE_HANDLER) {}
    }
    return o_ctxRect(view, rect, c, d, e, f, g, h);
}
static void InstallVolClear() {
    uint8_t* pass = g_sigs[S_VOLPASS].at; uint8_t* call = g_sigs[S_VOLCLEAR].at;
    if (!pass || !call || call[0] != 0xE8) { Log("FIX volume light per eye: signatures missing, not installed"); return; }
    uint8_t* clr = Rip(call, 1, 5);
    MH_STATUS a = MH_CreateHook(pass, reinterpret_cast<void*>(&H_VolPass), reinterpret_cast<void**>(&o_volPass));
    if (a == MH_OK) a = MH_EnableHook(pass);
    MH_STATUS b = MH_CreateHook(clr, reinterpret_cast<void*>(&H_VolClear), reinterpret_cast<void**>(&o_volClear));
    if (b == MH_OK) b = MH_EnableHook(clr);
    const bool mistProbes = IniInt(L"Lab", L"MistProbes", 0) != 0;  // lab probes of build 110 (hdskip, hrprobe, blurskip, mistrect)
    if (mistProbes) {
        uint8_t* site = pass + (0x1cfa9eb - 0x1cfa7b0);  // the two calls are checked to be E8 into the expected bodies before hooking
        uint8_t* site2 = pass + (0x1cfa9da - 0x1cfa7b0);
        if (site[0] == 0xE8 && site2[0] == 0xE8) {
            uint8_t* f1 = Rip(site, 1, 5); uint8_t* f2 = Rip(site2, 1, 5);
            MH_STATUS c1 = MH_CreateHook(f1, reinterpret_cast<void*>(&H_HdCopy), reinterpret_cast<void**>(&o_hdCopy));
            if (c1 == MH_OK) c1 = MH_EnableHook(f1);
            MH_STATUS c2 = MH_CreateHook(f2, reinterpret_cast<void*>(&H_HdPrep), reinterpret_cast<void**>(&o_hdPrep));
            if (c2 == MH_OK) c2 = MH_EnableHook(f2);
            Log("LAB half depth probe hooks exe+0x%llx %s, exe+0x%llx %s", (unsigned long long)(f1 - g_base), MH_StatusToString(c1), (unsigned long long)(f2 - g_base), MH_StatusToString(c2));
        }
    }
    if (uint8_t* g = mistProbes ? g_sigs[S_HALFRES].at : nullptr) {
        uint8_t* site = g + 0x4a;
        if (site[0] == 0xE8) {
            uint8_t* f = Rip(site, 1, 5);
            MH_STATUS c = MH_CreateHook(f, reinterpret_cast<void*>(&H_HrComp), reinterpret_cast<void**>(&o_hrComp));
            if (c == MH_OK) c = MH_EnableHook(f);
            Log("LAB half resolution composite probe at exe+0x%llx: %s", (unsigned long long)(f - g_base), MH_StatusToString(c));
        }
    }
    if (mistProbes) {
        uint8_t* job = g_base + 0x1cf5810; uint8_t* site = g_base + 0x1cf5876;
        static const uint8_t head[10] = {0x48, 0x89, 0x5C, 0x24, 0x18, 0x56, 0x48, 0x83, 0xEC, 0x40};
        if (!memcmp(job, head, 10) && site[0] == 0xE8) {
            uint8_t* f = Rip(site, 1, 5);
            MH_STATUS c1 = MH_CreateHook(job, reinterpret_cast<void*>(&H_BlurJob), reinterpret_cast<void**>(&o_blurJob));
            if (c1 == MH_OK) c1 = MH_EnableHook(job);
            MH_STATUS c2 = MH_CreateHook(f, reinterpret_cast<void*>(&H_Blur), reinterpret_cast<void**>(&o_blur));
            if (c2 == MH_OK) c2 = MH_EnableHook(f);
            Log("LAB blur probe: job %s, blur exe+0x%llx %s", MH_StatusToString(c1), (unsigned long long)(f - g_base), MH_StatusToString(c2));
        } else Log("LAB blur probe: bytes differ, not installed");
    }
    if (uint8_t* site = mistProbes && g_sigs[S_HALFRES].at ? g_sigs[S_HALFRES].at - (0x1ce6418 - 0x1ce627c) : nullptr) {
        if (site[0] == 0xE8) {
            uint8_t* f = Rip(site, 1, 5); g_ctxRectRet = site + 5;
            MH_STATUS c = MH_CreateHook(f, reinterpret_cast<void*>(&H_CtxRect), reinterpret_cast<void**>(&o_ctxRect));
            if (c == MH_OK) c = MH_EnableHook(f);
            Log("LAB mist rect probe at exe+0x%llx (call exe+0x%llx): %s", (unsigned long long)(f - g_base), (unsigned long long)(site - g_base), MH_StatusToString(c));
        }
    }
    Log("hook volume light view pass at exe+0x%llx: %s; amount clear at exe+0x%llx: %s", (unsigned long long)(pass - g_base), MH_StatusToString(a),
        (unsigned long long)(clr - g_base), MH_StatusToString(b));
}
// Lab only (build 110): load a save copied from another Steam account. The game keys its saves to the signed-in account's
// SteamID (Steve's copied save showed "Save data is corrupted" under RigB's VR Lab account). [Lab] SaveAccountId = that account's
// 32-bit ID makes ISteamUser021::GetSteamID (vtable slot 2) return it, in this process only. Off (0) by default, never in a player
// build's ini. Online stays blocked by the mod as always.
static uint32_t g_saveAccount = 0;
using FnGetSteamId = uint64_t*(__fastcall*)(void*, uint64_t*);
static FnGetSteamId o_getSteamId;
// Build 270: the switch stopped reaching the save folder under veearelab (RigB 2026-12-20, Steam client of 2026-12-16/19): the
// interface hook went in late (after the game's own SteamAPI_Init and, probably, its first GetSteamID). Now the
// FindOrCreateUserInterface hook goes in from DllMain, before any game code runs, and the first calls are logged.
static volatile LONG c_steamIdCalls = 0;
static uint64_t* __fastcall H_GetSteamId(void* self, uint64_t* out) {
    uint64_t* r = o_getSteamId(self, out);
    const uint64_t was = out ? *out : 0;
    if (g_saveAccount && out) *out = (*out & 0xFFFFFFFF00000000ull) | g_saveAccount;
    const LONG n = InterlockedIncrement(&c_steamIdCalls);
    if (n <= 4 || n == 100 || n == 1000) {
        uint8_t* ra = static_cast<uint8_t*>(_ReturnAddress());
        HMODULE mod = nullptr;
        GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, reinterpret_cast<LPCWSTR>(ra), &mod);
        wchar_t mn[MAX_PATH] = L"?"; if (mod) GetModuleFileNameW(mod, mn, MAX_PATH);
        const wchar_t* b = wcsrchr(mn, L'\\');
        Log("LAB save account: GetSteamID call %ld from %ls+0x%llx: account %u reported as %u", n, b ? b + 1 : mn,
            (unsigned long long)(ra - reinterpret_cast<uint8_t*>(mod)), uint32_t(was), out ? uint32_t(*out) : 0u);
    }
    return r;
}
using FnFindIface = void*(__cdecl*)(int32_t, const char*);
static FnFindIface o_findIface;
static volatile LONG g_steamIdHooked = 0;
static volatile LONG c_findIface = 0;
static void* __cdecl H_FindIface(int32_t user, const char* ver) {
    void* r = o_findIface(user, ver);
    __try {
        if (InterlockedIncrement(&c_findIface) <= 16) Log("LAB save account: interface asked %s -> %p", ver ? ver : "(null)", r);
        if (r && ver && !strcmp(ver, "SteamUser021") && !InterlockedExchange(&g_steamIdHooked, 1)) {
            void* f = (*reinterpret_cast<void***>(r))[2];
            MH_STATUS st = MH_CreateHook(f, reinterpret_cast<void*>(&H_GetSteamId), reinterpret_cast<void**>(&o_getSteamId));
            if (st == MH_OK) st = MH_EnableHook(f);
            Log("LAB save account: SteamUser021 GetSteamID hook %s, account id reported as %u", MH_StatusToString(st), g_saveAccount);
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {}
    return r;
}
static bool g_findIfaceHooked = false;
static void HookFindIface(HMODULE m, const char* when) {
    void* f = m ? reinterpret_cast<void*>(GetProcAddress(m, "SteamInternal_FindOrCreateUserInterface")) : nullptr;
    MH_STATUS st = f ? MH_CreateHook(f, reinterpret_cast<void*>(&H_FindIface), reinterpret_cast<void**>(&o_findIface)) : MH_ERROR_FUNCTION_NOT_FOUND;
    if (st == MH_OK) st = MH_EnableHook(f);
    g_findIfaceHooked = st == MH_OK;
    Log("LAB save account %u: SteamInternal_FindOrCreateUserInterface hook %s (%s)", g_saveAccount, MH_StatusToString(st), when);
}
static void InstallSaveAccountEarly() {  // from DllMain: steam_api64 is a static import of ds.exe, so it is mapped already
    g_saveAccount = static_cast<uint32_t>(IniInt(L"Lab", L"SaveAccountId", 0));
    if (!g_saveAccount) return;
    HMODULE m = GetModuleHandleW(L"steam_api64.dll");
    if (m) { HookFindIface(m, "at load, before the game runs"); return; }
    // winhttp is loaded before steam_api64 (both static imports of ds.exe). A thread started here runs once the loader lets go,
    // when every import is mapped but before the game's main code gets to SteamAPI_Init (RigB 270 run 1: the late hook missed the
    // game's first GetSteamID, which picks the save folder).
    HANDLE t = CreateThread(nullptr, 0, [](void*) -> DWORD {
        for (int i = 0; i < 20000; ++i) {
            if (HMODULE mm = GetModuleHandleW(L"steam_api64.dll")) { HookFindIface(mm, "watcher thread, before SteamAPI_Init"); return 0; }
            Sleep(0);
        }
        Log("LAB save account: steam_api64 never mapped");
        return 0;
    }, nullptr, 0, nullptr);
    if (t) CloseHandle(t);
    Log("LAB save account %u: steam_api64 not mapped yet at load, watcher thread %s", g_saveAccount, t ? "started" : "failed");
}
static void InstallSaveAccount() {
    if (!g_saveAccount) return;
    HMODULE m = LoadLibraryW(L"steam_api64.dll");
    if (!g_findIfaceHooked) HookFindIface(m, "late");
    void* f = g_findIfaceHooked ? reinterpret_cast<void*>(1) : nullptr;
    Log("LAB save account: by the late install the game asked %ld interfaces, GetSteamID called %ld times", c_findIface, c_steamIdCalls);
    // The game may have fetched the interface before this runs: ask for it now too (same object; hooks slot 2 once).
    using FnHUser = int32_t(__cdecl*)();
    auto hu = m ? reinterpret_cast<FnHUser>(GetProcAddress(m, "SteamAPI_GetHSteamUser")) : nullptr;
    if (hu && f) { const int32_t u = hu(); if (u) H_FindIface(u, "SteamUser021"); else Log("LAB save account: Steam user not ready yet"); }
}
// Mist per eye (build 111; Steve's item 4, waterfall mist over the water in the right eye only). Inside volume_light_view_pass each
// view's turn rebuilds the half resolution depth and then draws every view's HalfDepthOnly meshes (water surfaces and the like) into it
// through exe+0x1c66cd0 with the rectangle {0, 0, whole half-res width, height}: each view's meshes land stretched over both eye halves.
// The mist particles fade against that depth, so the left half got the left part of the water stretched and the right half the right
// part, and in the right eye the mist was drawn over the water. Fix: give the pass the view's own rectangle halved, {L/2, T/2, R/2, B/2}
// from the view copy (+0x1490), the same halving the half-res forward pass uses. A no-op with one view at (0, 0).
// g_halfDepthRect: 1 fix, 0 the game's. [Fix] MistPerEye, live `mistfix`, menu row "Mist per eye".
static volatile int g_halfDepthRect = 1;
static volatile LONG c_hdmCalls = 0, c_hdmSet = 0, c_hdmWhole = 0, g_hdmLog = 0;
using FnHdMesh = void*(__fastcall*)(void*, void*, uint8_t*, void*, void*, void*, int*, void*);
static FnHdMesh o_hdMesh;
static void* __fastcall H_HdMesh(void* a, void* b, uint8_t* vc, void* d, void* e, void* f, int* rect, void* h) {
    InterlockedIncrement(&c_hdmCalls);
    const int* list = t_volViewList;
    const int k = t_hdmCall++;
    if (g_halfDepthRect == 1 && rect && list) {
        __try {
            const int n = list[0];
            // The view loop calls this once per view j, in order, inside each view's turn: call k is view k % n.
            if (n == 2 && rect[0] == 0 && rect[1] == 0) {
                const uint8_t* view = reinterpret_cast<uint8_t* const*>(list + 2)[k % n];
                const int* vr = reinterpret_cast<const int*>(view + 0x1f0);
                // The view records here carry the volume light rectangle (1/8 of the scene: 0 0 430 374 and 430 0 861 374 at 6888 wide).
                // The half-res target is drawn per eye as the half-res forward pass does: left eye 0..scene/4, right eye scene/4..scene/2
                // (with DLSS the eyes fill only part of the target: 0..1148 and 1148..2296 of 3444).
                const int sw = g_sceneW;
                if (sw <= 0) return o_hdMesh(a, b, vc, d, e, f, rect, h);
                // Build 291: a view that covers the whole width (the sink mirror's reflection view in MirrorMono 2, rectangles 0..whole)
                // is not an eye half: halving it drew its meshes over the left half only, a shade seam down the middle of the reflection.
                if ((vr[2] - vr[0]) * 8 > sw * 3 / 4) { InterlockedIncrement(&c_hdmWhole); return o_hdMesh(a, b, vc, d, e, f, rect, h); }
                const bool right = vr[0] > 0;
                int r[4] = {right ? sw / 4 : 0, 0, right ? sw / 2 : sw / 4, (std::min)(rect[3], vr[3] * 4 + 3)};
                if (r[2] > rect[2]) r[2] = rect[2];
                if (g_hdmLog < 4 && InterlockedIncrement(&g_hdmLog) <= 4)
                    Log("MISTFIX half depth meshes: view %d of %d rect %d %d %d %d, scene width %d, game rect %d %d %d %d -> %d %d %d %d", k % n, n,
                        vr[0], vr[1], vr[2], vr[3], g_sceneW, rect[0], rect[1], rect[2], rect[3], r[0], r[1], r[2], r[3]);
                if (r[2] > r[0] && r[3] > r[1]) {
                    InterlockedIncrement(&c_hdmSet);
                    return o_hdMesh(a, b, vc, d, e, f, r, h);
                }
            }
        } __except (EXCEPTION_EXECUTE_HANDLER) {}
    }
    return o_hdMesh(a, b, vc, d, e, f, rect, h);
}
static void InstallHalfDepthRect() {
    uint8_t* f = g_sigs[S_HALFDEPTHMESH].at;
    MH_STATUS st = f ? MH_CreateHook(f, reinterpret_cast<void*>(&H_HdMesh), reinterpret_cast<void**>(&o_hdMesh)) : MH_ERROR_FUNCTION_NOT_FOUND;
    if (st == MH_OK) st = MH_EnableHook(f);
    Log("hook half depth mesh pass at exe+0x%llx: %s (mist per eye %d)", f ? (unsigned long long)(f - g_base) : 0ull, MH_StatusToString(st), g_halfDepthRect);
}
// Soft lit effects in one eye (build 255, Steve's build 243/250 snaps: tunnel glow, smoke plume, rain, RigB truck-ride wheel dust
// left eye only even with both eyes on one camera). LightSampling (technique 15, HOOK_MAP 15.8 item 4): each view's job builds its
// render context with the rectangle {0, 0, whole half-res target} (two eyes wide), so each view's lighting samples for particles and
// fog land stretched over both halves, and the later view overwrites the earlier. Fix as for the mist: the view's own half of the
// half-res target (left 0..scene/4, right scene/4..scene/2). `lsfix` 0 off (the game's), 1 right eye = view index 1 (ecx & 3),
// 2 right eye = view mask 2 (ecx & 3 == 2), 3 right eye from the view record rectangle (+0x1f0 left > 0). [Fix] LightSamplingPerEye
// (default 0 until proven on RigB). Logs LSFIX.
// Build 268 (Steve's 2026-12-20 RigA run: chimney smoke right eye only, BTs one eye, water and reflections per eye): 255's one RigB
// run logged only load-screen contexts (256 x 256, one view), so the two-view rectangles were never seen. Now the six detail
// lines are logged again for two views (separate cap, reset by `lsfix`), with the 3rd/4th arguments as pointers and the size
// they point at. Lab modes 4 and 5 skip one view's whole LightSampling job (4 the right view, 5 the left), to test whether the
// later view overwrites the earlier view's samples: if the smoke comes back in the left eye with 4, it is an overwrite.
static volatile int g_lsFix = 0;
// Build 271: [Fix] ParticleLightingOneEye (default 1): with two views the right view's LightSampling job is skipped and the right
// eye uses the left view's particle light samples (both views share one 256 x 256 sample atlas, and the right view's run spoils the
// samples: RigB 270 ride dust left eye only, in both eyes with the right job skipped). Only with two views (g_rectsFor == 2), so one
// view, Rebuilt Stereo and alternate eye are untouched. Live `lsoneeye 0|1`; a non-zero `lsfix` overrides it.
static volatile int g_lsOneEye = 1;
static thread_local int t_lsView = -1;
static thread_local const int* t_lsRec = nullptr;
static volatile LONG c_lsCalls = 0, c_lsSet = 0, g_lsLog = 0, g_lsLog2 = 0, c_lsSkipped = 0;
static uint8_t* g_lsCtxRet = nullptr;
using FnLsView = void*(__fastcall*)(uint64_t, uint8_t*, void*, void*, void*, void*, void*, void*);
static FnLsView o_lsView;
static void* __fastcall H_LsView(uint64_t idx, uint8_t* view, void* c, void* d, void* e, void* f, void* g, void* h) {
    const int prev = t_lsView; const int* prevRec = t_lsRec;
    const int m = g_lsFix ? g_lsFix : (g_lsOneEye ? 4 : 0);
    if ((m == 4 || m == 5) && g_rectsFor == 2 && view) {
        bool right = false;
        __try { right = reinterpret_cast<const int*>(view + 0x1f0)[0] > 0; } __except (EXCEPTION_EXECUTE_HANDLER) {}
        if (right == (m == 4)) { InterlockedIncrement(&c_lsSkipped); return nullptr; }
    }
    t_lsView = int(idx & 3);
    t_lsRec = view ? reinterpret_cast<const int*>(view + 0x1f0) : nullptr;
    void* r = o_lsView(idx, view, c, d, e, f, g, h);
    t_lsView = prev; t_lsRec = prevRec;
    return r;
}
using FnLsCtx = void*(__fastcall*)(void*, int*, uint64_t, uint64_t, void*, void*, void*, void*);
static FnLsCtx o_lsCtx;
static void* __fastcall H_LsCtx(void* a, int* rect, uint64_t w, uint64_t hgt, void* e, void* f, void* g, void* h) {
    if (static_cast<uint8_t*>(_ReturnAddress()) != g_lsCtxRet || t_lsView < 0 || !rect) return o_lsCtx(a, rect, w, hgt, e, f, g, h);
    InterlockedIncrement(&c_lsCalls);
    const int mode = g_lsFix;
    __try {
        int vr[4] = {-1, -1, -1, -1};
        if (t_lsRec) memcpy(vr, t_lsRec, 16);
        volatile LONG* cap = g_rectsFor == 2 ? &g_lsLog2 : &g_lsLog;
        if (*cap < 6 && InterlockedIncrement(cap) <= 6) {
            int sz[4] = {-1, -1, -1, -1};
            __try { if (w > 0x10000) memcpy(sz, reinterpret_cast<const void*>(w), 8); if (hgt > 0x10000) memcpy(sz + 2, reinterpret_cast<const void*>(hgt), 8); } __except (EXCEPTION_EXECUTE_HANDLER) {}
            Log("LSFIX light sampling view: index bits %d, view record rect %d %d %d %d, game rect %d %d %d %d, arg3 %p -> %d %d, arg4 %p -> %d %d, scene width %d, views %d, mode %d",
                t_lsView, vr[0], vr[1], vr[2], vr[3], rect[0], rect[1], rect[2], rect[3], reinterpret_cast<void*>(w), sz[0], sz[1],
                reinterpret_cast<void*>(hgt), sz[2], sz[3], int(g_sceneW), g_rectsFor, mode);
        }
        const int sw = g_sceneW;
        if (mode && g_rectsFor == 2 && sw > 0 && rect[0] == 0 && rect[1] == 0) {
            const bool right = mode == 1 ? t_lsView == 1 : mode == 2 ? t_lsView == 2 : vr[0] > 0;
            int r[4] = {right ? sw / 4 : 0, 0, right ? sw / 2 : sw / 4, rect[3]};
            if (r[2] > rect[2]) r[2] = rect[2];
            if (r[2] > r[0]) { InterlockedIncrement(&c_lsSet); return o_lsCtx(a, r, w, hgt, e, f, g, h); }
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {}
    return o_lsCtx(a, rect, w, hgt, e, f, g, h);
}

// Build 277 probe (Steve's 276 run, 2026-12-21: BTs in the right eye only). SCAN_HOLO_ANSWER.md section 4: SimpleGeneratedMesh
// (prepare exe+0x365f4d0) and RopeMesh (prepare exe+0x366ced0) keep a per-view table sized once at set-up and do not hide on a
// failed lookup, so one set up under one view would draw in one eye for its whole life. Read only: counts prepares per class,
// the table entry count (drawable +0x78) seen with two views, and the draw bits 23/24 of drawable +0x28 after the prepare.
// MESHPROBE line every 5 s while the classes are active. [Lab] MeshProbe (default 1, logging only).
struct MeshProbe { const char* name; const char* sig; volatile LONG calls, one, two, other, drawn; void* (__fastcall* orig)(uint8_t*, void*, void*, void*, void*, void*, void*, void*); };
static MeshProbe g_meshProbe[2] = {
    { "SimpleGeneratedMesh", "40 53 56 41 54 41 55 41 57 48 83 EC 50 48 83 79 34 00 48 8D 71 A0 4C 8B" },
    { "RopeMesh", "48 89 5C 24 18 55 56 57 41 54 41 55 41 56 41 57 48 8D AC 24 E0 FB FF FF" } };
template <int I> static void* __fastcall H_MeshPrep(uint8_t* d, void* b, void* c, void* e, void* f, void* g, void* h, void* k) {
    MeshProbe& m = g_meshProbe[I];
    void* r = m.orig(d, b, c, e, f, g, h, k);
    InterlockedIncrement(&m.calls);
    if (g_rectsFor == 2 && d) {
        __try {
            const int n = *reinterpret_cast<const int*>(d + 0x78);
            InterlockedIncrement(n == 1 ? &m.one : n == 2 ? &m.two : &m.other);
            if (*reinterpret_cast<const uint32_t*>(d + 0x28) & 0x1800000u) InterlockedIncrement(&m.drawn);
        } __except (EXCEPTION_EXECUTE_HANDLER) {}
    }
    return r;
}
static void InstallMeshProbe() {
    if (!IniInt(L"Lab", L"MeshProbe", 1)) return;
    void* hooks[2] = { reinterpret_cast<void*>(&H_MeshPrep<0>), reinterpret_cast<void*>(&H_MeshPrep<1>) };
    for (int i = 0; i < 2; ++i) {
        int n = 0;
        uint8_t* at = Scan(g_meshProbe[i].sig, &n);
        MH_STATUS st = MH_ERROR_FUNCTION_NOT_FOUND;
        if (n == 1 && at[-1] == 0xCC) { st = MH_CreateHook(at, hooks[i], reinterpret_cast<void**>(&g_meshProbe[i].orig)); if (st == MH_OK) st = MH_EnableHook(at); }
        Log("MESHPROBE %s prepare: %d matches (exe+0x%llx), hook %s", g_meshProbe[i].name, n, n == 1 ? (unsigned long long)(at - g_base) : 0ull, MH_StatusToString(st));
    }
}
static void MeshProbeReport() {
    for (auto& m : g_meshProbe) {
        const LONG c = InterlockedExchange(&m.calls, 0);
        if (!c) continue;
        Log("MESHPROBE %s: prepares %ld; with two views: table entries 1: %ld, 2: %ld, other: %ld, draw bits set after prepare %ld", m.name, c,
            InterlockedExchange(&m.one, 0), InterlockedExchange(&m.two, 0), InterlockedExchange(&m.other, 0), InterlockedExchange(&m.drawn, 0));
    }
}
static void InstallLightSamplingFix() {
    g_lsFix = IniInt(L"Fix", L"LightSamplingPerEye", 0);
    g_lsOneEye = IniInt(L"Fix", L"ParticleLightingOneEye", 1) ? 1 : 0;
    Log("LSFIX particle lighting from one eye (ParticleLightingOneEye) %d", int(g_lsOneEye));
    uint8_t* v = g_sigs[S_LSVIEW].at; uint8_t* site = g_sigs[S_LSCTX].at;
    if (!v || !site || site[0] != 0xE8) { Log("LSFIX light sampling: not found (view %p, call %p), not installed", v, site); return; }
    uint8_t* callee = Rip(site, 1, 5);
    g_lsCtxRet = site + 5;
    MH_STATUS a = MH_CreateHook(v, reinterpret_cast<void*>(&H_LsView), reinterpret_cast<void**>(&o_lsView));
    if (a == MH_OK) a = MH_EnableHook(v);
    MH_STATUS b = MH_CreateHook(callee, reinterpret_cast<void*>(&H_LsCtx), reinterpret_cast<void**>(&o_lsCtx));
    if (b == MH_OK) b = MH_EnableHook(callee);
    Log("LSFIX light sampling per eye: view exe+0x%llx %s, context set-up exe+0x%llx %s, mode %d", (unsigned long long)(v - g_base), MH_StatusToString(a),
        (unsigned long long)(callee - g_base), MH_StatusToString(b), g_lsFix);
}
// Ground per eye (HOOK_MAP 21): mHPOSReconstructScaleOffset (view constants +0x280) rebuilds a pixel's view position from
// the projection's two scale terms only, so an off-centre eye (every real headset) gets positions off sideways by
// (tanLeft + tanRight) / 2 x distance. After the game builds the block, add the projection's own off-centre terms
// (P20 / P00, P21 / P11) to the offset at +0x288 / +0x28c. Centred projections give zero, so every caller can go through.
// g_hposFix: 1 on, -1 the opposite sign (lab check), 0 off.
static volatile int g_hposFix = 0;
static int g_centredViews = 1;
static volatile LONG c_hposFixed = 0;
using FnViewConst = void*(__fastcall*)(uint8_t*, uint8_t*, uintptr_t, uintptr_t, uintptr_t, uintptr_t, uintptr_t, uintptr_t);
static FnViewConst o_viewConst;
static void* __fastcall H_ViewConst(uint8_t* out, uint8_t* cam, uintptr_t a, uintptr_t b, uintptr_t c, uintptr_t d, uintptr_t e, uintptr_t f) {
    void* r = o_viewConst(out, cam, a, b, c, d, e, f);
    const int sgn = g_hposFix;
    if (sgn && out) {
        __try {
            const float* P = reinterpret_cast<const float*>(out + 0x40);
            const float cx = std::fabs(P[2]) > 1e-6f ? P[2] : P[8];
            const float cy = std::fabs(P[6]) > 1e-6f ? P[6] : P[9];
            if (P[0] != 0.0f && P[5] != 0.0f && (std::fabs(cx) > 1e-6f || std::fabs(cy) > 1e-6f)) {
                float* hp = reinterpret_cast<float*>(out + 0x280);
                const float dx = sgn * cx / P[0], dy = sgn * cy / P[5];
                static volatile LONG logged = 0;
                if (InterlockedIncrement(&logged) <= 4)
                    Log("FIX view position offset: P00 %.4f P11 %.4f, P[2] %.4f P[8] %.4f, P[6] %.4f P[9] %.4f; scale/offset %.5f %.5f %.5f %.5f; adding %.5f %.5f (eye tangents L %.3f..%.3f R %.3f..%.3f at near %.3f)",
                        P[0], P[5], P[2], P[8], P[6], P[9], hp[0], hp[1], hp[2], hp[3], dx, dy,
                        g_lastEdges[0][2], g_lastEdges[0][3], g_lastEdges[1][2], g_lastEdges[1][3], 0.0f);
                hp[2] += dx;
                hp[3] += dy;
                InterlockedIncrement(&c_hposFixed);
            }
        } __except (EXCEPTION_EXECUTE_HANDLER) {}
    }
    return r;
}
// Per-view constants upload (SCAN_MARKERS_ANSWER.md, 2026-11-29): the CPU keeps mViewport (+0x230) as {left, top, right,
// bottom}, but the shaders read .zw as the view's width and height. For the right-half view that doubles the width, which
// thins every screen-space size in x (the scanner's X marks broke into dots). Fix on the GPU copy only: .z -= .x, .w -= .y.
// A no-op for any rectangle at (0, 0).
using FnViewCb = void(__fastcall*)(const uint8_t*, void*);
static FnViewCb o_viewCb;
static volatile int g_vpSizeFix = 1;
static volatile LONG c_viewCbFixed = 0;
static void __fastcall H_ViewCb(const uint8_t* blk, void* ctx) {
    if (!g_vpSizeFix || !blk) return o_viewCb(blk, ctx);
    const float* v = reinterpret_cast<const float*>(blk + 0x230);
    if (v[0] == 0.0f && v[1] == 0.0f) return o_viewCb(blk, ctx);
    alignas(64) uint8_t t[0x340];
    memcpy(t, blk, sizeof t);
    float* vp = reinterpret_cast<float*>(t + 0x230);
    vp[2] -= vp[0];
    vp[3] -= vp[1];
    InterlockedIncrement(&c_viewCbFixed);
    o_viewCb(t, ctx);
}
// Sam's face (HOOK_MAP 13.1 item 4): a G-buffer pass took the viewport's right edge as its width, wrong for the right-half view.
static void SetFaceFix(bool on) {
    uint8_t* at = g_sigs[S_GEOMW].at;
    static const uint8_t orig[8] = {0x8B, 0x40, 0x08, 0x99, 0x2B, 0xC2, 0xD1, 0xF8}, fix[8] = {0x8B, 0x50, 0x08, 0x2B, 0x10, 0xD1, 0xFA, 0x92};
    if (PatchCode(at, on ? orig : fix, on ? fix : orig, 8, "projection params width")) Log("FIX G-buffer pass width %s", on ? "= right - left (both eyes)" : "= right edge (the game's own)");
}

// Clouds (HOOK_MAP 13.4): the game draws one cloud picture, half the two-eye target, with one camera, and both eyes sample it
// at whole-target UV. The fix runs the cloud renderer once per view, each run drawing only into that view's part.
static int g_cloudPass = -1;          // view being drawn (cloud renderer hook), -1 outside
static int g_cloudX = 0, g_cloudW = 0, g_cloudSetW = 0, g_cloudSetH = 0;
static float g_cloudUv[4];
static uint8_t g_cloudHist[2][0x80];
static bool g_cloudHistValid[2];
static volatile int g_cloudProbe = 0;  // lab: log which renderer fields each per-view cloud upsample changes
static uint8_t* g_retMarch = nullptr, *g_retResolve = nullptr, *g_retCopy = nullptr, *g_retPixRect = nullptr, *g_retPixRect0 = nullptr;
static volatile LONG c_cloudRuns = 0, c_cloudDraws = 0, c_cloudRects = 0;
using FnClouds = void*(__fastcall*)(uint8_t*);
static FnClouds o_cloudJob;
static void* __fastcall H_CloudJob(uint8_t* job) { g_cloudJob = job; return o_cloudJob(job); }
using FnCloudRender = void*(__fastcall*)(uint8_t*, void*, uint8_t*, float, uintptr_t, void*, void*, void*);
static FnCloudRender o_cloudRender;
static void* __fastcall H_CloudRender(uint8_t* r, void* ctx, uint8_t* view, float a4, uintptr_t a5, void* a6, void* a7, void* a8) {
    if (!g_cloudFix || g_rectsFor != 2 || !g_cloudJob || g_renderW <= 0) {
        if (g_cloudCs && g_rectsFor == 2 && !(g_cloudReuse & 1)) return o_cloudRender(r, ctx, view, a4, a5 & ~uintptr_t(0xff), a6, a7, a8);
        return o_cloudRender(r, ctx, view, a4, a5, a6, a7, a8);
    }
    void* ret = nullptr;
    g_cloudSetW = *reinterpret_cast<int32_t*>(r + 0x268);
    g_cloudSetH = *reinterpret_cast<int32_t*>(r + 0x26c);
    const int views = g_cloudFix == 1 ? 1 : 2;
    // The views' rectangles are in the scene's own pixels: with DLSS (or any upscaler) that is the smaller render size,
    // not g_renderW (the upscaled picture). Map them over the widest right edge of the two views (build 40).
    int span = 0;
    for (int k = 0; k < 2; ++k) {
        uint8_t* v = *reinterpret_cast<uint8_t**>(g_cloudJob + 0x50 + 8 * k);
        if (v) span = std::max(span, reinterpret_cast<const int32_t*>(v + 0x1f0)[2]);
    }
    if (span <= 0) span = g_renderW;
    static int loggedSpan = 0;
    if (span != loggedSpan) { loggedSpan = span; Log("CLOUDS per-view upsample: view rectangles span %d px (picture %d), cloud set %dx%d", span, g_renderW, g_cloudSetW, g_cloudSetH); }
    for (int k = 0; k < views; ++k) {
        uint8_t* v = *reinterpret_cast<uint8_t**>(g_cloudJob + 0x50 + 8 * k);
        if (!v) continue;
        const int32_t* rc = reinterpret_cast<const int32_t*>(v + 0x1f0);
        g_cloudX = int(int64_t(rc[0]) * g_cloudSetW / span);
        g_cloudW = int(int64_t(rc[2] - rc[0]) * g_cloudSetW / span);
        g_cloudUv[0] = float(g_cloudX) / g_cloudSetW; g_cloudUv[1] = 0; g_cloudUv[2] = float(g_cloudX + g_cloudW) / g_cloudSetW; g_cloudUv[3] = 1;
        if (g_cloudHistValid[k]) memcpy(r + 0x620, g_cloudHist[k], 0x80);
        g_cloudPass = k;
        // Modes 1 and 2: no frame-to-frame reuse. Mode 3: the game's reuse per eye (each view its own history, the reprojection
        // matrix mapped into the view's half by CloudReprojStub).
        static uint8_t before[0x700];
        const bool probe = g_cloudProbe > 0;
        if (probe) memcpy(before, r, sizeof before);
        ret = o_cloudRender(r, ctx, v, a4, g_cloudFix == 3 && g_cloudHistValid[k] ? a5 : (a5 & ~uintptr_t(0xff)), a6, a7, a8);
        if (probe) {
            --g_cloudProbe;
            char line[1400]; int n = snprintf(line, sizeof line, "CLOUDPROBE view %d a5 %llx valid %d changed:", k, (unsigned long long)a5, int(g_cloudHistValid[k]));
            for (int o = 0; o < 0x700 && n < 1300; o += 4)
                if (memcmp(before + o, r + o, 4)) n += snprintf(line + n, sizeof line - n, " +%x %x>%x", o, *reinterpret_cast<uint32_t*>(before + o), *reinterpret_cast<uint32_t*>(r + o));
            Log("%s", line);
        }
        g_cloudPass = -1;
        memcpy(g_cloudHist[k], r + 0x620, 0x80);
        g_cloudHistValid[k] = true;
        InterlockedIncrement(&c_cloudRuns);
    }
    return ret;
}
// The upsample's ReprojectionMatrix (HOOK_MAP 13.2, cloud_reproj_matrix_set): maps a pixel to last frame's position over the
// whole texture. Per eye it must land in that eye's half. g_cloudReprojForm: 1 clip x, rows; 2 clip x, columns; 3 uv, rows;
// 4 uv, columns; 0 untouched.
static volatile int g_cloudReprojForm = 1;
static int32_t g_cloudReprojSlot = 0;
static volatile LONG c_cloudReproj = 0;
static void* __fastcall CloudReprojStub(void* prog, void* h, float* m, uintptr_t n, uintptr_t five) {
    const int f = g_cloudReprojForm;
    if (g_cloudFix == 3 && g_cloudPass >= 0 && f >= 1 && f <= 4 && g_cloudSetW > 0 && m) {
        const float a = float(g_cloudW) / g_cloudSetW;
        const float b = (f <= 2) ? (2.0f * g_cloudX + g_cloudW) / g_cloudSetW - 1.0f : float(g_cloudX) / g_cloudSetW;
        if (f == 1 || f == 3) { for (int k = 0; k < 4; ++k) m[k] = a * m[k] + b * m[12 + k]; }      // row 0 = a row 0 + b row 3
        else { for (int k = 0; k < 4; ++k) m[4 * k] = a * m[4 * k] + b * m[4 * k + 3]; }             // column 0 = a column 0 + b column 3
        InterlockedIncrement(&c_cloudReproj);
    }
    return reinterpret_cast<FnShaftSet>((*reinterpret_cast<void***>(prog))[g_cloudReprojSlot / 8])(prog, h, m, n, five);
}
using FnRectDraw = void*(__fastcall*)(void*, int, int, int, int, const float*, void*, void*);
static FnRectDraw o_rectDraw;
static void* __fastcall H_RectDraw(void* ctx, int x, int y, int w, int h, const float* uv, void* a7, void* a8) {
    if (g_cloudPass >= 0) {
        uint8_t* ret = static_cast<uint8_t*>(_ReturnAddress());
        if (ret == g_retMarch || ret == g_retResolve || ret == g_retCopy) {
            InterlockedIncrement(&c_cloudDraws);
            return o_rectDraw(ctx, g_cloudX, y, g_cloudW, h, g_cloudUv, a7, a8);
        }
    }
    return o_rectDraw(ctx, x, y, w, h, uv, a7, a8);
}
using FnPix2View = void*(__fastcall*)(void*, int32_t*, void*, void*, uintptr_t, void*, void*, void*);
static FnPix2View o_pix2view;
static void* __fastcall H_Pix2View(void* out, int32_t* rect, void* size, void* proj, uintptr_t flag, void* a6, void* a7, void* a8) {
    if (g_cloudPass >= 0) {
        uint8_t* ret = static_cast<uint8_t*>(_ReturnAddress());
        if (ret == g_retPixRect || ret == g_retPixRect0) {
            InterlockedIncrement(&c_cloudRects);
            int32_t rc[4] = {g_cloudX, 0, g_cloudX + g_cloudW, g_cloudSetH};
            return o_pix2view(out, rc, size, proj, flag, a6, a7, a8);
        }
    }
    return o_pix2view(out, rect, size, proj, flag, a6, a7, a8);
}

// The real cloud ray march (HOOK_MAP 14): a compute pass over the whole low resolution cloud texture, run once per frame with
// view 0's camera. The fix runs it with view 1 over the whole texture, then with view 0 over the left half only.
using FnCloudCs = void*(__fastcall*)(uint8_t*, void*, uint8_t*, void*, uintptr_t, uintptr_t, uintptr_t, uintptr_t, uintptr_t, uintptr_t, uintptr_t, uintptr_t, uintptr_t, uint8_t*);
static FnCloudCs o_cloudCs;
static volatile int g_halfDispatch = 0;
static uint8_t* g_retCloudDispatch = nullptr;
static volatile LONG c_cloudCsRuns = 0, c_cloudCsHalf = 0, c_cloudCsNoView = 0;
static int g_viewMember = -1;  // which member of the deferred renderer's view entries the cloud job passes (8 or 16)
static uint8_t* CloudView1(uint8_t* view0) {
    __try {
        uint8_t* rs = g_pRenderSystem ? *g_pRenderSystem : nullptr;
        uint8_t* pipe = rs ? *reinterpret_cast<uint8_t**>(*reinterpret_cast<uint8_t**>(rs + 0xe8) + 0x10) : nullptr;
        if (!pipe || *reinterpret_cast<int32_t*>(pipe + 0x110a8) < 2) return nullptr;
        uint8_t* arr = *reinterpret_cast<uint8_t**>(pipe + 0x110a0);
        static int dumped = 0;
        if (dumped < 3) {
            ++dumped;
            const uint64_t* q = reinterpret_cast<const uint64_t*>(arr);
            Log("FIX cloud march views: game passes %p; deferred entries %llx %llx %llx | %llx %llx %llx; clouds job %p %p", view0, q[0], q[1], q[2], q[3], q[4], q[5],
                g_cloudJob ? *reinterpret_cast<void**>(g_cloudJob + 0x50) : nullptr, g_cloudJob ? *reinterpret_cast<void**>(g_cloudJob + 0x58) : nullptr);
        }
        if (g_cloudJob && *reinterpret_cast<uint8_t**>(g_cloudJob + 0x50) == view0) return *reinterpret_cast<uint8_t**>(g_cloudJob + 0x58);
        if (g_viewMember < 0) {
            for (int m = 0; m < 0x18; m += 8)
                if (*reinterpret_cast<uint8_t**>(arr + m) == view0) { g_viewMember = m; Log("FIX cloud march: view entries member +0x%x is the view the game passes", m); }
            if (g_viewMember < 0) return nullptr;
        }
        if (*reinterpret_cast<uint8_t**>(arr + g_viewMember) != view0) return nullptr;
        return *reinterpret_cast<uint8_t**>(arr + 0x18 + g_viewMember);
    } __except (EXCEPTION_EXECUTE_HANDLER) { return nullptr; }
}
static void* __fastcall H_CloudCs(uint8_t* r, void* ctx, uint8_t* view, void* a4, uintptr_t s5, uintptr_t s6, uintptr_t s7, uintptr_t s8, uintptr_t s9, uintptr_t s10,
                                  uintptr_t s11, uintptr_t s12, uintptr_t s13, uint8_t* reproj) {
    Seq('K', 0);
    if (!g_cloudCs || g_rectsFor != 2) return o_cloudCs(r, ctx, view, a4, s5, s6, s7, s8, s9, s10, s11, s12, s13, reproj);
    uint8_t* v1 = CloudView1(view);
    if (!v1) { InterlockedIncrement(&c_cloudCsNoView); return o_cloudCs(r, ctx, view, a4, s5, s6, s7, s8, s9, s10, s11, s12, s13, reproj); }
    // First test without frame-to-frame reuse (one camera's history over the whole texture).
    uint8_t keep = 0;
    if (reproj && !(g_cloudReuse & 2) && g_cloudFix != 3) { keep = reproj[0x20]; reproj[0x20] = 0; } else if (reproj) keep = reproj[0x20];
    void* ret = o_cloudCs(r, ctx, v1, a4, s5, s6, s7, s8, s9, s10, s11, s12, s13, reproj);
    InterlockedIncrement(&c_cloudCsRuns);
    if (g_cloudCs == 1) {
        g_halfDispatch = 1;
        ret = o_cloudCs(r, ctx, view, a4, s5, s6, s7, s8, s9, s10, s11, s12, s13, reproj);
        g_halfDispatch = 0;
    }
    if (reproj) reproj[0x20] = keep;
    return ret;
}
using FnDispatchCall = void*(__fastcall*)(void*, uint32_t, uint32_t, uint32_t, uintptr_t, uintptr_t, uintptr_t, uintptr_t);
static FnDispatchCall o_engineDispatch;
static volatile int g_inscatterHalf = 0;
static uint8_t* g_retInscatterDispatch = nullptr;
static volatile LONG c_inscatterHalf = 0;
static void* __fastcall H_EngineDispatch(void* ctx, uint32_t x, uint32_t y, uint32_t z, uintptr_t a5, uintptr_t a6, uintptr_t a7, uintptr_t a8) {
    if (g_inscatterHalf && static_cast<uint8_t*>(_ReturnAddress()) == g_retInscatterDispatch) {
        InterlockedIncrement(&c_inscatterHalf);
        x = (x + 1) / 2;
    }
    if (g_halfDispatch && static_cast<uint8_t*>(_ReturnAddress()) == g_retCloudDispatch) {
        InterlockedIncrement(&c_cloudCsHalf);
        x = (x + 1) / 2;
    }
    return o_engineDispatch(ctx, x, y, z, a5, a6, a7, a8);
}
// Sky inscatter (HOOK_MAP 16.8): a compute over its whole texture with view 0's rays, once per frame. Same recipe as the cloud
// march: view 1 over the whole texture, then view 0 over the left half. g_inscatterFix: 0 off, 1 both views, 2 view 1 only (lab).
using FnInscatter = void*(__fastcall*)(uint8_t*, uint8_t*);
static FnInscatter o_inscatter;
static volatile int g_inscatterFix = 1;
static volatile LONG c_inscatterRuns = 0;
static void* __fastcall H_Inscatter(uint8_t* obj, uint8_t* block) {
    Seq('I', 0);
    if (!g_inscatterFix || g_rectsFor != 2 || !obj || !block) return o_inscatter(obj, block);
    static volatile LONG logged = 0;
    if (InterlockedIncrement(&logged) <= 1) {
        __try {
            const int idx = *reinterpret_cast<int*>(g_base + 0x6d098e8);
            uint8_t* tex = *reinterpret_cast<uint8_t**>(obj + 0x20 + 8 * idx);
            Log("FIX sky inscatter: object byte +9 = %u, output texture %p, +0x34 = %u x %u (index %d)", obj[9], tex,
                tex ? reinterpret_cast<uint16_t*>(tex + 0x34)[0] : 0, tex ? reinterpret_cast<uint16_t*>(tex + 0x34)[1] : 0, idx);
        } __except (EXCEPTION_EXECUTE_HANDLER) { Log("FIX sky inscatter: object byte +9 = %u (texture read failed)", obj[9]); }
    }
    uint8_t** pv = reinterpret_cast<uint8_t**>(block + 8);
    uint8_t* v0 = *pv;
    uint8_t* v1 = CloudView1(v0);
    if (!v1) return o_inscatter(obj, block);
    *pv = v1;
    void* ret = o_inscatter(obj, block);
    InterlockedIncrement(&c_inscatterRuns);
    *pv = v0;
    if (g_inscatterFix == 1) {
        g_inscatterHalf = 1;
        ret = o_inscatter(obj, block);
        g_inscatterHalf = 0;
    }
    return ret;
}
static uint8_t* g_pLcCompute = nullptr;
// Sam's face (HOOK_MAP 14.8): the occlusion depth capture is built for a buffer starting at x = 0, so in the right-half view it
// culls his face mesh (the sky shows through). Occlusion culling off while two views run brought the face back on RigB at no
// measured GPU cost in the open (2026-11-24). The switch is a byte read only by the occlusion scheduler.
static uint8_t* g_pOcclusionOn = nullptr;
static int g_occlusionOffWanted = 1;
static void OcclusionForViews(bool stereo) {
    if (!g_pOcclusionOn || !g_occlusionOffWanted) return;
    const uint8_t want = stereo ? 0 : 1;
    if (*g_pOcclusionOn != want) {
        *g_pOcclusionOn = want;
        Log("FIX occlusion culling %s", want ? "on (one view)" : "off while two views run (Sam's face in the right eye)");
    }
}  // light compose compute path byte (HOOK_MAP 14.3, face lead)

static void SetMainMask(bool on) {
    if (!g_cullMaskImm) return;
    DWORD old;
    if (VirtualProtect(g_cullMaskImm, 4, PAGE_EXECUTE_READWRITE, &old)) {
        *g_cullMaskImm = on ? 0xed0830u : 0xec8830u;
        VirtualProtect(g_cullMaskImm, 4, old, &old);
        FlushInstructionCache(GetCurrentProcess(), g_cullMaskImm, 4);
        Log("CULL view 0 object mask %#x (%s)", *g_cullMaskImm, on ? "the main view's" : "the side view's, as the game has it");
    }
}

// The engine's "out of scratch memory" fatal error (exe+0x1950640, found 2026-11-20 from the crash at exe+0x19506f3): called by the
// fixed scratch allocator (exe+0x1963090) when an allocation does not fit. Logged with the allocator's fields before the game stops.
using FnScratchFatal = void*(__fastcall*)(uint8_t*, uint8_t, uint32_t, uint32_t, uint32_t);
static FnScratchFatal o_scratchFatal;
static void* __fastcall H_ScratchFatal(uint8_t* a, uint8_t usage, uint32_t size, uint32_t align, uint32_t capacity) {
    __try {
        Log("SCRATCH out of memory: allocator %p (exe+0x%llx if static), usage %u, asked %u bytes align %u, capacity %u (+0x140 %u), used +0xc0 %u, base %p, +0x84 %u, "
            "growable +0x148 %p, caller exe+0x%llx",
            a, (unsigned long long)(a - g_base), usage, size, align, capacity, *reinterpret_cast<uint32_t*>(a + 0x140), *reinterpret_cast<uint32_t*>(a + 0xc0), *reinterpret_cast<void**>(a),
            *reinterpret_cast<uint32_t*>(a + 0x84), *reinterpret_cast<void**>(a + 0x148), (unsigned long long)(static_cast<uint8_t*>(_ReturnAddress()) - g_base));
        for (int i = 0; i < 0x160; i += 0x20) {
            const uint32_t* q = reinterpret_cast<const uint32_t*>(a + i);
            Log("SCRATCH +%03x: %08x %08x %08x %08x %08x %08x %08x %08x", i, q[0], q[1], q[2], q[3], q[4], q[5], q[6], q[7]);
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) { Log("SCRATCH out of memory (allocator unreadable)"); }
    return o_scratchFatal(a, usage, size, align, capacity);
}

// Highest use of the device's frame scratch block (device +0x9c0) per frame, read just before the engine empties it (HOOK_MAP 11).
using FnScratchReset = void*(__fastcall*)(uint8_t*);
static FnScratchReset o_scratchReset;
static std::atomic<uint32_t> g_scratchPeak{0};
static uint32_t g_scratchCap = 0;
// Held game menu (Issue 3): Steve's delivery terminal menu (build 57 log, 2026-11-30 18:41) kept two views but the game
// stopped drawing the 3D scene under it: frame scratch use fell from about 95 MB to 6.8 MB, GPU from 8 to 1.6 ms, and two
// snapshots 12 s apart were byte-identical. A frame with two views and scratch use under g_heldMenuMb counts as "held".
static std::atomic<uint32_t> g_scratchLast{0};
static std::atomic<uint64_t> g_scratchResets{0};
static std::atomic<uint32_t> g_heldMenuMb{30};
static volatile int g_heldLayout = 1;     // [Fix] HeldMenuLayout (build 272), see LayoutUpdate
static volatile int g_heldLayoutPct = 40;  // [Fix] HeldMenuLayoutPct
static volatile int g_heldLayoutSlow = 1;  // [Fix] HeldMenuLayoutSlow (build 285), see LayoutUpdate
static int g_heldMenuFix = 1;                       // [Fix] HeldMenuHold
// Held game menu, whole UI (Issue 3, build 112): Steve's delivery terminal (build 111 snapshot DSVR_20261203_163515_ui) is laid
// out on one 16:9 canvas stretched over the WHOLE two-eye UI target, not once per eye like the HUD: the left half showed only
// the menu's left part ("Deliver R..." cut at the eye edge). While held, the whole target goes to the panel. [Fix] HeldMenuWholeUi.
static volatile int g_heldMenuMargin = 0;            // [Fix] HeldMenuMargin, thousandths of the UI width cut off each side
static std::atomic<uint64_t> g_lastDrawnSerial{0};   // pose serial of the last frame that drew the scene
// Held picture from one view (build 194, Steve's Quest 3 run of build 159, 2026-12-13): in Rebuilt Stereo the game draws one view
// per tick in the left half. When a menu opens (the Act 1 start menu with Sam's hands), the game stops drawing the 3D scene and
// keeps its last picture, and soon after stops DLSS, so the mod drops to two views. The kept picture then has the menu camera
// (Sam's hands) in the left half only; the right half still holds an old frame from the last two-view tick (third person, another
// direction). Sent as two eyes, the right eye showed that old frame. Now, while the scene is not drawn and the last drawn frame had
// one view, both eyes get the left half (the same picture, no wrong camera). [Fix] HeldOneViewMono (default 1), lab heldmono.
// "Not drawn": frame scratch under 15 MB (Steve's log: held menu 3.9 to 7.3 MB; one-view play about 44 MB on RigB).
static std::atomic<int> g_lastDrawnViews{0};          // views (g_rectsFor) when the scene was last really drawn
static volatile int g_heldOneViewMono = 1;
static std::atomic<uint32_t> g_heldOneViewMb{15};      // [Fix] HeldOneViewMB: under this frame scratch the scene counts as not drawn
// Start-up logos. [VR] SkipIntroLogos: 0 = as the game does, 1 = logos shown, A (or Enter / Space) ends the current logo
// (default, build 170, Steve 2026-12-05), 2 = skip them all (build 113).
static int g_introMode = 1;
// Mode 2 (build 113, Steve 2026-12-03; idea and offsets from Lyall's DeathStrandingDCFix, MIT): on the first state set, jump
// from state 1 to state 6 and cut every logo's show time to 0.01 s.
using FnIntroState = void(__fastcall*)(uint8_t*, uint32_t);
static FnIntroState o_introState;
static bool g_introSkipped = false;
static void __fastcall H_IntroState(uint8_t* seq, uint32_t state) {
    if (seq && !g_introSkipped) {
        g_introSkipped = true;
        if ((state & 0xFF) == 0x01) state = (state & ~0xFFu) | 0x06u;
        for (int i = 0; i < 4; ++i) *reinterpret_cast<float*>(seq + 0xE8 + 4 * i) = 0.01f;
        Log("INTRO start-up logos skipped (state %u)", state & 0xFF);
    }
    o_introState(seq, state);
}
// Mode 1 (build 170): the menu thread only raises a request; the logo tick (game thread) takes it and sets the elapsed time of
// the current logo to its show time, so the game's own tick pushes its fade screen and goes on to the next logo as usual. The
// write happens inside the game's own tick, so it cannot race the tick's read-add-write of +0xF8. No sequence pointer is kept:
// the tick gets it in rcx every call, so nothing can be written after the sequence is freed.
using FnIntroTick = uintptr_t(__fastcall*)(uint8_t*, float);
static FnIntroTick o_introTick;
static volatile LONG g_introSkipAsk = 0;             // 0 none, 1 pad A, 2 key, 3 lab
static std::atomic<ULONGLONG> g_introTickAt{0};      // GetTickCount64 of the last logo tick
static std::atomic<int> g_introState{-1};
static uintptr_t __fastcall H_IntroTick(uint8_t* seq, float dt) {
    if (seq) {
        const int st = seq[0xA0];
        if (st != g_introState.load()) Log("INTRO logo state %d (next %d)", st, seq[0xA1]);
        g_introState = st;
        g_introTickAt = GetTickCount64();
        const LONG ask = InterlockedExchange(&g_introSkipAsk, 0);
        if (ask) {
            static const char* kBy[] = {"", "A", "key", "lab"};
            const int idx = st == 3 ? 0 : st == 5 ? 1 : st == 6 ? 2 : st == 7 ? 3 : -1;
            if (idx >= 0) {
                float* elapsed = reinterpret_cast<float*>(seq + 0xF8);
                const float show = *reinterpret_cast<float*>(seq + 0xE8 + 4 * idx);
                if (*elapsed < show) {
                    Log("INTRO logo skipped by %s (state %d -> next, %.2f of %.2f s shown)", kBy[ask & 3], st, *elapsed, show);
                    *elapsed = show;
                } else Log("INTRO press by %s in state %d: logo already ending (%.2f of %.2f s)", kBy[ask & 3], st, *elapsed, show);
            } else Log("INTRO press by %s in state %d: no show timer there (%s), left alone", kBy[ask & 3], st, st == 4 ? "screen with play/stop, maybe a movie" : "between logos");
        }
    }
    return o_introTick(seq, dt);
}
static bool IntroLive(ULONGLONG now) { const ULONGLONG at = g_introTickAt.load(); return at && now - at < 500; }
// Upload pools (build 265, Steve's RigA crash 2026-12-20 on build 253): the device's per-frame GPU upload pools at device +0x5b8940
// (two frame halves 0xb80 apart, kinds 0..2 at 0x1c0 apart; +0xc0 used, +0x140 capacity). Kind 0 is 124 MB and filled up with two
// views at a heavy spot (Main thread, exe+0x1964080 -> fixed scratch exe+0x1963090 -> game's fatal exe+0x1950640). Highest use per 5 s.
static std::atomic<uint32_t> g_upPeak[3]{};
static uint32_t g_upCap[3]{};
static void UploadPoolSample(uint8_t* dev) {
    for (int k = 0; k < 3; ++k)
        for (int h = 0; h < 2; ++h) {
            uint8_t* pool = dev + 0x5b8940 + h * 0xb80 + k * 0x1c0;
            const uint32_t used = *reinterpret_cast<uint32_t*>(pool + 0xc0);
            g_upCap[k] = *reinterpret_cast<uint32_t*>(pool + 0x140);
            uint32_t o = g_upPeak[k].load();
            while (used > o && !g_upPeak[k].compare_exchange_weak(o, used)) {}
        }
}

static void* __fastcall H_ScratchReset(uint8_t* a) {
    uint8_t* dev = g_pDevice ? *g_pDevice : nullptr;
    if (dev && a == dev + 0x9c0) {
        __try { UploadPoolSample(dev); } __except (EXCEPTION_EXECUTE_HANDLER) {}
        const uint32_t used = *reinterpret_cast<uint32_t*>(a + 0xc0);
        g_scratchCap = *reinterpret_cast<uint32_t*>(a + 0x140);
        uint32_t o = g_scratchPeak.load();
        while (used > o && !g_scratchPeak.compare_exchange_weak(o, used)) {}
        g_scratchLast = used;
        ++g_scratchResets;
        g_bcFrame.fetch_add(1, std::memory_order_relaxed);
        if (used >= g_heldMenuMb.load() * 1048576u) { g_lastDrawnSerial = g_poseSerial; g_lastDrawnViews = g_rectsFor; }
    }
    return o_scratchReset(a);
}

static void PerFrameGame();
// Two views only while the game plays: a save loading with two views on crashed in the renderer's workers (RigB, build 12,
// three times, exe+0x19506f3 and exe+0x19c00f0). The game's pause count above 0 (loading, pause menu) goes back to one view.
static double g_playSince = 0;
static bool StereoAllowed() {
    if (!g_module) return false;
    const int32_t pause = *reinterpret_cast<int32_t*>(g_module + 0x20) - (g_freeze ? 1 : 0);
    const double now = Now();
    if (pause > 0) { g_playSince = 0; return false; }
    // Build 248 (Steve, build 247, 2026-12-13): story movies play while the game is unpaused, so the game drew two views under
    // them (build 243 log: the whole rebirth movie sq_cs00_s00600 and part of sq_cs00_s00500). The flat screen shows the game's
    // own picture, which then held the two-view frame: the short "throat and baby" clip in each half, out of step, and the
    // subtitles of the movie after it twice. One view while a full-size movie is open ([Fix] MovieOneView, default 1).
    if (g_movieOneView && MovieOnScreen()) { g_playSince = 0; return false; }
    if (g_playSince == 0) g_playSince = now;
    // Build 196 (Steve, build 243, 2026-12-13): right after a movie the game unpauses for about 3 s between story parts (after the
    // rebirth movie sq_cs00_s00600: pause 0 from 11:11:00.7 to 11:11:03.7 in his log), so after 2 s the eyes got one second of
    // two-view 3D between flat screens, seen as a short clip "in each eye separately". Within 30 s of a movie closing, play must
    // last 4 s before two views come back. [Fix] AfterMovieStereoMs (default 4000, 2000 = as before).
    const double need = MovieClosedAgo() < 30.0 ? std::max(2.0, g_afterMovieMs / 1000.0) : 2.0;
    return now - g_playSince > need;
}
// Builds the frame's views. Here: the head pose for this tick, the two rectangles, the view mode fix.
static uint8_t* g_lastMgr = nullptr;
// Doubled subtitles (build 197 lab probe, Steve's build 243 report): with two views the game draws per-view UI (HUD, subtitles)
// once in each half of the UI target, and full-screen menus once over the whole target. While a 2D screen is held the panel
// shows the whole target, so a subtitle shows twice (build 159 Codec snapshot 203934: two identical copies 1684 px apart).
// Probe: lab `heldrectsui 1`: while HELDMENU is on, the viewport's rectangle list is one whole-target rectangle during the UI
// pass only (MenuModule::Render), put back right after. If the game lays per-view UI from that list, the subtitle comes once,
// centred. Off by default; nothing changes unless turned on. Logs HELDUI.
static volatile int g_heldRectsUi = 0;
static std::atomic<DWORD> g_gvuTid{0};
using FnMenuRender = void*(__fastcall*)(void*, void*, void*, void*, void*, void*, void*, void*);
static FnMenuRender o_menuRender;
static volatile LONG c_menuRender = 0, c_menuSwapped = 0;
static void* __fastcall H_MenuRender(void* a, void* b, void* c, void* d, void* e, void* f, void* g, void* h) {
    const LONG n = InterlockedIncrement(&c_menuRender);
    if (n == 1) Log("HELDUI menu render on thread %lu (view build thread %lu)", GetCurrentThreadId(), g_gvuTid.load());
    uint8_t* mgr = g_lastMgr;
    if (!g_heldRectsUi || !g_heldMenuOn || !mgr) return o_menuRender(a, b, c, d, e, f, g, h);
    int32_t* pCount = nullptr;
    uint8_t* arr = nullptr;
    int32_t saved[4] = {}, savedCount = 0;
    __try {
        const int32_t nvp = *reinterpret_cast<int32_t*>(mgr + 0x88);
        uint8_t* vp0 = nvp > 0 ? **reinterpret_cast<uint8_t***>(mgr + 0x90) : nullptr;
        if (vp0) {
            pCount = reinterpret_cast<int32_t*>(vp0 + 0x5f8);
            arr = *reinterpret_cast<uint8_t**>(vp0 + 0x600);
            savedCount = *pCount;
            if (arr && savedCount == 2) {
                int32_t* r0 = reinterpret_cast<int32_t*>(arr);
                const int32_t* r1 = reinterpret_cast<int32_t*>(arr + 0x30);
                memcpy(saved, r0, 16);
                r0[0] = std::min(r0[0], r1[0]); r0[2] = std::max(r0[2], r1[2]);
                *pCount = 1;
                if (InterlockedIncrement(&c_menuSwapped) <= 3) Log("HELDUI UI pass with one rectangle %d,%d..%d,%d (was 2)", r0[0], r0[1], r0[2], r0[3]);
            } else pCount = nullptr;
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) { pCount = nullptr; }
    void* r = o_menuRender(a, b, c, d, e, f, g, h);
    if (pCount) { memcpy(arr, saved, 16); *pCount = savedCount; }
    return r;
}
// ---------------------------------------------------------------- lab frame trace (build 130, cutscene judder hunt)
// Events from the game and Present threads in one ring: G = view build done (pose serial, game clock, camera), L = the mod's cap
// done (work and wait), F = final composite queued (serial), P = frame handed to the XR slots (serial). Headset side: XrTrace*.
struct GameTraceRec { char type; uint8_t cap60; int16_t pause; float scale; uint64_t t, serial; double clock, cam[3]; float fwd[3]; uint32_t a, b; int64_t pred; double clock2; double scam[3]; float sfwd[3]; };
static GameTraceRec* g_gtr = nullptr;
static volatile LONG g_gtrN = 0, g_gtrMax = 0;
static void GTrace(char type, uint64_t serial, uint32_t a = 0, uint32_t b = 0, bool cam = false) {
    if (g_gtrN >= g_gtrMax) return;
    const LONG i = InterlockedIncrement(&g_gtrN) - 1;
    if (i >= g_gtrMax || !g_gtr) return;
    GameTraceRec& r = g_gtr[i];
    r.type = type; r.t = UsNow(); r.serial = serial; r.a = a; r.b = b; r.pred = XrLastPredicted();
    r.cap60 = g_pCap60 ? *g_pCap60 : 255;
    if (g_module) {
        r.clock = *reinterpret_cast<double*>(g_module + 0x60 + 0x30);
        r.scale = *reinterpret_cast<float*>(g_module + 0x84);
        r.pause = int16_t(*reinterpret_cast<int32_t*>(g_module + 0x20));
        r.clock2 = *reinterpret_cast<double*>(g_module + 0xa0 + 0x30);
    }
    if (cam) { memcpy(r.cam, g_lastCam, 24); memcpy(r.fwd, g_lastFwd, 12); memcpy(r.scam, g_csOutCam, 24); memcpy(r.sfwd, g_csSmOut.f, 12); }
}
static std::wstring g_traceBase;
static void FrameTraceStart(int frames) {
    g_gtrMax = 0;
    if (!g_gtr) g_gtr = static_cast<GameTraceRec*>(calloc(80000, sizeof(GameTraceRec)));
    g_gtrN = 0;
    const int n = std::clamp(frames, 1, 20000);
    SYSTEMTIME st; GetLocalTime(&st);
    wchar_t b[64]; swprintf_s(b, L"frametrace_%02d%02d%02d", st.wHour, st.wMinute, st.wSecond);
    g_traceBase = g_dir + b;
    XrTraceStart(n);
    g_gtrMax = std::min(80000, n * 4 + 64);
    Log("TRACE started: %d headset frames, files %ls_xr.csv and _game.csv", n, g_traceBase.c_str());
}
static void FrameTraceDump() {
    const LONG n = std::min(g_gtrN, g_gtrMax);
    g_gtrMax = 0;
    const bool xr = XrTraceDump((g_traceBase + L"_xr.csv").c_str());
    FILE* f = _wfopen((g_traceBase + L"_game.csv").c_str(), L"w");
    if (f) {
        fprintf(f, "type,t,serial,clock,scale,pause,cap60,camx,camy,camz,fx,fy,fz,a,b,pred,clock2,sx,sy,sz,sfx,sfy,sfz\n");
        for (LONG i = 0; i < n; ++i) {
            const GameTraceRec& r = g_gtr[i];
            fprintf(f, "%c,%llu,%llu,%.9f,%.4f,%d,%u,%.5f,%.5f,%.5f,%.6f,%.6f,%.6f,%u,%u,%lld,%.9f,%.5f,%.5f,%.5f,%.6f,%.6f,%.6f\n", r.type ? r.type : '?', (unsigned long long)r.t, (unsigned long long)r.serial, r.clock, r.scale,
                    r.pause, r.cap60, r.cam[0], r.cam[1], r.cam[2], r.fwd[0], r.fwd[1], r.fwd[2], r.a, r.b, (long long)r.pred, r.clock2, r.scam[0], r.scam[1], r.scam[2], r.sfwd[0], r.sfwd[1], r.sfwd[2]);
        }
        fclose(f);
    }
    Log("TRACE written: %ld game events, headset file %s, base %ls", n, xr ? "ok" : "failed", g_traceBase.c_str());
}

// ---------------------------------------------------------------- lab rider probe (build 240, vehicle / elevator judder)
// Read only. `riderprobe <frames>`: one row per game_view_update (game thread): time, game clock, physics world step fields, Sam's
// entity position (Player::GetLocalPlayer(0) +0x70, Entity +0xc8 WorldTransform), Sam's parent entity (+0x70) and its pose, the
// Sequences updated since the last row (ptr, frame counter +0x37c), the entities moved by AttachToSequenceLocatorMover since the
// last row (and whether Sam is one), and the game camera (row N gets the camera the views took in that same update).
// Hooks go in on the first `riderprobe` (lazily) and only call through while no probe runs.
using FnSeqUpd = uint64_t(__fastcall*)(uint8_t*, void*);
using FnLocMover = void(__fastcall*)(uint8_t*, float);
using FnGetPlayer = uint8_t*(__fastcall*)(int);
static FnSeqUpd o_seqUpd = nullptr;
static FnLocMover o_locMover = nullptr;
static FnGetPlayer g_getPlayer = nullptr;
static uint8_t** g_pPhysWorld = nullptr;
static volatile LONG g_rpOn = 0;
static SRWLOCK g_rpLock = SRWLOCK_INIT;
struct RpSeq { uint8_t* p; int32_t frame; };
struct RpAcc { int nSeq, nLoc; RpSeq seq[8]; uint8_t* loc[8]; };
static RpAcc g_rpAcc{};
struct RiderRec {
    uint64_t t; double clock; float pRaw, pStep, pAcc, pSim, pAlpha; uint8_t pSkip, cap60, samOnLoc, nSeq, nLoc; int16_t pause;
    double sam[3]; float samR[9]; double par[3]; float parR[9]; uint64_t samEnt, parEnt;
    RpSeq seq[4]; double loc0[3]; uint64_t locEnt0;
    double cam[3], scam[3];
    double shA[3], shB[3]; float scPhase; uint8_t scRide;  // build 242: Sam's shown pose (rep +0xa0) read at this row's start (A) and at the next row's start (B); shared phase
};
static RiderRec* g_rpRec = nullptr;
static int g_rpN = 0, g_rpMax = 0;
static std::wstring g_rpPath;
static int32_t RpReadFrame(uint8_t* seq) { __try { return *reinterpret_cast<int32_t*>(seq + 0x37c); } __except (EXCEPTION_EXECUTE_HANDLER) { return -1; } }
static uint8_t* RpReadPtr(uint8_t* at) { __try { return *reinterpret_cast<uint8_t**>(at); } __except (EXCEPTION_EXECUTE_HANDLER) { return nullptr; } }
static uint64_t __fastcall H_SeqUpd(uint8_t* seq, void* info) {
    const uint64_t ret = o_seqUpd(seq, info);
    if (!g_rpOn) return ret;
    const int32_t fr = RpReadFrame(seq);
    AcquireSRWLockExclusive(&g_rpLock);
    int i = 0;
    for (; i < g_rpAcc.nSeq; ++i) if (g_rpAcc.seq[i].p == seq) { g_rpAcc.seq[i].frame = fr; break; }
    if (i == g_rpAcc.nSeq && i < 8) { g_rpAcc.seq[i] = {seq, fr}; ++g_rpAcc.nSeq; }
    ReleaseSRWLockExclusive(&g_rpLock);
    return ret;
}
static void __fastcall H_LocMover(uint8_t* mover, float dt) {
    o_locMover(mover, dt);
    if (!g_rpOn) return;
    uint8_t* ent = RpReadPtr(mover + 0x48);
    AcquireSRWLockExclusive(&g_rpLock);
    int i = 0;
    for (; i < g_rpAcc.nLoc; ++i) if (g_rpAcc.loc[i] == ent) break;
    if (i == g_rpAcc.nLoc && i < 8) { g_rpAcc.loc[i] = ent; ++g_rpAcc.nLoc; }
    ReleaseSRWLockExclusive(&g_rpLock);
}
static void RiderReadEnt(uint8_t* ent, double* pos, float* rot) {
    __try { memcpy(pos, ent + 0xc8, 24); if (rot) memcpy(rot, ent + 0xc8 + 0x18, 36); } __except (EXCEPTION_EXECUTE_HANDLER) { pos[0] = pos[1] = pos[2] = 0; }
}
static uint8_t* RpGetSam() {
    __try { uint8_t* pl = g_getPlayer ? g_getPlayer(0) : nullptr; return pl ? *reinterpret_cast<uint8_t**>(pl + 0x70) : nullptr; } __except (EXCEPTION_EXECUTE_HANDLER) { return nullptr; }
}
static void RiderProbeDump() {
    FILE* f = _wfopen(g_rpPath.c_str(), L"w");
    if (!f) { Log("RIDER probe: cannot write %ls", g_rpPath.c_str()); return; }
    fprintf(f, "t_us,clock,cap60,pause,p_raw,p_step,p_acc,p_sim,p_alpha,p_skip,sam_ent,samx,samy,samz,par_ent,parx,pary,parz,par_r0,par_r1,par_r2,par_r3,par_r4,par_r5,par_r6,par_r7,par_r8,sam_on_loc,n_loc,loc0_ent,loc0x,loc0y,loc0z,n_seq,seq0,seq0f,seq1,seq1f,seq2,seq2f,seq3,seq3f,camx,camy,camz,scamx,scamy,scamz,shax,shay,shaz,shbx,shby,shbz,sc_phase,sc_ride\n");
    for (int i = 0; i < g_rpN; ++i) {
        const RiderRec& r = g_rpRec[i];
        fprintf(f, "%llu,%.9f,%u,%d,%.7f,%.7f,%.7f,%.7f,%.6f,%u,%llx,%.5f,%.5f,%.5f,%llx,%.5f,%.5f,%.5f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%u,%u,%llx,%.5f,%.5f,%.5f,%u",
                (unsigned long long)r.t, r.clock, r.cap60, r.pause, r.pRaw, r.pStep, r.pAcc, r.pSim, r.pAlpha, r.pSkip, (unsigned long long)r.samEnt, r.sam[0], r.sam[1], r.sam[2],
                (unsigned long long)r.parEnt, r.par[0], r.par[1], r.par[2], r.parR[0], r.parR[1], r.parR[2], r.parR[3], r.parR[4], r.parR[5], r.parR[6], r.parR[7], r.parR[8],
                r.samOnLoc, r.nLoc, (unsigned long long)r.locEnt0, r.loc0[0], r.loc0[1], r.loc0[2], r.nSeq);
        for (int k = 0; k < 4; ++k) fprintf(f, ",%llx,%d", (unsigned long long)(uintptr_t)r.seq[k].p, r.seq[k].frame);
        fprintf(f, ",%.5f,%.5f,%.5f,%.5f,%.5f,%.5f", r.cam[0], r.cam[1], r.cam[2], r.scam[0], r.scam[1], r.scam[2]);
        fprintf(f, ",%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.4f,%u\n", r.shA[0], r.shA[1], r.shA[2], r.shB[0], r.shB[1], r.shB[2], r.scPhase, r.scRide);
    }
    fclose(f);
    Log("RIDER probe written: %d rows, %ls", g_rpN, g_rpPath.c_str());
}
static void RiderProbeStart(int frames) {
    if (!g_sigs[S_SEQUPD].at || !g_sigs[S_SEQLOCMOVER].at || !g_sigs[S_GETPLAYER].at || !g_sigs[S_PHYSCALL].at) { Log("RIDER probe: a signature is missing, not started"); return; }
    if (!o_seqUpd) {
        uint8_t* a = g_sigs[S_SEQUPD].at;
        uint8_t* b = g_sigs[S_SEQLOCMOVER].at;
        MH_STATUS x = MH_CreateHook(a, reinterpret_cast<void*>(&H_SeqUpd), reinterpret_cast<void**>(&o_seqUpd));
        if (x == MH_OK) x = MH_EnableHook(a);
        MH_STATUS y = MH_CreateHook(b, reinterpret_cast<void*>(&H_LocMover), reinterpret_cast<void**>(&o_locMover));
        if (y == MH_OK) y = MH_EnableHook(b);
        Log("RIDER probe hooks: sequence update %s, sequence locator mover %s", MH_StatusToString(x), MH_StatusToString(y));
        if (x != MH_OK || y != MH_OK) return;
        g_getPlayer = reinterpret_cast<FnGetPlayer>(g_sigs[S_GETPLAYER].at);
        g_pPhysWorld = reinterpret_cast<uint8_t**>(Rip(g_sigs[S_PHYSCALL].at, 3, 7));
        Log("RIDER probe: physics world global exe+0x%llx", (unsigned long long)(reinterpret_cast<uint8_t*>(g_pPhysWorld) - g_base));
    }
    if (g_rpOn) { g_rpOn = 0; Sleep(50); }
    if (!g_rpRec) g_rpRec = static_cast<RiderRec*>(calloc(20000, sizeof(RiderRec)));
    SYSTEMTIME st; GetLocalTime(&st);
    wchar_t b[64]; swprintf_s(b, L"rider_%02d%02d%02d.csv", st.wHour, st.wMinute, st.wSecond);
    g_rpPath = g_dir + b;
    g_rpN = 0;
    g_rpMax = std::clamp(frames, 1, 20000);
    AcquireSRWLockExclusive(&g_rpLock); g_rpAcc = {}; ReleaseSRWLockExclusive(&g_rpLock);
    g_rpOn = 1;
    Log("RIDER probe started: %d game frames, file %ls", g_rpMax, g_rpPath.c_str());
}
// Build 241: Sam's parent entity pose for RiderSmooth, once per game_view_update (before the views take the camera).
static void RiderParentUpdate() {
    if (!g_riderSmooth || !g_getPlayer) { g_rsValid = false; return; }
    uint8_t* sam = RpGetSam();
    uint8_t* par = sam ? RpReadPtr(sam + 0x70) : nullptr;
    bool ok = false;
    if (par) {
        __try { memcpy(g_rsParPos, par + 0xc8, 24); memcpy(g_rsParR, par + 0xc8 + 0x18, 36); ok = true; } __except (EXCEPTION_EXECUTE_HANDLER) { ok = false; }
        if (ok) for (int c = 0; c < 3; ++c) {
            const float n = g_rsParR[3 * c] * g_rsParR[3 * c] + g_rsParR[3 * c + 1] * g_rsParR[3 * c + 1] + g_rsParR[3 * c + 2] * g_rsParR[3 * c + 2];
            if (!(n > 0.98f && n < 1.02f)) ok = false;  // not a plain rotation (scaled or not set): leave the world frame
        }
    }
    const uintptr_t ent = ok ? reinterpret_cast<uintptr_t>(par) : 0;
    if (ent != g_rsParEnt) Log("RIDER smooth: %s (parent entity %llx, cutscene camera smoothing %s)", ent ? "Sam has a parent entity, smoothing in its frame" : "no parent entity, world frame",
                               (unsigned long long)ent, g_csActive ? "active" : "idle");
    g_rsParEnt = ent;
    g_rsValid = ok;
    static int s_n = 0;
    if (++s_n % 720 == 0 && (c_rsFrames || c_rsCtl)) Log("RIDER smooth frames %ld, control frames %ld, control max round-trip error %.3g", c_rsFrames, c_rsCtl, g_rsCtlMaxErr);
}
// ---------------------------------------------------------------- Build 242: [Fix] SequenceCarrySmooth (off by default, not tested live)
// Static map: re\RIDER_JUDDER_STATIC.md "Render-side smoothing". In a Sequence ride (Sam's entity has a parent chain whose top entity, the
// vehicle, moves only on the Sequence's whole 59.94 Hz frames) the vehicle, Sam and everything attached to the vehicle are shown between
// their last two Sequence poses at the same phase as the camera (CamSmooth, one Sequence frame late). Then camera, vehicle and riders move
// together every frame and the landscape stays smooth too. Only what the renderer reads changes: EntityRep::Update (exe+0x23753b0) shows
// lerp(entity +0x108, entity +0xc8, t); for a carried entity the hook puts the pose of the previous Sequence step in +0x108 for the length
// of that call (put back after) and forces t to the shared phase (rep +0x17c with rep +0x1a4 bit 22, put back after). The game's own
// ModelRep / SkinnedModelRep blend (MsgUpdateBlending, exe+0x23a6780) reads the same three inputs inside that call, so model, skin and
// motion vectors (rep +0xe0 = the previous shown pose) follow. Entity +0xc8, physics and gameplay are not touched.
// Live `seqsmooth 0|1|2`: 0 off, 1 on, 2 zero-difference control (bookkeeping and the +0x108 round trip with the same bytes, no t).
struct ScHist { uintptr_t ent; double key; double seenT; uint8_t prev[0x3c], cur[0x3c]; bool have; };
static ScHist g_scH[256];
static SRWLOCK g_scLock = SRWLOCK_INIT;
static double g_scKey = -1.0, g_scLastT = 0.0;
static uintptr_t g_scRoot = 0;
static uint8_t g_scRootPose[0x3c];
static bool g_scHaveRoot = false;
static uint8_t g_scHist[72];
static int g_scHistI = 0, g_scHolds = 0, g_scMovedPrev = 0;
static volatile LONG c_scCalls = 0, c_scSmoothed = 0, c_scSnaps = 0, c_scCtl = 0, c_scFault = 0, c_scSteps = 0;
typedef void(__fastcall* FnRepUpd)(uint8_t* rep, uint8_t* ctx);
static FnRepUpd o_repUpd = nullptr;
static double ScReadKey() { __try { return g_module ? *reinterpret_cast<double*>(g_module + 0x90) : -1.0; } __except (EXCEPTION_EXECUTE_HANDLER) { return -1.0; } }
static bool ScReadPose(uint8_t* ent, uint8_t* out) { __try { memcpy(out, ent + 0xc8, 0x3c); return true; } __except (EXCEPTION_EXECUTE_HANDLER) { return false; } }
// The top entity of Sam's parent chain (null when Sam has no parent).
static uint8_t* ScFindRoot() {
    uint8_t* sam = RpGetSam();
    if (!sam) return nullptr;
    uint8_t* e = RpReadPtr(sam + 0x70);
    if (!e) return nullptr;
    for (int i = 0; i < 8; ++i) { uint8_t* p = RpReadPtr(e + 0x70); if (!p) break; e = p; }
    return e;
}
// Once per game frame (keyed on the game clock, module +0x90), from whichever comes first: the camera (CamSmooth) or the first entity rep.
// The same step/hold correction as CamSmooth, but driven by the ride's top entity, so camera and entities share one phase.
// Build 242b: the root's step is taken when it is seen (any caller, any time in the frame), not only at the frame's first call:
// on RigB the first call of a frame came before the ride's root had moved, so the phase ran one frame late (view steps 22 / 240 mm).
static double g_scRaw = 0.0;
static bool g_scMovedKey = false;
static uint8_t g_scRootPrevPose[0x3c];  // build 244: the root's pose before its last step (for SequenceCarryAttached)
static void ScRootStep(const uint8_t* pose) {  // under g_scLock
    memcpy(g_scRootPrevPose, g_scHaveRoot ? g_scRootPose : pose, 0x3c);
    memcpy(g_scRootPose, pose, 0x3c);
    if (!g_scHaveRoot) { g_scHaveRoot = true; return; }
    if (g_scMovedKey) return;
    g_scMovedKey = true;
    if (g_scRaw < 1.0) g_scRaw = 1.0;  // the game stepped: its clock passed a frame
    g_scRaw -= 1.0;
    if (g_scRaw >= 1.0) g_scRaw = 0.999;
    g_scPhase = std::min(g_scRaw, 0.999);
    InterlockedIncrement(&c_scSteps);
}
static void SeqClockTick() {
    const double key = ScReadKey();
    if (key == g_scKey) {
        // Same frame: only look whether the root moved since the last look (lock-free check first).
        uint8_t* root = reinterpret_cast<uint8_t*>(g_scRoot);
        uint8_t pose[0x3c];
        if (!root || g_scMovedKey || !ScReadPose(root, pose) || memcmp(pose, g_scRootPose, 0x3c) == 0) return;
        AcquireSRWLockExclusive(&g_scLock);
        if (key == g_scKey && reinterpret_cast<uint8_t*>(g_scRoot) == root && memcmp(pose, g_scRootPose, 0x3c) != 0) ScRootStep(pose);
        ReleaseSRWLockExclusive(&g_scLock);
        return;
    }
    AcquireSRWLockExclusive(&g_scLock);
    if (key != g_scKey) {
        // Close the last frame: a frame with no root step is a hold.
        const uint8_t held = (!g_scMovedKey && g_scMovedPrev) ? 1 : 0;
        g_scHolds += held - g_scHist[g_scHistI];
        g_scHist[g_scHistI] = held;
        g_scHistI = (g_scHistI + 1) % 72;
        g_scMovedPrev = g_scMovedKey ? 1 : 0;
        if (!g_scMovedKey && g_scRaw >= 1.0) g_scRaw = 0.999;  // the game held: its clock had not reached the next frame yet
        g_scKey = key;
        g_scMovedKey = false;
        const double now = Now();
        double dt = g_scLastT > 0 ? now - g_scLastT : 0.0;
        g_scLastT = now;
        if (dt > 0.1) dt = 0.1;
        g_scRaw += dt * 59.94;
        g_scPhase = std::min(g_scRaw, 0.999);
        uint8_t* root = ScFindRoot();
        const uintptr_t r = reinterpret_cast<uintptr_t>(root);
        if (r != g_scRoot) {
            g_scRoot = r; g_scHaveRoot = false; g_scRaw = 0; g_scPhase = 0; g_scHolds = 0; g_scMovedPrev = 0; memset(g_scHist, 0, sizeof(g_scHist));
            Log("SEQSMOOTH ride root %llx (%s)", (unsigned long long)r, r ? "Sam has a parent chain" : "none");
        }
        uint8_t pose[0x3c];
        if (!root || !ScReadPose(root, pose)) g_scRide = false;
        else {
            if (!g_scHaveRoot || memcmp(pose, g_scRootPose, 0x3c) != 0) ScRootStep(pose);
            const bool ride = g_scHolds >= 4;  // held-after-move about 12 times a second at 72: a Sequence-stepped ride
            if (ride != g_scRide) Log("SEQSMOOTH ride %s (holds %d in 72 frames)", ride ? "on" : "off", g_scHolds);
            g_scRide = ride;
        }
    }
    ReleaseSRWLockExclusive(&g_scLock);
}
static bool ScCarried(uint8_t* ent) {
    if (!g_scRoot) return false;
    uint8_t* e = ent;
    for (int i = 0; i < 10 && e; ++i) { if (reinterpret_cast<uintptr_t>(e) == g_scRoot) return true; e = RpReadPtr(e + 0x70); }
    return false;
}
// Under g_scLock. Updates the entity's step history; returns the slot.
static ScHist* ScTrack(uintptr_t ent, const uint8_t* cur, double now) {
    ScHist* h = nullptr; ScHist* old = &g_scH[0];
    for (ScHist& x : g_scH) { if (x.ent == ent) { h = &x; break; } if (x.seenT < old->seenT) old = &x; }
    if (!h) { h = old; h->ent = ent; h->have = false; }
    const bool gap = h->have && (now - h->seenT) > 0.1;  // not seen for a while: start again
    h->seenT = now;
    if (!h->have || gap) { memcpy(h->prev, cur, 0x3c); memcpy(h->cur, cur, 0x3c); h->have = true; h->key = g_scKey; return h; }
    if (memcmp(cur, h->cur, 0x3c) != 0) {
        const double* a = reinterpret_cast<const double*>(cur); const double* b = reinterpret_cast<const double*>(h->cur);
        const double d2 = (a[0] - b[0]) * (a[0] - b[0]) + (a[1] - b[1]) * (a[1] - b[1]) + (a[2] - b[2]) * (a[2] - b[2]);
        const float* fa = reinterpret_cast<const float*>(cur + 0x18); const float* fb = reinterpret_cast<const float*>(h->cur + 0x18);
        float dmin = 1.0f;
        for (int c = 0; c < 3; ++c) dmin = std::min(dmin, fa[3 * c] * fb[3 * c] + fa[3 * c + 1] * fb[3 * c + 1] + fa[3 * c + 2] * fb[3 * c + 2]);
        if (d2 > 4.0 || dmin < 0.94f) { memcpy(h->prev, cur, 0x3c); InterlockedIncrement(&c_scSnaps); }  // a teleport or cut: more than 2 m or 20 degrees in one step
        else memcpy(h->prev, h->cur, 0x3c);
        memcpy(h->cur, cur, 0x3c);
    }
    h->key = g_scKey;
    return h;
}
static int g_scAttach = 0;  // build 244 [Fix] SequenceCarryAttached, below
static bool SaRepUpd(uint8_t* rep, uint8_t* ctx, uint8_t* ent);
static int g_caMode = 0;  // build 251 [Fix] CutsceneSmoothAll, below
static int g_caRide = 1;  // build 252 [Fix] CutsceneSmoothInRides (1), live `cssallride 0|1`: 0 = CutsceneSmoothAll stays out while a Sequence ride runs
static bool CaActive();
static void CaRepUpd(uint8_t* rep, uint8_t* ctx, uint8_t* ent);
static void __fastcall H_RepUpd(uint8_t* rep, uint8_t* ctx) {
    if (!g_seqSmooth && !g_caMode) { o_repUpd(rep, ctx); return; }
    if (g_seqSmooth) SeqClockTick();
    uint8_t* ent = (g_seqSmooth && g_scRide) ? RpReadPtr(rep + 0x80) : nullptr;
    const bool carried = ent && ScCarried(ent);
    // Build 251: an entity the ride path leaves alone goes on to the general cutscene smoothing (SaRepUpd returns false when it did nothing).
    if (ent && g_scAttach && !carried && SaRepUpd(rep, ctx, ent)) return;
    if (!carried) {
        uint8_t* e2 = g_caMode && CaActive() ? RpReadPtr(rep + 0x80) : nullptr;
        if (e2) CaRepUpd(rep, ctx, e2); else o_repUpd(rep, ctx);
        return;
    }
    InterlockedIncrement(&c_scCalls);
    uint8_t cur[0x3c], prev[0x3c], saved[0x3c];
    if (!ScReadPose(ent, cur)) { o_repUpd(rep, ctx); return; }
    AcquireSRWLockExclusive(&g_scLock);
    ScHist* h = ScTrack(reinterpret_cast<uintptr_t>(ent), cur, Now());
    memcpy(prev, h->prev, 0x3c);
    const float u = static_cast<float>(std::clamp(g_scPhase, 0.0, 1.0));
    ReleaseSRWLockExclusive(&g_scLock);
    const int mode = g_seqSmooth;
    uint32_t* flags = reinterpret_cast<uint32_t*>(rep + 0x1a4);
    float* tOv = reinterpret_cast<float*>(rep + 0x17c);
    bool swapped = false, forced = false;
    uint32_t bit22 = 0; float tSaved = 0;
    __try {
        memcpy(saved, ent + 0x108, 0x3c);
        memcpy(ent + 0x108, mode == 1 ? prev : saved, 0x3c);
        swapped = true;
        if (mode == 1) { bit22 = *flags & (1u << 22); tSaved = *tOv; *tOv = u; *flags |= (1u << 22); forced = true; }
    } __except (EXCEPTION_EXECUTE_HANDLER) { InterlockedIncrement(&c_scFault); }
    o_repUpd(rep, ctx);
    __try {
        if (swapped) memcpy(ent + 0x108, saved, 0x3c);
        if (forced) { *tOv = tSaved; *flags = (*flags & ~(1u << 22)) | bit22; }
    } __except (EXCEPTION_EXECUTE_HANDLER) { InterlockedIncrement(&c_scFault); }
    InterlockedIncrement(mode == 1 ? &c_scSmoothed : &c_scCtl);
}
// ---------------------------------------------------------------- Build 244: [Fix] SequenceCarryAttached (on by default, not tested live)
// Steve's build 243 run (2026-12-13, Pimax): truck and riders steady, but Sam's hair sat about 10 cm ahead along the ride and the straps and
// buckles on the body bag were off too. Static read (RE_NOTES "rider judder", 2026-12-13 evening): 243 smooths only entities whose +0x70
// parent chain reaches the ride's root, and only through entity +0x108 / +0xc8. Two things move with the ride and miss that:
//  a) a Model hung on another entity's helper (Model +0xa8, a game-side matrix provider): ModelRep MsgUpdateBlending (exe+0x23a6780) takes
//     its previous and current pose from the provider (the providing entity's sim pose times the helper), not from entity +0x108 / +0xc8, so
//     the 243 swap does not reach it: it shows the newest sim pose (always when its own rep is not carried, t = 1; on held Sequence frames
//     otherwise), ahead of the smoothed body by up to one Sequence step (104-113 mm on the truck).
//  b) entities with no parent link that their own mover keeps on the ride (assumed for straps, buckles, loose parts).
// Both get the ride's rigid correction D = root shown pose x inverse(root sim pose): what the root shows this frame, applied to their sim pose.
// Chosen by test, not by type: within 30 m of the root and fixed in the root's frame (same local position within 3 cm over 4 root steps).
// Live `seqattach 0|1|2`: 0 off, 1 on, 2 detection only (counts and the sample log lines, nothing changed: the control).
struct ScPose { double p[3]; float c[9]; };  // WorldTransform: position (doubles), RotMatrix Col0..Col2 (RTTI RotMatrix): world = p + R local
static FnRepUpd o_mrBlend = nullptr;  // ModelRep MsgUpdateBlending (rcx ModelRep, rdx msg): same shape as the rep update
typedef uint8_t*(__fastcall* FnModelCur)(uint8_t* model, uint8_t* out);
static FnModelCur g_modelCur = nullptr;
static volatile LONG c_saEnt = 0, c_saMr = 0, c_saSeen = 0;
struct CmSlot { uintptr_t key; double seenT; double l[3]; double rootAt[3]; int streak; bool logged; float lr[9];
                uint32_t nFr, nCo, nLag, nReset; float maxDl; double wAt[3]; uint8_t miss; };  // build 252: census counters (SEQCENSUS), world position last frame (loose test)
// Build 251: 4096 slots (was 1024): every entity near the ride passes through here, and evicting a strap's slot restarted its 4-step test.
static CmSlot g_cm[4096];
static int g_saRigid = 1;  // [Fix] SequenceCarryAttachedRigid (1), live `seqattachrigid 0|1`: 0 = the 250 behaviour, the control
// Build 252 [Fix] SequenceCarryLoose (1), live `seqattachloose 0|1`: 0 = the 251 behaviour (rigid test), the control.
static int g_saLoose = 1;
static volatile LONG c_saLag = 0;
static volatile LONG g_saLogged = 0;
static void ScPoseRead(const uint8_t* src, ScPose& o) { memcpy(o.p, src, 24); memcpy(o.c, src + 24, 36); }
static void ScPoseWrite(const ScPose& o, uint8_t* dst) { memcpy(dst, o.p, 24); memcpy(dst + 24, o.c, 36); }
static void ScRotT(const float* c, const double* v, double* o) { for (int i = 0; i < 3; ++i) o[i] = c[3 * i] * v[0] + c[3 * i + 1] * v[1] + c[3 * i + 2] * v[2]; }
static void ScRot(const float* c, const double* v, double* o) { for (int i = 0; i < 3; ++i) o[i] = c[i] * v[0] + c[3 + i] * v[1] + c[6 + i] * v[2]; }
static void ScMul(const float* a, const float* b, float* o) {  // o = A B (column storage: element (i, k) at [3k + i])
    for (int k = 0; k < 3; ++k) for (int i = 0; i < 3; ++i) o[3 * k + i] = a[i] * b[3 * k] + a[3 + i] * b[3 * k + 1] + a[6 + i] * b[3 * k + 2];
}
static void ScMulT(const float* a, const float* b, float* o) {  // o = A B^T
    for (int k = 0; k < 3; ++k) for (int i = 0; i < 3; ++i) o[3 * k + i] = a[i] * b[k] + a[3 + i] * b[3 + k] + a[6 + i] * b[6 + k];
}
// This frame's ride: S = root shown (its last two sim poses blended at the shared phase, as the engine shows it), C = root sim now.
// Blend two WorldTransforms at u (positions lerped, rotation columns lerped then made orthonormal again). False if degenerate.
static bool ScPoseLerp(const ScPose& P, const ScPose& C, double u, ScPose& S);
static ScPose g_scRidePrevOut;  // build 251: the root's pose before its last step, as read by the last ScRideFrame (thread: any; read right after)
static bool ScRideFrame(ScPose& S, ScPose& C, ScPose* Pout = nullptr) {
    uint8_t* root = reinterpret_cast<uint8_t*>(g_scRoot);
    uint8_t cur[0x3c], prev[0x3c];
    if (!root || !g_scRide || !ScReadPose(root, cur)) return false;
    AcquireSRWLockShared(&g_scLock);
    memcpy(prev, g_scRootPrevPose, 0x3c);
    const double u = std::clamp(g_scPhase, 0.0, 1.0);
    ReleaseSRWLockShared(&g_scLock);
    ScPose P; ScPoseRead(prev, P); ScPoseRead(cur, C);
    if (Pout) *Pout = P;
    double d2 = 0; for (int i = 0; i < 3; ++i) d2 += (C.p[i] - P.p[i]) * (C.p[i] - P.p[i]);
    if (d2 > 4.0) P = C;  // the root jumped: no blend
    return ScPoseLerp(P, C, u, S);
}
static bool ScPoseLerp(const ScPose& P, const ScPose& C, double u, ScPose& S) {
    for (int i = 0; i < 3; ++i) S.p[i] = P.p[i] + (C.p[i] - P.p[i]) * u;
    for (int i = 0; i < 9; ++i) S.c[i] = float(P.c[i] + (C.c[i] - P.c[i]) * u);
    // Small rotation per step: blend the columns, then make them orthonormal again (Gram-Schmidt, keep the handedness).
    float* x = S.c; float* y = S.c + 3; float* z = S.c + 6;
    float n = sqrtf(x[0] * x[0] + x[1] * x[1] + x[2] * x[2]); if (n < 1e-6f) return false;
    for (int i = 0; i < 3; ++i) x[i] /= n;
    const float dp = x[0] * y[0] + x[1] * y[1] + x[2] * y[2]; for (int i = 0; i < 3; ++i) y[i] -= dp * x[i];
    n = sqrtf(y[0] * y[0] + y[1] * y[1] + y[2] * y[2]); if (n < 1e-6f) return false;
    for (int i = 0; i < 3; ++i) y[i] /= n;
    const float cx = x[1] * y[2] - x[2] * y[1], cy = x[2] * y[0] - x[0] * y[2], cz = x[0] * y[1] - x[1] * y[0];
    const float zs = (z[0] * cx + z[1] * cy + z[2] * cz) < 0 ? -1.f : 1.f;
    z[0] = zs * cx; z[1] = zs * cy; z[2] = zs * cz;
    return true;
}
// Shown = S x C^-1 x E: p' = S.p + R_D (E.p - C.p), R' = R_D R_E, with R_D = R_S R_C^T.
static void ScApply(const ScPose& S, const ScPose& C, const ScPose& E, ScPose& o) {
    float rd[9]; ScMulT(S.c, C.c, rd);
    const double v[3] = {E.p[0] - C.p[0], E.p[1] - C.p[1], E.p[2] - C.p[2]};
    double w[3]; ScRot(rd, v, w);
    for (int i = 0; i < 3; ++i) o.p[i] = S.p[i] + w[i];
    ScMul(rd, E.c, o.c);
}
// Is this pose fixed in the root's frame? key = entity or ModelRep. Under g_scLock. *first = true the first time it qualifies.
// Build 251 (rigid, g_saRigid 1): Steve's 250 run, straps and buckles on the body bag about one step off the bag, on some frames and not on
// others; his log: the 3 attached entities qualified on only 46 % of their frames (99 a second for 3). Cause (static from the code, fits the
// log, not traced): some parts take the root's new pose one game frame after the root (their mover runs before the root's in some frames,
// job order). On that frame their local position against the root's NEW pose is one step (about 10 cm) off, the 3 cm test reset the streak,
// and the part showed its raw sim pose until it qualified again 4 root steps later. Now the local pose is also taken against the root's
// pose BEFORE its last step: whichever of the two matches the kept local pose keeps the streak, and the part is shown at
// root shown x kept local pose (rigid in the ride's frame), so a one-frame lag no longer shows. *L gets the kept local pose.
static bool CmUpdate(uintptr_t key, const ScPose& E, const ScPose& C, const ScPose* Pprev, double now, bool* first, ScPose* L) {
    *first = false;
    const size_t h = size_t((uint64_t(key >> 4) * 0x9E3779B97F4A7C15ull) >> 52);  // 12 bits
    CmSlot* s = nullptr; CmSlot* old = nullptr;
    for (int k = 0; k < 16; ++k) {
        CmSlot& x = g_cm[(h + k) & 4095];
        if (x.key == key) { s = &x; break; }
        if (!old || x.seenT < old->seenT) old = &x;
    }
    auto local = [](const ScPose& R, const ScPose& X, double* lp, float* lr) {
        const double d[3] = {X.p[0] - R.p[0], X.p[1] - R.p[1], X.p[2] - R.p[2]};
        ScRotT(R.c, d, lp);
        // R_R^T R_X (columns of the result: R_R^T applied to X's columns)
        for (int k = 0; k < 3; ++k) for (int i = 0; i < 3; ++i) lr[3 * k + i] = R.c[3 * i] * X.c[3 * k] + R.c[3 * i + 1] * X.c[3 * k + 1] + R.c[3 * i + 2] * X.c[3 * k + 2];
    };
    double l[3]; float lr[9];
    local(C, E, l, lr);
    if (!s || now - s->seenT > 0.5) {
        if (!s) { s = old; s->logged = false; }
        if (s->key != key) { s->nFr = s->nCo = s->nLag = s->nReset = 0; s->maxDl = 0; s->miss = 0; }
        memcpy(s->wAt, E.p, sizeof(E.p));
        s->key = key; s->seenT = now; memcpy(s->l, l, sizeof(l)); memcpy(s->lr, lr, sizeof(lr)); memcpy(s->rootAt, C.p, sizeof(C.p)); s->streak = 0;
        return false;
    }
    s->seenT = now;
    auto dist = [](const double* a, const double* b) { double q = 0; for (int i = 0; i < 3; ++i) q += (a[i] - b[i]) * (a[i] - b[i]); return sqrt(q); };
    ++s->nFr;
    if (g_saLoose) {
        // Build 252 loose test. Steve's 251 run: the straps still judder "like crazy" while the 3 rigid parts qualified on every frame
        // (fixed-in-ride seen 216 a second = 3 x 72), so the straps are not among them: they flex, sway or slide a little in the truck's
        // frame (more than the rigid test's 3 cm from a kept pose), so 251 left them to CutsceneSmoothAll, which smooths at their own
        // phase and cannot take out a one-frame lag behind the root (assumed cause, not traced: see RE_NOTES 2026-12-13 night). Here the
        // local pose is followed frame to frame instead of against a kept one: take it against the root's pose now and against its pose
        // before its last step, keep whichever is nearer last frame's local pose (that takes out the lag), and call the part carried when
        // the root moved 2 cm or more since last frame and the part moved in the root's frame by under a third of that (and under 3 cm):
        // a thing standing by the road moves in the root's frame by the whole root step. Carried parts are shown at root shown x this
        // frame's local pose: their own small motion stays, the ride's 60 Hz steps and the lag go.
        double dl = dist(l, s->l);
        bool lagPick = false;
        if (Pprev) {
            double lp[3]; float lpr[9];
            local(*Pprev, E, lp, lpr);
            const double dlp = dist(lp, s->l);
            if (dlp + 0.005 < dl) { memcpy(l, lp, sizeof(l)); memcpy(lr, lpr, sizeof(lr)); dl = dlp; lagPick = true; InterlockedIncrement(&c_saLag); ++s->nLag; }
        }
        const double dr = dist(C.p, s->rootAt);
        // The part must also move in the world: a thing standing by the road matches the root's pose before its last step on every
        // step frame (the lag pick would call it carried), but it never moves. So the streak grows only on frames where the part itself
        // moved by at least half the root's move (a carried part: on the root's step frame, or the frame after when it lags), and a
        // root step the part did not follow is let pass (no growth, no reset) when the lag pick explains it.
        const double dw = dist(E.p, s->wAt);
        if (dl > s->maxDl) s->maxDl = float(dl);
        if (dl > 0.03) { if (s->streak) ++s->nReset; s->streak = 0; }
        else if (dr >= 0.02 && dw >= 0.5 * dr) {
            if (dl <= std::max(0.005, dr / 3.0)) s->streak = std::min(s->streak + 1, 1000);
            else { if (s->streak) ++s->nReset; s->streak = 0; }
        }
        else if (dr >= 0.02 && dw < 0.5 * dr && (!lagPick || s->miss >= 1)) { if (s->streak) ++s->nReset; s->streak = 0; }  // the root moved, this did not (twice running: not a lag)
        s->miss = (dr >= 0.02 && dw < 0.5 * dr) ? uint8_t(std::min(s->miss + 1, 100)) : (dw >= 0.005 ? 0 : s->miss);
        memcpy(s->l, l, sizeof(l)); memcpy(s->lr, lr, sizeof(lr)); memcpy(s->rootAt, C.p, sizeof(C.p)); memcpy(s->wAt, E.p, sizeof(E.p));
        if (L) { memcpy(L->p, l, sizeof(l)); memcpy(L->c, lr, sizeof(lr)); }
        const bool co = s->streak >= 4;
        if (co) ++s->nCo;
        if (co && !s->logged) { s->logged = true; *first = true; }
        return co;
    }
    double dl = dist(l, s->l);
    const double dr = dist(C.p, s->rootAt);
    if (g_saRigid && dl > 0.03 && Pprev) {
        double lp[3]; float lpr[9];
        local(*Pprev, E, lp, lpr);
        if (dist(lp, s->l) <= 0.03) { memcpy(l, lp, sizeof(l)); memcpy(lr, lpr, sizeof(lr)); dl = dist(l, s->l); InterlockedIncrement(&c_saLag); }  // one frame behind the root
    }
    if (dl > 0.03) s->streak = 0;                                  // moved in the root's frame: not carried
    else if (dr >= 0.02) s->streak = std::min(s->streak + 1, 1000);  // the root moved and this stayed put in its frame
    if (g_saRigid) { if (dl <= 0.03 || s->streak == 0) { memcpy(s->l, l, sizeof(l)); memcpy(s->lr, lr, sizeof(lr)); } if (dr >= 0.02) memcpy(s->rootAt, C.p, sizeof(C.p)); }
    else if (dl > 0.03 || dr >= 0.02) { memcpy(s->l, l, sizeof(l)); memcpy(s->rootAt, C.p, sizeof(C.p)); }
    if (L) { memcpy(L->p, s->l, sizeof(s->l)); memcpy(L->c, s->lr, sizeof(s->lr)); }
    const bool co = s->streak >= 4;
    if (co) ++s->nCo;
    if (co && !s->logged) { s->logged = true; *first = true; }
    return co;
}
// Shown = S x L (L = pose in the root's frame): p' = S.p + R_S L.p, R' = R_S R_L.
static void ScApplyLocal(const ScPose& S, const ScPose& L, ScPose& o) {
    double w[3]; ScRot(S.c, L.p, w);
    for (int i = 0; i < 3; ++i) o.p[i] = S.p[i] + w[i];
    ScMul(S.c, L.c, o.c);
}
static void SaLogFirst(const char* what, uint8_t* obj, uint8_t* ent, const double* pos, const ScPose& C) {
    if (InterlockedIncrement(&g_saLogged) > 48) return;
    const double d[3] = {pos[0] - C.p[0], pos[1] - C.p[1], pos[2] - C.p[2]};
    double l[3]; ScRotT(C.c, d, l);
    uintptr_t vo = 0, ve = 0;
    __try { vo = *reinterpret_cast<uintptr_t*>(obj); if (ent) ve = *reinterpret_cast<uintptr_t*>(ent); } __except (EXCEPTION_EXECUTE_HANDLER) {}
    const uintptr_t b = reinterpret_cast<uintptr_t>(g_base);
    Log("SEQATTACH fixed in the ride's frame: %s %llx vtable exe+0x%llx, entity %llx vtable exe+0x%llx, at %.2f %.2f %.2f m in the root's frame", what,
        (unsigned long long)(uintptr_t)obj, (unsigned long long)(vo ? vo - b : 0), (unsigned long long)(uintptr_t)ent, (unsigned long long)(ve ? ve - b : 0), l[0], l[1], l[2]);
}
// Build 250: the game camera is a CameraEntity, and in a ride it is fixed in the ride's frame, so 244 moved it too. The game's camera
// block takes the camera entity's SHOWN pose, so the camera reached CamSmooth already smoothed (Steve's 247 log: CSSMOOTH holds 0 of 72
// and a phase fix every frame for the whole ride, 243: holds 12 of 72), and CamSmooth then blended two smoothed frames at the root's
// phase: the camera lagged by 0 to 1 frame of travel (up to about 90 mm) in the 60 Hz beat, which shows as the near truck, Sam and Igor
// juddering as one against the far landscape. Camera entities are never corrected here: what derives from CameraEntity (RTTI, by name).
// Decima RTTI (re\rtti.py): compound type kind byte +4 = 4, base count byte +6, name char* +0x40, bases table +0x60 (entries 0x10: type, offset).
static const char* SaRttiName(const uint8_t* t) {
    __try { if (!t || t[4] != 4) return nullptr; return *reinterpret_cast<const char* const*>(t + 0x40); } __except (EXCEPTION_EXECUTE_HANDLER) { return nullptr; }
}
static bool SaRttiIsCamera(const uint8_t* t, int depth) {
    if (!t || depth > 10) return false;
    __try {
        if (t[4] != 4) return false;
        const char* n = *reinterpret_cast<const char* const*>(t + 0x40);
        if (n && strcmp(n, "CameraEntity") == 0) return true;
        const int nb = t[6];
        const uint8_t* bt = *reinterpret_cast<const uint8_t* const*>(t + 0x60);
        for (int k = 0; k < nb && k < 8 && bt; ++k)
            if (SaRttiIsCamera(*reinterpret_cast<const uint8_t* const*>(bt + k * 0x10), depth + 1)) return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
    return false;
}
// The RTTI of an object: one of its first four virtual functions is GetRTTI = lea rax, [rip + rtti]; ret.
static const uint8_t* SaObjRtti(const uint8_t* obj) {
    __try {
        const uint8_t* const* vt = *reinterpret_cast<const uint8_t* const* const*>(obj);
        for (int k = 0; k < 4; ++k) {
            const uint8_t* f = vt[k];
            if (f[0] == 0x48 && f[1] == 0x8d && f[2] == 0x05 && f[7] == 0xc3) return f + 7 + *reinterpret_cast<const int32_t*>(f + 3);
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {}
    return nullptr;
}
struct SaVtClass { uintptr_t vt; int camera; };  // per vtable: 1 camera, 0 not, cached
static SaVtClass g_saVt[64];
static int g_saVtN = 0;
static SRWLOCK g_saVtLock = SRWLOCK_INIT;
static volatile LONG c_saCamSkip = 0;
static int g_saCamSkip = 1;  // [Fix] SequenceCarryAttachedSkipCamera (1), live `seqattachcam 0|1`: 0 = the 244 behaviour (camera moved too), the control
static bool SaIsCamera(uint8_t* ent) {
    uintptr_t vt = 0;
    __try { vt = *reinterpret_cast<uintptr_t*>(ent); } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
    AcquireSRWLockShared(&g_saVtLock);
    for (int i = 0; i < g_saVtN; ++i) if (g_saVt[i].vt == vt) { const bool c = g_saVt[i].camera != 0; ReleaseSRWLockShared(&g_saVtLock); return c; }
    ReleaseSRWLockShared(&g_saVtLock);
    const uint8_t* t = SaObjRtti(ent);
    const bool cam = SaRttiIsCamera(t, 0);
    AcquireSRWLockExclusive(&g_saVtLock);
    bool fresh = true;
    for (int i = 0; i < g_saVtN; ++i) if (g_saVt[i].vt == vt) fresh = false;
    if (fresh && g_saVtN < 64) { g_saVt[g_saVtN].vt = vt; g_saVt[g_saVtN].camera = cam ? 1 : 0; ++g_saVtN; }
    else fresh = false;  // known, or the cache is full (then no log line: this runs again on every call)
    ReleaseSRWLockExclusive(&g_saVtLock);
    if (!fresh) return cam;
    const char* n = SaRttiName(t);
    Log("SEQATTACH class of vtable exe+0x%llx: %s%s", (unsigned long long)(vt - reinterpret_cast<uintptr_t>(g_base)), n ? n : "(no RTTI)", cam ? " (a camera: never moved)" : "");
    return cam;
}
// b) An entity outside the parent chain: shown = D x its sim pose, through the engine's own blend (entity +0x108 = that pose, t forced 0).
// Build 251: returns false when it did nothing (the caller then runs the rep update itself, through the general cutscene smoothing);
// with SequenceCarryAttachedRigid the shown pose is the root's shown pose x the kept local pose (CmUpdate), not D x this frame's sim pose.
static bool SaRepUpd(uint8_t* rep, uint8_t* ctx, uint8_t* ent) {
    ScPose S, C, E, O, P;
    uint8_t cur[0x3c];
    if (g_saCamSkip && SaIsCamera(ent)) { InterlockedIncrement(&c_saCamSkip); return false; }
    if (!ScRideFrame(S, C, &P) || !ScReadPose(ent, cur)) return false;
    ScPoseRead(cur, E);
    const double dx = E.p[0] - C.p[0], dy = E.p[1] - C.p[1], dz = E.p[2] - C.p[2];
    if (dx * dx + dy * dy + dz * dz > 900.0) return false;
    bool first = false;
    ScPose L;
    AcquireSRWLockExclusive(&g_scLock);
    const bool co = CmUpdate(reinterpret_cast<uintptr_t>(ent), E, C, &P, Now(), &first, &L);
    ReleaseSRWLockExclusive(&g_scLock);
    if (first) SaLogFirst("entity", ent, ent, E.p, C);
    if (!co) return false;
    InterlockedIncrement(&c_saSeen);
    if (g_scAttach != 1) return false;
    if (g_saRigid) ScApplyLocal(S, L, O); else ScApply(S, C, E, O);
    uint8_t want[0x3c], saved[0x3c];
    ScPoseWrite(O, want);
    uint32_t* flags = reinterpret_cast<uint32_t*>(rep + 0x1a4);
    float* tOv = reinterpret_cast<float*>(rep + 0x17c);
    bool swapped = false, forced = false; uint32_t bit22 = 0; float tSaved = 0;
    __try {
        memcpy(saved, ent + 0x108, 0x3c);
        memcpy(ent + 0x108, want, 0x3c); swapped = true;
        bit22 = *flags & (1u << 22); tSaved = *tOv; *tOv = 0.0f; *flags |= (1u << 22); forced = true;
    } __except (EXCEPTION_EXECUTE_HANDLER) { InterlockedIncrement(&c_scFault); }
    o_repUpd(rep, ctx);
    __try {
        if (swapped) memcpy(ent + 0x108, saved, 0x3c);
        if (forced) { *tOv = tSaved; *flags = (*flags & ~(1u << 22)) | bit22; }
    } __except (EXCEPTION_EXECUTE_HANDLER) { InterlockedIncrement(&c_scFault); }
    InterlockedIncrement(&c_saEnt);
    return true;
}
// a) A Model hung on a helper (Model +0xa8 provider): after the game's blend, its shown pose (ModelRep +0x88) = D x the provider's current pose.
static bool SaModel(uint8_t* mr) {
    if (!g_scAttach || g_seqSmooth != 1 || !g_scRide || !g_modelCur) return false;
    uint8_t* model = RpReadPtr(mr + 0x20);
    if (!model) return false;
    uint64_t prov = 0;
    __try { prov = *reinterpret_cast<uint64_t*>(model + 0xa8); } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
    if (!prov) return false;
    ScPose S, C, E, O, P;
    if (!ScRideFrame(S, C, &P)) return false;
    alignas(16) uint8_t out[0x50] = {};
    uint8_t* r = nullptr;
    __try { r = g_modelCur(model, out); if (r) ScPoseRead(r, E); } __except (EXCEPTION_EXECUTE_HANDLER) { InterlockedIncrement(&c_scFault); return false; }
    if (!r) return false;
    const double dx = E.p[0] - C.p[0], dy = E.p[1] - C.p[1], dz = E.p[2] - C.p[2];
    if (dx * dx + dy * dy + dz * dz > 900.0) return false;
    bool first = false;
    ScPose L;
    AcquireSRWLockExclusive(&g_scLock);
    const bool co = CmUpdate(reinterpret_cast<uintptr_t>(mr), E, C, &P, Now(), &first, &L);
    ReleaseSRWLockExclusive(&g_scLock);
    if (first) SaLogFirst("model on a helper", model, RpReadPtr(model + 0x48), E.p, C);
    if (!co) return false;
    InterlockedIncrement(&c_saSeen);
    if (g_scAttach != 1) return false;
    if (g_saRigid) ScApplyLocal(S, L, O); else ScApply(S, C, E, O);
    __try { ScPoseWrite(O, mr + 0x88); } __except (EXCEPTION_EXECUTE_HANDLER) { InterlockedIncrement(&c_scFault); return false; }
    InterlockedIncrement(&c_saMr);
    return true;
}
static void CaModel(uint8_t* mr);
static void __fastcall H_MrBlend(uint8_t* mr, uint8_t* msg) {
    o_mrBlend(mr, msg);
    if (SaModel(mr)) return;
    if (g_caMode && CaActive()) CaModel(mr);
}
static void SeqAttachSet(int mode) {
    mode = std::clamp(mode, 0, 2);
    if (mode && !o_mrBlend) {
        if (!g_sigs[S_MRBLEND].at || !g_sigs[S_MODELCUR].at) {
            Log("SEQATTACH: a signature is missing (modelrep blend %p, model current %p), stays off", g_sigs[S_MRBLEND].at, g_sigs[S_MODELCUR].at);
            g_scAttach = 0;
            return;
        }
        g_modelCur = reinterpret_cast<FnModelCur>(g_sigs[S_MODELCUR].at);
        uint8_t* a = g_sigs[S_MRBLEND].at;
        MH_STATUS x = MH_CreateHook(a, reinterpret_cast<void*>(&H_MrBlend), reinterpret_cast<void**>(&o_mrBlend));
        if (x == MH_OK) x = MH_EnableHook(a);
        Log("SEQATTACH hook on ModelRep MsgUpdateBlending exe+0x%llx: %s", (unsigned long long)(a - g_base), MH_StatusToString(x));
        if (x != MH_OK) { o_mrBlend = nullptr; g_scAttach = 0; return; }
    }
    g_scAttach = mode;
    g_saLogged = 0;
    Log("FIX sequence carry attached %d (0 off, 1 things fixed in the ride's frame outside the parent chain move with it, 2 detection only)%s",
        g_scAttach, g_seqSmooth ? "" : " (needs SequenceCarrySmooth on)");
}
static void SeqSmoothSet(int mode) {
    mode = std::clamp(mode, 0, 2);
    if (mode && !o_repUpd) {
        if (!g_sigs[S_REPUPD].at || !g_sigs[S_REPBLEND].at || !g_sigs[S_REPINTERP].at || !g_sigs[S_ENTPRE].at || !g_sigs[S_GETPLAYER].at) {
            Log("SEQSMOOTH: a signature is missing (rep update %p, blend override %p, interp call %p, entity preupdate %p, local player %p), stays off",
                g_sigs[S_REPUPD].at, g_sigs[S_REPBLEND].at, g_sigs[S_REPINTERP].at, g_sigs[S_ENTPRE].at, g_sigs[S_GETPLAYER].at);
            g_seqSmooth = 0;
            return;
        }
        if (!g_getPlayer) g_getPlayer = reinterpret_cast<FnGetPlayer>(g_sigs[S_GETPLAYER].at);
        uint8_t* a = g_sigs[S_REPUPD].at;
        MH_STATUS x = MH_CreateHook(a, reinterpret_cast<void*>(&H_RepUpd), reinterpret_cast<void**>(&o_repUpd));
        if (x == MH_OK) x = MH_EnableHook(a);
        Log("SEQSMOOTH hook on EntityRep::Update exe+0x%llx: %s", (unsigned long long)(a - g_base), MH_StatusToString(x));
        if (x != MH_OK) { o_repUpd = nullptr; g_seqSmooth = 0; return; }
    }
    g_seqSmooth = mode;
    Log("FIX sequence carry smoothing %d (0 off, 1 riders and vehicle shown at the camera's phase, 2 control)", g_seqSmooth);
}
// Build 252: SEQCENSUS, every 10 s in a ride: each object within 8 m of the root seen in the last half second by the attached test
// (entities outside the parent chain and helper models), its class, its place in the root's frame (as of its last frame), frames seen,
// frames carried, lag picks, streak resets and the largest frame-to-frame move in the root's frame. Meant to name the straps.
static void SaCensus() {
    struct Row { uintptr_t key; double l[3]; uint32_t fr, co, lag, rs; float mx; };
    Row rows[40]; int n = 0, total = 0;
    const double now = Now();
    AcquireSRWLockShared(&g_scLock);
    for (const CmSlot& x : g_cm) {
        if (!x.key || now - x.seenT > 0.5) continue;
        const double d2 = x.l[0] * x.l[0] + x.l[1] * x.l[1] + x.l[2] * x.l[2];
        if (d2 > 64.0) continue;
        ++total;
        if (n < 40) { Row& r = rows[n++]; r.key = x.key; memcpy(r.l, x.l, sizeof(r.l)); r.fr = x.nFr; r.co = x.nCo; r.lag = x.nLag; r.rs = x.nReset; r.mx = x.maxDl; }
    }
    ReleaseSRWLockShared(&g_scLock);
    Log("SEQCENSUS %d objects within 8 m of the ride's root (loose %d, rigid %d, cutscene smoothing in rides %d)", total, g_saLoose, g_saRigid, g_caRide);
    const uintptr_t b = reinterpret_cast<uintptr_t>(g_base);
    for (int i = 0; i < n; ++i) {
        uintptr_t vt = 0; const char* cn = nullptr;
        __try { vt = *reinterpret_cast<uintptr_t*>(rows[i].key); cn = SaRttiName(SaObjRtti(reinterpret_cast<const uint8_t*>(rows[i].key))); } __except (EXCEPTION_EXECUTE_HANDLER) {}
        Log("SEQCENSUS %llx %s (vtable exe+0x%llx) at %.2f %.2f %.2f m: frames %u, carried %u, lag picks %u, resets %u, largest local move %.1f cm",
            (unsigned long long)rows[i].key, cn ? cn : "(no RTTI)", (unsigned long long)(vt ? vt - b : 0), rows[i].l[0], rows[i].l[1], rows[i].l[2],
            rows[i].fr, rows[i].co, rows[i].lag, rows[i].rs, rows[i].mx * 100.0);
    }
}
static void SeqSmoothLog() {
    static int s_n = 0;
    if (g_seqSmooth && ++s_n % 720 == 0)
        Log("SEQSMOOTH ride %d, root %llx, phase %.3f, steps %ld, carried rep calls %ld, smoothed %ld, control %ld, snaps %ld, faults %ld | attached %d: fixed-in-ride seen %ld, entities moved %ld, helper models moved %ld, camera skipped %ld (skip %d), one frame behind the root %ld (rigid %d)",
            g_scRide ? 1 : 0, (unsigned long long)g_scRoot, g_scPhase, c_scSteps, c_scCalls, c_scSmoothed, c_scCtl, c_scSnaps, c_scFault,
            g_scAttach, c_saSeen, c_saEnt, c_saMr, c_saCamSkip, g_saCamSkip, c_saLag, g_saRigid);
    if (g_seqSmooth && g_scRide && s_n % 720 == 0) SaCensus();
}

// ---------------------------------------------------------------- Build 251: [Fix] CutsceneSmoothAll (on by default)
// Steve, build 250 (2026-12-13): judder in the in-engine cutscenes, all of them. Cause (RE_NOTES 2026-12-03, CUTSCENE_STEP_ANSWER.md):
// the cutscene player (Sequence) moves everything it drives in whole 59.94 Hz frames; at 72 fps every sixth frame repeats the last pose.
// CamSmooth (build 133) smooths only the camera, 243 only the ride's parent chain, so characters, props and their bones still step at 60
// against a smooth camera (12 judders a second at 72).
// Here, while the game's cutscene flag is on (or a Sequence ride runs), every entity, every skeleton and every Model hung on a helper whose
// shown pose changes only on a 59.94 Hz cadence is shown between its last two different poses, one cutscene frame late (like the camera),
// at its own phase (real time x 59.94, corrected by its own steps and holds: the same algorithm as CamSmooth, so things that step on the
// same frames as the camera get the same phase). Chosen per object by its step pattern, not by type: in the last 12 frames it moved on at
// least (12 x 59.94 x frame time - 2) frames, held on at least one, never held twice in a row. Things that move every frame (physics,
// particles, the player in play) or slower (30 Hz) are left alone; cameras never (RTTI, the 247 lesson).
//  - Entities: EntityRep::Update (exe+0x23753b0), the same swap as 243: entity +0x108 = the older pose, t forced (rep +0x17c, bit 22).
//  - Bones: SkinnedModelRep MsgUpdateBlending (exe+0x23a68f0) blends the animation's previous and current local bone poses (anim +0x170,
//    two 0x70 records picked by anim +0x250; bones from +0x30 to +0x38, 0x30 bytes each) with the rep's t, in the pose blend exe+0x1d89290
//    (rcx out, rdx previous, r8 current, xmm3 t). For a stepping skeleton the hook hands that one call a copy of the previous record whose
//    bones are the kept older pose, and t = the skeleton's own phase. Nothing of the game's is written.
//  - Models on a helper (Model +0xa8 provider: hair, things in hands): ModelRep MsgUpdateBlending, after the game's blend, +0x88 = blend of
//    the provider's last two different poses (Model::GetCurrentTransform exe+0x2390b10).
// Cuts: a jump over 2 m or 20 degrees, a skeleton whose bone count changed, or a camera cut (CamSmooth) snaps. Live `cssall 0|1|2`:
// 0 off, 1 on, 2 the control (same bookkeeping and the same calls with the game's own values: output identical by code).
// Log: `CUTSMOOTH cutscene N ...` when a cutscene ends (and every 10 s while one runs): what was seen, what stepped at 60, what was smoothed,
// the held frames of the shown poses before (the game's) and after (what the renderer got), so any cutscene in a log says if it was covered.
struct CaCore { double lastT, raw, avgDt; uint16_t mv; uint8_t stepper, isCam; uint16_t quiet, n; LONG cs, csStep, cut; };
struct CaRec { uintptr_t key; CaCore c; uint8_t prev[0x3c], cur[0x3c], shown[0x3c]; uint8_t haveShown; };
struct CaSkin { uintptr_t key; CaCore c; SRWLOCK lk; std::vector<uint8_t> prev, cur; uint64_t shownHash; uint8_t haveShown; };
static CaRec g_caE[8192];
static CaRec g_caM[2048];  // models on helpers (pose = the provider's current)
static CaSkin g_caS[512];
static SRWLOCK g_caLockE = SRWLOCK_INIT, g_caLockM = SRWLOCK_INIT, g_caLockS = SRWLOCK_INIT;
static LONG g_caCs = 0;           // cutscene serial (1, 2, ...), 0 = none yet
static bool g_caWasOn = false;
static double g_caStartT = 0, g_caLastLogT = 0;
static LONG g_caCutSeen = 0;       // c_csSnaps (camera cuts) as of the last frame tick
static LONG g_caCutAtStart = 0;
static volatile LONG c_caESeen, c_caEStep, c_caESm, c_caESnap, c_caESimHeld, c_caEShownHeld, c_caMSeen, c_caMStep, c_caMSm,
    c_caSSeen, c_caSStep, c_caSSm, c_caSHeld, c_caSSub, c_caSReset, c_caCtl, c_caFault, c_caCamHeld, c_caCamFrames, c_caSShownHeld;
static bool CaActive() { return g_caMode && !(g_scRide && !g_caRide) && ((g_pCap60 && *g_pCap60) || (g_seqSmooth == 1 && g_scRide)); }
static inline int CaPop12(unsigned v) { int n = 0; v &= 0xfff; while (v) { v &= v - 1; ++n; } return n; }
// One frame of one object. moved: its pose differs from the last one seen. Returns true when it was held after a move (a step the game
// would show as a repeat). Updates the phase and the 60 Hz classification.
static bool CaCoreUpdate(CaCore& c, bool moved, double now) {
    double dt = c.lastT > 0 ? now - c.lastT : 0.0;
    c.lastT = now;
    if (dt > 0.1) dt = 0.1;
    if (dt > 0) c.avgDt = c.avgDt > 0 ? c.avgDt * 0.9 + dt * 0.1 : dt;
    const bool held = !moved && (c.mv & 1);
    c.mv = uint16_t((c.mv << 1) | (moved ? 1 : 0));
    if (c.n < 1000) ++c.n;
    c.raw += dt * 59.94;
    if (moved) { if (c.raw < 1.0) c.raw = 1.0; c.raw -= 1.0; if (c.raw >= 1.0) c.raw = 0.999; }
    else if (c.raw >= 1.0) c.raw = 0.999;
    c.quiet = moved ? 0 : uint16_t(std::min(c.quiet + 1, 1000));
    const unsigned m = c.mv & 0xfff;
    const int moves = CaPop12(m);
    const bool pair = ((~m) & ((~m) >> 1) & 0x7ff) != 0;
    const int need = std::clamp(int(floor(12.0 * 59.94 * c.avgDt)) - 2, 3, 10);
    const bool fit = c.n >= 12 && moves >= need && moves <= 11 && !pair;
    if (fit) c.stepper = 1;
    else if (c.stepper && (m == 0xfff || c.quiet > 36)) c.stepper = 0;  // moves every frame now, or stopped for half a second
    return held;
}
// Same-frame guard: a second call within 3 ms is the same frame (rep updates run once a frame; this only protects the bookkeeping).
static inline bool CaSameFrame(const CaCore& c, double now) { return c.lastT > 0 && now - c.lastT < 0.003; }
template <class T> static T* CaFind(T* tab, int size, uintptr_t key, double now) {
    const size_t h = size_t((uint64_t(key >> 4) * 0x9E3779B97F4A7C15ull) >> 40) % size_t(size);
    T* old = nullptr;
    for (int k = 0; k < 16; ++k) {
        T& x = tab[(h + k) % size];
        if (x.key == key) return &x;
        if (!old || x.c.lastT < old->c.lastT) old = &x;
    }
    if (old->c.lastT > 0 && now - old->c.lastT < 1.0) return nullptr;  // all 16 busy this second: leave this one alone
    return old;
}
static bool CaSnapPose(const uint8_t* a, const uint8_t* b) {  // a cut or teleport: more than 2 m or 20 degrees between two poses
    const double* pa = reinterpret_cast<const double*>(a); const double* pb = reinterpret_cast<const double*>(b);
    const double d2 = (pa[0] - pb[0]) * (pa[0] - pb[0]) + (pa[1] - pb[1]) * (pa[1] - pb[1]) + (pa[2] - pb[2]) * (pa[2] - pb[2]);
    const float* fa = reinterpret_cast<const float*>(a + 0x18); const float* fb = reinterpret_cast<const float*>(b + 0x18);
    float dmin = 1.0f;
    for (int c = 0; c < 3; ++c) dmin = std::min(dmin, fa[3 * c] * fb[3 * c] + fa[3 * c + 1] * fb[3 * c + 1] + fa[3 * c + 2] * fb[3 * c + 2]);
    return d2 > 4.0 || dmin < 0.94f;
}
// Track one rigid pose (entity sim pose or a helper model's provider pose). Under the table's lock. *u = phase, returns true = smooth it.
static bool CaTrackPose(CaRec* r, uintptr_t key, const uint8_t* sim, double now, bool isNew, volatile LONG* seen, volatile LONG* step, float* u, bool* simHeld) {
    *simHeld = false;
    if (isNew) { memset(r, 0, sizeof(*r)); r->key = key; memcpy(r->prev, sim, 0x3c); memcpy(r->cur, sim, 0x3c); r->c.cut = g_caCutSeen; }
    if (r->c.cs != g_caCs) { r->c.cs = g_caCs; InterlockedIncrement(seen); }
    if (!CaSameFrame(r->c, now)) {
        const bool moved = memcmp(sim, r->cur, 0x3c) != 0;
        if (moved) {
            if (r->c.cut != g_caCutSeen || CaSnapPose(sim, r->cur)) { memcpy(r->prev, sim, 0x3c); InterlockedIncrement(&c_caESnap); }
            else memcpy(r->prev, r->cur, 0x3c);
            memcpy(r->cur, sim, 0x3c);
        }
        r->c.cut = g_caCutSeen;
        *simHeld = CaCoreUpdate(r->c, moved, now);
    }
    if (r->c.stepper && r->c.csStep != g_caCs) { r->c.csStep = g_caCs; InterlockedIncrement(step); }
    *u = float(std::clamp(r->c.raw, 0.0, 1.0));
    return r->c.stepper != 0;
}
static void CaRepUpd(uint8_t* rep, uint8_t* ctx, uint8_t* ent) {
    uint8_t sim[0x3c], prev[0x3c], saved[0x3c];
    if (!ScReadPose(ent, sim)) { o_repUpd(rep, ctx); return; }
    const double now = Now();
    const uintptr_t key = reinterpret_cast<uintptr_t>(ent);
    AcquireSRWLockExclusive(&g_caLockE);
    CaRec* r = CaFind(g_caE, 8192, key, now);
    const bool isNew = r && r->key != key;
    if (isNew) { memset(r, 0, sizeof(*r)); r->key = key; r->c.lastT = now; r->c.isCam = 2; }  // 2 = class not looked at yet (lastT = now: not evicted meanwhile)
    ReleaseSRWLockExclusive(&g_caLockE);
    if (!r) { o_repUpd(rep, ctx); return; }
    if (isNew) { const uint8_t cam = SaIsCamera(ent) ? 1 : 0; AcquireSRWLockExclusive(&g_caLockE); if (r->key == key) r->c.isCam = cam; ReleaseSRWLockExclusive(&g_caLockE); }
    AcquireSRWLockExclusive(&g_caLockE);
    if (r->key != key || r->c.isCam) { ReleaseSRWLockExclusive(&g_caLockE); o_repUpd(rep, ctx); return; }  // reused meanwhile, or a camera
    float u = 1.0f; bool simHeld = false;
    const bool fresh = r->c.n == 0;
    if (fresh) { memcpy(r->prev, sim, 0x3c); memcpy(r->cur, sim, 0x3c); r->c.cut = g_caCutSeen; r->c.lastT = 0; }
    const bool go = CaTrackPose(r, key, sim, now, false, &c_caESeen, &c_caEStep, &u, &simHeld);
    if (go) { memcpy(prev, r->prev, 0x3c); if (simHeld) InterlockedIncrement(&c_caESimHeld); }
    ReleaseSRWLockExclusive(&g_caLockE);
    if (!go) { o_repUpd(rep, ctx); return; }
    const int mode = g_caMode;
    uint32_t* flags = reinterpret_cast<uint32_t*>(rep + 0x1a4);
    float* tOv = reinterpret_cast<float*>(rep + 0x17c);
    bool swapped = false, forced = false; uint32_t bit22 = 0; float tSaved = 0;
    __try {
        memcpy(saved, ent + 0x108, 0x3c);
        memcpy(ent + 0x108, mode == 1 ? prev : saved, 0x3c); swapped = true;
        if (mode == 1) { bit22 = *flags & (1u << 22); tSaved = *tOv; *tOv = u; *flags |= (1u << 22); forced = true; }
    } __except (EXCEPTION_EXECUTE_HANDLER) { InterlockedIncrement(&c_caFault); }
    o_repUpd(rep, ctx);
    uint8_t shown[0x3c]; bool haveShown = false;
    __try {
        if (swapped) memcpy(ent + 0x108, saved, 0x3c);
        if (forced) { *tOv = tSaved; *flags = (*flags & ~(1u << 22)) | bit22; }
        memcpy(shown, rep + 0xa0, 0x3c); haveShown = true;
    } __except (EXCEPTION_EXECUTE_HANDLER) { InterlockedIncrement(&c_caFault); }
    InterlockedIncrement(mode == 1 ? &c_caESm : &c_caCtl);
    if (haveShown) {
        AcquireSRWLockExclusive(&g_caLockE);
        if (r->key == key) {
            // A shown hold: the renderer got the same pose as last frame while the object is moving (moved this frame or the one before).
            if (r->haveShown && (r->c.mv & 3) && memcmp(shown, r->shown, 0x3c) == 0) InterlockedIncrement(&c_caEShownHeld);
            memcpy(r->shown, shown, 0x3c); r->haveShown = 1;
        }
        ReleaseSRWLockExclusive(&g_caLockE);
    }
}
static void CaModel(uint8_t* mr) {
    if (!g_modelCur) return;
    uint8_t* model = RpReadPtr(mr + 0x20);
    if (!model) return;
    uint64_t prov = 0;
    __try { prov = *reinterpret_cast<uint64_t*>(model + 0xa8); } __except (EXCEPTION_EXECUTE_HANDLER) { return; }
    if (!prov) return;  // a plain Model follows its entity (smoothed in CaRepUpd)
    alignas(16) uint8_t out[0x50] = {};
    uint8_t sim[0x3c];
    __try { uint8_t* q = g_modelCur(model, out); if (!q) return; memcpy(sim, q, 0x3c); } __except (EXCEPTION_EXECUTE_HANDLER) { InterlockedIncrement(&c_caFault); return; }
    const double now = Now();
    const uintptr_t key = reinterpret_cast<uintptr_t>(mr);
    float u = 1.0f; bool simHeld = false;
    uint8_t prev[0x3c], cur[0x3c];
    AcquireSRWLockExclusive(&g_caLockM);
    CaRec* r = CaFind(g_caM, 2048, key, now);
    if (!r) { ReleaseSRWLockExclusive(&g_caLockM); return; }
    const bool smooth = CaTrackPose(r, key, sim, now, r->key != key, &c_caMSeen, &c_caMStep, &u, &simHeld);
    memcpy(prev, r->prev, 0x3c); memcpy(cur, r->cur, 0x3c);
    ReleaseSRWLockExclusive(&g_caLockM);
    if (!smooth) return;
    if (g_caMode != 1) { InterlockedIncrement(&c_caCtl); return; }
    ScPose P, C, S;
    ScPoseRead(prev, P); ScPoseRead(cur, C);
    if (!ScPoseLerp(P, C, u, S)) return;
    __try { ScPoseWrite(S, mr + 0x88); } __except (EXCEPTION_EXECUTE_HANDLER) { InterlockedIncrement(&c_caFault); return; }
    InterlockedIncrement(&c_caMSm);
}
// Skeletons. The override for the one pose blend call inside this SkinnedModelRep's blend (thread local: the blend runs on job threads).
struct CaPoseOv { const uint8_t* cur; const uint8_t* prevBones; size_t bytes; float u; int mode; };
static thread_local CaPoseOv* t_caPose = nullptr;
static thread_local std::vector<uint8_t> t_caBones;
typedef uint64_t(__fastcall* FnPoseBlend)(uint8_t* out, const uint8_t* prev, const uint8_t* cur, float t, uint8_t mode, int arg);
static FnPoseBlend o_poseBlend = nullptr;
static uint64_t __fastcall H_PoseBlend(uint8_t* out, const uint8_t* prev, const uint8_t* cur, float t, uint8_t mode, int arg) {
    CaPoseOv* o = t_caPose;
    if (!o || cur != o->cur) return o_poseBlend(out, prev, cur, t, mode, arg);
    t_caPose = nullptr;
    alignas(16) uint8_t fake[0x70];
    __try { memcpy(fake, prev, 0x70); } __except (EXCEPTION_EXECUTE_HANDLER) { InterlockedIncrement(&c_caFault); return o_poseBlend(out, prev, cur, t, mode, arg); }
    if (o->mode == 1) {
        const uint8_t* b = o->prevBones;
        *reinterpret_cast<const uint8_t**>(fake + 0x30) = b;
        *reinterpret_cast<const uint8_t**>(fake + 0x38) = b + o->bytes;
        InterlockedIncrement(&c_caSSm);
        return o_poseBlend(out, fake, cur, o->u, mode, arg);
    }
    InterlockedIncrement(&c_caCtl);
    return o_poseBlend(out, fake, cur, t, mode, arg);  // control: a copy of the game's own record, the game's own t
}
static bool CaSafeCmp(const uint8_t* a, const uint8_t* b, size_t n, int* res) { __try { *res = memcmp(a, b, n); return true; } __except (EXCEPTION_EXECUTE_HANDLER) { return false; } }
static bool CaSafeHash(const uint8_t* p, size_t n, uint64_t* h) {  // FNV-1a over 8-byte words
    __try { uint64_t x = 1469598103934665603ull; for (size_t i = 0; i + 8 <= n; i += 8) { x ^= *reinterpret_cast<const uint64_t*>(p + i); x *= 1099511628211ull; } *h = x; return true; }
    __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
static bool CaSafeCopy(uint8_t* d, const uint8_t* src, size_t n) { __try { memcpy(d, src, n); return true; } __except (EXCEPTION_EXECUTE_HANDLER) { return false; } }
// One frame of one skeleton (under its record lock): keep the last two different bone poses. False on a fault reading the game's bones.
static bool CaSkinStep(CaSkin* r, const uint8_t* b, size_t bytes, double now) {
    if (r->cur.size() != bytes) {  // first sight or the bone count changed (LOD): start again
        if (!r->cur.empty()) InterlockedIncrement(&c_caSReset);
        r->cur.resize(bytes);
        if (!CaSafeCopy(r->cur.data(), b, bytes)) { r->cur.clear(); return false; }
        r->prev = r->cur; r->c.stepper = 0; r->c.mv = 0; r->c.n = 0; r->c.lastT = now; r->c.cut = g_caCutSeen;
        return true;
    }
    if (CaSameFrame(r->c, now)) return true;
    int cmp = 0;
    if (!CaSafeCmp(b, r->cur.data(), bytes, &cmp)) return false;
    const bool moved = cmp != 0;
    if (moved) {
        if (r->c.cut != g_caCutSeen) { if (!CaSafeCopy(r->prev.data(), b, bytes)) return false; }  // a camera cut: no blend across it
        else r->prev.swap(r->cur);
        if (!CaSafeCopy(r->cur.data(), b, bytes)) return false;
    }
    r->c.cut = g_caCutSeen;
    if (CaCoreUpdate(r->c, moved, now) && r->c.stepper) InterlockedIncrement(&c_caSHeld);
    return true;
}
typedef void(__fastcall* FnSkinBlend)(uint8_t* smr, uint8_t* msg);
static FnSkinBlend o_skinBlend = nullptr;
static void __fastcall H_SkinBlend(uint8_t* smr, uint8_t* msg) {
    if (!g_caMode || !o_poseBlend || !CaActive()) { o_skinBlend(smr, msg); return; }
    uint8_t* anim = RpReadPtr(smr + 0x20);
    const uint8_t* curRec = nullptr; const uint8_t* b = nullptr; size_t bytes = 0;
    __try {
        if (anim) {
            const int idx = *reinterpret_cast<int*>(anim + 0x250) & 1;
            curRec = anim + 0x170 + idx * 0x70;
            b = *reinterpret_cast<const uint8_t* const*>(curRec + 0x30);
            const uint8_t* e = *reinterpret_cast<const uint8_t* const*>(curRec + 0x38);
            bytes = (b && e > b) ? size_t(e - b) : 0;
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) { bytes = 0; }
    if (!bytes || bytes % 0x30 || bytes > 0x30 * 2048) { o_skinBlend(smr, msg); return; }
    const double now = Now();
    const uintptr_t key = reinterpret_cast<uintptr_t>(anim);
    AcquireSRWLockExclusive(&g_caLockS);
    CaSkin* r = CaFind(g_caS, 512, key, now);
    if (r && r->key != key) {  // a new slot: keep its buffers' memory, reset the rest
        r->key = key; r->c = CaCore{}; r->c.cut = g_caCutSeen; r->prev.clear(); r->cur.clear(); r->c.lastT = now; r->haveShown = 0;
    }
    if (r) AcquireSRWLockExclusive(&r->lk);
    ReleaseSRWLockExclusive(&g_caLockS);
    if (!r) { o_skinBlend(smr, msg); return; }
    CaPoseOv ov{};
    bool use = false;
    if (r->c.cs != g_caCs) { r->c.cs = g_caCs; InterlockedIncrement(&c_caSSeen); }
    if (!CaSkinStep(r, b, bytes, now)) InterlockedIncrement(&c_caFault);
    if (r->c.stepper) {
        if (r->c.csStep != g_caCs) { r->c.csStep = g_caCs; InterlockedIncrement(&c_caSStep); }
        t_caBones.assign(r->prev.begin(), r->prev.end());
        ov.cur = curRec; ov.prevBones = t_caBones.data(); ov.bytes = bytes; ov.u = float(std::clamp(r->c.raw, 0.0, 1.0)); ov.mode = g_caMode;
        use = true;
    }
    ReleaseSRWLockExclusive(&r->lk);
    if (use) { t_caPose = &ov; InterlockedIncrement(&c_caSSub); }
    o_skinBlend(smr, msg);
    t_caPose = nullptr;
    // What the renderer got: the rep's own bone record (rep +0x180 + its flip index +0x260 x 0x70). A shown hold = the same bones as last
    // frame while the skeleton is moving (it moved this frame or the one before). Measured for stepping skeletons only.
    if (use) {
        const uint8_t* rb = nullptr; const uint8_t* re2 = nullptr;
        __try { const int ri = *reinterpret_cast<int*>(smr + 0x260) & 1; const uint8_t* rec = smr + 0x180 + ri * 0x70;
                rb = *reinterpret_cast<const uint8_t* const*>(rec + 0x30); re2 = *reinterpret_cast<const uint8_t* const*>(rec + 0x38); } __except (EXCEPTION_EXECUTE_HANDLER) { rb = nullptr; }
        uint64_t hh = 0;
        if (rb && re2 > rb && size_t(re2 - rb) <= 0x30 * 2048 && CaSafeHash(rb, size_t(re2 - rb), &hh)) {
            AcquireSRWLockExclusive(&r->lk);
            if (r->key == key) {
                if (r->haveShown && (r->c.mv & 3) && r->shownHash == hh) InterlockedIncrement(&c_caSShownHeld);
                r->shownHash = hh; r->haveShown = 1;
            }
            ReleaseSRWLockExclusive(&r->lk);
        }
    }
}
// Once per frame from CamSmooth (camera hook): cutscene start and end, the log lines, camera cuts for the snaps.
static void CaLogLine(const char* what) {
    Log("CUTSMOOTH cutscene %ld %s after %.1f s (mode %d): entities seen %ld, stepping at 60 %ld, smoothed %ld, snapped %ld, held frames before %ld after %ld"
        " | skeletons seen %ld, stepping %ld, smoothed %ld, held frames before %ld after %ld, restarts %ld | models on helpers seen %ld, stepping %ld, smoothed %ld"
        " | camera held before %ld of %ld frames, cuts %ld | control %ld, faults %ld",
        g_caCs, what, Now() - g_caStartT, g_caMode, c_caESeen, c_caEStep, c_caESm, c_caESnap, c_caESimHeld, c_caEShownHeld,
        c_caSSeen, c_caSStep, c_caSSm, c_caSHeld, c_caSShownHeld, c_caSReset, c_caMSeen, c_caMStep, c_caMSm, c_caCamHeld, c_caCamFrames, c_csSnaps - g_caCutAtStart, c_caCtl, c_caFault);
}
static void CaFrameTick(bool camHeld) {
    if (!g_caMode) { g_caWasOn = false; return; }
    const bool on = CaActive();
    const double now = Now();
    g_caCutSeen = c_csSnaps;
    if (on && !g_caWasOn) {
        ++g_caCs; g_caStartT = g_caLastLogT = now; g_caCutAtStart = c_csSnaps;
        c_caESeen = c_caEStep = c_caESm = c_caESnap = c_caESimHeld = c_caEShownHeld = c_caMSeen = c_caMStep = c_caMSm = 0;
        c_caSSeen = c_caSStep = c_caSSm = c_caSHeld = c_caSSub = c_caSReset = c_caCtl = c_caFault = c_caCamHeld = c_caCamFrames = c_caSShownHeld = 0;
        Log("CUTSMOOTH cutscene %ld started (%s)", g_caCs, (g_pCap60 && *g_pCap60) ? "cutscene flag on" : "Sequence ride");
    }
    if (on) {
        InterlockedIncrement(&c_caCamFrames);
        if (camHeld) InterlockedIncrement(&c_caCamHeld);
        if (now - g_caLastLogT >= 10.0) { g_caLastLogT = now; CaLogLine("so far"); }
    }
    if (!on && g_caWasOn) CaLogLine("ended");
    g_caWasOn = on;
}
static bool CaHook(uint8_t* a, void* fn, void** orig, const char* what) {
    if (*orig) return true;
    MH_STATUS x = MH_CreateHook(a, fn, orig);
    if (x == MH_OK) x = MH_EnableHook(a);
    Log("CUTSMOOTH hook on %s exe+0x%llx: %s", what, (unsigned long long)(a - g_base), MH_StatusToString(x));
    if (x != MH_OK) { *orig = nullptr; return false; }
    return true;
}
static void CaSet(int mode) {
    mode = std::clamp(mode, 0, 2);
    if (mode) {
        if (!g_sigs[S_REPUPD].at || !g_sigs[S_REPBLEND].at || !g_sigs[S_REPINTERP].at || !g_sigs[S_ENTPRE].at || !g_sigs[S_MRBLEND].at || !g_sigs[S_MODELCUR].at
            || !g_sigs[S_SKINBLEND].at || !g_sigs[S_SKINLAYOUT].at || !g_sigs[S_POSEBLEND].at) {
            Log("CUTSMOOTH: a signature is missing (rep %p, model %p, current %p, skin %p, skin layout %p, pose blend %p), stays off", g_sigs[S_REPUPD].at,
                g_sigs[S_MRBLEND].at, g_sigs[S_MODELCUR].at, g_sigs[S_SKINBLEND].at, g_sigs[S_SKINLAYOUT].at, g_sigs[S_POSEBLEND].at);
            g_caMode = 0;
            return;
        }
        if (!g_modelCur) g_modelCur = reinterpret_cast<FnModelCur>(g_sigs[S_MODELCUR].at);
        bool ok = CaHook(g_sigs[S_POSEBLEND].at, reinterpret_cast<void*>(&H_PoseBlend), reinterpret_cast<void**>(&o_poseBlend), "the pose blend")
               && CaHook(g_sigs[S_SKINBLEND].at, reinterpret_cast<void*>(&H_SkinBlend), reinterpret_cast<void**>(&o_skinBlend), "SkinnedModelRep MsgUpdateBlending")
               && CaHook(g_sigs[S_MRBLEND].at, reinterpret_cast<void*>(&H_MrBlend), reinterpret_cast<void**>(&o_mrBlend), "ModelRep MsgUpdateBlending")
               && CaHook(g_sigs[S_REPUPD].at, reinterpret_cast<void*>(&H_RepUpd), reinterpret_cast<void**>(&o_repUpd), "EntityRep::Update");
        if (!ok) { g_caMode = 0; return; }
    }
    g_caMode = mode;
    Log("FIX cutscene smoothing of everything %d (0 off, 1 entities, skeletons and helper models that step at 59.94 Hz shown between their last two poses, 2 control)", g_caMode);
}

// Game thread, at the start of game_view_update.
static void RiderProbeFrame() {
    if (!g_rpOn || !g_rpRec) return;
    double shown[3] = {0, 0, 0};
    if (uint8_t* s0 = RpGetSam()) if (uint8_t* rp = RpReadPtr(s0 + 0x60)) { __try { memcpy(shown, rp + 0xa0, 24); } __except (EXCEPTION_EXECUTE_HANDLER) {} }
    if (g_rpN > 0) { RiderRec& p = g_rpRec[g_rpN - 1]; memcpy(p.cam, g_lastCam, 24); memcpy(p.scam, g_csOutCam, 24); memcpy(p.shB, shown, 24); }
    if (g_rpN >= g_rpMax) { g_rpOn = 0; RiderProbeDump(); return; }
    RiderRec& r = g_rpRec[g_rpN++];
    memset(&r, 0, sizeof(r));
    r.t = UsNow();
    r.cap60 = g_pCap60 ? *g_pCap60 : 255;
    if (g_module) { r.clock = *reinterpret_cast<double*>(g_module + 0x60 + 0x30); r.pause = int16_t(*reinterpret_cast<int32_t*>(g_module + 0x20)); }
    uint8_t* w = g_pPhysWorld ? RpReadPtr(reinterpret_cast<uint8_t*>(g_pPhysWorld)) : nullptr;
    if (w) {
        __try {
            r.pRaw = *reinterpret_cast<float*>(w + 0x2fc); r.pStep = *reinterpret_cast<float*>(w + 0x90); r.pAcc = *reinterpret_cast<float*>(w + 0x94);
            r.pSim = *reinterpret_cast<float*>(w + 0x9c); r.pAlpha = *reinterpret_cast<float*>(w + 0x304); r.pSkip = *(w + 0x308);
        } __except (EXCEPTION_EXECUTE_HANDLER) {}
    }
    uint8_t* sam = RpGetSam();
    r.samEnt = reinterpret_cast<uint64_t>(sam);
    memcpy(r.shA, shown, 24); r.scPhase = float(g_scPhase); r.scRide = g_scRide ? 1 : 0;
    if (sam) {
        RiderReadEnt(sam, r.sam, r.samR);
        uint8_t* par = RpReadPtr(sam + 0x70);
        r.parEnt = reinterpret_cast<uint64_t>(par);
        if (par) RiderReadEnt(par, r.par, r.parR);
    }
    AcquireSRWLockExclusive(&g_rpLock);
    RpAcc a = g_rpAcc;
    g_rpAcc.nSeq = 0; g_rpAcc.nLoc = 0;
    ReleaseSRWLockExclusive(&g_rpLock);
    r.nSeq = uint8_t(a.nSeq); r.nLoc = uint8_t(a.nLoc);
    for (int k = 0; k < 4 && k < a.nSeq; ++k) r.seq[k] = a.seq[k];
    for (int k = 0; k < a.nLoc && k < 8; ++k) if (sam && a.loc[k] == sam) r.samOnLoc = 1;
    if (a.nLoc > 0) {
        uint8_t* e = (a.loc[0] == sam && a.nLoc > 1) ? a.loc[1] : a.loc[0];
        r.locEnt0 = reinterpret_cast<uint64_t>(e);
        if (e) RiderReadEnt(e, r.loc0, nullptr);
    }
}

static void* __fastcall H_Gvu(uint8_t* mgr, void* timer) {
    g_gvuTid = GetCurrentThreadId();
    InterlockedIncrement64(&c_gvu);
    g_lastMgr = mgr;
    const uint64_t t0 = UsNow();
    RiderProbeFrame();
    RiderParentUpdate();
    SeqSmoothLog();
    PerFrameGame();
    CsCheckRecords(mgr, 1);  // last frame's records, after the render side had them
    __try {
        const int32_t nvp = *reinterpret_cast<int32_t*>(mgr + 0x88);
        uint8_t* vp0 = nvp > 0 ? **reinterpret_cast<uint8_t***>(mgr + 0x90) : nullptr;
        if (vp0 && o_setRects) {
            const int want = g_vrEyes && (StereoAllowed() || !g_vr.load()) ? (g_altEye && g_vr.load() ? 3 : 2) : 1;
            const int32_t nr = *reinterpret_cast<int32_t*>(vp0 + 0x5f8);
            uint8_t* arr = *reinterpret_cast<uint8_t**>(vp0 + 0x600);
            int32_t full[4] = {};
            bool gameRect = false;  // build 189: one rectangle the game set itself (not our alternate eye half)
            if (arr && nr > 0) {
                memcpy(full, arr, 16);
                if (nr == 2) { full[0] = std::min(full[0], reinterpret_cast<int32_t*>(arr + 0x30)[0]); full[2] = std::max(full[2], reinterpret_cast<int32_t*>(arr + 0x30)[2]); }
                else if (g_rectsFor == 3 && nr == 1) {
                    // Alternate eye: the one rectangle is the left half we set. In cutscenes the game puts back its own full
                    // rectangle; doubling that made it render 2x wide (13776) and each eye showed only 2/3 (build 189 fix).
                    if (full[0] == g_rects[0] && full[1] == g_rects[1] && full[2] == g_rects[2] && full[3] == g_rects[3]) full[2] = full[0] + 2 * (full[2] - full[0]);
                    else { gameRect = true; static LONG s_gameRectLogs = 0; if (InterlockedIncrement(&s_gameRectLogs) <= 20) Log("VIEWS alternate eye: the game set its own rectangle %d,%d..%d,%d (ours %d..%d): set the halves again", full[0], full[1], full[2], full[3], g_rects[0], g_rects[2]); }
                }
            }
            bool gameTwo = false;  // build 286 lab
            if (g_rectFix && arr && nr == 2 && g_rectsFor == 2) {
                const int32_t* a0 = reinterpret_cast<int32_t*>(arr); const int32_t* a1 = reinterpret_cast<int32_t*>(arr + 0x30);
                if (memcmp(a0, g_rects, 16) != 0 || memcmp(a1, g_rects + 4, 16) != 0) {
                    gameTwo = true; InterlockedIncrement(&c_rectFixed);
                    static LONG s_l = 0; if (InterlockedIncrement(&s_l) <= 20) Log("LAB rectfix: the game set two rectangles %d..%d and %d..%d (ours %d..%d, %d..%d): set the halves again", a0[0], a0[2], a1[0], a1[2], g_rects[0], g_rects[2], g_rects[4], g_rects[6]);
                    full[0] = std::min(a0[0], a1[0]); full[1] = std::min(a0[1], a1[1]); full[2] = std::max(a0[2], a1[2]); full[3] = std::max(a0[3], a1[3]);
                }
            }
            static int rectsSwapped = 0;
            const bool sizeChanged = g_rectsFor == want && ((full[2] != (want == 3 ? 2 * g_rects[2] - g_rects[0] : std::max(g_rects[2], g_rects[6]))) || full[3] != g_rects[3] || rectsSwapped != g_swapRects);
            rectsSwapped = g_swapRects;
            if (arr && full[2] > full[0] && full[3] > full[1] && (nr != (want == 3 ? 1 : want) || g_rectsFor != want || sizeChanged || gameRect || gameTwo)) {
                int32_t* r = g_rects;
                r[0] = full[0]; r[1] = full[1]; r[2] = full[2]; r[3] = full[3];
                r[4] = full[0]; r[5] = full[1]; r[6] = full[2]; r[7] = full[3];
                if (want == 2) {
                    const int32_t mid = (full[0] + full[2]) / 2;
                    if (g_swapRects) { r[0] = mid; r[2] = full[2]; r[4] = full[0]; r[6] = mid; }  // view 0 right half, view 1 left half
                    else { r[2] = mid; r[4] = mid; }
                } else if (want == 3) {
                    const int32_t mid = (full[0] + full[2]) / 2;
                    r[2] = mid; r[6] = mid;
                }
                struct { int32_t count, pad; int32_t* p; } list = {want == 3 ? 1 : want, 0, r};
                o_setRects(vp0, &list, 0);
                g_rectsFor = want;
                g_renderW = full[2] - full[0];
                g_renderH = full[3] - full[1];
                Log("VIEWS %d rectangle(s) over %dx%d (left eye 0..%d, right eye %d..%d)", want, g_renderW, g_renderH, r[2], r[4], r[6]);
            }
        }
        if (InterlockedExchange(&g_vpDump, 0)) {  // build 286 lab
            const int32_t n = *reinterpret_cast<int32_t*>(mgr + 0x88);
            uint8_t** vps = *reinterpret_cast<uint8_t***>(mgr + 0x90);
            const uint8_t* vm = (g_pViewModes && *g_pViewModes) ? *g_pViewModes : nullptr;
            Log("VPDUMP %d viewport(s), view modes %d %d %d %d, main view %d", n, vm ? vm[0] : -9, vm ? vm[1] : -9, vm ? vm[2] : -9, vm ? vm[3] : -9, g_pMainViewIndex ? *g_pMainViewIndex : -9);
            for (int i = 0; i < n && i < 8 && vps; ++i) {
                uint8_t* vp = vps[i];
                if (!vp) { Log("VPDUMP vp %d null", i); continue; }
                const int32_t nr = *reinterpret_cast<int32_t*>(vp + 0x5f8);
                const int32_t* ar = *reinterpret_cast<int32_t**>(vp + 0x600);
                char buf[400]; int o = snprintf(buf, sizeof buf, "VPDUMP vp %d %p: %d rect(s)", i, vp, nr);
                for (int k = 0; k < nr && k < 4 && ar; ++k) o += snprintf(buf + o, sizeof buf - o, " [%d %d %d %d]", ar[k * 12], ar[k * 12 + 1], ar[k * 12 + 2], ar[k * 12 + 3]);
                Log("%s", buf);
            }
        }
        {  // build 286 lab MirrorMono: the private room sink mirror sets view 0's mode to 2 and both views to the whole width:
           // the game draws the mirror's reflection with view 0. Leave view 0 to the game, draw view 1 in the right half, both eyes get it.
            const int32_t n = *reinterpret_cast<int32_t*>(mgr + 0x88);
            uint8_t* v0 = n > 0 ? **reinterpret_cast<uint8_t***>(mgr + 0x90) : nullptr;
            const uint8_t* vm = (g_pViewModes && *g_pViewModes) ? *g_pViewModes : nullptr;
            if (v0 && o_setRects && vm) {
                const int32_t nr = *reinterpret_cast<int32_t*>(v0 + 0x5f8);
                int32_t* arr = *reinterpret_cast<int32_t**>(v0 + 0x600);
                const bool want = g_mirrorMono && g_rectsFor == 2 && vm[0] == 2 && nr == 2 && arr && g_renderW > 0;
                if (want) {
                    const int32_t W = g_renderW, H = g_renderH;
                    int32_t* a1 = reinterpret_cast<int32_t*>(reinterpret_cast<uint8_t*>(arr) + 0x30);
                    if (!(a1[0] == W / 2 && a1[2] == W && a1[1] == 0 && a1[3] == H)) {
                        memcpy(g_mirrorRects, arr, 16);
                        g_mirrorRects[4] = W / 2; g_mirrorRects[5] = 0; g_mirrorRects[6] = W; g_mirrorRects[7] = H;
                        struct { int32_t count, pad; int32_t* p; } list = {2, 0, g_mirrorRects};
                        o_setRects(v0, &list, 0);
                        if (!g_mirrorActive) InterlockedIncrement(&c_mirrorScenes);
                        g_mirrorActive = 1;
                        Log("LAB mirrormono: view 0 mode 2, game rectangles %d..%d: view 0 left to the game, view 1 drawn in %d..%d, both eyes get it", g_mirrorRects[0], g_mirrorRects[2], W / 2, W);
                    }
                } else if (g_mirrorActive) {
                    g_mirrorActive = 0;
                    if (g_rectsFor == 2 && arr) {
                        struct { int32_t count, pad; int32_t* p; } list = {2, 0, g_rects};
                        o_setRects(v0, &list, 0);
                    }
                    Log("LAB mirrormono: view 0 mode %d again, eye halves set back (%d..%d, %d..%d)", vm[0], g_rects[0], g_rects[2], g_rects[4], g_rects[6]);
                }
            }
        }
        CsProbeFrame(g_mainCallsThisFrame);
        g_mainCallsThisFrame = 0;
        if (g_rectsFor == 3) { g_altParity ^= 1; InterlockedIncrement(&c_altEye[g_altParity]); }
        if (MirStereo()) { g_mirParity ^= 1; InterlockedIncrement(&c_mirEye[g_mirParity]); }
        Seq('V', 0);
        if (g_rectsFor == 2 && g_modeFix && g_pViewModes && *g_pViewModes) (*g_pViewModes)[1] = 0;
        if (g_rectsFor == 2 && g_mode0Fix && g_pViewModes && *g_pViewModes) {  // build 286 lab: the private room mirror sets view 0's mode to 2
            uint8_t& m0 = (*g_pViewModes)[0];
            if (m0 != 0) { if (!g_mode0Seen) { g_mode0Seen = 1; Log("LAB view 0 mode was %d, set to 0 (mode0fix)", int(m0)); } InterlockedIncrement(&c_mode0Fixed); m0 = 0; }
        }
        OcclusionForViews(g_rectsFor == 2);
    } __except (EXCEPTION_EXECUTE_HANDLER) { Log("VIEWS view manager read faulted"); }
    t_modUs += UsNow() - t0;
    void* gr = o_gvu(mgr, timer);
    if (g_gtrMax) GTrace('G', g_poseSerial, uint32_t(UsNow() - t0), 0, true);
    CsCheckRecords(mgr, 0);
    if (g_csProbe) {  // the viewport's rectangle entries (0x30 bytes each) after the view build, logged when they change
        __try {
            const int32_t nvp = *reinterpret_cast<int32_t*>(mgr + 0x88);
            uint8_t* vp0 = nvp > 0 ? **reinterpret_cast<uint8_t***>(mgr + 0x90) : nullptr;
            const int32_t nr = vp0 ? *reinterpret_cast<int32_t*>(vp0 + 0x5f8) : 0;
            uint8_t* arr = vp0 ? *reinterpret_cast<uint8_t**>(vp0 + 0x600) : nullptr;
            static int32_t last[24]; static int lastN = -1; static double lastT = 0;
            if (arr && nr >= 1 && nr <= 2) {
                int32_t cur[24] = {};
                memcpy(cur, arr, nr * 0x30);
                if ((nr != lastN || memcmp(cur, last, sizeof(cur)) != 0) && Now() - lastT > 0.5) {
                    lastT = Now(); lastN = nr; memcpy(last, cur, sizeof(cur));
                    const float* f = reinterpret_cast<const float*>(cur);
                    Log("CSRECT %d entries: [0] %d %d %d %d | %d %d %d %d | %g %g %g %g ; [1] %d %d %d %d | %d %d %d %d | %g %g %g %g", nr,
                        cur[0], cur[1], cur[2], cur[3], cur[4], cur[5], cur[6], cur[7], f[8], f[9], f[10], f[11],
                        cur[12], cur[13], cur[14], cur[15], cur[16], cur[17], cur[18], cur[19], f[20], f[21], f[22], f[23]);
                }
            }
        } __except (EXCEPTION_EXECUTE_HANDLER) {}
    }
    return gr;
}

// HOOK_MAP 9.5: the final TAA pass uses only the main rectangle's size, never its origin. Hand it the whole target.
static volatile LONG c_mainRect = 0;
using FnMainRect = int32_t*(__fastcall*)(void*, int32_t*);
static FnMainRect o_mainRect;
static int32_t g_lastMainRect[4];
static int32_t* __fastcall H_MainRect(void* mgr, int32_t* out) {
    int32_t* r = o_mainRect(mgr, out);
    InterlockedIncrement(&c_mainRect);
    if (r && r[0] != 0x7fffffff) {
        if (g_fullRect && g_rectsFor == 2) { r[0] = 0; r[1] = 0; }
        memcpy(g_lastMainRect, r, 16);
    }
    return r;
}

// After the final composite (game thread): the frame's scene and UI pictures and their states go to the Present thread.
static void* __fastcall H_Final(void* a, void* b, void* c, void* d, void* e, void* f, void* g, void* h) {
    void* r = o_final(a, b, c, d, e, f, g, h);
    Seq('F', 0);
    InterlockedIncrement64(&c_final);
    if (!g_vr.load() || !g_copy) return r;
    const uint64_t t0 = UsNow();
    ID3D12Resource* scene = CachedResource(0x08);
    ID3D12Resource* ui = CachedResource(0x00);
    // With an upscaler (DLSS) the scene picture (+0x08) is the smaller render size and the upscaled one is +0x18 (HOOK_MAP 8):
    // take +0x18 when it has the full render size and +0x08 does not.
    if (scene && g_renderW > 0) {
        const D3D12_RESOURCE_DESC sd = scene->GetDesc();
        if (int(sd.Width) != g_renderW) {
            ID3D12Resource* up = CachedResource(0x18);
            if (up) {
                const D3D12_RESOURCE_DESC ud = up->GetDesc();
                if (int(ud.Width) == g_renderW && int(ud.Height) == g_renderH) {
                    static bool logged = false;
                    if (!logged) { logged = true; Log("COPY eyes from the upscaled picture (%llux%u) instead of the scene (%llux%u)", (unsigned long long)ud.Width, ud.Height, (unsigned long long)sd.Width, sd.Height); }
                    scene = up;
                }
            }
        }
    }
    g_watch[0] = scene;
    g_watch[1] = ui;
    if (scene && g_watchSeen[0].load()) {
        const uint64_t head = g_fifoHead.load();
        FrameMsg& m = g_fifo[head % kFifo];
        m.serial = g_poseValid ? g_poseSerial : 0;
        m.scene = scene;
        m.sceneState = g_watchState[0].load();
        m.ui = ui && g_watchSeen[1].load() ? ui : nullptr;
        m.uiState = g_watchState[1].load();
        m.rect[0] = 0; m.rect[1] = 0; m.rect[2] = g_renderW; m.rect[3] = g_renderH;
        m.mono = g_rectsFor != 2 && g_rectsFor != 3;
        m.altEye = g_rectsFor == 3 ? g_altParity : -1;
        // Scene not drawn this frame (frame scratch under HeldOneViewMB) and last drawn with one view: left half only.
        m.leftOnly = g_heldOneViewMono && !m.mono && g_lastDrawnViews.load() == 3 && g_scratchLast.load() < g_heldOneViewMb.load() * 1048576u;
        if (m.leftOnly) m.altEye = -1;
        m.rightOnly = !m.mono && !m.leftOnly && g_rectsFor == 2 && g_mirrorActive;
        if (m.rightOnly && MirStereo()) m.altEye = g_mirParity;  // build 288 lab: only this eye was drawn, in the right half
        m.marks.n = 0;
        if (g_mkMode == 1 && g_mkDrawn && g_mkSerial == m.serial && !m.mono && !m.leftOnly && !m.rightOnly) m.marks = g_mkFrame;
        m.uiPass = g_onceNow ? 1 : g_onceTest ? 2 : 0;
        g_onceNow = g_onceTest = false;
        if (g_gtrMax) GTrace('F', m.serial);
        g_fifoHead = head + 1;
        if (head + 1 - g_fifoTail.load() > kFifo - 1) g_fifoTail = head + 2 - kFifo;
    }
    t_modUs += UsNow() - t0;
    return r;
}

static double g_lastStereoT = 0;
static void* __fastcall H_Present(void* sc) {
    InterlockedIncrement64(&c_present);
    Seq('P', 0);
    {
        int st = g_censusState.load();
        if (st == 1) { g_censusN = 0; g_censusState = 2; }
        else if (st == 2) g_censusState = 3;
    }
    ++g_presentCount;
    const uint64_t t0 = UsNow();
    if (g_vr.load()) {
        const uint64_t tail = g_fifoTail.load(), head = g_fifoHead.load();
        bool stereo = false;
        if (tail < head) {
            const FrameMsg m = g_fifo[tail % kFifo];
            g_fifoTail = tail + 1;
            if (m.serial && !m.mono && !MovieOnScreen()) {
                stereo = true;
                g_lastStereoT = Now();
                const bool heldWhole = (g_heldMenuOn && g_heldMenuWhole && !g_uiFull) || m.uiPass == 1;
                XrSetUiCrop(heldWhole ? std::clamp(static_cast<int>(g_heldMenuMargin), 0, 400) / 1000.0f : -1.0f);
                static bool s_leftOnly = false;
                if (m.leftOnly != s_leftOnly) {
                    s_leftOnly = m.leftOnly;
                    Log("HELDVIEW %s", m.leftOnly ? "held picture drawn with one view: both eyes get its left half" : "scene drawn again: eyes from their own halves");
                }
                int halfRect[4] = {m.rect[0], m.rect[1], m.rect[0] + (m.rect[2] - m.rect[0]) / 2, m.rect[3]};
                int rightRect[4] = {m.rect[0] + (m.rect[2] - m.rect[0]) / 2, m.rect[1], m.rect[2], m.rect[3]};
                // build 288 lab MirrorStereo: one eye drawn in the right half; XrSubmitFrame reads an alternate eye from the left
                // half of the rectangle it gets, so give it one twice as wide that starts at the right half
                const bool mirAlt = m.rightOnly && m.altEye >= 0;
                int mirRect[4] = {rightRect[0], m.rect[1], rightRect[0] + 2 * (rightRect[2] - rightRect[0]), m.rect[3]};
                const bool ok = XrSubmitFrame(m.scene, m.sceneState, m.leftOnly ? halfRect : mirAlt ? mirRect : m.rightOnly ? rightRect : m.rect, m.ui, m.uiState, m.serial,
                                              m.leftOnly || (m.rightOnly && !mirAlt), !(g_uiFull || heldWhole), mirAlt ? m.altEye : m.rightOnly ? -1 : m.altEye,
                                              m.marks.n && !g_uiFull && !heldWhole ? &m.marks : nullptr, m.uiPass);
                if (!ok) InterlockedIncrement64(&c_submitFail);
                if (g_gtrMax) GTrace('P', m.serial, ok ? 1 : 0, uint32_t(head - tail));
            }
        } else {
            InterlockedIncrement64(&c_fifoEmpty);
        }
        // Frozen world behind the pause screen (build 192): only while the game has stayed paused since the last two-eye frame,
        // so the title, a fresh load from the title and movies keep the void. Pause count back to 0 without a stereo frame ends it.
        {
            static bool pausedFromPlay = false;
            const int32_t pause = g_module ? *reinterpret_cast<int32_t*>(g_module + 0x20) - (g_freeze ? 1 : 0) : 0;
            // Unpausing: the game's pause count drops to 0 about 2 s before the first two-eye frame (RigB, build 192), so the
            // void only comes back after 3 s at pause 0 with no two-eye frame (a load from play).
            static double zeroSince = 0;
            if (stereo) { pausedFromPlay = true; zeroSince = 0; }
            else if (pause > 0) zeroSince = 0;
            else {
                if (zeroSince == 0) zeroSince = Now();
                if (Now() - zeroSince > 3.0 && Now() - g_lastStereoT > 0.5) pausedFromPlay = false;
            }
            XrSetPauseWorldNow(pausedFromPlay && !MovieOnScreen());
        }
        // No 3D world for a while (title, menus, loading, pause): the game's own picture goes on a flat screen.
        if (!stereo && (Now() - g_lastStereoT > 0.5 || MovieOnScreen())) {
            __try {
                IDXGISwapChain3* chain = sc ? *reinterpret_cast<IDXGISwapChain3**>(static_cast<uint8_t*>(sc) + 0x30) : nullptr;
                ID3D12Resource* bb = nullptr;
                if (chain && SUCCEEDED(chain->GetBuffer(chain->GetCurrentBackBufferIndex(), IID_PPV_ARGS(&bb))) && bb) {
                    XrSubmitScreen(bb, D3D12_RESOURCE_STATE_PRESENT);
                    bb->Release();
                }
            } __except (EXCEPTION_EXECUTE_HANDLER) {}
        }
    }
    const uint64_t t1 = UsNow();
    void* r = o_present(sc);
    const uint64_t t2 = UsNow();
    t_subUs += t1 - t0; MaxU(t_subMax, t1 - t0);
    t_presUs += t2 - t1; MaxU(t_presMax, t2 - t1);
    return r;
}

// ---------------------------------------------------------------- pacing: the game's limiter is skipped, the mod caps at the headset's real rate
static double g_nextDeadline = 0.0;
static double g_knownHz = 0.0;
// The full rate is remembered per headset (by the name OpenXR reports): a rate learned on one headset (or the lab's 144 Hz
// fake) must not make a later 72 Hz headset look like a smoothing runtime at half rate (RigB 2026-11-24 capped at 144).
static std::wstring g_hzKey = L"HeadsetHz";     // the highest full rate seen for this headset (saved)
static double g_lowSince = 0.0;
static double g_lastFrameT = 0.0;
static double CapHz() {
    if (g_cap > 0) return g_cap;
    const int64_t p = XrPeriodNs();
    const double now = Now();
    if (p > 0) {
        const double hz = 1e9 / double(p);
        if (hz >= 30 && hz <= 250) {
            if (g_knownHz <= 0 || hz > g_knownHz * 1.03) {
                Log("PACE headset rate %.2f Hz (was %.2f): the mod caps the game here", hz, g_knownHz);
                g_knownHz = hz;
                IniPut(L"VR", g_hzKey.c_str(), int(hz + 0.5));
                g_lowSince = 0;
            } else if (hz < g_knownHz * 0.97) {
                // Lower: a runtime's smoothing halves or thirds the period; follow only a steady, different rate.
                const double ratio = hz / g_knownHz;
                const bool smoothing = fabs(ratio - 0.5) < 0.03 || fabs(ratio - 2.0 / 3.0) < 0.03 || fabs(ratio - 1.0 / 3.0) < 0.03;
                if (smoothing) g_lowSince = 0;
                else if (g_lowSince == 0) g_lowSince = now;
                else if (now - g_lowSince > 20.0) {
                    Log("PACE the headset rate is now %.2f Hz (steady 20 s), following it", hz);
                    g_knownHz = hz;
                    IniPut(L"VR", g_hzKey.c_str(), int(hz + 0.5));
                    g_lowSince = 0;
                }
            } else {
                g_lowSince = 0;
            }
        }
    }
    return g_knownHz > 0 ? g_knownHz : 72.0;
}
static void* __fastcall H_Limiter(void* game) {
    if (g_cap60Force >= 0 && g_pCap60) *g_pCap60 = uint8_t(g_cap60Force);
    InterlockedIncrement64(&c_limiter);
    const double t0 = Now();
    if (g_lastFrameT > 0) {
        const uint64_t fu = uint64_t((t0 - g_lastFrameT) * 1e6);
        t_frameUs += fu; MaxU(t_frameMax, fu); ++t_frames;
        const int64_t pn = XrPeriodNs();  // frames longer than 1.25 headset periods: the headset shows a held frame
        if (pn > 0 && double(fu) > 1.25 * double(pn) / 1000.0) ++t_longFrames;
    }
    void* r = nullptr;
    if (g_limiter || !g_vr.load()) {
        r = o_limiter(game);
    } else {
        const double period = 1.0 / CapHz();
        double now = Now();
        // Deadline cap: next deadline = previous + period; more than a period late re-anchors on now (no wait), so one late
        // frame never halves the rate.
        g_nextDeadline += period;
        if (g_nextDeadline == period || now - g_nextDeadline > period) g_nextDeadline = now;
        while ((now = Now()) < g_nextDeadline) {
            if (g_nextDeadline - now > 0.002) Sleep(1); else YieldProcessor();
        }
    }
    const double t1 = Now();
    const uint64_t cu = uint64_t((t1 - t0) * 1e6);
    t_capUs += cu; MaxU(t_capMax, cu);
    if (g_gtrMax) GTrace('L', g_poseSerial, g_lastFrameT > 0 ? uint32_t((t0 - g_lastFrameT) * 1e6) : 0, uint32_t(cu));
    g_lastFrameT = t1;
    return r;
}

// ---------------------------------------------------------------- first person (HOOK_MAP 20, build 57)
// The game's own first person camera is its "Subjective" camera module (module 2). The look-around first person (marker, compass,
// BB) leaves it when Sam moves; the script function SetEnableForceSubjectiveCameraMode (used for the truck, bike and turret views)
// sets bit 7 of DSCameraInterface+0x29c, and with that bit the module's stay check keeps it on. The mod sets that bit on the game
// thread every frame while View is First person (the radio prologue clears it), and clears it once when View goes back.
static std::atomic<int> g_fpWanted{0};
static int g_fpSetByUs = 0;
static float g_fpInterp = 0.3f;  // seconds, the game's blend into the module (DSCameraInterface+0x208)
static uint8_t** g_camIface = nullptr;  // exe global holding the DSCameraInterface pointer
static std::atomic<uint32_t> c_fpReasserts{0}, c_subjCalls{0}, c_subjStay{0};
using FnSubjCheck = bool(__fastcall*)(void*);
static FnSubjCheck o_subjCheck;
static std::atomic<uint8_t*> g_subjMod{nullptr};
static std::atomic<int> g_fpHudClear{0};
static std::atomic<uint32_t> g_fpPcClear{0};
static uint8_t** g_gameState = nullptr;              // exe global holding the DSGameState pointer; +8 = 64-bit script state bits
static std::atomic<uint64_t> g_gsClear{0};           // lab: script state bits cleared every frame on the game thread
static uint64_t GameState2() { uint8_t* g = g_gameState ? *g_gameState : nullptr; return g ? *reinterpret_cast<uint64_t*>(g + 8) : 0; }  // lab: bits cleared in the player camera component's +0x5b0 dword each check  // lab bits: 1 cam+0x1478 bit 0x40, 2 cam+0x147c bit 0x08, 4 player cam component +0x5b0 bit 4
static uint8_t* SubjCam() { uint8_t* m = g_subjMod.load(); return m ? *reinterpret_cast<uint8_t**>(m + 8) : nullptr; }
static uint8_t* SubjPc() {
    uint8_t* m = g_subjMod.load();
    uint8_t* e = m ? *reinterpret_cast<uint8_t**>(m + 0x28) : nullptr;
    return e ? *reinterpret_cast<uint8_t**>(e + 0x428) : nullptr;
}
static bool __fastcall H_SubjCheck(void* mod) {
    const bool r = o_subjCheck(mod);
    g_subjMod = static_cast<uint8_t*>(mod);
    c_subjCalls.fetch_add(1, std::memory_order_relaxed);
    if (r) c_subjStay.fetch_add(1, std::memory_order_relaxed);
    if (const int c = g_fpHudClear.load()) {
        if (uint8_t* cam = SubjCam()) {
            if (c & 1) cam[0x1478] &= ~0x40;
            if (c & 2) cam[0x147c] &= ~0x08;
        }
        if (c & 4) if (uint8_t* pc = SubjPc()) pc[0x5b0] &= ~0x04;
    }
    if (const uint32_t m = g_fpPcClear.load()) if (uint8_t* pc = SubjPc()) *reinterpret_cast<uint32_t*>(pc + 0x5b0) &= ~m;
    return r;
}
// Camera mode events: counted per id (lab), and id 2 (sent on entering first person) skipped while the mod holds first person and
// [Fix] FirstPersonHud is on.
static std::atomic<uint32_t> c_camEvent[16], c_camEventSkipped{0};
static std::atomic<int> g_fpHudEvent{0};
using FnCamEvent = void(__fastcall*)(void*, int);
static FnCamEvent o_camEvent;
static void __fastcall H_CamEvent(void* cam, int id) {
    c_camEvent[id & 15].fetch_add(1, std::memory_order_relaxed);
    if (id == 2 && g_fpHudEvent.load() && g_fpWanted.load()) { c_camEventSkipped.fetch_add(1, std::memory_order_relaxed); return; }
    o_camEvent(cam, id);
}
static void FirstPersonTick() {
    if (const uint64_t m = g_gsClear.load()) if (uint8_t* g = g_gameState ? *g_gameState : nullptr) *reinterpret_cast<uint64_t*>(g + 8) &= ~m;
    if (!g_camIface) return;
    uint8_t* ci = *g_camIface;
    if (!ci) return;
    const bool want = g_fpWanted.load() != 0;
    uint8_t& flags = ci[0x29c];
    if (want) {
        if (!(flags & 0x80)) {
            flags |= 0x80;
            *reinterpret_cast<float*>(ci + 0x208) = g_fpInterp;
            if (g_fpSetByUs) c_fpReasserts.fetch_add(1, std::memory_order_relaxed);
            else Log("FP force first person on (interface %p, flags now %#x)", ci, flags);
            g_fpSetByUs = 1;
        }
    } else if (g_fpSetByUs) {
        flags &= 0x7f;
        *reinterpret_cast<float*>(ci + 0x208) = -1.0f;  // as the game's own clear (exe+0x32a913d)
        g_fpSetByUs = 0;
        Log("FP force first person off (flags now %#x)", flags);
    }
}
static void ApplyFirstPerson(bool on, const char* why) {
    g_fpWanted = on ? 1 : 0;
    Log("FP view %s requested (%s)%s", on ? "first person" : "third person", why, g_camIface ? "" : ": signature missing, view unchanged");
}
static void FirstPersonProbeLog() {
    {   // lab: game camera position, heading and pitch (degrees; z up), for the control checks
        const float hd = std::atan2(g_lastFwd[1], g_lastFwd[0]) * 57.29578f, pt = std::asin(std::clamp(g_lastFwd[2], -1.0f, 1.0f)) * 57.29578f;
        Log("FP camera %.3f %.3f %.3f heading %.2f pitch %.2f", g_lastCam[0], g_lastCam[1], g_lastCam[2], hd, pt);
    }
    uint8_t* ci = g_camIface ? *g_camIface : nullptr;
    uint8_t* cam = SubjCam();
    uint8_t* pc = SubjPc();
    Log("FP probe: interface %p flags %#x interp %.2f | wanted %d set %d re-set %u | subjective stay checks %u, stay %u | module %p camera %p +1478 %#x +147b %#x +147c %#x | player camera %p +5b0 %#x | lab clear %d",
        ci, ci ? ci[0x29c] : 0, ci ? *reinterpret_cast<float*>(ci + 0x208) : 0.0f, g_fpWanted.load(), g_fpSetByUs, c_fpReasserts.load(), c_subjCalls.load(), c_subjStay.load(),
        g_subjMod.load(), cam, cam ? cam[0x1478] : 0, cam ? cam[0x147b] : 0, cam ? cam[0x147c] : 0, pc, pc ? *reinterpret_cast<uint32_t*>(pc + 0x5b0) : 0, g_fpHudClear.load());
    {
        char b[256]; int n = 0;
        for (int i = 0; i < 16; ++i) if (const uint32_t v = c_camEvent[i].load()) n += sprintf_s(b + n, sizeof b - n, " %d:%u", i, v);
        if (!n) b[0] = 0;
        Log("FP camera events sent (id:count)%s | id 2 skipped %u | HUD event block %d", b, c_camEventSkipped.load(), g_fpHudEvent.load());
    }
    Log("FP game state2 %#llx (HUD hide immediately %d, fade out %d), lab clear %#llx", (unsigned long long)GameState2(), (GameState2() & 0x2000) ? 1 : 0, (GameState2() & 0x4000) ? 1 : 0,
        (unsigned long long)g_gsClear.load());
}
static void* __fastcall H_Gmu(uint8_t* m) {
    if (g_cap60Force >= 0 && g_pCap60) *g_pCap60 = uint8_t(g_cap60Force);
    FirstPersonTick();
    InterlockedIncrement64(&c_gmu);
    g_module = m;
    if (g_freeze) {
        int32_t* pc = reinterpret_cast<int32_t*>(m + 0x20);
        *pc += 1;
        void* r = o_gmu(m);
        *pc -= 1;
        return r;
    }
    return o_gmu(m);
}

static std::atomic<HWND> g_gameWnd{nullptr};
static LRESULT CALLBACK H_Wndproc(HWND h, UINT msg, WPARAM w, LPARAM l) {
    g_gameWnd = h;
    if (g_vr.load() && g_forceFocus && msg == WM_ACTIVATEAPP && w == 0) return 0;  // VR keeps the game active
    return o_wndproc(h, msg, w, l);
}

// ---------------------------------------------------------------- mod menu (Phase 1 rows only)
static std::atomic<bool> g_menuOpen{false}, g_padSwallow{false}, g_keysSwallow{false}, g_menuKeys{false};
static std::atomic<bool> g_menuDs{false};  // the menu was last driven by a DualSense: show its button names
static int g_menuTab = 0, g_menuRow = 0;
enum Item { I_WORLDMARK, I_STEREO, I_RECENTER, I_PITCH, I_HUDMODE, I_RES, I_HUDSIZE, I_HUDX, I_HUDY, I_HUDDIST, I_MSIZE, I_MX, I_MY, I_MDIST, I_SNAP, I_CLOSE, I_SAMEPOINT, I_CLOUDSHARP, I_CENTRED, I_OCCL, I_TILES, I_DLSSMV, I_LOADBASE, I_LOADPERF, I_PICTURE, I_VIEW, I_WORLDSCALE, I_TILEEYE, I_VOLEYE, I_SWAPHALVES, I_SHADOWQ, I_MISTEYE, I_HIRESTEX, I_VIGNETTE, I_RBMV, I_SNAPSERIES };
struct Tab { const wchar_t* name; std::vector<Item> items; };
// Build 52 (Steve, 2026-11-29): player options only, no tab longer than the six rows the panel shows (no scrolling).
// The test rows (occlusion culling, light tile lists, both eyes from one point) are gone from the menu; their lab commands stay.
// Build 57 (Steve, 2026-11-30): View and World scale on GENERAL; five rows at most per tab, so Picture, snapshot and Close moved to MORE.
// Build 81 (Steve, 2026-12-01): Light tiles per eye on MORE (GRAPHICS is full).
// Build 245 (Steve, 2026-12-13, menu cleanup): players see four tabs. Fixes that are always on and test rows left the player menu;
// their ini keys, defaults and lab commands are unchanged. Picture moved to HUD, Close menu to MENU, the MORE tab is gone.
// [VR] ShowTestTab=1 adds two tabs for headset testing: FIXES (the always-on fixes, snapshot) and TEST (the test rows).
static const Tab kTabs[] = {
    {L"GENERAL", {I_RECENTER, I_VIEW, I_WORLDSCALE, I_PITCH, I_RES, I_STEREO}},
    {L"GRAPHICS", {I_CLOUDSHARP, I_HIRESTEX, I_LOADBASE, I_LOADPERF}},
    {L"HUD", {I_HUDMODE, I_WORLDMARK, I_HUDSIZE, I_HUDX, I_HUDY, I_HUDDIST, I_PICTURE}},
    {L"MENU", {I_MSIZE, I_MX, I_MY, I_MDIST, I_CLOSE}},
    // Build 248 (Steve, 2026-12-13): DEVELOPER tab always shown, for his headset snapshots.
    {L"DEVELOPER", {I_SNAP, I_SNAPSERIES}},
    // Shown only with [VR] ShowTestTab=1.
    {L"FIXES", {I_DLSSMV, I_CENTRED, I_TILEEYE, I_MISTEYE}},
    {L"TEST", {I_SWAPHALVES, I_TILES, I_SAMEPOINT, I_SHADOWQ, I_VIGNETTE, I_RBMV}},
};
static const int kPlayerTabs = 5, kAllTabs = 7;
static_assert(sizeof(kTabs) / sizeof(kTabs[0]) == kAllTabs, "tab count");
static int g_showTestTab = 0;  // [VR] ShowTestTab
static int TabCount() { return g_showTestTab ? kAllTabs : kPlayerTabs; }
static const int kMenuW = 1024, kMenuH = 704;
static std::vector<uint32_t> g_menuImage;

// Rebuilt Stereo (RESTEREO_PLAN.md step 8). [VR] StereoMode 0 Native (default), 1 Rebuilt Stereo: alternate eye (one view per
// tick), DLSS per eye (each eye its own feature, evaluated on its own ticks, rebuilt motion vectors) and the eye not drawn
// rebuilt from its own last picture (steps 5 to 7). Only while DLSS runs (depth and vectors come from its evaluate); without
// it the mod stays in native and says so. The game's own dropped frames are not hidden: the eye not drawn is rebuilt only
// when the game delivers a new frame (RULES.md "Never hide a dropped frame").
static int g_stereoMode = 0;
static int g_iniDlssPerEye = 0;
// Build 187 TEST row "Test: Rebuilt DLSS vectors" ([Test] RebuiltDlssVectors): 0 Fixed (object part x2, default), 1 Fixed
// (object part x1), 2 Game's (no fix). The lab cannot tell 0 from 1 or the game's (step 7); Steve's eyes can.
static int g_rbMvChoice = 0;
static int RbMvWanted() { return g_rbMvChoice == 2 ? 0 : 1; }
static bool DlssLive() { return g_lastNgxMs && GetTickCount64() - g_lastNgxMs < 1000; }
static void StereoApply(bool live) {
    const bool on = g_stereoMode && live;
    if (on) XrRbOption("obj", g_rbMvChoice == 1 ? 1.0f : 2.0f);  // before the early return: Fixed x2 -> x1 keeps the same mode
    if (on == (g_altEye != 0) && (on ? g_rbAlt && g_rbMvFixMode == RbMvWanted() : true)) return;
    g_altEye = on ? 1 : 0;
    g_dlssPerEye = on ? 1 : g_iniDlssPerEye;
    if (on) g_eyeDlssFailed = false;
    g_rbMode = on ? 1 : (g_rbTest ? 1 : 0);
    g_rbAlt = on ? 1 : 0;
    g_rbMvFixMode = on ? RbMvWanted() : 0;
    XrRbSetAlt(g_rbAlt, g_rbNear);
    XrRbSetMvFix(g_rbMvFixMode);
    Log("STEREO %s (setting %s, DLSS %s)", on ? "Rebuilt Stereo running" : "native", g_stereoMode ? "Rebuilt Stereo" : "Native", live ? "running" : "off");
}
static void SetRbMvChoice(int m, const char* why) {
    g_rbMvChoice = std::clamp(m, 0, 2);
    IniPut(L"Test", L"RebuiltDlssVectors", g_rbMvChoice);
    Log("TEST rebuilt DLSS vectors %d (%s): %s", g_rbMvChoice, why, g_rbMvChoice == 0 ? "fixed, objects x2" : g_rbMvChoice == 1 ? "fixed, objects x1" : "game's");
    if (g_altEye) StereoApply(DlssLive());
}
static void SetStereoMode(int m, const char* why) {
    g_stereoMode = m ? 1 : 0;
    IniPut(L"VR", L"StereoMode", g_stereoMode);
    Log("SETTINGS stereo %s (%s)", g_stereoMode ? "Rebuilt Stereo" : "Native", why);
    StereoApply(DlssLive());
}
static bool g_rowLocked = false;      // set by ItemText: the row cannot change now (no arrows)
static int g_confirmItem = -1;          // Load buttons: the first press arms, the second within 4 s applies
static ULONGLONG g_confirmAt = 0;
static void ItemText(Item it, wchar_t (&name)[64], wchar_t (&value)[64], wchar_t (&tip)[512]) {
    value[0] = 0;
    g_rowLocked = false;
    switch (it) {
    case I_RECENTER:
        wcscpy_s(name, L"Recenter");
        swprintf_s(tip, L"Puts the view, the HUD and this menu in front of you as you sit now. Press A or Enter. The headset's own recenter does the same.");
        break;
    case I_VIEW:
        wcscpy_s(name, L"View");
        wcscpy_s(value, g_set.view == 1 ? L"First person" : L"Third person");
        swprintf_s(tip, g_set.view == 1
            ? L"First person: you see through Sam's eyes. World scale is held at 100%% here. Switch back to third person to get your own world scale back (%d%%)."
            : L"Third person: the camera follows behind Sam, as in the flat game. First person puts you in Sam's head; it sets world scale to 100%% while it is on and restores yours when you come back.",
            g_set.worldScale);
        break;
    case I_WORLDSCALE:
        wcscpy_s(name, L"World scale");
        swprintf_s(value, L"%d%%", g_set.view == 1 ? 100 : g_set.worldScale);
        g_rowLocked = g_set.view == 1;
        swprintf_s(tip, g_set.view == 1
            ? L"Locked at 100%% in first person. Your third person value (%d%%) comes back when you switch the view back."
            : L"How big the world feels. 100%% is real size. Higher makes the world look smaller around you, like a model. Lower makes it look bigger. Changes at once.",
            g_set.worldScale);
        break;
    case I_PITCH:
        wcscpy_s(name, L"Decoupled pitch");
        wcscpy_s(value, g_set.decoupledPitch ? L"On" : L"Off");
        swprintf_s(tip, L"On: when the game camera tilts up or down, the world stays level and you look up and down with your head. "
                        L"Off: the camera's tilt moves your view, as in the flat game. Turning left and right always follows the camera.");
        break;
    case I_HUDMODE: {
        static const wchar_t* const m[3] = {L"Fixed", L"Follows head", L"Hidden"};
        wcscpy_s(name, L"HUD");
        wcscpy_s(value, m[g_set.hudMode]);
        static const wchar_t* const t[3] = {L"Fixed: the HUD stays in place in the room in front of you. Turn your head to look at it.",
                                            L"Follows head: the HUD stays in front of your face wherever you look.", L"Hidden: no HUD panel."};
        swprintf_s(tip, L"How the game's HUD is shown. %ls", t[g_set.hudMode]);
        break;
    }
    case I_RES:
        wcscpy_s(name, L"Resolution");
        swprintf_s(value, L"%d%%", g_set.resolution);
        swprintf_s(tip, L"Picture size per eye. 100%% is the size your headset asks for (%dx%d). Running now: %d%% (%dx%d per eye). Next launch: %d%% (%dx%d per eye). "
                        L"Changes apply when the game starts again.",
                   g_recW, g_recH, g_resolutionNow, g_eyeW, g_eyeH, g_set.resolution, (g_recW * g_set.resolution / 100) & ~1, (g_recH * g_set.resolution / 100) & ~1);
        break;
    case I_WORLDMARK:
        wcscpy_s(name, L"Markers in the world");
        wcscpy_s(value, !g_mkInstalled ? L"Not available" : g_set.worldMarkers ? L"On" : L"Off");
        swprintf_s(tip, L"On: map markers, delivery targets and cargo icons stand at their real place in the world. "
                        L"Off: they are drawn on the HUD panel, as in the flat game.%ls", g_set.hudMode == 2 ? L" Not shown while HUD is Hidden." : L"");
        break;
    case I_HUDSIZE: wcscpy_s(name, L"HUD size"); swprintf_s(value, L"%d cm", g_set.hudSize); swprintf_s(tip, L"Width of the HUD panel."); break;
    case I_HUDX: wcscpy_s(name, L"HUD left / right"); swprintf_s(value, L"%d cm", g_set.hudX); swprintf_s(tip, L"Moves the HUD panel sideways. Negative is left."); break;
    case I_HUDY: wcscpy_s(name, L"HUD up / down"); swprintf_s(value, L"%d cm", g_set.hudY); swprintf_s(tip, L"Moves the HUD panel up or down from eye height. Negative is down."); break;
    case I_HUDDIST: wcscpy_s(name, L"HUD distance"); swprintf_s(value, L"%d cm", g_set.hudDist); swprintf_s(tip, L"How far away the HUD panel sits."); break;
    case I_MSIZE: wcscpy_s(name, L"Menu size"); swprintf_s(value, L"%d cm", g_set.menuSize); swprintf_s(tip, L"Width of this menu. Changes at once; the menu stays where you opened it."); break;
    case I_MX: wcscpy_s(name, L"Menu left / right"); swprintf_s(value, L"%d cm", g_set.menuX); swprintf_s(tip, L"Moves this menu sideways. Negative is left. Never moves the HUD."); break;
    case I_MY: wcscpy_s(name, L"Menu up / down"); swprintf_s(value, L"%d cm", g_set.menuY); swprintf_s(tip, L"Moves this menu up or down from eye height. Never moves the HUD."); break;
    case I_MDIST: wcscpy_s(name, L"Menu distance"); swprintf_s(value, L"%d cm", g_set.menuDist); swprintf_s(tip, L"How far away this menu sits. Never moves the HUD."); break;
    case I_SNAPSERIES:
        wcscpy_s(name, L"Snapshot series");
        swprintf_s(tip, L"Takes 10 pictures, one every half second for 5 seconds, for things that happen too fast for one snapshot. Press A or Enter: the menu "
                        L"closes and the first picture is taken half a second later. Saved in the game folder (vrlab_snaps). The game may stutter a little while it runs.");
        break;
    case I_SNAP:
        wcscpy_s(name, L"Take snapshot");
        swprintf_s(tip, L"Saves what both eyes see, side by side, as a picture in the game folder (vrlab_snaps). Press A or Enter: the menu closes and the picture is taken 3 seconds later.");
        break;
    case I_OCCL:
        wcscpy_s(name, L"Test: occlusion culling");
        wcscpy_s(value, g_occlusionOffWanted ? L"Off" : L"On");
        swprintf_s(tip, L"For the scanner markers that differ between your eyes. Scan, then flip this and look again with each eye. "
                        L"Off is the mod's normal setting.");
        break;
    case I_TILES:
        wcscpy_s(name, L"Test: every light in every tile");
        wcscpy_s(value, g_tileListsOff ? L"Off" : L"On");
        swprintf_s(tip, L"For the scanner markers that differ between your eyes. Scan, then flip this and look again with each eye. "
                        L"On is the game's normal setting.");
        break;
    case I_PICTURE: {
        const int m = XrPictureMode();
        wcscpy_s(name, L"Picture");
        wcscpy_s(value, m == 1 ? L"Steady" : m == 2 ? L"Panel" : L"Auto");
        swprintf_s(tip, L"How the HUD and this menu are shown. Panel: sharpest, the headset draws them. Steady: drawn into each eye, for headsets where panels "
                        L"stretch or shear when you turn your head. Auto picks Steady on Virtual Desktop and Panel everywhere else. Now: %ls.",
                   XrPictureSteady() ? L"Steady" : L"Panel");
        break;
    }
    case I_LOADBASE:
    case I_LOADPERF: {
        const bool perf = it == I_LOADPERF;
        wcscpy_s(name, perf ? L"Load best VR performance" : L"Load VR baseline settings");
        const bool armed = g_confirmItem == int(it) && GetTickCount64() - g_confirmAt < 4000;
        wcscpy_s(value, armed ? L"Press A again" : L"");
        if (perf)
            swprintf_s(tip, L"Sets the game's graphics for the highest frame rate in VR: shadows Low, model detail Low, DLSS on (Quality). The effects that look wrong in VR "
                            L"stay off. Press A twice. The game's own Graphics menu may still show the old values until you change one there.");
        else
            swprintf_s(tip, L"Puts the game's graphics back to what the mod sets on install: shadows High, model detail High, DLSS off, frame limit off, VSync, depth of field, "
                            L"motion blur, AO and reflections off. Press A twice. Never changes this menu or the HUD.");
        break;
    }
    case I_STEREO:
        wcscpy_s(name, L"Stereo");
        if (!g_stereoMode && !DlssLive()) { wcscpy_s(value, L"Native"); g_rowLocked = true; }  // build 261: Rebuilt Stereo needs DLSS, not Native (the tip says so)
        else wcscpy_s(value, g_stereoMode ? (DlssLive() ? L"Rebuilt Stereo" : L"Rebuilt Stereo (paused, DLSS off)") : L"Native");
        swprintf_s(tip, L"Native: both eyes drawn every frame, the best picture. Rebuilt Stereo: one eye is drawn each frame, the other is rebuilt "
                        L"from its own last picture and depth. About 3 ms less GPU time per frame. Needs DLSS on in the game's graphics menu "
                        L"(it goes back to Native by itself while DLSS is off). Fast moving things may show faint edges.");
        break;
    case I_RBMV:
        wcscpy_s(name, L"Test: Rebuilt DLSS vectors");
        wcscpy_s(value, g_rbMvChoice == 0 ? L"Fixed" : g_rbMvChoice == 1 ? L"Fixed, objects x1" : L"Game's");
        swprintf_s(tip, L"Only in Rebuilt Stereo. Which motion the sharpening (DLSS) is told about. Fixed is the default. Walk past people and "
                        L"BTs and turn your head, then try the others: which one smears or blurs moving things least? Tell Claude.");
        break;
    case I_HIRESTEX:
        wcscpy_s(name, L"High-res textures");
        wcscpy_s(value, g_hiResTex ? L"On" : L"Off");
        swprintf_s(tip, L"On: sharper textures. Texture filtering goes from the game's 2x to 16x, and with DLSS on, textures are picked for "
                        L"your headset's resolution instead of DLSS's lower one. The game also keeps at least 3 GB for streaming textures. "
                        L"Takes effect the next time you start the game.");
        break;
    case I_MISTEYE:
        wcscpy_s(name, L"Mist per eye");
        wcscpy_s(value, g_halfDepthRect == 1 ? L"On" : L"Off");
        swprintf_s(tip, L"On: mist, spray and steam fade at water and other surfaces the same way in both eyes. Off: the game's own way, which in VR "
                        L"draws waterfall mist over the water in the right eye only. No GPU cost seen.");
        break;
    case I_VOLEYE:
        wcscpy_s(name, L"Fog volumes per eye");
        wcscpy_s(value, g_volClear == 1 ? L"On" : L"Off");
        swprintf_s(tip, L"On: local fog and mist (waterfalls, spray, haze pockets) is drawn for both eyes. Off: the game's own way, which in VR "
                        L"keeps that fog only in the right eye.");
        break;
    case I_TILEEYE:
        wcscpy_s(name, L"Light tiles per eye");
        wcscpy_s(value, g_idxVp == 1 ? L"On" : L"Off");
        swprintf_s(tip, L"On: each eye gets its own list of the lights near it. Off: the game's own lists, which in VR leave dark square blocks in caves and "
                        L"other places lit by lamps or torches, different in each eye. No GPU cost seen.");
        break;
    case I_CENTRED:
        wcscpy_s(name, L"Centred eye views");
        wcscpy_s(value, g_centredViews ? L"On" : L"Off");
        swprintf_s(tip, L"On: the game draws each eye with a centred view a little wider than your headset's, and the headset lines it up. "
                        L"This avoids ground patches that differ between your eyes on headsets with off-centre eye views (like Pimax). Off: the headset's own views.");
        break;
    case I_DLSSMV:
        wcscpy_s(name, L"DLSS motion fix");
        wcscpy_s(value, g_dlssMvFix ? L"On" : L"Off");
        swprintf_s(tip, L"Only matters with DLSS on. On: DLSS gets each eye's motion at the right scale. "
                        L"Off: the game's own value, which doubles sideways motion in VR and can make the world seem to pulse or breathe.");
        break;
    case I_CLOUDSHARP:
        wcscpy_s(name, L"Cloud sharpening");
        wcscpy_s(value, g_cloudFullRes ? L"On" : L"Off");
        swprintf_s(tip, L"On: the clouds are drawn at full detail every frame instead of a low resolution picture stretched over the sky. "
                        L"Costs about 2 ms of GPU time per frame. Turn it off if the game can no longer hold your headset's rate.");
        break;
    case I_SWAPHALVES:
        wcscpy_s(name, L"Test: swap eye halves");
        wcscpy_s(value, g_swapRects ? L"On" : L"Off");
        swprintf_s(tip, L"For the light that ends in a hard straight line in one eye. On: the game draws each eye in the other half of its picture (you see no "
                        L"change in 3D). If the hard line moves to your other eye, tell Claude. Off is normal.");
        break;
    case I_SHADOWQ:
        wcscpy_s(name, L"Test: shadow quality");
        wcscpy_s(value, g_testShadow == 0 ? L"Low" : g_testShadow == 1 ? L"Medium" : g_testShadow == 2 ? L"High" : L"Game's");
        swprintf_s(tip, L"For the light that ends in a hard straight line in one eye. Left and right pick Low, Medium or High and send it to the game "
                        L"(same as its Shadow Resolution). Does the line change? Set it back to your usual value after.");
        break;
    case I_VIGNETTE:
        wcscpy_s(name, L"Test: cutscene shading");
        wcscpy_s(value, g_vignetteOff == 0 ? L"Game's" : g_vignetteOff == 1 ? L"Vignette off" : L"Vignette, blur off");
        swprintf_s(tip, L"For the darker shading in story scenes (the cave with Fragile). The game darkens the picture edges once over both eyes, "
                        L"so each eye gets it on a different side. Vignette off is the fix. Game's puts it back to compare. Tell Claude which looks right.");
        break;
    case I_SAMEPOINT:
        wcscpy_s(name, L"Test: both eyes from one point");
        wcscpy_s(value, g_devSamePoint ? L"On" : L"Off");
        swprintf_s(tip, L"For finding the ground difference between your eyes. On: both eyes see from the same point, so there is no 3D depth, and anything that still "
                        L"looks different between your eyes is a fault. Take a snapshot with it on at a spot where the ground differs. Turn it off to play.");
        break;
    case I_CLOSE: wcscpy_s(name, L"Close menu"); swprintf_s(tip, L"Closes this menu. B, Insert, or both sticks held also close it."); break;
    }
}

// Drawn with GDI. Styled after the game's own menus: dark translucent panel, thin white lines, pale blue for the chosen row.
// No game art or fonts are used (Bahnschrift is part of Windows).
static volatile int g_menuDump = 0;
static void MenuDraw() {
    BITMAPINFO bi{};
    bi.bmiHeader.biSize = sizeof(bi.bmiHeader);
    bi.bmiHeader.biWidth = kMenuW;
    bi.bmiHeader.biHeight = -kMenuH;
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    void* bits = nullptr;
    HDC dc = CreateCompatibleDC(nullptr);
    HBITMAP bmp = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
    if (!bmp) { DeleteDC(dc); return; }
    HGDIOBJ oldBmp = SelectObject(dc, bmp);
    auto fill = [&](int l, int t, int r, int b, COLORREF c) {
        RECT rc{l, t, r, b};
        HBRUSH br = CreateSolidBrush(c);
        FillRect(dc, &rc, br);
        DeleteObject(br);
    };
    // Build 52 look, after the game's own menus: near-black panel, off-white light caps with wide spacing, hairline rules,
    // thin corner brackets, and the game's pale cyan accent for the selection (an outline and a faint wash, not a solid block).
    const COLORREF white = RGB(232, 236, 238), dim = RGB(122, 132, 140), line = RGB(176, 184, 190), sel = RGB(96, 200, 236),
                   selWash = RGB(20, 44, 56), rule = RGB(52, 60, 68), ink = white;
    for (int y = 0; y < kMenuH; ++y) fill(0, y, kMenuW, y + 1, RGB(8 + y * 6 / kMenuH, 10 + y * 8 / kMenuH, 13 + y * 10 / kMenuH));
    auto bracket = [&](int l, int t, int r, int b, int len, COLORREF c) {
        fill(l, t, l + len, t + 2, c); fill(l, t, l + 2, t + len, c);
        fill(r - len, t, r, t + 2, c); fill(r - 2, t, r, t + len, c);
        fill(l, b - 2, l + len, b, c); fill(l, b - len, l + 2, b, c);
        fill(r - len, b - 2, r, b, c); fill(r - 2, b - len, r, b, c);
    };
    bracket(12, 12, kMenuW - 12, kMenuH - 12, 36, line);
    HFONT title = CreateFontW(30, 0, 0, 0, FW_LIGHT, 0, 0, 0, DEFAULT_CHARSET, 0, 0, ANTIALIASED_QUALITY, 0, L"Bahnschrift Light");
    HFONT tabF = CreateFontW(TabCount() >= 5 ? 24 : 30, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0, ANTIALIASED_QUALITY, 0, L"Bahnschrift");
    HFONT rowF = CreateFontW(34, 0, 0, 0, FW_LIGHT, 0, 0, 0, DEFAULT_CHARSET, 0, 0, ANTIALIASED_QUALITY, 0, L"Bahnschrift Light");
    HFONT tipF = CreateFontW(27, 0, 0, 0, FW_LIGHT, 0, 0, 0, DEFAULT_CHARSET, 0, 0, ANTIALIASED_QUALITY, 0, L"Bahnschrift Light");
    HFONT smallF = CreateFontW(22, 0, 0, 0, FW_LIGHT, 0, 0, 0, DEFAULT_CHARSET, 0, 0, ANTIALIASED_QUALITY, 0, L"Bahnschrift Light");
    SetBkMode(dc, TRANSPARENT);
    HGDIOBJ oldFont = SelectObject(dc, title);
    SetTextColor(dc, white);
    RECT tr{40, 14, kMenuW - 40, 54};
    SetTextCharacterExtra(dc, 6);
    DrawTextW(dc, L"DEATH STRANDING VR", -1, &tr, DT_LEFT | DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX);
    SetTextCharacterExtra(dc, 0);
    SelectObject(dc, smallF);
    SetTextColor(dc, dim);
    DrawTextW(dc, L"VERSION " MOD_VERSION_W, -1, &tr, DT_RIGHT | DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX);
    fill(40, 60, kMenuW - 40, 61, line);
    // Tabs: thin underline under the open one.
    SelectObject(dc, tabF);
    const int tabTop = 72, tabBottom = 116, tabW = (kMenuW - 80) / TabCount();
    SetTextCharacterExtra(dc, 4);
    for (int t = 0; t < TabCount(); ++t) {
        const int l = 40 + t * tabW;
        RECT a{l, tabTop, l + tabW, tabBottom};
        SetTextColor(dc, t == g_menuTab ? white : dim);
        DrawTextW(dc, kTabs[t].name, -1, &a, DT_CENTER | DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX);
        if (t == g_menuTab) { fill(l + 24, tabBottom - 2, l + tabW - 24, tabBottom, sel); fill(l + tabW / 2 - 4, tabBottom - 6, l + tabW / 2 + 4, tabBottom - 2, sel); }
    }
    SetTextCharacterExtra(dc, 0);
    // Section keys at the ends of the tab bar, as the game's menus show them.
    SelectObject(dc, smallF);
    SetTextColor(dc, dim);
    RECT lbR{14, tabTop, 40, tabBottom}, rbR{kMenuW - 40, tabTop, kMenuW - 14, tabBottom};
    DrawTextW(dc, g_menuKeys.load() ? L"‹" : g_menuDs.load() ? L"L1" : L"LB", -1, &lbR, DT_CENTER | DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX);
    DrawTextW(dc, g_menuKeys.load() ? L"›" : g_menuDs.load() ? L"R1" : L"RB", -1, &rbR, DT_CENTER | DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX);
    SelectObject(dc, tabF);
    fill(40, tabBottom + 4, kMenuW - 40, tabBottom + 5, rule);
    // Rows.
    const Tab& tab = kTabs[g_menuTab];
    const int rowTop = 136, rowH = tab.items.size() > 6 ? 50 : 58;  // build 296: seven rows fit where six did
    wchar_t tip[512] = L"";
    SelectObject(dc, rowF);
    for (size_t i = 0; i < tab.items.size(); ++i) {
        const int top = rowTop + int(i) * rowH;
        const bool s = int(i) == g_menuRow;
        wchar_t name[64], value[64], t[512];
        ItemText(tab.items[i], name, value, t);
        if (s) {
            wcscpy_s(tip, t);
            fill(40, top + 4, kMenuW - 40, top + rowH - 4, selWash);
            fill(40, top + 4, 44, top + rowH - 4, sel);
            bracket(40, top + 4, kMenuW - 40, top + rowH - 4, 14, sel);
        } else {
            fill(56, top + rowH - 1, kMenuW - 56, top + rowH, rule);
        }
        SetTextColor(dc, s ? ink : RGB(200, 206, 210));
        RECT a{64, top, kMenuW - 64, top + rowH};
        DrawTextW(dc, name, -1, &a, DT_LEFT | DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX);
        if (value[0]) {
            wchar_t shown[80];
            swprintf_s(shown, s && !g_rowLocked ? L"◂   %ls   ▸" : L"%ls", value);
            DrawTextW(dc, shown, -1, &a, DT_RIGHT | DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX);
        }
    }
    // Explanation area.
    const int tipTop = rowTop + 6 * 58 + 10, tipBottom = kMenuH - 64;
    fill(40, tipTop, kMenuW - 40, tipTop + 1, rule);
    fill(40, tipTop + 14, 42, tipBottom - 8, sel);
    SelectObject(dc, tipF);
    SetTextColor(dc, white);
    RECT tipR{64, tipTop + 16, kMenuW - 56, tipBottom - 8};
    DrawTextW(dc, tip, -1, &tipR, DT_LEFT | DT_WORDBREAK | DT_NOPREFIX);
    SelectObject(dc, smallF);
    SetTextColor(dc, dim);
    RECT help{40, kMenuH - 56, kMenuW - 40, kMenuH - 14};
    DrawTextW(dc, g_menuKeys.load() ? L"PgUp / PgDn: section     Arrows: choose and change     Enter: select     Esc or Insert: close"
                                    : g_menuDs.load() ? L"L1 / R1: section    Left stick or D-pad: choose and change    Cross: select    Circle: close"
                                    : L"LB / RB: section     Left stick or D-pad: choose and change     A: select     B: close",
              -1, &help, DT_CENTER | DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX);
    GdiFlush();
    g_menuImage.resize(size_t(kMenuW) * kMenuH);
    const uint32_t* src = static_cast<const uint32_t*>(bits);
    const uint32_t alpha = 236;
    for (size_t i = 0; i < g_menuImage.size(); ++i) {
        const uint32_t p = src[i];
        const uint32_t r = ((p >> 16) & 0xff) * alpha / 255, g = ((p >> 8) & 0xff) * alpha / 255, b = (p & 0xff) * alpha / 255;
        g_menuImage[i] = (alpha << 24) | (b << 16) | (g << 8) | r;  // RGBA in memory, premultiplied
    }
    SelectObject(dc, oldFont);
    SelectObject(dc, oldBmp);
    DeleteObject(title); DeleteObject(tabF); DeleteObject(rowF); DeleteObject(tipF); DeleteObject(smallF);
    DeleteObject(bmp);
    DeleteDC(dc);
    XrMenuShow(g_menuImage.data(), kMenuW, kMenuH);
    if (g_menuDump) {  // lab: write what the menu panel shows (RigB cannot show panels)
        g_menuDump = 0;
        wchar_t path[MAX_PATH]; swprintf_s(path, L"C:\\VRLab\\evidence\\DeathStrandingVR\\menu_tab%d.bmp", g_menuTab);
        if (FILE* f = _wfopen(path, L"wb")) {
            BITMAPFILEHEADER fh{}; BITMAPINFOHEADER ih{};
            ih.biSize = sizeof ih; ih.biWidth = kMenuW; ih.biHeight = -kMenuH; ih.biPlanes = 1; ih.biBitCount = 32;
            fh.bfType = 0x4D42; fh.bfOffBits = sizeof fh + sizeof ih; fh.bfSize = fh.bfOffBits + kMenuW * kMenuH * 4;
            fwrite(&fh, sizeof fh, 1, f); fwrite(&ih, sizeof ih, 1, f); fwrite(g_menuImage.data(), 4, size_t(kMenuW) * kMenuH, f); fclose(f);  // RGBA bytes: red and blue swapped as a BMP
            Log("LAB menu image written: %ls", path);
        }
    }
}
static void ApplyFirstPerson(bool on, const char* why);
// View row: g_set.worldScale always keeps the third person value; first person runs at 100 percent and the stored value is in use
// again in third person. Both are saved, so a restart comes back the same way.
static void SetView(int view, const char* why) {
    const float before = EffectiveWorldScale();
    g_set.view = view == 1 ? 1 : 0;
    Log("SETTINGS view %s (%s): world scale in use %.2f -> %.2f, third person value kept at %d%%", g_set.view ? "first person" : "third person", why, before,
        EffectiveWorldScale(), g_set.worldScale);
    ApplyFirstPerson(g_set.view == 1, why);
}
static void MenuOpen() { g_menuOpen = true; MenuDraw(); Log("MENU open"); }
static void MenuCloseLog();
static void MenuClose() { g_menuOpen = false; g_padSwallow = true; g_keysSwallow = true; XrMenuHide(); MenuCloseLog(); }
static void MenuChange(int dir) {
    const Tab& tab = kTabs[g_menuTab];
    const Item it = tab.items[std::clamp(g_menuRow, 0, int(tab.items.size()) - 1)];
    const int s = dir < 0 ? -1 : 1;
    switch (it) {
    case I_RECENTER: if (dir == 0) XrRecenter("menu"); break;
    case I_OCCL: g_occlusionOffWanted = !g_occlusionOffWanted; if (!g_occlusionOffWanted && g_pOcclusionOn) *g_pOcclusionOn = 1; Log("DEV occlusion culling %s", g_occlusionOffWanted ? "off" : "on"); break;
    case I_TILES: SetTileListsOff(!g_tileListsOff); break;
    case I_STEREO: if (g_stereoMode || DlssLive()) SetStereoMode(g_stereoMode ? 0 : 1, "menu"); break;
    case I_HIRESTEX: SetHiResTex(!g_hiResTex, "menu"); break;
    case I_VIGNETTE: SetVignetteOff((g_vignetteOff + (dir < 0 ? 2 : 1)) % 3, "menu"); break;
    case I_RBMV: SetRbMvChoice((g_rbMvChoice + (dir < 0 ? 2 : 1)) % 3, "menu"); break;
    case I_MISTEYE: g_halfDepthRect = g_halfDepthRect == 1 ? 0 : 1; IniPut(L"Fix", L"MistPerEye", g_halfDepthRect); Log("SETTINGS mist per eye %s", g_halfDepthRect == 1 ? "on" : "off"); break;
    case I_VOLEYE: g_volClear = g_volClear == 1 ? 0 : 1; IniPut(L"Fix", L"VolumeLightPerEye", g_volClear); Log("SETTINGS fog volumes per eye %s", g_volClear == 1 ? "on" : "off"); break;
    case I_SWAPHALVES: g_swapRects = !g_swapRects; Log("TEST swap eye halves %s", g_swapRects ? "on" : "off"); break;
    case I_SHADOWQ: g_testShadow = (g_testShadow + 1) % 3; g_oneShotShadow = g_testShadow; SendSettings("test: shadow quality"); Log("TEST shadow quality %d", g_testShadow); break;
    case I_TILEEYE: g_idxVp = g_idxVp == 1 ? 0 : 1; IniPut(L"Fix", L"TileIndexPerEye", g_idxVp); Log("SETTINGS light tiles per eye %s", g_idxVp == 1 ? "on" : "off"); break;
    case I_CENTRED: g_centredViews = !g_centredViews; XrSetSymmetricView(g_centredViews != 0); IniPut(L"VR", L"CentredViews", g_centredViews); Log("SETTINGS centred eye views %s", g_centredViews ? "on" : "off"); break;
    case I_PICTURE: { int m = (XrPictureMode() + (dir < 0 ? 2 : 1)) % 3; XrSetPictureMode(m); IniPut(L"VR", L"Picture", m); break; }
    case I_LOADBASE:
    case I_LOADPERF:
        if (dir != 0) break;
        if (g_confirmItem != int(it) || GetTickCount64() - g_confirmAt >= 4000) { g_confirmItem = int(it); g_confirmAt = GetTickCount64(); break; }
        g_confirmItem = -1;
        if (it == I_LOADPERF) { g_oneShotShadow = 0; g_oneShotLod = 0; g_oneShotDlss = 1; g_oneShotDlssQ = 2; g_oneShotLimit = 240; }
        else { g_oneShotShadow = 2; g_oneShotLod = 2; g_oneShotDlss = 0; g_oneShotLimit = 240; }
        SendSettings(it == I_LOADPERF ? "menu: load best VR performance" : "menu: load VR baseline settings");
        break;
    case I_DLSSMV: g_dlssMvFix = !g_dlssMvFix; IniPut(L"Fix", L"DlssMotionFix", g_dlssMvFix); Log("SETTINGS DLSS motion fix %s", g_dlssMvFix ? "on" : "off"); break;
    case I_CLOUDSHARP: SetCloudFullRes(!g_cloudFullRes); g_cloudDetail = g_cloudFullRes ? 1 : 0; if (g_rectsFor == 2) SendSettings("cloud detail"); IniPut(L"Fix", L"CloudFullRes", g_cloudFullRes ? 1 : 0); Log("SETTINGS full resolution clouds %s", g_cloudFullRes ? "on" : "off"); break;
    case I_SAMEPOINT: g_devSamePoint = !g_devSamePoint; Log("DEV both eyes from one point %s", g_devSamePoint ? "on" : "off"); break;
    case I_PITCH: g_set.decoupledPitch = !g_set.decoupledPitch; Log("SETTINGS decoupled pitch %s", g_set.decoupledPitch ? "on" : "off"); break;
    case I_VIEW: SetView(1 - g_set.view, "menu"); break;
    case I_WORLDSCALE:
        if (!dir) break;
        if (g_set.view == 1) { Log("SETTINGS world scale row locked in first person (third person value %d%%)", g_set.worldScale); break; }
        g_set.worldScale = std::clamp(g_set.worldScale + 5 * s, 50, 200);
        Log("SETTINGS world scale %d%% (in use %.2f)", g_set.worldScale, EffectiveWorldScale());
        break;
    case I_HUDMODE: g_set.hudMode = (g_set.hudMode + (dir < 0 ? 2 : 1)) % 3; break;
    case I_RES: if (dir) g_set.resolution = std::clamp(g_set.resolution + 5 * s, 50, 200); break;
    case I_WORLDMARK:
        if (!g_mkInstalled) break;
        g_set.worldMarkers = !g_set.worldMarkers;
        g_mkMode = g_set.worldMarkers;
        Log("SETTINGS markers in the world %s", g_set.worldMarkers ? "on" : "off");
        break;
    case I_HUDSIZE: if (dir) g_set.hudSize = std::clamp(g_set.hudSize + 10 * s, 40, 400); break;
    case I_HUDX: if (dir) g_set.hudX = std::clamp(g_set.hudX + 5 * s, -150, 150); break;
    case I_HUDY: if (dir) g_set.hudY = std::clamp(g_set.hudY + 5 * s, -150, 150); break;
    case I_HUDDIST: if (dir) g_set.hudDist = std::clamp(g_set.hudDist + 10 * s, 50, 500); break;
    case I_MSIZE: if (dir) g_set.menuSize = std::clamp(g_set.menuSize + 10 * s, 40, 300); break;
    case I_MX: if (dir) g_set.menuX = std::clamp(g_set.menuX + 5 * s, -150, 150); break;
    case I_MY: if (dir) g_set.menuY = std::clamp(g_set.menuY + 5 * s, -150, 150); break;
    case I_MDIST: if (dir) g_set.menuDist = std::clamp(g_set.menuDist + 10 * s, 50, 500); break;
    case I_SNAP:
        if (dir == 0) {
            MenuClose();
            CreateThread(nullptr, 0, [](void*) -> DWORD {
                Sleep(3000);
                CreateDirectoryW((g_dir + L"vrlab_snaps").c_str(), nullptr);
                SYSTEMTIME t;
                GetLocalTime(&t);
                wchar_t n[64];
                swprintf_s(n, L"DSVR_%04d%02d%02d_%02d%02d%02d.jpg", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond);
                XrSnapshot((g_dir + L"vrlab_snaps\\" + n).c_str());
                Log("MENU snapshot requested: %ls", n);
                return 0;
            }, nullptr, 0, nullptr);
            return;
        }
        break;
    case I_SNAPSERIES:
        if (dir == 0) {
            MenuClose();
            CreateThread(nullptr, 0, [](void*) -> DWORD {
                CreateDirectoryW((g_dir + L"vrlab_snaps").c_str(), nullptr);
                SYSTEMTIME t;
                GetLocalTime(&t);
                wchar_t stem[48];
                swprintf_s(stem, L"DSVR_%04d%02d%02d_%02d%02d%02d", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond);
                Log("MENU snapshot series started: %ls, 10 pictures 0.5 s apart", stem);
                for (int i = 1; i <= 10; ++i) {
                    Sleep(500);
                    wchar_t n[64];
                    swprintf_s(n, L"%ls_s%02d.jpg", stem, i);
                    XrSnapshot((g_dir + L"vrlab_snaps\\" + n).c_str());
                    Log("MENU snapshot series %d of 10 requested: %ls", i, n);
                }
                return 0;
            }, nullptr, 0, nullptr);
            return;
        }
        break;
    case I_CLOSE: if (dir == 0) { MenuClose(); return; } break;
    }
    SaveSettings();
    ApplyPanels();
    // Build 245: no hide and re-place here any more; ApplyPanels moves the menu from the spot it was opened at, only when its own placement changed.
    Log("MENU item %d -> res %d hud %d (%d %d %d %d) menu (%d %d %d %d)", int(it), g_set.resolution, g_set.hudMode, g_set.hudSize, g_set.hudX, g_set.hudY, g_set.hudDist,
        g_set.menuSize, g_set.menuX, g_set.menuY, g_set.menuDist);
    MenuDraw();
}

// Pad: the game reads XInput (XINPUTUAP.dll). While the menu is open, and until every button is let go after it closes, the game
// sees an idle pad.
using FnXInput = DWORD(WINAPI*)(DWORD, void*);
static FnXInput o_xinput[5];  // 0 XINPUTUAP, 1 xinput1_4, 2 xinput1_4 #100 (GetStateEx), 3 xinput1_3, 4 xinput9_1_0
static std::atomic<uint32_t> c_xinputBtnSeen{0}, c_wgiBtnSeen{0};
static std::atomic<uint32_t> c_xinput{0};
static thread_local bool t_modPadRead = false;  // the mod's own pad read: XINPUTUAP goes through Windows.Gaming.Input, so it must not be blanked
// Build 262 (GitHub issue 1, Xbox pad over Virtual Desktop: Insert opened the menu, both sticks did not): the pad as the game
// itself last read it, in XInput layout, taken before any blank. The menu poll uses it when its own XInput read finds no pad.
static std::atomic<uint32_t> g_gamePadButtons{0};  // XInput button bits
static std::atomic<uint32_t> g_gamePadStick{0};    // left stick: x in the low 16 bits, y in the high 16 bits
static std::atomic<ULONGLONG> g_gamePadAt{0};
static std::atomic<int> g_gamePadPath{0};          // 1 XInput, 2 Windows.Gaming.Input
static void NoteGamePad(int path, uint32_t buttons, short lx, short ly) {
    g_gamePadButtons = buttons;
    g_gamePadStick = uint32_t(uint16_t(lx)) | (uint32_t(uint16_t(ly)) << 16);
    g_gamePadPath = path;
    g_gamePadAt = GetTickCount64();
}
template <int K>
static DWORD WINAPI H_XInput(DWORD pad, void* state) {
    if (t_modPadRead) return o_xinput[K](pad, state);
    ++c_xinput;
    const DWORD r = o_xinput[K](pad, state);
    {   // Build 262 probe: who calls, and what comes back (once per hook and result).
        static std::atomic<uint32_t> seen{0};
        const uint32_t bit = (r == 0 ? 1u : 2u) << (K * 2);
        if (!(seen.fetch_or(bit) & bit)) {
            HMODULE m = nullptr;
            wchar_t name[MAX_PATH] = L"?";
            if (GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, static_cast<LPCWSTR>(_ReturnAddress()), &m)) GetModuleFileNameW(m, name, MAX_PATH);
            Log("PAD probe XInput hook %d: first result %lu for slot %lu, caller %ls+0x%llx", K, r, pad, wcsrchr(name, L'\\') ? wcsrchr(name, L'\\') + 1 : name, (unsigned long long)(reinterpret_cast<uintptr_t>(_ReturnAddress()) - reinterpret_cast<uintptr_t>(m)));
        }
    }
    if (r == 0) { const WORD* w = static_cast<const WORD*>(state); NoteGamePad(1, w[2], short(w[4]), short(w[5])); }
    if (r == 0 && (g_menuOpen.load() || g_padSwallow.load())) {
        if (static_cast<WORD*>(state)[2] & 0x030F) ++c_xinputBtnSeen;  // D-pad, LB, RB seen before the blank
        const DWORD packet = *static_cast<DWORD*>(state);
        memset(state, 0, 16);
        *static_cast<DWORD*>(state) = packet;
    }
    return r;
}
// Build 262 probe: GetRawInputBuffer (the Steam overlay hooks it; its virtual pad may arrive there as HID reports).
typedef unsigned __int64 QWORD;  // NEXTRAWINPUTBLOCK needs it
using FnRawBuf = UINT(WINAPI*)(PRAWINPUT, PUINT, UINT);
static FnRawBuf o_rawBuf;
static std::atomic<uint32_t> c_rawBufCalls{0}, c_rawBufHid{0}, c_rawBufOther{0};
static UINT WINAPI H_RawBuf(PRAWINPUT data, PUINT size, UINT hs) {
    const UINT n = o_rawBuf(data, size, hs);
    ++c_rawBufCalls;
    if (data && n != UINT(-1) && n > 0) {
        PRAWINPUT ri = data;
        for (UINT i = 0; i < n; ++i) {
            if (ri->header.dwType == RIM_TYPEHID) ++c_rawBufHid; else ++c_rawBufOther;
            ri = NEXTRAWINPUTBLOCK(ri);
        }
    }
    return n;
}
// Build 262 probe: a private copy of xinput1_4 (renamed), to see whether the pad can be read past the Steam overlay's hooks.
static FnXInput g_xinputCopy = nullptr;
static void LoadXInputCopy() {
    static bool tried = false;
    if (tried) return;
    tried = true;
    wchar_t sys[MAX_PATH], tmp[MAX_PATH], dst[MAX_PATH];
    GetSystemDirectoryW(sys, MAX_PATH);
    wcscat_s(sys, L"\\xinput1_4.dll");
    GetTempPathW(MAX_PATH, tmp);
    swprintf_s(dst, L"%sdsvr_xin14.dll", tmp);
    CopyFileW(sys, dst, FALSE);
    HMODULE m = LoadLibraryW(dst);
    g_xinputCopy = m ? reinterpret_cast<FnXInput>(GetProcAddress(m, "XInputGetState")) : nullptr;
    Log("PAD private xinput copy %ls: %s", dst, g_xinputCopy ? "loaded" : "failed");
}
// Keyboard: raw input key presses are blanked while the menu is open (key releases pass, so nothing sticks).
using FnRaw = UINT(WINAPI*)(HRAWINPUT, UINT, LPVOID, PUINT, UINT);
static FnRaw o_raw;
static std::atomic<uint32_t> c_rawHid{0};
static std::atomic<uint64_t> g_rawBlocked[4];
static UINT WINAPI H_Raw(HRAWINPUT h, UINT cmd, LPVOID data, PUINT size, UINT hs) {
    const UINT r = o_raw(h, cmd, data, size, hs);
    if (data && cmd == RID_INPUT && r != UINT(-1) && r >= sizeof(RAWINPUTHEADER) + sizeof(RAWKEYBOARD)) {
        RAWINPUT* ri = static_cast<RAWINPUT*>(data);
        if (ri->header.dwType == RIM_TYPEHID) ++c_rawHid;
        if (ri->header.dwType == RIM_TYPEKEYBOARD) {
            const UINT vk = ri->data.keyboard.VKey;
            const bool up = (ri->data.keyboard.Flags & RI_KEY_BREAK) != 0;
            bool blank = false;
            if (vk < 256) {
                if (!up && (g_menuOpen.load() || g_keysSwallow.load())) { g_rawBlocked[vk / 64].fetch_or(1ull << (vk % 64)); blank = true; }
                else if (up && ((g_rawBlocked[vk / 64].fetch_and(~(1ull << (vk % 64))) >> (vk % 64)) & 1)) blank = true;
            }
            if (blank) { ri->data.keyboard.MakeCode = 0; ri->data.keyboard.VKey = 0xFF; }
        }
    }
    return r;
}
// Pad, second path: the game also reads Xbox pads through Windows.Gaming.Input (Steve, build 42: inputs reached the game with
// the menu open although XInput was blanked). Hook IGamepad::GetCurrentReading (vtable slot 8, shared by every Gamepad object)
// once a pad exists, and blank the reading the same way.
using FnWgiRead = HRESULT(STDMETHODCALLTYPE*)(ABI::Windows::Gaming::Input::IGamepad*, ABI::Windows::Gaming::Input::GamepadReading*);
static FnWgiRead o_wgiRead;
static std::atomic<uint32_t> c_wgi{0}, c_wgiBlanked{0};
static bool g_wgiHooked = false;
static HRESULT STDMETHODCALLTYPE H_WgiRead(ABI::Windows::Gaming::Input::IGamepad* g, ABI::Windows::Gaming::Input::GamepadReading* r) {
    const HRESULT h = o_wgiRead(g, r);
    if (t_modPadRead) return h;
    ++c_wgi;
    if (SUCCEEDED(h) && r) {
        // Windows.Gaming.Input button bits to XInput's: Menu, View, A, B, X, Y, D-pad up/down/left/right, LB, RB, L3, R3.
        static const uint16_t kMap[14] = {0x0010, 0x0020, 0x1000, 0x2000, 0x4000, 0x8000, 0x0001, 0x0002, 0x0004, 0x0008, 0x0100, 0x0200, 0x0040, 0x0080};
        const unsigned wb = unsigned(r->Buttons);
        uint32_t xb = 0;
        for (int i = 0; i < 14; ++i) if (wb & (1u << i)) xb |= kMap[i];
        NoteGamePad(2, xb, short(std::clamp(r->LeftThumbstickX, -1.0, 1.0) * 32767), short(std::clamp(r->LeftThumbstickY, -1.0, 1.0) * 32767));
    }
    if (SUCCEEDED(h) && r && (g_menuOpen.load() || g_padSwallow.load())) {
        if (unsigned(r->Buttons) & 0x0FC0) ++c_wgiBtnSeen;  // D-pad, LB, RB seen before the blank (mask fixed in build 262)
        const UINT64 t = r->Timestamp;
        memset(r, 0, sizeof *r);
        r->Timestamp = t;
        ++c_wgiBlanked;
    }
    return h;
}
static void TryHookWgi() {
    using namespace ABI::Windows::Gaming::Input;
    using Microsoft::WRL::ComPtr;
    static int tries = 0;
    if (g_wgiHooked || tries > 600) return;  // build 262: tried every 2 s for 20 minutes, also when the mod's own XInput read sees no pad
    ++tries;
    const HRESULT ri = RoInitialize(RO_INIT_MULTITHREADED);
    ComPtr<IGamepadStatics> statics;
    HRESULT h = RoGetActivationFactory(Microsoft::WRL::Wrappers::HStringReference(RuntimeClass_Windows_Gaming_Input_Gamepad).Get(), IID_PPV_ARGS(&statics));
    ComPtr<ABI::Windows::Foundation::Collections::IVectorView<Gamepad*>> pads;
    unsigned n = 0;
    if (SUCCEEDED(h)) h = statics->get_Gamepads(&pads);
    if (SUCCEEDED(h)) h = pads->get_Size(&n);
    if (SUCCEEDED(h) && n > 0) {
        ComPtr<IGamepad> pad;
        h = pads->GetAt(0, &pad);
        if (SUCCEEDED(h) && pad) {
            void* f = (*reinterpret_cast<void***>(pad.Get()))[8];
            MH_STATUS st = MH_CreateHook(f, reinterpret_cast<void*>(&H_WgiRead), reinterpret_cast<void**>(&o_wgiRead));
            if (st == MH_OK) st = MH_EnableHook(f);
            g_wgiHooked = st == MH_OK;
            Log("PAD hook Windows.Gaming.Input GetCurrentReading: %s (%u pad(s))", st == MH_OK ? "in place" : MH_StatusToString(st), n);
        }
    } else if (tries == 1 || tries == 30 || tries == 600) Log("PAD Windows.Gaming.Input: %u pad(s), hr %08lx (try %d)", n, (unsigned long)h, tries);
    if (SUCCEEDED(ri)) RoUninitialize();
}
static void MenuCloseLog() {
    Log("MENU closed (game pad reads so far: XInput %u, Windows.Gaming.Input %u, blanked %u, WGI hook %s)", c_xinput.load(), c_wgi.load(), c_wgiBlanked.load(), g_wgiHooked ? "on" : "off");
}
// HID diagnostics (build 45): the game imports SetupAPI and HidD_*; Steve's pad still reaches the game with the menu open although
// every Windows.Gaming.Input read is blanked. Log HID device opens and count reads on them.
using FnCreateFileW = HANDLE(WINAPI*)(LPCWSTR, DWORD, DWORD, LPSECURITY_ATTRIBUTES, DWORD, DWORD, HANDLE);
using FnReadFile = BOOL(WINAPI*)(HANDLE, LPVOID, DWORD, LPDWORD, LPOVERLAPPED);
static FnCreateFileW o_createFileW;
static FnReadFile o_readFile;
static std::atomic<HANDLE> g_hidHandles[8];
static std::atomic<uint32_t> c_hidReads{0};
#include "dualsense.inc"
static HANDLE WINAPI H_CreateFileW(LPCWSTR path, DWORD a, DWORD sh, LPSECURITY_ATTRIBUTES sa, DWORD cd, DWORD fl, HANDLE t) {
    HANDLE h = o_createFileW(path, a, sh, sa, cd, fl, t);
    { const DWORD err = GetLastError(); DsNoteOpen(path, a, sh, fl, h); SetLastError(err); }
    if (path && h != INVALID_HANDLE_VALUE && (wcsstr(path, L"hid#") || wcsstr(path, L"HID#") || wcsstr(path, L"{4d1e55b2"))) {
        for (auto& slot : g_hidHandles) { HANDLE e = nullptr; if (slot.compare_exchange_strong(e, h)) break; }
        static std::atomic<int> logged{0};
        if (logged.fetch_add(1) < 12) Log("PAD HID open %ls -> %p", path, h);
    }
    return h;
}
static BOOL WINAPI H_ReadFile(HANDLE h, LPVOID b, DWORD n, LPDWORD rd, LPOVERLAPPED ov) {
    for (auto& slot : g_hidHandles) if (slot.load() == h) { ++c_hidReads; break; }
    if (!DsGameHandle(h)) return o_readFile(h, b, n, rd, ov);
    const BOOL ok = o_readFile(h, b, n, rd, ov);
    DsAfterRead(h, b, rd, ov, ok);
    return ok;
}
// Pad, third path (build 46): Steam Input. Steve's Bluetooth pad reaches the game through ISteamInput ("SteamInput006"; the game
// has a SteamInputDevice class) even with every Windows.Gaming.Input read blanked. Hook the interface's GetDigitalActionData
// (vtable +0x60) and GetAnalogActionData (+0x78), slots read from steam_api64.dll's own flat wrappers. Both are member calls
// with a hidden return pointer: fn(this, ret, controller, action) -> ret. Blank: digital bState = 0, analog x = y = 0.
using FnSiAction = uint8_t*(__fastcall*)(void*, uint8_t*, uint64_t, uint64_t);
static FnSiAction o_siDigital, o_siAnalog;
static std::atomic<uint32_t> c_siDigital{0}, c_siAnalog{0}, c_siBlanked{0};
static std::atomic<uint32_t> c_siDigitalTotal{0};  // build 262: never reset, for the Steam-Input-only log line
static bool g_siHooked = false;
// Build 262 (GitHub issue 1): with Steam Input on, the game reads the pad only through Steam Input digital actions, and those are
// named after the pad's buttons (ds_cross, ds_left_analog = L3, ds_right_analog = R3, ... strings in ds.exe 1.0.0.4). The game's
// own GetDigitalActionData calls are watched; the handle for each name comes from GetDigitalActionHandle (slot read from
// steam_api64's flat wrapper), asked on the game's own thread at most once a second until Steam knows them.
using FnSiHandle = uint64_t(__fastcall*)(void*, const char*);
static int g_siHandleSlot = -1;
struct SiButton { const char* name; uint16_t bit; };
static const SiButton kSiButtons[] = {{"ds_up", 0x0001}, {"ds_down", 0x0002}, {"ds_left", 0x0004}, {"ds_right", 0x0008},
                                      {"ds_start", 0x0010}, {"ds_select", 0x0020}, {"ds_left_analog", 0x0040}, {"ds_right_analog", 0x0080},
                                      {"ds_left_1", 0x0100}, {"ds_right_1", 0x0200}, {"ds_cross", 0x1000}, {"ds_circle", 0x2000},
                                      {"ds_square", 0x4000}, {"ds_triangle", 0x8000}};
static uint64_t g_siHandles[14];
static std::atomic<bool> g_siHandlesKnown{false};
static std::atomic<uint32_t> g_siButtons{0};       // XInput layout, from the game's last reads
static std::atomic<ULONGLONG> g_siButtonsAt{0};
static void SiNoteDigital(void* self, uint64_t action, const uint8_t* r) {
    if (!g_siHandlesKnown.load()) {
        static ULONGLONG lastAsk = 0;
        const ULONGLONG now = GetTickCount64();
        if (g_siHandleSlot < 0 || now - lastAsk < 1000) return;
        lastAsk = now;
        FnSiHandle get = reinterpret_cast<FnSiHandle>((*reinterpret_cast<void***>(self))[g_siHandleSlot / 8]);
        int known = 0;
        for (int i = 0; i < 14; ++i) if ((g_siHandles[i] = get(self, kSiButtons[i].name)) != 0) ++known;
        if (known < 2 || !g_siHandles[6] || !g_siHandles[7]) return;
        g_siHandlesKnown = true;
        Log("PAD Steam Input button actions: %d of 14 known (L3 %llu, R3 %llu)", known, (unsigned long long)g_siHandles[6], (unsigned long long)g_siHandles[7]);
    }
    for (int i = 0; i < 14; ++i) {
        if (g_siHandles[i] != action) continue;
        uint32_t b = g_siButtons.load();
        b = (r[0] && r[1]) ? (b | kSiButtons[i].bit) : (b & ~uint32_t(kSiButtons[i].bit));
        g_siButtons = b;
        g_siButtonsAt = GetTickCount64();
        break;
    }
}
static uint8_t* __fastcall H_SiDigital(void* self, uint8_t* ret, uint64_t ctrl, uint64_t action) {
    uint8_t* r = o_siDigital(self, ret, ctrl, action);
    ++c_siDigital;
    ++c_siDigitalTotal;
    if (r && !t_modPadRead) SiNoteDigital(self, action, r);  // before the blank below
    if (r && !t_modPadRead && (g_menuOpen.load() || g_padSwallow.load())) { r[0] = 0; ++c_siBlanked; }
    return r;
}
static uint8_t* __fastcall H_SiAnalog(void* self, uint8_t* ret, uint64_t ctrl, uint64_t action) {
    uint8_t* r = o_siAnalog(self, ret, ctrl, action);
    ++c_siAnalog;
    if (r && !t_modPadRead && (g_menuOpen.load() || g_padSwallow.load())) { memset(r + 4, 0, 8); ++c_siBlanked; }
    return r;
}
static void TryHookSteamInput() {
    static int tries = 0;
    if (g_siHooked || tries > 60) return;
    ++tries;
    HMODULE sa = GetModuleHandleW(L"steam_api64.dll");
    if (!sa) return;
    using FnUser = int(__cdecl*)();
    using FnFind = void*(__cdecl*)(int, const char*);
    auto getUser = reinterpret_cast<FnUser>(GetProcAddress(sa, "SteamAPI_GetHSteamUser"));
    auto find = reinterpret_cast<FnFind>(GetProcAddress(sa, "SteamInternal_FindOrCreateUserInterface"));
    const uint8_t* dig = reinterpret_cast<const uint8_t*>(GetProcAddress(sa, "SteamAPI_ISteamInput_GetDigitalActionData"));
    const uint8_t* ana = reinterpret_cast<const uint8_t*>(GetProcAddress(sa, "SteamAPI_ISteamInput_GetAnalogActionData"));
    if (const uint8_t* hd = reinterpret_cast<const uint8_t*>(GetProcAddress(sa, "SteamAPI_ISteamInput_GetDigitalActionHandle"))) {
        // call or jmp qword ptr [rax + disp8] (FF 50 / FF 60) or [rax + disp32] (FF 90 / FF A0).
        for (int i = 0; i < 40 && g_siHandleSlot < 0; ++i) {
            if (hd[i] != 0xFF) continue;
            if (hd[i + 1] == 0x50 || hd[i + 1] == 0x60) g_siHandleSlot = hd[i + 2];
            else if (hd[i + 1] == 0x90 || hd[i + 1] == 0xA0) g_siHandleSlot = *reinterpret_cast<const int32_t*>(hd + i + 2);
        }
    }
    if (!getUser || !find || !dig || !ana) { if (tries == 1) Log("PAD Steam Input: steam_api64 exports missing"); return; }
    // Read the slots from the flat wrappers: "call qword ptr [rax + disp8]" = FF 50 xx.
    int sd = -1, sn = -1;
    for (int i = 0; i < 40; ++i) { if (sd < 0 && dig[i] == 0xFF && dig[i + 1] == 0x50) sd = dig[i + 2]; if (sn < 0 && ana[i] == 0xFF && ana[i + 1] == 0x50) sn = ana[i + 2]; }
    const int user = getUser();
    void* si = user ? find(user, "SteamInput006") : nullptr;
    if (!si || sd < 0 || sn < 0) { if (tries == 1 || tries == 60) Log("PAD Steam Input: interface %p, slots %d %d, user %d (try %d)", si, sd, sn, user, tries); return; }
    void** vt = *reinterpret_cast<void***>(si);
    MH_STATUS a = MH_CreateHook(vt[sd / 8], reinterpret_cast<void*>(&H_SiDigital), reinterpret_cast<void**>(&o_siDigital));
    if (a == MH_OK) a = MH_EnableHook(vt[sd / 8]);
    MH_STATUS b = MH_CreateHook(vt[sn / 8], reinterpret_cast<void*>(&H_SiAnalog), reinterpret_cast<void**>(&o_siAnalog));
    if (b == MH_OK) b = MH_EnableHook(vt[sn / 8]);
    g_siHooked = a == MH_OK && b == MH_OK;
    Log("PAD hook Steam Input (interface %p, slots +0x%x +0x%x, action handle +0x%x): digital %s, analog %s", si, sd, sn, g_siHandleSlot, MH_StatusToString(a), MH_StatusToString(b));
}
// Pad, fourth path (build 47): window key messages. Steve (build 46): the D-pad still reaches the game with the menu open (quick
// actions, photo mode) although Windows.Gaming.Input is fully blanked and Steam Input is unused. Windows also sends a pad's
// D-pad and buttons to the focused window as WM_KEYDOWN with VK_GAMEPAD_* codes (0xC3 to 0xDA). Filter key-down and character
// messages to the game while the menu is open (key-ups pass, so nothing sticks), and make GetAsyncKeyState/GetKeyState report
// keys up for the game's own calls. Counted per virtual key for the log.
static volatile int g_msgBlock = 1;
static std::atomic<uint32_t> c_msgBlocked{0}, c_msgGamepadVk{0}, c_keyStateBlocked{0};
static std::atomic<uint32_t> g_lastBlockedVk{0};
static bool BlockingInput() { return g_menuOpen.load() || g_padSwallow.load() || g_keysSwallow.load(); }
static void FilterMsg(MSG* m) {
    if (!m || !g_msgBlock || t_modPadRead || !BlockingInput()) return;
    const UINT t = m->message;
    if (t == WM_KEYDOWN || t == WM_SYSKEYDOWN || t == WM_CHAR || t == WM_SYSCHAR || t == WM_DEADCHAR || t == WM_SYSDEADCHAR || t == WM_APPCOMMAND) {
        const UINT vk = (t == WM_KEYDOWN || t == WM_SYSKEYDOWN) ? UINT(m->wParam) : 0;
        if (vk >= 0xC3 && vk <= 0xDA) ++c_msgGamepadVk;
        if (vk) g_lastBlockedVk = vk;
        ++c_msgBlocked;
        m->message = WM_NULL;
    }
}
using FnPeekMsg = BOOL(WINAPI*)(LPMSG, HWND, UINT, UINT, UINT);
using FnGetMsg = BOOL(WINAPI*)(LPMSG, HWND, UINT, UINT);
using FnKeyState = SHORT(WINAPI*)(int);
static FnPeekMsg o_peekW, o_peekA;
static FnGetMsg o_getW, o_getA;
static FnKeyState o_asyncKey, o_keyState;
static BOOL WINAPI H_PeekW(LPMSG m, HWND h, UINT a, UINT b, UINT r) { const BOOL ok = o_peekW(m, h, a, b, r); if (ok) FilterMsg(m); return ok; }
static BOOL WINAPI H_PeekA(LPMSG m, HWND h, UINT a, UINT b, UINT r) { const BOOL ok = o_peekA(m, h, a, b, r); if (ok) FilterMsg(m); return ok; }
static BOOL WINAPI H_GetW(LPMSG m, HWND h, UINT a, UINT b) { const BOOL ok = o_getW(m, h, a, b); if (ok > 0) FilterMsg(m); return ok; }
static BOOL WINAPI H_GetA(LPMSG m, HWND h, UINT a, UINT b) { const BOOL ok = o_getA(m, h, a, b); if (ok > 0) FilterMsg(m); return ok; }
static SHORT WINAPI H_AsyncKey(int vk) {
    const SHORT r = o_asyncKey(vk);
    if (g_msgBlock && !t_modPadRead && BlockingInput() && (r & 0x8000)) { ++c_keyStateBlocked; return 0; }
    return r;
}
static SHORT WINAPI H_KeyState(int vk) {
    const SHORT r = o_keyState(vk);
    if (g_msgBlock && !t_modPadRead && BlockingInput() && (r & 0x8000)) { ++c_keyStateBlocked; return SHORT(r & 1); }
    return r;
}
static void InstallMsgHooks() {
    HMODULE u = GetModuleHandleW(L"user32.dll");
    struct { const char* n; void* d; void** o; } hs[] = {
        {"PeekMessageW", reinterpret_cast<void*>(&H_PeekW), reinterpret_cast<void**>(&o_peekW)}, {"PeekMessageA", reinterpret_cast<void*>(&H_PeekA), reinterpret_cast<void**>(&o_peekA)},
        {"GetMessageW", reinterpret_cast<void*>(&H_GetW), reinterpret_cast<void**>(&o_getW)}, {"GetMessageA", reinterpret_cast<void*>(&H_GetA), reinterpret_cast<void**>(&o_getA)},
        {"GetAsyncKeyState", reinterpret_cast<void*>(&H_AsyncKey), reinterpret_cast<void**>(&o_asyncKey)}, {"GetKeyState", reinterpret_cast<void*>(&H_KeyState), reinterpret_cast<void**>(&o_keyState)}};
    std::string line;
    for (auto& h : hs) {
        void* f = u ? reinterpret_cast<void*>(GetProcAddress(u, h.n)) : nullptr;
        MH_STATUS st = f ? MH_CreateHook(f, h.d, h.o) : MH_ERROR_FUNCTION_NOT_FOUND;
        if (st == MH_OK) st = MH_EnableHook(f);
        line += std::string(" ") + h.n + " " + MH_StatusToString(st);
    }
    Log("PAD key message filter:%s", line.c_str());
}
// Bink movies on the flat screen (Phase 2): while a full-size Bink movie is open, the frame goes to the room-fixed screen (the
// game's whole picture, so the movie is seen whole, not split across the eyes). Hooks bink2w64.dll BinkOpen / BinkClose;
// HBINK starts with Width, Height (U32).
using FnBinkOpen = void*(__stdcall*)(const char*, uint32_t);
using FnBinkClose = void(__stdcall*)(void*);
static FnBinkOpen o_binkOpen;
static FnBinkClose o_binkClose;
static std::atomic<int> g_binkMovies{0};
static void* g_binkBig[8];
static volatile int g_binkScreen = 1;  // [Fix] MoviesOnScreen
static void* __stdcall H_BinkOpen(const char* name, uint32_t flags) {
    void* h = o_binkOpen(name, flags);
    if (h) {
        const uint32_t w = reinterpret_cast<uint32_t*>(h)[0], hh = reinterpret_cast<uint32_t*>(h)[1];
        const bool big = w >= 1024 && hh >= 500;
        if (big) for (auto& b : g_binkBig) if (!b) { b = h; ++g_binkMovies; break; }
        Log("MOVIE open %s %ux%u%s", name ? name : "(handle)", w, hh, big ? " (on the flat screen)" : "");
    }
    return h;
}
static std::atomic<double> g_binkClosedAt{0.0};
static void __stdcall H_BinkClose(void* h) {
    for (auto& b : g_binkBig) if (b && b == h) { b = nullptr; --g_binkMovies; g_binkClosedAt = Now(); Log("MOVIE closed"); break; }
    o_binkClose(h);
}
static double MovieClosedAgo() { const double t = g_binkClosedAt.load(); return t > 0 ? Now() - t : 1e9; }
static bool MovieOnScreen() { return g_binkScreen && g_binkMovies.load() > 0; }
static void InstallBinkHooks() {
    HMODULE b = GetModuleHandleW(L"bink2w64.dll");
    if (!b) b = LoadLibraryW(L"bink2w64.dll");
    void* o = b ? reinterpret_cast<void*>(GetProcAddress(b, "BinkOpen")) : nullptr;
    void* c = b ? reinterpret_cast<void*>(GetProcAddress(b, "BinkClose")) : nullptr;
    MH_STATUS a = o ? MH_CreateHook(o, reinterpret_cast<void*>(&H_BinkOpen), reinterpret_cast<void**>(&o_binkOpen)) : MH_ERROR_FUNCTION_NOT_FOUND;
    if (a == MH_OK) a = MH_EnableHook(o);
    MH_STATUS d = c ? MH_CreateHook(c, reinterpret_cast<void*>(&H_BinkClose), reinterpret_cast<void**>(&o_binkClose)) : MH_ERROR_FUNCTION_NOT_FOUND;
    if (d == MH_OK) d = MH_EnableHook(c);
    Log("MOVIE hooks BinkOpen %s, BinkClose %s", MH_StatusToString(a), MH_StatusToString(d));
}
// Phase 2: when VR does not start, tell the player on the monitor instead of only logging (a thread, so the game never waits).
static void VrFailNotice(const char* why) {
    static std::atomic<bool> shown{false};
    if (shown.exchange(true)) return;
    char* text = new char[1024];
    sprintf_s(text, 1024, "Death Stranding VR could not start VR:\n\n%s\n\nThe game keeps running on the monitor. Start SteamVR or Virtual Desktop "
                          "(with your headset on and awake) first, then start the game again.\n\nDetails are in DeathStrandingVR.log in the game folder.", why);
    struct Box { static DWORD WINAPI Run(void* p) {
        MessageBoxA(nullptr, static_cast<char*>(p), "Death Stranding VR", MB_OK | MB_ICONWARNING | MB_TOPMOST | MB_SETFOREGROUND);
        delete[] static_cast<char*>(p);
        return 0;
    } };
    if (HANDLE t = CreateThread(nullptr, 0, &Box::Run, text, 0, nullptr)) CloseHandle(t);
    else delete[] text;
}
static void InstallInputHooks() {
    // The game loads xinput1_4.dll by name later (its XInputDevice class): load it now so the hook can go in (builds 43 to 47
    // never hooked it: "FUNCTION_NOT_FOUND", the DLL was not loaded yet). Ordinal 100 is XInputGetStateEx.
    const struct { const wchar_t* dll; const char* fn; int k; bool load; void* det; } xs[] = {
        {L"XINPUTUAP.dll", "XInputGetState", 0, true, reinterpret_cast<void*>(&H_XInput<0>)},
        {L"xinput1_4.dll", "XInputGetState", 1, true, reinterpret_cast<void*>(&H_XInput<1>)},
        {L"xinput1_4.dll", MAKEINTRESOURCEA(100), 2, true, reinterpret_cast<void*>(&H_XInput<2>)},
        {L"xinput1_3.dll", "XInputGetState", 3, false, reinterpret_cast<void*>(&H_XInput<3>)},
        {L"xinput9_1_0.dll", "XInputGetState", 4, false, reinterpret_cast<void*>(&H_XInput<4>)}};
    for (const auto& x : xs) {
        HMODULE m = GetModuleHandleW(x.dll);
        if (!m && x.load) m = LoadLibraryW(x.dll);
        void* f = m ? reinterpret_cast<void*>(GetProcAddress(m, x.fn)) : nullptr;
        MH_STATUS st = f ? MH_CreateHook(f, x.det, reinterpret_cast<void**>(&o_xinput[x.k])) : MH_ERROR_FUNCTION_NOT_FOUND;
        if (st == MH_OK) st = MH_EnableHook(f);
        Log("PAD hook %ls %s: %s", x.dll, IS_INTRESOURCE(x.fn) ? "#100" : x.fn, st == MH_OK ? "in place" : (m ? MH_StatusToString(st) : "not loaded"));
    }
    {
        HMODULE k32 = GetModuleHandleW(L"kernelbase.dll");
        void* cf = k32 ? reinterpret_cast<void*>(GetProcAddress(k32, "CreateFileW")) : nullptr;
        void* rf = k32 ? reinterpret_cast<void*>(GetProcAddress(k32, "ReadFile")) : nullptr;
        MH_STATUS a = cf ? MH_CreateHook(cf, reinterpret_cast<void*>(&H_CreateFileW), reinterpret_cast<void**>(&o_createFileW)) : MH_ERROR_FUNCTION_NOT_FOUND;
        if (a == MH_OK) a = MH_EnableHook(cf);
        MH_STATUS b = rf ? MH_CreateHook(rf, reinterpret_cast<void*>(&H_ReadFile), reinterpret_cast<void**>(&o_readFile)) : MH_ERROR_FUNCTION_NOT_FOUND;
        if (b == MH_OK) b = MH_EnableHook(rf);
        Log("PAD HID watch: CreateFileW %s, ReadFile %s", MH_StatusToString(a), MH_StatusToString(b));
    }
    void* f = reinterpret_cast<void*>(GetProcAddress(GetModuleHandleW(L"user32.dll"), "GetRawInputData"));
    MH_STATUS st = f ? MH_CreateHook(f, reinterpret_cast<void*>(&H_Raw), reinterpret_cast<void**>(&o_raw)) : MH_ERROR_FUNCTION_NOT_FOUND;
    if (st == MH_OK) st = MH_EnableHook(f);
    Log("KEYS raw input hook: %s, menu key %#x", st == MH_OK ? "in place" : MH_StatusToString(st), g_set.menuKey);
    {
        void* fb = reinterpret_cast<void*>(GetProcAddress(GetModuleHandleW(L"user32.dll"), "GetRawInputBuffer"));
        MH_STATUS sb = fb ? MH_CreateHook(fb, reinterpret_cast<void*>(&H_RawBuf), reinterpret_cast<void**>(&o_rawBuf)) : MH_ERROR_FUNCTION_NOT_FOUND;
        if (sb == MH_OK) sb = MH_EnableHook(fb);
        Log("PAD probe GetRawInputBuffer hook: %s", MH_StatusToString(sb));
    }
    InstallDualSense();
    InstallMsgHooks();
    g_binkScreen = IniInt(L"Fix", L"MoviesOnScreen", 1);
    g_afterMovieMs = std::clamp(IniInt(L"Fix", L"AfterMovieStereoMs", 4000), 0, 20000);
    g_movieOneView = IniInt(L"Fix", L"MovieOneView", 1);
    g_heldMenuFix = IniInt(L"Fix", L"HeldMenuHold", 1);
    g_heldOneViewMono = IniInt(L"Fix", L"HeldOneViewMono", 1);
    g_heldOneViewMb = static_cast<uint32_t>(std::clamp(IniInt(L"Fix", L"HeldOneViewMB", 15), 1, 200));
    XrSetHeldMenuPanel(IniInt(L"Fix", L"HeldMenuPanel", 1));
    g_heldMenuWhole = IniInt(L"Fix", L"HeldMenuWholeUi", 1);
    g_heldRectsUi = IniInt(L"Fix", L"HeldUiOneRect", 0);  // build 268: doubled subtitles on held Codec / cufflink screens (Steve 2026-12-20 A, B); default 0 until proven
    g_heldMenuMargin = std::clamp(IniInt(L"Fix", L"HeldMenuMargin", 0), 0, 400);
    XrSetHeldMenuPanelWidth(std::clamp(IniInt(L"Fix", L"HeldMenuPanelWidthCm", 320), 100, 800) / 100.0f);
    XrSetHeldMenuPanelHeight(std::clamp(IniInt(L"Fix", L"HeldMenuPanelHeightCm", 180), 50, 600) / 100.0f);
    XrSetHeldMenuAspect(IniInt(L"Fix", L"HeldMenuAspect", 0));
    g_heldMenuMb = static_cast<uint32_t>(std::clamp(IniInt(L"Fix", L"HeldMenuScratchMB", 30), 1, 200));
    g_heldLayout = std::clamp(IniInt(L"Fix", L"HeldMenuLayout", 1), 0, 2);
    g_heldLayoutPct = std::clamp(IniInt(L"Fix", L"HeldMenuLayoutPct", 40), 5, 100);
    g_heldLayoutSlow = IniInt(L"Fix", L"HeldMenuLayoutSlow", 1);
    XrSetUiLayoutProbe(g_heldLayout);
    InstallBinkHooks();
}
static bool GameInFront() {
    HWND f = GetForegroundWindow();
    DWORD pid = 0;
    if (f) GetWindowThreadProcessId(f, &pid);
    return pid == GetCurrentProcessId();
}
// Build 191: the mod's own pad reads go through xinput1_4 first. XINPUTUAP reads through Windows.Gaming.Input, which returns
// nothing while another window has focus (on Steve's PC SteamVR or headset software can hold focus during play), so the
// both-sticks combo was not seen in play (RigA build 190 log: one MENU open at the title, none in 6 minutes of play; RigB:
// combo with the Headset Window in front did nothing).
static FnXInput ModPadGet() { return o_xinput[1] ? o_xinput[1] : o_xinput[0]; }
// Every 16 ms on the menu thread.
static void PollMenu() {
    FnXInput get = ModPadGet();
    struct { DWORD packet; WORD buttons; uint8_t lt, rt; short lx, ly, rx, ry; } st{};
    WORD buttons = 0;
    int src = 0;  // build 263: where the buttons came from, for the stick click log (names in kPadSrc below)
    static ULONGLONG lastPadScan = 0;
    static int padSlot = -1;
    const ULONGLONG now = GetTickCount64();
    struct ModRead { ModRead() { t_modPadRead = true; } ~ModRead() { t_modPadRead = false; } } modRead;
    if (get) {
        // Poll only the connected pad; look for one at most once a second (empty slots cost CPU).
        if (padSlot >= 0 && get(DWORD(padSlot), &st) == 0) buttons = st.buttons;
        else if (now - lastPadScan > 1000) {
            lastPadScan = now;
            padSlot = -1;
            for (DWORD p = 0; p < 4; ++p) if (get(p, &st) == 0) { padSlot = int(p); buttons = st.buttons; Log("PAD Xbox pad in slot %lu", p); break; }
        }
        if (padSlot >= 0) src = 1;
    }
    static ULONGLONG lastWgiTry = 0;
    if ((!g_wgiHooked || !g_siHooked) && now - lastWgiTry > 2000) { lastWgiTry = now; TryHookWgi(); TryHookSteamInput(); }
    // Build 262: no pad through the mod's own xinput1_4 read. Try XINPUTUAP (works while the game window is in front), then the
    // game's own last read (XInput or Windows.Gaming.Input, under 250 ms old).
    static int fallbackLogged = 0;
    // Build 262 (GitHub issue 1, reproduced on RigB): with Steam Input on for the game, the Steam overlay hides the pad from every
    // xinput1_4 call in the process (the game's own get 1167, not connected), but a private copy of xinput1_4 under another name
    // still reads it. Polled like the read above: the slot found, a new look at most once a second.
    static int copySlot = -1;
    static ULONGLONG lastCopyScan = 0;
    if (padSlot < 0) {
        if (copySlot >= 0 && g_xinputCopy && g_xinputCopy(DWORD(copySlot), &st) == 0) { buttons = st.buttons; src = 2; }
        else if (now - lastCopyScan > 1000) {
            lastCopyScan = now;
            copySlot = -1;
            LoadXInputCopy();
            if (g_xinputCopy) for (DWORD p = 0; p < 4; ++p) if (g_xinputCopy(p, &st) == 0) { copySlot = int(p); buttons = st.buttons; Log("PAD Xbox pad in slot %lu through the private xinput copy: xinput1_4 sees none (Steam Input on for this game?)", p); break; }
        }
    } else copySlot = -1;
    if (padSlot < 0 && copySlot < 0) {
        // Like the xinput1_4 read above: poll only the slot found, look for one at most once a second (empty slots cost CPU).
        static int uapSlot = -1;
        static ULONGLONG lastUapScan = 0;
        if (o_xinput[0] && o_xinput[0] != get) {
            if (uapSlot >= 0 && o_xinput[0](DWORD(uapSlot), &st) == 0) { buttons = st.buttons; src = 3; }
            else if (now - lastUapScan > 1000) {
                lastUapScan = now;
                uapSlot = -1;
                for (DWORD p = 0; p < 4; ++p) if (o_xinput[0](p, &st) == 0) { uapSlot = int(p); buttons = st.buttons; if (fallbackLogged != 1) { fallbackLogged = 1; Log("PAD menu reads the pad through XINPUTUAP (slot %lu): xinput1_4 sees none", p); } break; }
            }
        }
        if (!buttons && now - g_gamePadAt.load() < 250) {
            buttons = WORD(g_gamePadButtons.load());
            src = g_gamePadPath.load() == 2 ? 5 : 4;
            const uint32_t s = g_gamePadStick.load();
            st.lx = short(s & 0xFFFF);
            st.ly = short(s >> 16);
            if (fallbackLogged != 2 + g_gamePadPath.load()) {
                fallbackLogged = 2 + g_gamePadPath.load();
                Log("PAD menu reads the pad from the game's own %ls reads: the mod's own XInput read sees no pad", g_gamePadPath.load() == 2 ? L"Windows.Gaming.Input" : L"XInput");
            }
        }
    }
    // Build 262: buttons from the game's Steam Input reads (under 250 ms old), when Steam Input is on for the game.
    static bool siLogged = false;
    if (now - g_siButtonsAt.load() < 250) {
        const WORD sb = WORD(g_siButtons.load());
        if (sb && !siLogged && padSlot < 0) { siLogged = true; Log("PAD menu reads the pad's buttons from the game's Steam Input reads: the mod's own XInput read sees no pad"); }
        if (sb && !buttons) src = 6;
        buttons |= sb;
    }
    // Build 294: a PS5 DualSense, read by the mod itself (dualsense.inc, not tested with a real pad).
    WORD dsButtons = 0;
    short dsLx = 0, dsLy = 0;
    if (DsRead(&dsButtons, &dsLx, &dsLy)) {
        if (dsButtons && !buttons) src = 7;
        buttons |= dsButtons;
        if (std::abs(int(dsLx)) > std::abs(int(st.lx))) st.lx = dsLx;
        if (std::abs(int(dsLy)) > std::abs(int(st.ly))) st.ly = dsLy;
    }
    // Build 263 (GitHub issue 1 follow-up): log every stick click press and release with where the mod saw it, so one player log
    // shows whether L3/R3 reach the mod at all. At most 20 lines a minute.
    {
        static WORD lastClicks = 0;
        static ULONGLONG minuteStart = 0;
        static int linesThisMinute = 0;
        static const wchar_t* const kPadSrc[8] = {L"no pad", L"xinput1_4", L"private xinput copy", L"XINPUTUAP", L"game's XInput reads", L"game's Windows.Gaming.Input reads", L"game's Steam Input reads", L"DualSense"};
        const WORD clicks = WORD(buttons & 0x00C0);
        if (clicks != lastClicks) {
            if (now - minuteStart > 60000) { minuteStart = now; linesThisMinute = 0; }
            if (++linesThisMinute <= 20)
                Log("PAD stick click: left %s, right %s (from %ls, pad slot %d, copy slot %d, all buttons %#06x)", (clicks & 0x40) ? "down" : "up", (clicks & 0x80) ? "down" : "up", kPadSrc[src], padSlot, copySlot, buttons);
            lastClicks = clicks;
        }
    }
    // Build 262: say once when only Steam Input carries the pad (the combo cannot be seen there; the menu key still works).
    static ULONGLONG noPadSince = 0;
    static bool siOnlyLogged = false;
    if (padSlot >= 0 || copySlot >= 0 || now - g_gamePadAt.load() < 2000) noPadSince = 0;
    else if (!noPadSince) noPadSince = now;
    else if (!siOnlyLogged && now - noPadSince > 20000 && c_siDigitalTotal.load() > 0 && !g_siHandlesKnown.load()) {
        siOnlyLogged = true;
        Log("PAD no pad visible to XInput or Windows.Gaming.Input for 20 s, but the game reads Steam Input (%u calls): Steam Input hides the pad from the mod, so both sticks cannot open the menu. Use the menu key, or turn Steam Input off for this game", c_siDigitalTotal.load());
    }
    const bool front = GameInFront();
    auto key = [front](int vk) { return front && ((o_asyncKey ? o_asyncKey(vk) : GetAsyncKeyState(vk)) & 0x8000) != 0; };
    // Release the swallow once everything is let go.
    if (g_padSwallow && !g_menuOpen && buttons == 0) g_padSwallow = false;
    const bool anyKey = key(VK_UP) || key(VK_DOWN) || key(VK_LEFT) || key(VK_RIGHT) || key(VK_RETURN) || key(VK_ESCAPE) || key(VK_PRIOR) || key(VK_NEXT) || key(g_set.menuKey);
    if (g_keysSwallow && !g_menuOpen && !anyKey) g_keysSwallow = false;
    if (buttons) g_menuDs = src == 7;
    // Open/close: both sticks held 0.5 s, or the menu key.
    static ULONGLONG chordSince = 0;
    static bool chordDone = false, keyWas = false;
    const bool chord = (buttons & 0x00C0) == 0x00C0;
    if (chord) {
        if (!chordSince) chordSince = now;
        if (!chordDone && now - chordSince >= 500) {
            chordDone = true;
            g_menuKeys = false;
            if (g_menuOpen) MenuClose(); else MenuOpen();
            return;
        }
    } else {
        chordSince = 0;
        chordDone = false;
    }
    // Build 294 (player on 1.1: Insert did nothing, no reason in the log): the menu key alone works whichever window is in front.
    // With another window in front, Shift, Ctrl, Alt or Windows held with it is that app's own shortcut (Shift+Insert pastes);
    // decided when the key goes down, so letting go of Shift first does not toggle the menu.
    auto rawKey = [](int vk) { return ((o_asyncKey ? o_asyncKey(vk) : GetAsyncKeyState(vk)) & 0x8000) != 0; };
    static bool rawWas = false, rawTheirs = false;
    const bool raw = rawKey(g_set.menuKey);
    if (raw && !rawWas) rawTheirs = !front && (rawKey(VK_SHIFT) || rawKey(VK_CONTROL) || rawKey(VK_MENU) || rawKey(VK_LWIN) || rawKey(VK_RWIN));
    rawWas = raw;
    const bool keyNow = raw && !rawTheirs;
    if (keyNow && !keyWas) {
        keyWas = true;
        g_menuKeys = true;
        if (!front) Log("KEYS menu key pressed while another window is in front: menu toggled, the other menu keys need the game window in front");
        if (g_menuOpen) MenuClose(); else MenuOpen();
        return;
    }
    keyWas = keyNow;
    if (!g_menuOpen) return;
    // Navigation with key repeat.
    struct Btn { bool down; int action; };
    // The left stick navigates too (build 47): on Steve's PC the D-pad reached the game by a path not yet blocked, the sticks did not.
    const int dz = 20000;
    const bool sUp = st.ly > dz, sDown = st.ly < -dz, sLeft = st.lx < -dz, sRight = st.lx > dz;
    const Btn b[] = {{(buttons & 0x0001) || sUp || key(VK_UP), 0}, {(buttons & 0x0002) || sDown || key(VK_DOWN), 1}, {(buttons & 0x0004) || sLeft || key(VK_LEFT), 2}, {(buttons & 0x0008) || sRight || key(VK_RIGHT), 3},
                     {(buttons & 0x1000) || key(VK_RETURN), 4}, {(buttons & 0x2000) || key(VK_ESCAPE) || key(VK_BACK), 5}, {(buttons & 0x0100) || key(VK_PRIOR), 6},
                     {(buttons & 0x0200) || key(VK_NEXT), 7}};
    static ULONGLONG downAt[8], lastFire[8];
    static bool was[8];
    for (int i = 0; i < 8; ++i) {
        bool fire = false;
        if (b[i].down) {
            if (!was[i]) { fire = true; downAt[i] = now; lastFire[i] = now; }
            else if (i < 4 && now - downAt[i] > 400 && now - lastFire[i] > 110) { fire = true; lastFire[i] = now; }
        }
        was[i] = b[i].down;
        if (!fire) continue;
        if (buttons) g_menuKeys = false; else g_menuKeys = true;
        const int n = int(kTabs[g_menuTab].items.size());
        switch (b[i].action) {
        case 0: g_menuRow = (g_menuRow + n - 1) % n; MenuDraw(); break;
        case 1: g_menuRow = (g_menuRow + 1) % n; MenuDraw(); break;
        case 2: MenuChange(-1); break;
        case 3: MenuChange(1); break;
        case 4: MenuChange(0); break;
        case 5: MenuClose(); return;
        case 6: g_menuTab = (g_menuTab + TabCount() - 1) % TabCount(); g_menuRow = 0; MenuDraw(); break;
        case 7: g_menuTab = (g_menuTab + 1) % TabCount(); g_menuRow = 0; MenuDraw(); break;
        }
    }
}
// Logo skip input (build 170): own pad read on the menu thread, only while the logo tick ran in the last 0.5 s. A fresh press of
// A, Enter or Space raises one request; held buttons and key repeat do nothing; not while the mod menu is open.
static void IntroPoll() {
    if (g_introMode != 1 || !o_introTick) return;
    const ULONGLONG now = GetTickCount64();
    static bool was = true;
    static ULONGLONG lastAsk = 0;
    if (!IntroLive(now)) { was = true; if (g_introSkipAsk) InterlockedExchange(&g_introSkipAsk, 0); return; }
    WORD buttons = 0;
    FnXInput get = ModPadGet();
    if (get) {
        struct ModRead { ModRead() { t_modPadRead = true; } ~ModRead() { t_modPadRead = false; } } modRead;
        struct { DWORD packet; WORD buttons; uint8_t lt, rt; short lx, ly, rx, ry; } st{};
        for (DWORD p = 0; p < 4; ++p) if (get(p, &st) == 0) { buttons = st.buttons; break; }
    }
    { WORD db = 0; short dx = 0, dy = 0; if (DsRead(&db, &dx, &dy)) buttons |= db; }
    const bool front = GameInFront();
    auto key = [front](int vk) { return front && ((o_asyncKey ? o_asyncKey(vk) : GetAsyncKeyState(vk)) & 0x8000) != 0; };
    const bool pad = (buttons & 0x1000) != 0, kb = key(VK_RETURN) || key(VK_SPACE);
    const bool down = pad || kb;
    if (down && !was && !g_menuOpen && now - lastAsk > 150) { lastAsk = now; InterlockedExchange(&g_introSkipAsk, pad ? 1 : 2); }
    was = down;
}
static DWORD WINAPI MenuThread(void*) {
    for (;;) {
        Sleep(16);
        IntroPoll();
        if (!g_vr.load()) continue;
        // The game ignores the pad while it is not the active app; the headset usually has the focus.
        if (g_forceFocus && g_pApp && *g_pApp) (*g_pApp)[0x68] = 1;
        PollMenu();
    }
}

// ---------------------------------------------------------------- per frame on the game thread
static double g_lastSettingsCheck = 0;
// Held game menu (Issue 3): engage after kOn held frames in a row, release after kOff drawn frames. While engaged the head
// pose of the last drawn frame is held (XrHoldPose): the game camera stops moving under the menu and the held picture is
// sent with the pose it was drawn with. [Fix] HeldMenuHold (default 1), lab `heldmenu 0/1`, `heldmenumb <MB>`.
// Held menu by UI layout (build 272, Steve 2026-12-21): his second delivery (morphine, Capital Knot City) showed the terminal cut
// off, the first and third were whole. The scratch rule only sees a menu once the game stops drawing the 3D scene under it; a
// terminal opened while the scene is still drawn never tripped it. The UI layout probe (xr.cpp) compares the two halves of the
// UI target: the HUD is drawn once per eye (halves the same), a whole-target menu differs. A frame whose halves differ on at
// least g_heldLayoutPct % of the points with content (and on at least kLayoutMinPoints points) also counts as held.
// [Fix] HeldMenuLayout: 0 off (GPU pass off too), 1 on (default), 2 probe and log only (the control). Lab heldlayout, heldlayoutpct.
// Build 285 (Steve 2026-12-21, build 284 on RigA): a mission complete window on returning to the city was cut off, full 3D behind
// it. His log (16:18:05 to 16:18:29) shows the window over a full-screen dimmer: all 8192 grid points carry UI (the dimmer is the
// same in both halves), only 110 to 476 differ (2 to 12 %), so neither the 40 % share nor the 600-point floor held. A small
// window (16:39:58 to 16:40:45 in the gaps of a flapping HELDMENU, 151 of 169 points, 89 %) also stayed under 600. Ordinary play in that log: 393 of 397 five-second lines with
// no differing point, the other four within 7 s of a menu; the private room mirror 125 to 133 of about 415 (30 %).
// Two slower rules besides the fast one (A: >= 600 points and >= HeldMenuLayoutPct %, as in 272):
//   B: full-screen UI (>= 7000 of 8192 points with content) and >= 100 differing points (a window on a dimmer);
//   C: >= 150 differing points and >= 60 % of the content (a small window).
// B or C must hold for kLayoutSlowOn s (short dips under kLayoutDip s allowed) before the frame counts as held, and the hold ends
// only after kLayoutSlowOff s with fewer than 50 differing points. [Fix] HeldMenuLayoutSlow (default 1, 0 = 272 behaviour).
static const uint32_t kLayoutMinPoints = 600;  // rule A floor, of 8192 grid points
static const uint32_t kLayoutFull = 7000, kLayoutDimDiff = 100, kLayoutSmallDiff = 150, kLayoutSmallPct = 60, kLayoutGone = 50;
static const double kLayoutSlowOn = 1.0, kLayoutSlowOff = 0.5, kLayoutDip = 0.3;
static bool g_layoutWhole = false, g_layoutSlowWhole = false;
static uint32_t g_layoutC = 0, g_layoutD = 0, g_layoutPeakPct = 0, g_layoutPeakC = 0, g_layoutPeakD = 0, g_layoutPeakDC = 0;
static uint64_t g_layoutReadsSeen = 0;
static double g_layoutFreshT = 0, g_layoutCandSince = 0, g_layoutCandLast = 0, g_layoutLastSeen = 0;
static void LayoutUpdate(double now) {
    uint32_t c = 0, d = 0;
    uint64_t reads = 0;
    if (!g_heldLayout || !XrUiLayout(&c, &d, &reads)) { g_layoutWhole = g_layoutSlowWhole = false; g_layoutCandSince = 0; return; }
    bool newRead = false;
    if (reads != g_layoutReadsSeen) {
        newRead = true;
        g_layoutReadsSeen = reads;
        g_layoutFreshT = now;
        g_layoutC = c;
        g_layoutD = d;
        const uint32_t pct = c ? d * 100 / c : 0;
        if (c >= kLayoutMinPoints && pct > g_layoutPeakPct) { g_layoutPeakPct = pct; g_layoutPeakC = c; }
        if (d > g_layoutPeakD) { g_layoutPeakD = d; g_layoutPeakDC = c; }
    }
    // Only fresh results from two-view frames count (the probe does not run on one-view or flat-screen frames).
    const bool once = now - g_onceT < 0.5;  // held panel HUD drawn once: results come only every kHeldTest s
    const bool fresh = now - g_layoutFreshT < (once ? 0.6 : 0.25) && g_rectsFor == 2;
    const uint32_t C = g_layoutC, D = g_layoutD;
    const bool ruleA = fresh && D >= kLayoutMinPoints && D * 100 >= C * static_cast<uint32_t>(g_heldLayoutPct);
    const bool ruleB = fresh && C >= kLayoutFull && D >= kLayoutDimDiff;
    const bool ruleC = fresh && D >= kLayoutSmallDiff && D * 100 >= C * kLayoutSmallPct;
    if (g_heldLayoutSlow && newRead && fresh) {
        if (ruleB || ruleC) {
            if (!g_layoutCandSince || now - g_layoutCandLast > (once ? 0.6 : kLayoutDip)) g_layoutCandSince = now;
            g_layoutCandLast = now;
        }
        if (D >= kLayoutGone) g_layoutLastSeen = now;
    }
    if (!fresh && now - g_layoutFreshT > kLayoutSlowOff) g_layoutCandSince = 0;
    bool slow = g_layoutSlowWhole;
    if (!g_heldLayoutSlow) slow = false;
    else if (!slow) slow = g_layoutCandSince && now - g_layoutCandLast <= (once ? 0.6 : kLayoutDip) && now - g_layoutCandSince >= kLayoutSlowOn;
    else if (now - g_layoutLastSeen > kLayoutSlowOff || g_rectsFor != 2) { slow = false; g_layoutCandSince = 0; }
    if (slow != g_layoutSlowWhole) {
        g_layoutSlowWhole = slow;
        if (slow) Log("UILAYOUT slow rule: window over %s (differ %u of %u points for %.1f s), frame scratch %.1f MB%s", C >= kLayoutFull ? "a full-screen layer" : "little UI",
                      D, C, now - g_layoutCandSince, g_scratchLast.load() / 1048576.0, g_heldLayout == 2 ? " (log only)" : "");
        else Log("UILAYOUT slow rule off (differ %u of %u)", D, C);
    }
    const bool whole = ruleA || g_layoutSlowWhole;
    if (whole != g_layoutWhole) {
        g_layoutWhole = whole;
        if (whole) Log("UILAYOUT whole-target menu: UI halves differ on %u of %u points with content (%u %%), frame scratch %.1f MB%s", D, C,
                       C ? D * 100 / C : 0, g_scratchLast.load() / 1048576.0, g_heldLayout == 2 ? " (log only)" : "");
        else Log("UILAYOUT halves match again (differ %u of %u)%s", D, C, fresh ? "" : " (no fresh two-view result)");
    }
}
static int g_heldRun = 0, g_drawnRun = 0;
static double g_heldMenuSince = 0, g_heldMenuLastLog = 0;
static uint64_t g_heldResetsSeen = 0;
static void HeldMenuCheck() {
    const uint64_t resets = g_scratchResets.load();
    if (resets == g_heldResetsSeen) return;  // no new frame finished since the last tick
    g_heldResetsSeen = resets;
    const uint32_t used = g_scratchLast.load();
    const double now = Now();
    LayoutUpdate(now);
    MkGuard(now, g_heldMenuOn || (g_rectsFor == 2 && now - g_layoutFreshT < 0.25 && g_layoutD >= kLayoutGone));
    const bool byScratch = g_rectsFor == 2 && used < g_heldMenuMb.load() * 1048576u;
    const bool byLayout = g_rectsFor == 2 && g_heldLayout == 1 && g_layoutWhole;
    const bool heldFrame = byScratch || byLayout;
    if (heldFrame) { ++g_heldRun; g_drawnRun = 0; } else { ++g_drawnRun; g_heldRun = 0; }
    const bool want = g_heldMenuFix && (g_heldMenuOn ? g_drawnRun < 2 : g_heldRun >= 8);
    if (want && !g_heldMenuOn) {
        const uint64_t s = g_lastDrawnSerial.load();
        const bool exact = XrHoldPose(true, s);
        g_heldMenuOn = true;
        g_heldMenuSince = g_heldMenuLastLog = now;
        if (byScratch)
            Log("HELDMENU on: the game stopped drawing the 3D scene with two views (frame scratch %.1f MB, under %u MB, %d frames): head pose held at serial %llu%s",
                used / 1048576.0, g_heldMenuMb.load(), g_heldRun, (unsigned long long)s, exact ? "" : " (not in the pose ring: newest pose held)");
        else
            Log("HELDMENU on by UI layout: a menu laid out over the whole UI target while the scene is still drawn (halves differ on %u of %u points, frame scratch %.1f MB, %d frames): head pose held at serial %llu%s",
                g_layoutD, g_layoutC, used / 1048576.0, g_heldRun, (unsigned long long)s, exact ? "" : " (not in the pose ring: newest pose held)");
    } else if (!want && g_heldMenuOn) {
        XrHoldPose(false, 0);
        g_heldMenuOn = false;
        Log("HELDMENU off after %.1f s: frame scratch %.1f MB, views %d%s", now - g_heldMenuSince, used / 1048576.0, g_rectsFor, g_heldMenuFix ? "" : " (fix turned off)");
    } else if (g_heldMenuOn && now - g_heldMenuLastLog >= 1.0) {
        g_heldMenuLastLog = now;
        Log("HELDMENU held %.1f s: frame scratch %.1f MB, views %d", now - g_heldMenuSince, used / 1048576.0, g_rectsFor);
    } else if (!g_heldMenuFix && heldFrame && g_heldRun == 8) {
        Log("HELDMENU seen with the fix off: frame scratch %.1f MB, views %d (pose not held)", used / 1048576.0, g_rectsFor);
    }
}
static void PerFrameGame() {
    if (g_stereoMode) StereoApply(DlssLive());
    RbDumpWrite();
    if (!g_vr.load()) return;
    if (g_settingsWanted.exchange(false) && !g_noSettings) SendSettings("VR start");
    EffectsOff();
    if (g_forceFocus && g_pApp && *g_pApp) (*g_pApp)[0x68] = 1;  // the game ignores the pad when it is not the active app
    HeldMenuCheck();
    XrEyePose p[2];
    uint64_t serial = 0;
    if (XrLocate(p, &serial)) {
        g_pose[0] = p[0];
        g_pose[1] = p[1];
        g_poseSerial = serial;
        g_poseValid = true;
    }
    const double now = Now();
    if (!g_autoRecentered && XrState() == 5 && g_poseValid && now - g_vrStart > 4.0) {
        g_autoRecentered = true;
        XrRecenter("automatic, at start");
    }
    if (XrTakeRuntimeRecenter()) XrRecenter("the headset's own recenter");
    // VSync and the effects held off for the whole session: the game's own menu can turn them back on.
    if (!g_noSettings && now - g_lastSettingsCheck > 2.0 && now - g_lastSettingsSent > 3.0) {
        g_lastSettingsCheck = now;
        uint8_t* dev = g_pDevice ? *g_pDevice : nullptr;
        const bool vsync = dev && dev[0x5ba04c];
        const bool fx = g_pFxAo && (g_pFxAo[0] || g_pFxAo[1] || g_pFxAo[3]);
        if (vsync || fx) {
            Log("GAMESET the game turned VSync (%d) or AO/SSR/motion blur (%d %d %d) on during VR. Turned off again: the headset paces the game", vsync ? 1 : 0,
                g_pFxAo ? g_pFxAo[0] : -1, g_pFxAo ? g_pFxAo[1] : -1, g_pFxAo ? g_pFxAo[3] : -1);
            SendSettings("held off");
        }
    }
}

// ---------------------------------------------------------------- command file (lab) and the stats lines
static void SetCloudMode(int v) {
    __try {
        uint8_t* rs = g_pRenderSystem ? *g_pRenderSystem : nullptr;
        uint8_t* pipe = rs ? *reinterpret_cast<uint8_t**>(*reinterpret_cast<uint8_t**>(rs + 0xe8) + 0x10) : nullptr;
        if (pipe) { uint8_t* m = pipe + 0x34a60 + 0x5a8; Log("CLOUDS mode %u -> %d", *m, v); *m = uint8_t(v); }
    } __except (EXCEPTION_EXECUTE_HANDLER) { Log("CLOUDS mode not reachable"); }
}
// Lab (HOOK_MAP 15.5 probe 7): every viewport and scissor rectangle set during a short window, by return address.
struct VpRec { uintptr_t ret; int kind; int r[4]; long n; };
static VpRec g_vpRecs[512];
static volatile long g_vpCount = 0, g_vpLock = 0, g_vpOn = 0;
static void VpNote(void* ret, int kind, const int* r) {
    if (!g_vpOn || !r) return;
    while (InterlockedExchange(&g_vpLock, 1)) YieldProcessor();
    const uintptr_t off = uintptr_t(static_cast<uint8_t*>(ret) - g_base);
    long i = 0;
    for (; i < g_vpCount; ++i) {
        VpRec& x = g_vpRecs[i];
        if (x.ret == off && x.kind == kind && !memcmp(x.r, r, 16)) { ++x.n; break; }
    }
    if (i == g_vpCount && g_vpCount < 512) { VpRec& x = g_vpRecs[g_vpCount++]; x.ret = off; x.kind = kind; memcpy(x.r, r, 16); x.n = 1; }
    InterlockedExchange(&g_vpLock, 0);
}
typedef void* (__fastcall* VpSetFn)(void*, const int*, float, float);
typedef void* (__fastcall* ScSetFn)(void*, const int*, uintptr_t, uintptr_t);
static VpSetFn o_vpSet = nullptr;
static ScSetFn o_scSet = nullptr;
// Lab (HOOK_MAP 15.5 probe 6): geometry batches drawn per half and phase; the half comes from the geometry pass's own viewport call.
static uint8_t* g_retGeomVp = nullptr;   // return address of the viewport set inside scene_geometry_pass (exe+0x1c65158)
static uint8_t* g_retBatch = nullptr;    // return address of geometry_batch_draw_call
static volatile long g_geomHalf = -1;
static volatile int g_skipPhase = -1;
static volatile LONG64 g_phaseSeen = 0;
static volatile long g_phaseOdd = -1;  // lab: batches of this phase are not drawn (both halves)
static volatile long g_batchCount[2][16];
static uintptr_t g_batchSeen[2][4096];
static volatile long g_batchSeenN[2];
typedef void* (__fastcall* BatchFn)(void*, void*, uintptr_t, uintptr_t);
static BatchFn o_batch = nullptr;
static void* __fastcall H_Batch(void* a, void* batch, uintptr_t phase, uintptr_t d) {
    if (g_skipPhase >= 0 && _ReturnAddress() == g_retBatch && int(phase & 0xffffffff) == g_skipPhase) return nullptr;  // lab: skip one phase
    if (g_vpOn && _ReturnAddress() == g_retBatch) {
        const long h = g_geomHalf;
        if (h == 0 || h == 1) {
            InterlockedIncrement(&g_batchCount[h][phase & 15]);
            if ((phase & 0xffffffff) < 64) InterlockedOr64(&g_phaseSeen, 1ll << (phase & 63)); else g_phaseOdd = long(phase);
            const long i = InterlockedIncrement(&g_batchSeenN[h]) - 1;
            if (i < 4096) g_batchSeen[h][i] = reinterpret_cast<uintptr_t>(batch) ^ (uintptr_t(phase & 15) << 60);
        }
    }
    return o_batch(a, batch, phase, d);
}
static void* __fastcall H_VpSet(void* ctx, const int* r, float a, float b) {
    if (r && _ReturnAddress() == g_retGeomVp) g_geomHalf = r[0] > 0 ? 1 : 0;
    VpNote(_ReturnAddress(), 0, r);
    return o_vpSet(ctx, r, a, b);
}
static void* __fastcall H_ScSet(void* ctx, const int* r, uintptr_t a, uintptr_t b) { VpNote(_ReturnAddress(), 1, r); return o_scSet(ctx, r, a, b); }
static void BatchDump() {
    Log("BATCH phases seen (bit = phase): 0x%llx, other value %ld", (unsigned long long)g_phaseSeen, g_phaseOdd);
    for (int h = 0; h < 2; ++h) {
        char line[512]; int n = 0;
        for (int ph = 0; ph < 16; ++ph) if (g_batchCount[h][ph]) n += sprintf_s(line + n, sizeof(line) - n, " phase %d: %ld", ph, g_batchCount[h][ph]);
        line[n] = 0;
        Log("BATCH %s half:%s (records %ld)", h ? "right" : "left", n ? line : " none", g_batchSeenN[h]);
    }
    // batches drawn in one half and not the other (same batch object and phase)
    for (int h = 0; h < 2; ++h) {
        const long na = std::min<long>(long(g_batchSeenN[h]), 4096L), nb = std::min<long>(long(g_batchSeenN[1 - h]), 4096L);
        int shown = 0, missing = 0;
        for (long i = 0; i < na; ++i) {
            bool found = false;
            for (long j = 0; j < nb && !found; ++j) found = g_batchSeen[1 - h][j] == g_batchSeen[h][i];
            if (!found) { ++missing; if (shown++ < 24) Log("BATCH only in the %s half: batch %p phase %llu", h ? "right" : "left", (void*)(g_batchSeen[h][i] & 0x0fffffffffffffffull), (unsigned long long)(g_batchSeen[h][i] >> 60)); }
        }
        Log("BATCH %d draws in the %s half have no twin in the other", missing, h ? "right" : "left");
    }
}
static void VpDump() {
    Log("VPLOG %ld distinct (return address, kind, rectangle) while two views ran, render %dx%d:", g_vpCount, g_renderW, g_renderH);
    for (long i = 0; i < g_vpCount; ++i) {
        const VpRec& x = g_vpRecs[i];
        Log("VPLOG %s ret exe+0x%llx  rect %d %d %d %d  x%ld", x.kind ? "scissor " : "viewport", (unsigned long long)x.ret, x.r[0], x.r[1], x.r[2], x.r[3], x.n);
    }
}

static void CensusDump() {
    const int n = std::min(g_censusN.load(), 2048);
    auto rel = [](void* p) -> unsigned long long {
        uint8_t* q = static_cast<uint8_t*>(p);
        return (q >= g_base && q < g_base + 0x9000000) ? (unsigned long long)(q - g_base) : 0ull;
    };
    Log("CENSUS %d dispatches in one frame (recorded order; command lists are recorded on several threads)", n);
    for (int i = 0; i < n; ++i) {
        const DispatchRec& r = g_census[i];
        Log("CENSUS %4d groups %u x %u x %u | exe+0x%llx exe+0x%llx exe+0x%llx exe+0x%llx", i, r.x, r.y, r.z, rel(r.ret[0]), rel(r.ret[1]), rel(r.ret[2]), rel(r.ret[3]));
    }
    __try {
        Log("FACE byte exe+0x6cd8bb0 = %u, light compose compute byte = %d", g_base[0x6cd8bb0], g_pLcCompute ? *g_pLcCompute : -1);
    } __except (EXCEPTION_EXECUTE_HANDLER) {}
}
// High-res textures lab commands (builds 150-153), outside Command's else-if chain (MSVC nesting limit).
// Lab probe (build 161): the per-view sun shadow render. Cave story scene part 2 (RigB, 2026-12-05): a straight shadow edge across
// Sam's face and chest in the left eye only, with one camera for both eyes (RE_NOTES "Sam's left-eye shadow: candidates"). The sun
// pass renders through exe+0x1d0da10 once per view with that view's frustum (HOOK_MAP 15.3); skipping one view's call shows whether
// the edge comes from it. [Lab] SunShadowProbe=1 installs the hook (off by default, never in a player's ini); live `sunskip 0|1|2`
// (0 none, 1 skip view 0's call, 2 skip view 1's), counts in the SUNVIEW line.
using FnSunView = void(__fastcall*)(void*, void*, uint32_t, void*, void*, void*, int32_t, int32_t);
static FnSunView o_sunView;
static volatile int g_sunSkip = 0;
static bool g_sunProbe = false;
static std::atomic<uint32_t> c_sunView0{0}, c_sunView1{0}, c_sunSkipped{0};
static void __fastcall H_SunView(void* a, void* b, uint32_t c, void* d, void* e, void* f, int32_t view, int32_t h) {
    if (view == 0) ++c_sunView0; else if (view == 1) ++c_sunView1;
    if (g_sunSkip > 0 && view == g_sunSkip - 1) { ++c_sunSkipped; return; }
    o_sunView(a, b, c, d, e, f, view, h);
}
// Lab probe (build 162): local light shadow renders per view. exe+0x1d0ee90 (view = 7th argument, light = 5th) and exe+0x1d102f0
// (view = 6th, light = 5th) render a spot or point light's shadow inside each view's light pass, from that view's light record.
// [Lab] SpotShadowProbe=1 installs both hooks; LSHADOW line counts per view; live `lshskip 0|1|2` skips view 0's or view 1's
// renders, `lshview 0|1|2` hands every render view 0's (1) or view 1's (2) index; `lshlog 1` lists one frame's renders.
using FnSpotA = void(__fastcall*)(void*, void*, void*, void*, void*, void*, int64_t, uint64_t, void*, void*);
using FnSpotB = void(__fastcall*)(void*, void*, void*, void*, void*, int64_t, uint64_t, void*, void*);
static FnSpotA o_spotA; static FnSpotB o_spotB;
static volatile int g_lshSkip = 0, g_lshView = 0; static volatile LONG g_lshLog = 0; static bool g_spotProbe = false;
static std::atomic<uint32_t> c_lshA[2]{}, c_lshB[2]{}, c_lshSkipped{0}, c_lshLights[2]{};
static std::atomic<uintptr_t> g_lshLast[2]{};
static int LshPre(int fn, void* light, int64_t& view) {
    int v = int(int32_t(view));
    if (v == 0 || v == 1) {
        (fn ? c_lshB : c_lshA)[v]++;
        if (g_lshLast[v].exchange(uintptr_t(light)) != uintptr_t(light)) c_lshLights[v]++;
    }
    if (g_lshLog > 0) {
        uint8_t b184 = 0, b185 = 0; int32_t t194 = -1;
        __try { b184 = static_cast<uint8_t*>(light)[0x184]; b185 = static_cast<uint8_t*>(light)[0x185]; t194 = *reinterpret_cast<int32_t*>(static_cast<uint8_t*>(light) + 0x194); } __except (EXCEPTION_EXECUTE_HANDLER) {}
        Log("LSHLOG %c view %d light %p type %d bytes184 %u %u", fn ? 'B' : 'A', v, light, t194, b184, b185);
    }
    if (g_lshSkip > 0 && v == g_lshSkip - 1) { ++c_lshSkipped; return 0; }
    if (g_lshView > 0 && (v == 0 || v == 1)) view = (view & ~0xffffffffLL) | (g_lshView - 1);
    return 1;
}
static void __fastcall H_SpotA(void* a, void* b, void* c, void* d, void* light, void* f, int64_t view, uint64_t fl, void* i, void* j) {
    if (LshPre(0, light, view)) o_spotA(a, b, c, d, light, f, view, fl, i, j);
}
static void __fastcall H_SpotB(void* a, void* b, void* c, void* d, void* light, int64_t view, uint64_t fl, void* h, void* i) {
    if (LshPre(1, light, view)) o_spotB(a, b, c, d, light, view, fl, h, i);
}
static void InstallSpotProbe() {
    if (!IniInt(L"Lab", L"SpotShadowProbe", 0)) return;
    uint8_t* a = g_sigs[S_SPOTSHA].at; uint8_t* b = g_sigs[S_SPOTSHB].at;
    if (!a || !b) { Log("LAB spot shadow probe: function not found, not installed"); return; }
    MH_STATUS ra = MH_CreateHook(a, reinterpret_cast<void*>(&H_SpotA), reinterpret_cast<void**>(&o_spotA));
    if (ra == MH_OK) ra = MH_EnableHook(a);
    MH_STATUS rb = MH_CreateHook(b, reinterpret_cast<void*>(&H_SpotB), reinterpret_cast<void**>(&o_spotB));
    if (rb == MH_OK) rb = MH_EnableHook(b);
    g_spotProbe = ra == MH_OK && rb == MH_OK;
    Log("LAB spot shadow probe: exe+0x%llx hook %s, exe+0x%llx hook %s", (unsigned long long)(a - g_base), MH_StatusToString(ra), (unsigned long long)(b - g_base), MH_StatusToString(rb));
}
// Fix (build 168, [Fix] LightVolumeEye, default 1): a type 1 local light's volume is drawn with the whole two-eye viewport, so in
// one eye a cutscene light lands in the wrong place (Sam's pale left-eye patch, cave part 2, cut by a straight edge of the volume).
// The light draw function gets the view index (5th argument); while it runs, small indexed draws with a whole-target viewport go
// to that view's eye rectangle instead (WholeVpDraw, mode 4). Live `lighteye 0|1`; LIGHTEYE counts in the periodic log.
using FnLight1 = void(__fastcall*)(void*, void*, void*, void*, int, uint64_t, void*);
static FnLight1 o_light1;
static volatile LONG c_light1Calls[2] = {0, 0}, c_light1Other = 0;
static int g_lightEyeIni = 1;
static void __fastcall H_Light1(void* a, void* b, void* c, void* d, int view, uint64_t f, void* g) {
    if (view == 0 || view == 1) InterlockedIncrement(&c_light1Calls[view]); else InterlockedIncrement(&c_light1Other);
    const int prev = t_lightView;
    t_lightView = view;
    o_light1(a, b, c, d, view, f, g);
    t_lightView = prev;
}
static void InstallLightEye() {
    g_lightEyeIni = IniInt(L"Fix", L"LightVolumeEye", 1);
    uint8_t* f = g_sigs[S_LIGHT1].at;
    if (!f) { Log("FIX light volume eye: light_type1_draw not found, not installed"); return; }
    MH_STATUS a = MH_CreateHook(f, reinterpret_cast<void*>(&H_Light1), reinterpret_cast<void**>(&o_light1));
    if (a == MH_OK) a = MH_EnableHook(f);
    Log("FIX light volume eye: exe+0x%llx hook %s, mode %d (draw hooks go in at the first light in play)", (unsigned long long)(f - g_base), MH_StatusToString(a), g_lightEyeIni);
    if (a == MH_OK && g_lightEyeIni) InterlockedExchange(&g_wholeVp, 4);
}
static DWORD WINAPI DrawProbeInstallThread(void*) { DrawProbeInstall(); return 0; }
// Lab probe and option (build 163): the forward pass scene copy that transparent layers (Sam's skin layer) read (HOOK_MAP 15.9).
// fullres_forward_views (rcx = view list: count, then view objects; rdx = target block, copy target size at +0x420/+0x424) loops
// over the views; per view it copies the scene colour under the view's transparency box (exe+0x1cd7a00 from exe+0x1cf996e,
// r8 = destination box, r9 = source box, float pixels x0 y0 x1 y1). [Lab] ForwardCopyProbe=1 installs both hooks; FWDCOPY line;
// live `fwdwhole 0|1|2` (0 the game's box, 1 the whole eye of the view whose rectangle holds the box centre, 2 the whole target),
// `fwdlog 1` lists the next 12 copies.
using FnFwdViews = void(__fastcall*)(void*, void*, void*, void*, void*, void*);
using FnFwdCopy = void(__fastcall*)(void*, void*, void*, void*, uint64_t, uint64_t, void*, uint64_t);
static FnFwdViews o_fwdViews; static FnFwdCopy o_fwdCopy;
static uint8_t* g_fwdCopyRet = nullptr;
static volatile int g_fwdWhole = 0; static volatile LONG g_fwdLog = 0; static bool g_fwdProbe = false;
static thread_local void* t_fwdList = nullptr; static thread_local uint8_t* t_fwdBlock = nullptr;
static std::atomic<uint32_t> c_fwdCopy[3]{}, c_fwdWhole{0}, c_fwdCalls{0};
static void __fastcall H_FwdViews(void* list, void* block, void* c, void* d, void* e, void* f) {
    ++c_fwdCalls; t_fwdList = list; t_fwdBlock = static_cast<uint8_t*>(block);
    o_fwdViews(list, block, c, d, e, f);
    t_fwdList = nullptr; t_fwdBlock = nullptr;
}
static void __fastcall H_FwdCopy(void* ctx, void* src, void* dstBox, void* srcBox, uint64_t a5, uint64_t a6, void* a7, uint64_t a8) {
    if (static_cast<uint8_t*>(_ReturnAddress()) != g_fwdCopyRet || !t_fwdList || !t_fwdBlock || !dstBox) { o_fwdCopy(ctx, src, dstBox, srcBox, a5, a6, a7, a8); return; }
    float box[4] = {}, rect[2][4] = {}, out[4] = {}; int n = 0, tw = 0, th = 0, view = 2;
    __try {
        memcpy(box, dstBox, 16);
        n = *static_cast<int32_t*>(t_fwdList);
        tw = *reinterpret_cast<int32_t*>(t_fwdBlock + 0x420); th = *reinterpret_cast<int32_t*>(t_fwdBlock + 0x424);
        for (int i = 0; i < n && i < 2; ++i) memcpy(rect[i], *reinterpret_cast<uint8_t**>(static_cast<uint8_t*>(t_fwdList) + 8 + 8 * i) + 0x1380, 16);
    } __except (EXCEPTION_EXECUTE_HANDLER) { o_fwdCopy(ctx, src, dstBox, srcBox, a5, a6, a7, a8); return; }
    const float cx = 0.5f * (box[0] + box[2]);
    for (int i = 0; i < n && i < 2; ++i) if (cx >= rect[i][0] && cx < rect[i][2]) { view = i; break; }
    ++c_fwdCopy[view];
    memcpy(out, box, 16);
    if (g_fwdWhole == 1 && view < 2) memcpy(out, rect[view], 16);
    else if (g_fwdWhole == 2 && tw > 0 && th > 0) { out[0] = 0; out[1] = 0; out[2] = float(tw); out[3] = float(th); }
    if (g_fwdWhole) {
        out[0] = std::clamp(out[0], 0.0f, float(tw)); out[2] = std::clamp(out[2], 0.0f, float(tw));
        out[1] = std::clamp(out[1], 0.0f, float(th)); out[3] = std::clamp(out[3], 0.0f, float(th));
        ++c_fwdWhole;
    }
    if (g_fwdLog > 0) {
        InterlockedDecrement(&g_fwdLog);
        Log("FWDLOG view %d of %d: box %.0f %.0f %.0f %.0f -> copy %.0f %.0f %.0f %.0f | rects %.0f %.0f %.0f %.0f / %.0f %.0f %.0f %.0f | target %d x %d", view, n,
            box[0], box[1], box[2], box[3], out[0], out[1], out[2], out[3], rect[0][0], rect[0][1], rect[0][2], rect[0][3], rect[1][0], rect[1][1], rect[1][2], rect[1][3], tw, th);
    }
    if (g_fwdWhole) o_fwdCopy(ctx, src, out, out, a5, a6, a7, a8);
    else o_fwdCopy(ctx, src, dstBox, srcBox, a5, a6, a7, a8);
}
static void InstallFwdProbe() {
    g_fwdWhole = IniInt(L"Fix", L"ForwardCopyWholeEye", 0);
    if (!IniInt(L"Lab", L"ForwardCopyProbe", 0) && !g_fwdWhole) return;
    uint8_t* f = g_sigs[S_FWDVIEWS].at; uint8_t* call = g_sigs[S_FWDCOPYCALL].at;
    if (!f || !call || call[0] != 0xE8) { Log("LAB forward copy probe: not found, not installed"); return; }
    g_fwdCopyRet = call + 5;
    uint8_t* t = Rip(call, 1, 5);
    MH_STATUS a = MH_CreateHook(f, reinterpret_cast<void*>(&H_FwdViews), reinterpret_cast<void**>(&o_fwdViews));
    if (a == MH_OK) a = MH_EnableHook(f);
    MH_STATUS b = MH_CreateHook(t, reinterpret_cast<void*>(&H_FwdCopy), reinterpret_cast<void**>(&o_fwdCopy));
    if (b == MH_OK) b = MH_EnableHook(t);
    g_fwdProbe = a == MH_OK && b == MH_OK;
    Log("LAB forward copy probe: views exe+0x%llx hook %s, copy exe+0x%llx hook %s, whole eye mode %d", (unsigned long long)(f - g_base), MH_StatusToString(a), (unsigned long long)(t - g_base), MH_StatusToString(b), g_fwdWhole);
}
static void InstallSunProbe() {
    if (!IniInt(L"Lab", L"SunShadowProbe", 0)) return;
    uint8_t* call = g_sigs[S_SUNVIEWCALL].at;
    if (!call || call[0] != 0xE8) { Log("LAB sun shadow probe: call site not found, not installed"); return; }
    uint8_t* t = Rip(call, 1, 5);
    MH_STATUS a = MH_CreateHook(t, reinterpret_cast<void*>(&H_SunView), reinterpret_cast<void**>(&o_sunView));
    if (a == MH_OK) a = MH_EnableHook(t);
    g_sunProbe = a == MH_OK;
    Log("LAB sun shadow probe: exe+0x%llx hook %s", (unsigned long long)(t - g_base), MH_StatusToString(a));
}
static bool TexCommand(const std::string& c, double v) {
    if (c == "hirestex") SetHiResTex(v != 0, "lab");
    else if (c == "vigoff") SetVignetteOff(int(v), "lab");
    else if (c == "dlssreset") { InterlockedExchange(&g_dlssForceReset, LONG(v)); Log("LAB DLSS reset forced: %d (N next evaluates, -1 every one, 0 off)", int(v)); }
    else if (c == "dlssset") { g_oneShotDlss = int(v); SendSettings("lab: DLSS one shot"); }
    else if (c == "fwdwhole") { g_fwdWhole = int(v); Log("LAB forward copy whole eye %d (0 game box, 1 whole eye, 2 whole target), probe %s", g_fwdWhole, g_fwdProbe ? "on" : "off"); }
    else if (c == "fwdlog") InterlockedExchange(&g_fwdLog, 12);
    else if (c == "lshskip") { g_lshSkip = int(v); Log("LAB spot shadow skip %d (0 none, 1 view 0, 2 view 1), probe %s", g_lshSkip, g_spotProbe ? "on" : "off ([Lab] SpotShadowProbe=1)"); }
    else if (c == "lshview") { g_lshView = int(v); Log("LAB spot shadow view index forced %d (0 own, 1 view 0, 2 view 1)", g_lshView); }
    else if (c == "lshlog") { InterlockedExchange(&g_lshLog, 1); Sleep(40); InterlockedExchange(&g_lshLog, 0); }
    else if (c == "sunskip") { g_sunSkip = int(v); Log("LAB sun shadow skip %d (0 none, 1 view 0, 2 view 1), probe %s", g_sunSkip, g_sunProbe ? "on" : "off ([Lab] SunShadowProbe=1)"); }
    else if (c == "streammb") { g_streamAsk = int(v); SendSettings("lab streaming memory"); }
    else if (c == "streampoke") { g_streamPoke = int(v); Log("LAB streaming memory poke %d MB (0 = leave)", g_streamPoke); }
    else if (c == "texbias") { g_texBiasPoke = float(v); Log("LAB streaming level poke %.2f (99 = leave)", g_texBiasPoke); }
    else if (c == "sampbias") SamplersRewrite(float(v), g_sampAniso);
    else if (c == "aniso") SamplersRewrite(g_sampBias, int(v));
    else if (c == "streamlevel") { g_texBiasPoke = float(v); Log("LAB streaming level %.2f (99 = leave)", g_texBiasPoke); }
    else return false;
    return true;
}
// Build 269 lab probe: ForwardSorter's input per view (the culling result: +0x20 item count, +0x28 items of 0x30 bytes; item +0x8
// & ~0xf = render part, part +0x4 bit 3 = skip, part +0x4c technique bits, bit 23 = FullResForwardForeground). Logs per view
// the item count and the parts with technique 23 (the scan wave quad), to see whether two views lose them before sorting.
static volatile LONG g_fsLog = 0;
static volatile LONG c_fsCalls = 0;
using FnFwdSort = void(__fastcall*)(int32_t*, uint8_t*, uint8_t*, int32_t);
static FnFwdSort o_fwdSort;
static void __fastcall H_FwdSort(int32_t* views, uint8_t* arg, uint8_t* r8, int32_t r9) {
    InterlockedIncrement(&c_fsCalls);
    if (g_fsLog > 0 && InterlockedDecrement(&g_fsLog) >= 0) {
        __try {
            const int n = views ? views[0] : 0;
            uint8_t** res = *reinterpret_cast<uint8_t***>(arg + 8);
            for (int v = 0; v < n && v < 4; ++v) {
                uint8_t* r = res[v];
                const int cnt = *reinterpret_cast<int32_t*>(r + 0x20);
                uint8_t* it = *reinterpret_cast<uint8_t**>(r + 0x28);
                int t[8] = {}, skip = 0, n23 = 0;
                char buf[1400]; int bl = 0; buf[0] = 0;
                for (int i = 0; i < cnt && i < 200000; ++i) {
                    uint8_t* part = reinterpret_cast<uint8_t*>(*reinterpret_cast<uint64_t*>(it + i * 0x30 + 8) & ~0xfull);
                    if (!part) continue;
                    const uint32_t fl = *reinterpret_cast<uint32_t*>(part + 4), tb = *reinterpret_cast<uint32_t*>(part + 0x4c);
                    if (fl & 8) { ++skip; continue; }
                    for (int b = 16; b < 24; ++b) if (tb & (1u << b)) ++t[b - 16];
                    if ((tb & 0x800000) && n23 < 6) {
                        const uint64_t* q = reinterpret_cast<const uint64_t*>(it + i * 0x30);
                        const uint32_t* pp = reinterpret_cast<const uint32_t*>(part);
                        bl += snprintf(buf + bl, sizeof(buf) - bl, " [%d item %llx %llx %llx %llx %llx %llx part %p: %x %x %x %x tb %x vt exe+0x%llx]", i,
                            (unsigned long long)q[0], (unsigned long long)q[1], (unsigned long long)q[2], (unsigned long long)q[3], (unsigned long long)q[4], (unsigned long long)q[5],
                            part, pp[0], pp[1], pp[2], pp[3], tb, (unsigned long long)(*reinterpret_cast<uint64_t*>(part) - reinterpret_cast<uint64_t>(g_base)));
                        if (bl > int(sizeof(buf)) - 300) bl = int(sizeof(buf)) - 300;
                    }
                    if (tb & 0x800000) ++n23;
                }
                Log("FWDSORT views %d view %d result %p items %d skip %d tech16..23 %d %d %d %d %d %d %d %d (t23 %d) r8 %p r9 %d%s", n, v, r, cnt, skip,
                    t[0], t[1], t[2], t[3], t[4], t[5], t[6], t[7], n23, r8, r9, buf);
            }
        } __except (EXCEPTION_EXECUTE_HANDLER) { Log("FWDSORT read faulted"); }
    }
    o_fwdSort(views, arg, r8, r9);
}

// Build 269 lab probe 2: who adds render items to the views' culling results. Per call site (return address) counts, and for
// parts with flags 0x20b2 (the scan wave's kind) the 6-frame stack. "iaprobe N" collects for N ms, then logs.
struct IaSlot { volatile LONG64 key; volatile LONG n; volatile LONG n20b2; };
static IaSlot g_iaSlots[512];
static volatile LONG g_iaOn = 0;
static uint64_t g_soWatch = 0;
static volatile LONG64 g_wkObj = 0;  // object to look for in the walks (iaobj, or the last watched-class object seen-updated)  // vtable rva logged even without adds (iawatch)
static volatile LONG64 g_iaStk[64][7];  // [0] = count, [1..6] stack
static thread_local int t_soAdds = 0;
struct SoSlot { volatile LONG64 vt; volatile LONG calls[2], adds[2], all[2]; volatile LONG64 obj; volatile LONG f28, mask[2], pm[2]; };
static SoSlot g_soSlots[256];
static void IaCount(uint64_t key, bool kind) {
    uint32_t h = uint32_t((key * 0x9E3779B97F4A7C15ull) >> 55);
    for (int k = 0; k < 512; ++k) {
        IaSlot& sl = g_iaSlots[(h + k) & 511];
        LONG64 cur = sl.key;
        if (cur == LONG64(key) || (cur == 0 && InterlockedCompareExchange64(&sl.key, LONG64(key), 0) == 0) || sl.key == LONG64(key)) {
            InterlockedIncrement(&sl.n); if (kind) InterlockedIncrement(&sl.n20b2); return;
        }
    }
}
using FnItemAdd = void(__fastcall*)(uint8_t*, uint8_t*);
static FnItemAdd o_itemAdd;
static void __fastcall H_ItemAdd(uint8_t* col, uint8_t* item) {
    if (g_iaOn) {
        bool kind = false;
        __try {
            const uint8_t* part = reinterpret_cast<const uint8_t*>(*reinterpret_cast<const uint64_t*>(item + 0x8) & ~0xfull);
            kind = part && *reinterpret_cast<const uint32_t*>(part) == 0x20b2;
        } __except (EXCEPTION_EXECUTE_HANDLER) {}
        IaCount(reinterpret_cast<uint64_t>(_ReturnAddress()), kind);
        if (kind) ++t_soAdds;
        if (kind) {
            void* st[7] = {};
            const USHORT got = RtlCaptureStackBackTrace(1, 6, st, nullptr);
            for (int k = 0; k < 64; ++k) {
                volatile LONG64* e = g_iaStk[k];
                if (e[0] == 0) {
                    if (InterlockedCompareExchange64(&e[0], 1, 0) == 0) { for (int j = 0; j < 6; ++j) e[1 + j] = j < got ? LONG64(st[j]) : 0; break; }
                }
                bool same = true;
                for (int j = 0; j < 6 && same; ++j) same = e[1 + j] == (j < got ? LONG64(st[j]) : 0);
                if (same) { InterlockedIncrement64(&e[0]); break; }
            }
        }
    }
    o_itemAdd(col, item);
}
using FnPartSub = void(__fastcall*)(uint8_t*, uintptr_t, uintptr_t, uintptr_t, uintptr_t, uintptr_t, uintptr_t, uintptr_t, uintptr_t, uintptr_t, uintptr_t, uintptr_t);
static FnPartSub o_partSub;
static uint8_t* volatile g_lastQ[2] = {};
static void __fastcall H_PartSub(uint8_t* q, uintptr_t a2, uintptr_t a3, uintptr_t a4, uintptr_t a5, uintptr_t a6, uintptr_t a7, uintptr_t a8, uintptr_t a9, uintptr_t a10, uintptr_t a11, uintptr_t a12) {
    if (!g_iaOn) { o_partSub(q, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12); return; }
    const int before = t_soAdds;
    o_partSub(q, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12);
    const int added = t_soAdds - before;
    __try {
        uint8_t* obj = reinterpret_cast<uint8_t*>(a5 - 0x34);
        const uint64_t vt = *reinterpret_cast<uint64_t*>(obj);
        const uint32_t mask = *reinterpret_cast<uint32_t*>(q + 0xd2c);
        const int side = (mask & 0x8000) ? 1 : 0;
        g_lastQ[side] = q;
        uint32_t h = uint32_t((vt * 0x9E3779B97F4A7C15ull) >> 56);
        for (int k = 0; k < 256; ++k) {
            SoSlot& sl = g_soSlots[(h + k) & 255];
            if (sl.vt == LONG64(vt) || (sl.vt == 0 && InterlockedCompareExchange64(&sl.vt, LONG64(vt), 0) == 0) || sl.vt == LONG64(vt)) {
                InterlockedIncrement(&sl.all[side]);
                if (added) { InterlockedIncrement(&sl.calls[side]); InterlockedAdd(&sl.adds[side], added); sl.obj = LONG64(obj); if (g_soWatch && vt - reinterpret_cast<uint64_t>(g_base) == g_soWatch) g_wkObj = LONG64(obj); }
                sl.f28 = *reinterpret_cast<LONG*>(obj + 0x28); sl.mask[side] = LONG(mask); sl.pm[side] = *reinterpret_cast<LONG*>(q + 0xcd8);
                break;
            }
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {}
}
struct SuSlot { volatile LONG n[2]; volatile LONG f28, f2c, fr[2]; volatile LONG64 obj; };
static SuSlot g_su;
using FnSeenUpd = void(__fastcall*)(uint8_t*, uint8_t*, uintptr_t, uintptr_t, uintptr_t, uintptr_t, uintptr_t, uintptr_t);
static FnSeenUpd o_seenUpd;
static void __fastcall H_SeenUpd(uint8_t* obj, uint8_t* q, uintptr_t a3, uintptr_t a4, uintptr_t a5, uintptr_t a6, uintptr_t a7, uintptr_t a8) {
    if (g_iaOn && g_soWatch) {
        __try {
            if (*reinterpret_cast<uint64_t*>(obj) - reinterpret_cast<uint64_t>(g_base) == g_soWatch) {
                const int side = (*reinterpret_cast<uint32_t*>(q + 0xd2c) & 0x8000) ? 1 : 0;
                InterlockedIncrement(&g_su.n[side]);
                g_su.obj = LONG64(obj); g_wkObj = LONG64(obj); g_su.f28 = *reinterpret_cast<LONG*>(obj + 0x28); g_su.f2c = *reinterpret_cast<LONG*>(obj + 0x2c);
                g_su.fr[side] = *reinterpret_cast<LONG*>(q + 0x590);
            }
        } __except (EXCEPTION_EXECUTE_HANDLER) {}
    }
    o_seenUpd(obj, q, a3, a4, a5, a6, a7, a8);
}
static volatile LONG g_wkLogs[2] = {}, g_wkFound[2] = {}, g_wkWalks[2] = {};
using FnVisWalk = void(__fastcall*)(uint8_t***, uint8_t**, uint32_t, uint32_t, uintptr_t, uintptr_t, uintptr_t, uintptr_t);
static FnVisWalk o_visWalk;
static void __fastcall H_VisWalk(uint8_t*** qpp, uint8_t** tree, uint32_t start, uint32_t end, uintptr_t allPlanes, uintptr_t col, uintptr_t occ, uintptr_t a8) {
    const LONG64 want = g_wkObj;
    if (g_iaOn && want) {
        __try {
            uint8_t* q = **qpp;
            const uint32_t qm = *reinterpret_cast<uint32_t*>(q + 0xd2c);
            const int side = (qm & 0x8000) ? 1 : 0;
            InterlockedIncrement(&g_wkWalks[side]);
            uint8_t* base = reinterpret_cast<uint8_t*>(uintptr_t(*tree) & ~uintptr_t(3));
            for (uint32_t i = start; i < end; ++i) {
                const uint32_t hi = i >> 4, lo = i & 15;
                uint8_t* chunk = base + uintptr_t(hi) * 0x240;
                const uint64_t op = *reinterpret_cast<uint64_t*>(chunk + 0x1c0 + lo * 8);
                if (!op || LONG64(op - 8) != want) continue;
                InterlockedIncrement(&g_wkFound[side]);
                if (InterlockedIncrement(&g_wkLogs[side]) > 2) break;
                const uint32_t fl = *reinterpret_cast<uint32_t*>(chunk + lo * 4);
                const float* bb = reinterpret_cast<const float*>(chunk + 0x40 + lo * 24);
                uint32_t ex = ((qm >> 4) & 1) << 8 | ((qm >> 5) & 1) << 11 | ((qm >> 6) & 1) << 12 | ((qm >> 7) & 1) << 13 | ((qm >> 8) & 1) << 16 | ((qm >> 9) & 1) << 9 | (qm & 15) << 17 | 0x40000000u;
                uint32_t rq = ((qm >> 10) & 1) << 9 | ((qm >> 6) & 1) << 10;
                const int np = *reinterpret_cast<int32_t*>(q + 0x80);
                char pl[600]; int pn = 0; pl[0] = 0; int culled = -1;
                for (int k = 0; k < np && k < 8; ++k) {
                    const float* P = reinterpret_cast<const float*>(q + k * 16);
                    const float px = P[0] < 0 ? bb[0] : bb[3], py = P[1] < 0 ? bb[1] : bb[4], pz = P[2] < 0 ? bb[2] : bb[5];
                    const float d = P[0] * px + P[1] * py + P[2] * pz + P[3];
                    if (!(d > 0) && culled < 0) culled = k;
                    pn += snprintf(pl + pn, sizeof(pl) - pn, " p%d(%.3f %.3f %.3f %.1f)=%.1f", k, P[0], P[1], P[2], P[3], d);
                }
                Log("WALK %s view (query %p mask %x): node %u of %u..%u, flags %08x, excluded %s, required %s, no-cull bit10 %d, bounds %.1f %.1f %.1f .. %.1f %.1f %.1f, planes %d, all-planes flag %d, first plane culling %d, occluder %p (node bit14 %d)%s",
                    side ? "side" : "main", q, qm, i, start, end, fl, (fl & ex) ? "YES" : "no", ((fl & rq) == rq) ? "met" : "NOT met", (fl >> 10) & 1,
                    bb[0], bb[1], bb[2], bb[3], bb[4], bb[5], np, int(allPlanes & 0xff), culled, reinterpret_cast<void*>(occ), (fl >> 14) & 1, pl);
                break;
            }
        } __except (EXCEPTION_EXECUTE_HANDLER) {}
    }
    o_visWalk(qpp, tree, start, end, allPlanes, col, occ, a8);
}
static DWORD WINAPI PeekThread(LPVOID n) {
    InterlockedExchange(&g_iaOn, 1);  // H_PartSub records the queries
    for (int i = 0; i < int(uintptr_t(n)); ++i) {
        Sleep(14);
        __try {
            uint8_t* o = reinterpret_cast<uint8_t*>(g_wkObj);
            uint8_t* q0 = g_lastQ[0]; uint8_t* q1 = g_lastQ[1];
            if (!o) { Log("OBJPEEK no object (run iawatch + iaprobe with one view first)"); break; }
            Log("OBJPEEK views %d obj %p vt exe+0x%llx +28 %08x +2c %d +20 %d +24 %d | query main %p frame %d mask %x | query side %p frame %d mask %x", g_rectsFor, o,
                (unsigned long long)(*reinterpret_cast<uint64_t*>(o) - reinterpret_cast<uint64_t>(g_base)), *reinterpret_cast<uint32_t*>(o + 0x28), *reinterpret_cast<int32_t*>(o + 0x2c),
                *reinterpret_cast<int32_t*>(o + 0x20), *reinterpret_cast<int32_t*>(o + 0x24),
                q0, q0 ? *reinterpret_cast<int32_t*>(q0 + 0x590) : -1, q0 ? *reinterpret_cast<uint32_t*>(q0 + 0xd2c) : 0,
                q1, q1 ? *reinterpret_cast<int32_t*>(q1 + 0x590) : -1, q1 ? *reinterpret_cast<uint32_t*>(q1 + 0xd2c) : 0);
        } __except (EXCEPTION_EXECUTE_HANDLER) { Log("OBJPEEK read faulted"); }
    }
    InterlockedExchange(&g_iaOn, 0);
    return 0;
}
static DWORD WINAPI IaThread(LPVOID ms) {
    g_wkLogs[0] = g_wkLogs[1] = g_wkFound[0] = g_wkFound[1] = g_wkWalks[0] = g_wkWalks[1] = 0;
    memset((void*)&g_su, 0, sizeof(g_su));
    memset((void*)g_soSlots, 0, sizeof(g_soSlots));
    memset((void*)g_iaSlots, 0, sizeof(g_iaSlots)); memset((void*)g_iaStk, 0, sizeof(g_iaStk));
    InterlockedExchange(&g_iaOn, 1);
    Sleep(DWORD(uintptr_t(ms)));
    InterlockedExchange(&g_iaOn, 0);
    Sleep(50);
    auto rel = [](LONG64 a) -> unsigned long long { const uint64_t b = reinterpret_cast<uint64_t>(g_base); return (uint64_t(a) >= b && uint64_t(a) < b + 0x10000000) ? uint64_t(a) - b : uint64_t(a); };
    Log("ITEMADD %d ms, views %d: call sites (return address: items, of them flags 0x20b2)", int(uintptr_t(ms)), g_rectsFor);
    for (auto& sl : g_iaSlots) if (sl.key) Log("ITEMADD site exe+0x%llx: %ld, 20b2 %ld", rel(sl.key), sl.n, sl.n20b2);
    for (auto& sl : g_soSlots) if (sl.vt && (sl.calls[0] || sl.calls[1] || (g_soWatch && uint64_t(sl.vt) - reinterpret_cast<uint64_t>(g_base) == g_soWatch)))
        Log("ITEMADD 20b2 object class vt exe+0x%llx (%s): visits main %ld side %ld, visits that added main %ld side %ld, items main %ld side %ld, last obj %p flags28 %08x, query mask main %x side %x, pass mask main %x side %x",
            rel(sl.vt), SaRttiName(SaObjRtti(reinterpret_cast<const uint8_t*>(sl.obj))), sl.all[0], sl.all[1], sl.calls[0], sl.calls[1], sl.adds[0], sl.adds[1], reinterpret_cast<void*>(sl.obj), unsigned(sl.f28), unsigned(sl.mask[0]), unsigned(sl.mask[1]), unsigned(sl.pm[0]), unsigned(sl.pm[1]));
    Log("ITEMADD walks main %ld side %ld, watched object found in them main %ld side %ld (object %p)", g_wkWalks[0], g_wkWalks[1], g_wkFound[0], g_wkFound[1], reinterpret_cast<void*>(g_wkObj));
    if (g_soWatch) Log("ITEMADD seen-update of class exe+0x%llx: main %ld side %ld, obj %p flags28 %08x +2c %d, query frame main %d side %d",
        (unsigned long long)g_soWatch, g_su.n[0], g_su.n[1], reinterpret_cast<void*>(g_su.obj), unsigned(g_su.f28), int(g_su.f2c), int(g_su.fr[0]), int(g_su.fr[1]));
    for (auto& e : g_iaStk) if (e[0]) Log("ITEMADD 20b2 stack x%lld: %llx %llx %llx %llx %llx %llx", e[0], rel(e[1]), rel(e[2]), rel(e[3]), rel(e[4]), rel(e[5]), rel(e[6]));
    return 0;
}

// Build 273: [Fix] EffectViewTables (SCAN_HOLO_ANSWER.md). Bit 1 = F1 (lookup includes the view, live), bit 2 = F2 (tables get two
// entries; only effects set up after the change, so it is applied at start-up before any save loads). 3 = both, 0 = the game's.
// Build 275: bit 4 = shared entry. Proven live on builds 273/274 (RE_NOTES 2026-12-21): the main view draws only the table's first
// entry; the side view draws whichever entry carries its bit, and only the first entry gets the effect's per-frame settings (the second
// drew a weaker wave). So both views must use the first entry: the per-view update writes the view list's mask (3 with two views, 1 with
// one) as the entry's tag instead of the view's own bit (je -> jmp, the game's own branch for tables without views), and F1 lets both
// views find it. Two update sites: the effect table update (exe+0x365f7fd: scan wave, route line, holograms) and the line effect
// update (exe+0x29a5d5b). 7 = all (default).
static int g_effViews = 0;
static void SetEffectViewTables(int mode) {
    static const uint8_t f2o[9] = {0x41, 0x83, 0xE0, 0x03, 0xF3, 0x41, 0x0F, 0xB8, 0xE8}, f2n[9] = {0xBD, 0x02, 0x00, 0x00, 0x00, 0x0F, 0x1F, 0x40, 0x00};
    static const uint8_t m1o[2] = {0x33, 0xC3}, m1n[2] = {0x23, 0xC3}, m2o = 0x74, m2n = 0x75;
    uint8_t* c = g_sigs[S_EFFCOUNT].at; uint8_t* m = g_sigs[S_EFFMATCH].at;
    const bool f1 = (mode & 1) != 0, f2 = (mode & 2) != 0;
    const bool a = PatchCode(c, f2 ? f2o : f2n, f2 ? f2n : f2o, 9, "effect view table count");
    const bool b = PatchCode(m, f1 ? m1o : m1n, f1 ? m1n : m1o, 2, "effect view lookup (and)") &&
                   PatchCode(m ? m + 4 : nullptr, f1 ? &m2o : &m2n, f1 ? &m2n : &m2o, 1, "effect view lookup (jne)");
    const bool f4 = (mode & 4) != 0, f8 = (mode & 8) != 0;
    static const uint8_t uo = 0x74, un = 0xEB;
    const bool u = PatchCode(g_sigs[S_EFFUPD].at, f4 ? &uo : &un, f4 ? &un : &uo, 1, "effect view update (list mask)") &&
                   PatchCode(g_sigs[S_EFFUPD2].at, f8 ? &uo : &un, f8 ? &un : &uo, 1, "line effect view update (list mask)");
    g_effViews = mode & 15;
    Log("FIX effect view tables mode %d: table count %s (%s), lookup %s (%s), shared entry: effect tables %s, line effects %s (%s); scan wave, route line, holograms%s", g_effViews,
        f2 ? "always 2" : "the game's (views at set-up)", a ? "ok" : "not written", f1 ? "entry includes the view" : "exact match (the game's)", b ? "ok" : "not written",
        f4 ? "on" : "off", f8 ? "on" : "off", u ? "ok" : "not written",
        f2 ? " (table count reaches only effects set up from now on: reload the save after a change)" : "");
}

// Rebuilt stereo lab commands (kept out of Command's chain: MSVC caps nested else-ifs).
static bool RbCommand(const std::string& c, double v, const char* arg) {
    if (MkCommand(c, v)) return true;
    if (c == "heldlayout") { g_heldLayout = std::clamp(int(v), 0, 2); XrSetUiLayoutProbe(g_heldLayout); Log("LAB held menu by UI layout %d (0 off, 1 on, 2 log only)", g_heldLayout); return true; }
    if (c == "heldlayoutslow") { g_heldLayoutSlow = int(v); Log("LAB held menu UI layout slow rules (window on a dimmer, small window) %d", g_heldLayoutSlow); return true; }
    if (c == "heldlayoutpct") { g_heldLayoutPct = std::clamp(int(v), 5, 100); Log("LAB held menu UI layout threshold %d %%", g_heldLayoutPct); return true; }
    if (c == "rebuild") { g_rbMode = int(v); g_rbThreadLogged = 0; Log("LAB rebuild %d (copies so far %llu, no state %llu, bad format %llu)", g_rbMode, (unsigned long long)c_rbCopies.load(), (unsigned long long)c_rbNoState.load(), (unsigned long long)c_rbBadFormat.load()); return true; }
    if (c == "rbdump") { g_rbDumpPath = arg; g_rbDumpLeft = 3; Log("LAB rebuild dump to %s", g_rbDumpPath.c_str()); return true; }
    if (c == "findvt") { unsigned long long vt = 0, fo = 0; int w = 0, h = 30; sscanf(arg, "%llx %llx %d %d", &vt, &fo, &w, &h); FindVt(uintptr_t(vt), uintptr_t(fo), w, h); return true; }
    if (c == "hwrw") { g_hwRw = int(v); Log("LAB hardware watch %s", g_hwRw == 3 ? "reads and writes" : "writes"); return true; }
    if (c == "mainzero") {  // lab (build 264): the game's main view index setter gets 0 instead of views - 1 (lea ecx,[rdi-1] -> xor ecx,ecx; nop)
        static const uint8_t orig[3] = {0x8D, 0x4F, 0xFF}, zero[3] = {0x31, 0xC9, 0x90};
        uint8_t* at = g_sigs[S_MVI].at ? g_sigs[S_MVI].at - 3 : nullptr;
        if (PatchCode(at, v ? orig : zero, v ? zero : orig, 3, "main view index 0")) Log("LAB main view index setter %s", v ? "gives 0" : "as the game has it");
        return true;
    }
    if (c == "stereo") { SetStereoMode(int(v), "lab"); return true; }
    if (c == "gpumark") { g_bcMode = int(v); Log("LAB breadcrumbs mode %d", g_bcMode); return true; }
    if (c == "gpumarkreport") { BcReport(); return true; }
    if (c == "iawatch") { unsigned long long w = 0; sscanf(arg, "%llx", &w); g_soWatch = w; Log("LAB iawatch class vt exe+0x%llx", w); return true; }
    if (c == "objpeek") { CloseHandle(CreateThread(nullptr, 0, PeekThread, reinterpret_cast<LPVOID>(uintptr_t(v > 0 ? v : 20)), 0, nullptr)); return true; }
    if (c == "iaobj") { unsigned long long w = 0; sscanf(arg, "%llx", &w); g_wkObj = LONG64(w); Log("LAB iaobj %llx", w); return true; }
    if (c == "effviews") { SetEffectViewTables(int(v)); return true; }
    if (c == "rootlog") { RootProbeInstall(); InterlockedExchange(&g_rootLog, LONG(v)); Log("LAB rootlog: the next %d eye-sized draws are logged with their root parameters", int(v)); return true; }
    if (c == "btfix") { g_btFix = int(v); RootProbeInstall(); Log("LAB BT both eyes %d (view parameter %d)", int(g_btFix), int(g_btParam)); return true; }
    if (c == "btmode") { g_btMode = int(v); Log("LAB BT replay mode %d", int(g_btMode)); return true; }
    if (c == "rectfix") { g_rectFix = int(v); Log("LAB rectfix %d (set the eye halves again when the game puts back two rectangles of its own; fixed so far %ld)", g_rectFix, c_rectFixed); return true; }
    if (c == "pivotpitch") { g_pivotPitch = std::clamp(int(v), 0, 2); Log("LAB pivotpitch %d (now %s, times on %ld)", g_pivotPitch, g_pivotOn ? "on" : "off", c_pivotOn); return true; }
    if (c == "mirrormono") { g_mirrorMono = int(v); Log("LAB mirrormono %d (0 off, 1 flat, 2 3D view 0 follows the eye, 3 3D view 0 left; active %ld, scenes %ld, eyes drawn %ld %ld)", g_mirrorMono, g_mirrorActive, c_mirrorScenes, c_mirEye[0], c_mirEye[1]); return true; }
    if (c == "vpdump") { InterlockedExchange(&g_vpDump, 1); return true; }
    if (c == "mode0fix") { g_mode0Fix = int(v); g_mode0Seen = 0; Log("LAB mode0fix %d (view 0 mode forced to 0 while two views run; fixed so far %ld)", g_mode0Fix, c_mode0Fixed); return true; }
    if (c == "tagsites") { SetTagSites(int(v)); return true; }
    if (c == "chiral") { SetChiralBoth(v != 0); return true; }
    if (c == "mainonly") { SetMainOnlyGates(int(v)); return true; }
    if (c == "btparam") { g_btParam = int(v); g_btV0 = 0; RootProbeInstall(); Log("LAB BT view parameter %d", int(g_btParam)); return true; }
    if (c == "iaprobe") { CloseHandle(CreateThread(nullptr, 0, IaThread, reinterpret_cast<LPVOID>(uintptr_t(v > 0 ? v : 500)), 0, nullptr)); return true; }
    if (c == "fsprobe") { InterlockedExchange(&g_fsLog, LONG(v)); Log("LAB fsprobe: the next %d ForwardSorter calls are logged (calls so far %ld)", int(v), c_fsCalls); return true; }
    if (c == "removedevice") {  // lab (build 266): removes the game's device on purpose, to test the GPU crash record (the game stops)
        ID3D12Device5* d5 = nullptr;
        if (g_gameDev && SUCCEEDED(g_gameDev->QueryInterface(__uuidof(ID3D12Device5), reinterpret_cast<void**>(&d5))) && d5) { Log("LAB removedevice: removing the game's device"); d5->RemoveDevice(); d5->Release(); }
        else Log("LAB removedevice: no device");
        return true;
    }
    if (c == "psolog") { InterlockedExchange(&g_psoLogLeft, LONG(v)); Log("LAB psolog: the next %d pipeline creations are logged (made so far %ld stream, failed %ld)", int(v), c_psoStream, c_psoFail); return true; }
    if (c == "psofailall") { InterlockedExchange(&g_psoFailAll, 1); InterlockedExchange(&g_psoFailForce, LONG(v)); Log("LAB psofailall: the next %d pipelines with a rewritten root signature are refused and rescued only by draw nothing (pairs %zu)", int(v), g_rootPairs.size()); return true; }
    if (c == "psofail") { InterlockedExchange(&g_psoFailAll, 0); InterlockedExchange(&g_psoFailForce, LONG(v)); Log("LAB psofail: the next %d pipelines with a rewritten root signature are refused on purpose (pairs %zu)", int(v), g_rootPairs.size()); return true; }
    if (c == "psorescue") { g_psoRescue = int(v); Log("LAB pipeline rescue %d (failed so far %ld, rescued %ld)", g_psoRescue, c_psoFail, c_psoRescued); return true; }
    if (c == "alteye") { g_altEye = int(v); Log("LAB alternate eye %d (frames drawn so far: left %ld, right %ld)", g_altEye, c_altEye[0], c_altEye[1]); return true; }
    if (c == "dlssodd") { g_dlssOddWidth = int(v); g_eyeDlssFailed = false; Log("LAB DLSS per eye with an odd render width %d", g_dlssOddWidth); return true; }
    if (c == "dlsseye") { g_dlssPerEye = int(v); if (v) g_eyeDlssFailed = false; Log("LAB DLSS per eye %d", g_dlssPerEye); return true; }
    if (c == "rbtest") {  // 0 off; step 4: 1 score the rebuilt eye against the real one, 2 also show it (holes magenta); step 5: 3 score, 4 show
        g_rbTest = int(v);
        if (g_rbTest && !g_rbMode) { g_rbMode = 1; g_rbThreadLogged = 0; }
        XrRbSetTest(g_rbTest, g_rbSrc, g_rbLag, g_rbFar, g_rbTol);
        Log("LAB rbtest %d (src %d, lag %d, far %d, tol %.3f), depth copies %s", g_rbTest, g_rbSrc, g_rbLag, g_rbFar, g_rbTol, g_rbMode ? "on" : "off");
        return true;
    }
    if (c == "rbopt") {  // step 6: rbopt <name> <value> (rebuild_xr.inc XrRbOption)
        char on[32] = {}; float ov = 0;
        if (sscanf(arg, "%31s %f", on, &ov) == 2 && XrRbOption(on, ov)) Log("LAB rbopt %s %.4f", on, ov);
        else Log("LAB rbopt: unknown '%s' (move, mvx, mvy, ticks, movingfrom, band, edge, back, prevother)", arg);
        return true;
    }
    if (c == "rbmvfix") {  // step 7: 1 rebuilt vectors for the drawn eye's DLSS in alternate eye, 2 check only, 0 off
        g_rbMvFixMode = std::clamp(int(v), 0, 2);
        if (g_rbMvFixMode && !g_rbMode) { g_rbMode = 1; g_rbThreadLogged = 0; }
        XrRbSetMvFix(g_rbMvFixMode);
        Log("LAB rbmvfix %d (DLSS per eye %d, alternate eye %d)", g_rbMvFixMode, g_dlssPerEye, g_altEye);
        return true;
    }
    if (c == "rbalt" || c == "rbnear") {  // step 5 in alternate eye (with `alteye 1`); rbnear: drawn eye wins when this much nearer
        if (c == "rbalt") { g_rbAlt = int(v) ? 1 : 0; if (g_rbAlt && !g_rbMode) { g_rbMode = 1; g_rbThreadLogged = 0; } }
        else g_rbNear = std::clamp(float(v), 1.0f, 2.0f);
        XrRbSetAlt(g_rbAlt, g_rbNear);
        Log("LAB rbalt %d (nearer %.3f), alternate eye %d, depth copies %s", g_rbAlt, g_rbNear, g_altEye, g_rbMode ? "on" : "off");
        return true;
    }
    if (c == "rbsrc" || c == "rblag" || c == "rbfar" || c == "rbtol") {
        if (c == "rbsrc") g_rbSrc = int(v) & 1;
        else if (c == "rblag") g_rbLag = std::clamp(int(v), 0, 8);
        else if (c == "rbfar") g_rbFar = int(v) ? 1 : 0;
        else g_rbTol = std::clamp(float(v), 0.5f, 1.0f);
        XrRbSetTest(g_rbTest, g_rbSrc, g_rbLag, g_rbFar, g_rbTol);
        Log("LAB rbtest %d (src %d, lag %d, far %d, tol %.3f)", g_rbTest, g_rbSrc, g_rbLag, g_rbFar, g_rbTol);
        return true;
    }
    return false;
}
static void Command(const std::string& line) {
    char name[64] = {};
    char arg[512] = {};
    double v = 0;
    const int n = sscanf(line.c_str(), "%63s %511[^\r\n]", name, arg);
    if (n < 1) return;
    v = atof(arg);
    const std::string c = name;
    // Own statement, not in the else-if chain below (that chain is at MSVC's nesting limit, C1061).
    if (c == "heldaspect") { XrSetHeldMenuAspect(int(v)); Log("LAB held game menu panel shape %d (0 = picture's own, 1 = 32:9 rule)", int(v)); Log("command: %s", line.c_str()); return; }
    if (c == "heldheight") { XrSetHeldMenuPanelHeight(std::clamp(int(v), 50, 600) / 100.0f); Log("LAB held game menu panel max height %d cm", int(v)); Log("command: %s", line.c_str()); return; }
    if (c == "pauseworld") { XrSetPauseWorld(int(v)); Log("LAB frozen world behind the pause screen %d", int(v)); return; }
    if (c == "fxoff") {  // lab: extra effect mask bits to clear every frame, hex (0 = none); bits given back are the game's to set again
        const uint32_t was = g_fxExtraOff;
        g_fxExtraOff = uint32_t(strtoul(arg, nullptr, 16));
        if (g_pPpMask) { *g_pPpMask |= (was & ~g_fxExtraOff & 0x77b6fu); g_fxLastWritten = *g_pPpMask; }
        Log("LAB effect mask extra bits off %#x (was %#x)", g_fxExtraOff, was);
        return;
    }
    if (TexCommand(c, v)) return;
    if (RbCommand(c, v, arg)) return;
    if (c == "introskip") {  // lab: the same request a fresh A press makes (build 170)
        const ULONGLONG now = GetTickCount64();
        if (g_introMode == 1 && o_introTick && IntroLive(now)) { InterlockedExchange(&g_introSkipAsk, 3); Log("LAB introskip asked (state %d)", g_introState.load()); }
        else Log("LAB introskip: no logo sequence running (mode %d, tick hook %s)", g_introMode, o_introTick ? "in" : "out");
        return;
    }
    if (c == "lsoneeye") { g_lsOneEye = int(v) ? 1 : 0; Log("LAB particle lighting from one eye %d (skipped %ld)", int(g_lsOneEye), InterlockedExchange(&c_lsSkipped, 0)); Log("command: %s", line.c_str()); return; }
    if (c == "lsfix") { g_lsFix = int(v); g_lsLog2 = 0; Log("LAB light sampling per eye %d (calls %ld, set %ld, skipped %ld)", g_lsFix, c_lsCalls, c_lsSet, InterlockedExchange(&c_lsSkipped, 0)); Log("command: %s", line.c_str()); return; }
    if (c == "heldrectsui") { g_heldRectsUi = int(v); Log("LAB held UI pass with one rectangle %d (menu renders %ld, swapped %ld)", g_heldRectsUi, c_menuRender, c_menuSwapped); Log("command: %s", line.c_str()); return; }
    if (c == "heldmono") { /* own block: the else-if chain below is at the MSVC nesting limit (C1061) */ g_heldOneViewMono = int(v); Log("LAB held one-view picture to both eyes %d (last drawn views %d)", g_heldOneViewMono, g_lastDrawnViews.load()); Log("command: %s", line.c_str()); return; }
    if (c == "seqsmooth") { /* own block (C1061 chain limit) */ SeqSmoothSet(int(v)); return; }
    if (c == "seqattachcam") { g_saCamSkip = v != 0 ? 1 : 0; Log("FIX sequence carry attached, camera entities skipped %d (0 = moved as in 244, the control)", g_saCamSkip); return; }
    if (c == "seqattach") { /* own block (C1061 chain limit) */ SeqAttachSet(int(v)); return; }
    if (c == "cssall") { /* own block (C1061 chain limit) */ CaSet(int(v)); return; }
    if (c == "seqattachloose") { /* own block (C1061) */ g_saLoose = v != 0 ? 1 : 0; Log("FIX sequence carry loose %d (0 = the 251 rigid test, the control)", g_saLoose); return; }
    if (c == "cssallride") { /* own block (C1061) */ g_caRide = v != 0 ? 1 : 0; Log("FIX cutscene smoothing of everything in rides %d (0 = stays out while a Sequence ride runs)", g_caRide); return; }
    if (c == "seqattachrigid") { g_saRigid = v != 0 ? 1 : 0; Log("FIX sequence carry attached rigid %d (0 = the 250 behaviour, the control)", g_saRigid); return; }
    if (c == "riderprobe") { /* own block (C1061 chain limit) */ RiderProbeStart(int(v)); return; }
    if (c == "ridersmooth") { g_riderSmooth = std::clamp(int(v), 0, 2); g_rsCtlMaxErr = 0; Log("FIX rider smoothing %d (0 off, 1 camera smoothed in the parent's frame, 2 control)", g_riderSmooth); return; }
    if (c == "sep") g_sep = v;
    else if (c == "lensoff") SetLensOff(v != 0);
    else if (c == "samecam") { g_sameCam = int(v); Log("SETTINGS same game camera for both eyes %s", g_sameCam ? "on" : "off"); }
    else if (c == "csprobe") { g_csProbe = int(v); Log("CSPROBE %s", g_csProbe ? "on" : "off"); }
    else if (c == "eyes") { g_vrEyes = int(v); g_rectsFor = -1; }
    else if (c == "modefix") g_modeFix = int(v);
    else if (c == "fullrect") g_fullRect = int(v);
    else if (c == "limiter") g_limiter = int(v);
    else if (c == "cap") g_cap = int(v);
    else if (c == "copy") g_copy = int(v);
    else if (c == "headpose") g_headPose = int(v);
    else if (c == "mainmask") { g_mainMask = int(v); SetMainMask(g_mainMask != 0); }
    else if (c == "sidemask") SetSideMaskForMain(v != 0);
    else if (c == "rainboth") SetRainBoth(v != 0);
    else if (c == "fwdcopy") SetForwardCopyBoth(v != 0);
    else if (c == "shaftsoff") SetLightShaftsOff(v != 0);
    else if (c == "shaft2") { g_shaft2 = int(v); Log("FIX light shafts per eye bits %d (a %ld, b %ld, c %ld)", int(v), c_shaftA, c_shaftB, c_shaftC); }
    else if (c == "inscatter") { g_inscatterFix = int(v); Log("FIX sky inscatter per view: %d (runs %ld, half dispatches %ld)", int(v), c_inscatterRuns, c_inscatterHalf); }
    else if (c == "shaftfix") { g_shaftFix = int(v); Log("FIX light shafts origin variant %d (calls so far %ld, biased %ld)", int(v), c_shaftCalls, c_shaftBiased); }
    else if (c == "cloudcam") SetCloudCamera(int(v));
    else if (c == "heldmenu") { g_heldMenuFix = int(v); Log("LAB held game menu fix %d (scratch now %.1f MB, views %d)", g_heldMenuFix, g_scratchLast.load() / 1048576.0, g_rectsFor); }
    else if (c == "heldpanel") { XrSetHeldMenuPanel(int(v)); Log("LAB held game menu panel %d", int(v)); }
    else if (c == "heldmargin") { g_heldMenuMargin = std::clamp(int(v), 0, 400); Log("LAB held game menu margin %d / 1000 each side", g_heldMenuMargin); }
    else if (c == "heldwidth") { XrSetHeldMenuPanelWidth(std::clamp(int(v), 100, 800) / 100.0f); Log("LAB held game menu panel width %d cm", int(v)); }
    else if (c == "edgemask") { XrSetPanelEdgeMask(int(v)); Log("LAB panel edge masks %d", int(v)); }
    else if (c == "screencrop") { XrSetScreenCrop(int(v)); Log("LAB flat screen 16:9 crop %d", int(v)); }
    else if (c == "heldwhole") { g_heldMenuWhole = int(v); Log("LAB held game menu whole UI %d", g_heldMenuWhole); }
    else if (c == "uifull") { g_uiFull = int(v); Log("LAB UI picture: %s", g_uiFull ? "whole target (both halves)" : "left half"); }
    else if (c == "heldmenumb") { g_heldMenuMb = static_cast<uint32_t>(std::clamp(int(v), 1, 200)); Log("LAB held game menu threshold %u MB", g_heldMenuMb.load()); }
    else if (c == "lighthist") SetLightHistoryBoth(v != 0);
    else if (c == "swapeyes") g_swapEyes = int(v);
    else if (c == "swaprects") { g_swapRects = int(v); Log("LAB swap eye halves %d", g_swapRects); }
    else if (c == "pos") Log("POS camera %.2f %.2f %.2f", g_lastCam[0], g_lastCam[1], g_lastCam[2]);
    else if (c == "squarepx") g_squarePx = int(v);
    else if (c == "symfov") g_symFov = int(v);
    else if (c == "fovshift") g_fovShift = float(v);
    else if (c == "samepoint") g_devSamePoint = int(v);
    else if (c == "view") SetView(int(v), "command");
    else if (c == "worldscale") { if (g_set.view == 1) Log("SETTINGS world scale locked in first person"); else { g_set.worldScale = std::clamp(int(v), 50, 200); Log("SETTINGS world scale %d%% (command, in use %.2f)", g_set.worldScale, EffectiveWorldScale()); } SaveSettings(); }
    else if (c == "fpprobe") FirstPersonProbeLog();
    else if (c == "fpinterp") g_fpInterp = float(v);
    else if (c == "fphud") { g_fpHudEvent = int(v); IniPut(L"Fix", L"FirstPersonHud", int(v)); Log("SETTINGS first person HUD event block %d", int(v)); }
    else if (c == "gsclr") { g_gsClear = _strtoui64(arg, nullptr, 16); Log("LAB game state2 clear mask %#llx", (unsigned long long)g_gsClear.load()); }
    else if (c == "fppcclr") { g_fpPcClear = uint32_t(strtoul(arg, nullptr, 16)); Log("LAB player camera +0x5b0 clear mask %#x", g_fpPcClear.load()); }
    else if (c == "fpdump") {  // lab: fpdump <file base>: raw bytes of the camera mode (0x1c20), the player camera component (0x800) and the module (0x140)
        auto dumpTo = [&](const char* sfx, const uint8_t* p, size_t n) {
            if (!p) return;
            char path[400]; sprintf_s(path, "%s_%s.bin", arg, sfx);
            __try { if (FILE* f = fopen(path, "wb")) { fwrite(p, 1, n, f); fclose(f); } } __except (EXCEPTION_EXECUTE_HANDLER) {}
        };
        dumpTo("cam", SubjCam(), 0x1c20); dumpTo("pc", SubjPc(), 0x800); dumpTo("mod", g_subjMod.load(), 0x140);
        Log("LAB first person dump %s (camera %p, player camera %p, module %p)", arg, SubjCam(), SubjPc(), g_subjMod.load());
    }
    else if (c == "fphudclr") { g_fpHudClear = int(v); Log("LAB first person flag clear bits %d", int(v)); }
    else if (c == "pitch") { g_set.decoupledPitch = v != 0; Log("SETTINGS decoupled pitch %s (command)", g_set.decoupledPitch ? "on" : "off"); }
    else if (c == "facefix") SetFaceFix(v != 0);
    else if (c == "poke") {  // lab: poke <exe offset hex> <byte>
        unsigned long long off = 0; unsigned val = 0;
        if (sscanf(arg, "%llx %u", &off, &val) == 2 && off < 0x9000000) {
            uint8_t* at = g_base + off;
            DWORD old;
            if (VirtualProtect(at, 1, PAGE_EXECUTE_READWRITE, &old)) { Log("POKE exe+0x%llx: %u -> %u", off, *at, val); *at = uint8_t(val); VirtualProtect(at, 1, old, &old); }
        }
    }
    else if (c == "skipcall") {  // lab: skipcall <exe offset hex> <1 = NOP the 5 byte call there, 0 = put it back> (HOOK_MAP 15.5 probe 3)
        unsigned long long off = 0; unsigned on = 0;
        static unsigned long long s_off[16]; static uint8_t s_orig[16][5]; static int s_n = 0;
        if (sscanf(arg, "%llx %u", &off, &on) == 2 && off < 0x9000000) {
            uint8_t* at = g_base + off;
            int k = 0;
            while (k < s_n && s_off[k] != off) ++k;
            static const uint8_t nops[5] = {0x90, 0x90, 0x90, 0x90, 0x90};
            if (k == s_n && at[0] == 0xE8 && s_n < 16) { s_off[k] = off; memcpy(s_orig[k], at, 5); ++s_n; }
            if (k < s_n && PatchCode(at, on ? s_orig[k] : nops, on ? nops : s_orig[k], 5, "skipcall"))
                Log("LAB call at exe+0x%llx %s (E8 %02x %02x %02x %02x)", off, on ? "skipped" : "restored", s_orig[k][1], s_orig[k][2], s_orig[k][3], s_orig[k][4]);
            else Log("LAB skipcall exe+0x%llx: not a call or not seen before, left alone", off);
        }
    }
    else if (c == "vplog") { g_vpCount = 0; g_vpOn = 1; Sleep(int(v) > 0 ? int(v) : 60); g_vpOn = 0; Sleep(20); VpDump(); }
    else if (c == "wholevp") {  // wholevp <0 off | 1 eye viewport | 2 skip> [min indices, default 12]
        int m = 0, mi = 12, lg = 0; sscanf(arg, "%d %d %d", &m, &mi, &lg);  // third number: log the next N such draws with their call stack (mode 3 = log only)
        g_drawProbe = 1; DrawProbeInstall(); g_wholeVpMin = mi; InterlockedExchange(&g_wholeVpLog, LONG(lg)); InterlockedExchange(&g_wholeVp, m);
        Log("LAB whole-target small draws mode %d (min indices %d; 4 = light view fix): so far seen %ld, fixed left %ld right %ld, skipped %ld, no eye %ld; type 1 light draws view 0 %ld, view 1 %ld, other %ld", m, mi, c_wholeSeen, c_wholeFixed[0], c_wholeFixed[1], c_wholeSkipped, c_wholeNoEye, c_light1Calls[0], c_light1Calls[1], c_light1Other);
    }
    else if (c == "drawlog") { int n = 0; sscanf(arg, "%d", &n); DrawLog(n); }
    else if (c == "drawskip") {  // drawskip <call exe offset or pipeline, hex> <0 left | 1 right | 2 both | -1 remove>; drawskip 0 clears
        unsigned long long k = 0; int view = 2;
        if (sscanf(arg, "%llx %d", &k, &view) >= 1) { if (view < 0) DrawUnskip(uintptr_t(k)); else DrawSkip(uintptr_t(k), view); }
    }
    else if (c == "skipfn") {  // lab: skipfn <exe offset hex> <1 = first byte becomes ret, 0 = put it back> (HOOK_MAP 15.8 probe 3)
        unsigned long long off = 0; unsigned on = 0;
        static unsigned long long f_off[32]; static uint8_t f_orig[32]; static int f_n = 0;
        if (sscanf(arg, "%llx %u", &off, &on) == 2 && off < 0x9000000) {
            uint8_t* at = g_base + off;
            int k = 0;
            while (k < f_n && f_off[k] != off) ++k;
            if (k == f_n && f_n < 32 && at[0] != 0xC3) { f_off[k] = off; f_orig[k] = at[0]; ++f_n; }
            static const uint8_t ret = 0xC3;
            if (k < f_n && PatchCode(at, on ? &f_orig[k] : &ret, on ? &ret : &f_orig[k], 1, "skipfn"))
                Log("LAB function exe+0x%llx %s (first byte %02x)", off, on ? "returns at once" : "restored", f_orig[k]);
            else Log("LAB skipfn exe+0x%llx: left alone", off);
        }
    }
    else if (c == "skipphase") { g_skipPhase = int(v); Log("LAB geometry phase %d skipped", int(v)); }
    else if (c == "batchlog") {  // one short window; frozen game, so every frame is the same
        memset((void*)g_batchCount, 0, sizeof(g_batchCount)); g_batchSeenN[0] = g_batchSeenN[1] = 0; g_geomHalf = -1;
        g_vpOn = 1; Sleep(int(v) > 0 ? int(v) : 10); g_vpOn = 0; Sleep(20); BatchDump();
    }
    else if (c == "census") { g_censusState = 1; for (int i = 0; i < 100 && g_censusState.load() != 3; ++i) Sleep(20); CensusDump(); g_censusState = 0; }
    else if (c == "cloudcs") { g_cloudCs = int(v); Log("FIX cloud march per view: %d", int(g_cloudCs)); }
    else if (c == "lcpath") { if (g_pLcCompute) { Log("FACE light compose compute byte %u -> %d", *g_pLcCompute, int(v)); *g_pLcCompute = uint8_t(v); } }
    else if (c == "cloudfix") { g_cloudFix = int(v); g_cloudHistValid[0] = g_cloudHistValid[1] = false; Log("FIX clouds per view: %d", int(g_cloudFix)); }
    else if (c == "cloudmode") SetCloudMode(int(v));
    else if (c == "focus") g_forceFocus = int(v);
    else if (c == "freeze") g_freeze = int(v);
    else if (c == "dump") g_dump = 1;
    else if (c == "recenter") XrRecenter("command");
    else if (c == "stamp") XrStamp(v != 0);
    else if (c == "hudpremul") XrHudPremultiplied(v != 0);
    else if (c == "settings") { g_noSettings = 0; SendSettings("command"); }
    else if (c == "mask") g_maskOff = int(v);
    else if (c == "keeprender") g_keepRenderSize = int(v);
    else if (c == "steady") XrPictureForceSteady(v != 0);
    else if (c == "windowmode") { g_askMode = int(v); SendSettings("windowmode command"); }
    else if (c == "fovscale") g_fovScale = float(v);
    else if (c == "fovviews") g_fovViews = int(v);
    else if (c == "rendersize") { if (sscanf(arg, "%d %d", &g_askW, &g_askH) == 2) SendSettings("rendersize command"); }
    else if (c == "menu") { if (v != 0) MenuOpen(); else MenuClose(); }
    else if (c == "menukey") { g_menuKeys = true; MenuChange(int(v)); }
    else if (c == "snap") {
        wchar_t w[512];
        MultiByteToWideChar(CP_UTF8, 0, arg, -1, w, 512);
        XrSnapshot(w);
    } else if (c == "fakehead") {
        float a[6] = {};
        const int k = sscanf(arg, "%f %f %f %f %f %f", &a[0], &a[1], &a[2], &a[3], &a[4], &a[5]);
        XrFakeHead(k > 0, a[0], a[1], a[2], a[3], a[4], a[5]);
    } else if (c == "nofake") XrFakeHead(false, 0, 0, 0, 0, 0, 0);
    else if (c == "fakesep") XrFakeSep(float(v));
    else if (c == "fakeswing") XrFakeSwing(float(v));
    else if (c == "vpsize") { g_vpSizeFix = int(v); Log("FIX per-view viewport size %s (fixed uploads so far %ld)", g_vpSizeFix ? "on" : "off", c_viewCbFixed); }
    else if (c == "msgblock") { g_msgBlock = int(v); Log("LAB key message filter %d", g_msgBlock); }
    else if (c == "menudump") { g_menuDump = 1; MenuDraw(); }
    else if (c == "menutab") { g_menuTab = std::clamp(int(v), 0, TabCount() - 1); g_menuRow = 0; MenuDraw(); }
    else if (c == "tilelock") { g_tileLock = int(v); Log("LAB tile lock %d", g_tileLock); }
    else if (c == "dlssmv") { g_dlssMvFix = int(v); Log("LAB DLSS motion fix %d", g_dlssMvFix); }
    else if (c == "dlsstrace") g_dlssTrace = int(v);
    else if (c == "cloudfull") SetCloudFullRes(v != 0);
    else if (c == "cloudforce") SetCloudReuseForced(v != 0);
    else if (c == "cloudprobe") g_cloudProbe = int(v);
    else if (c == "clouddetail") { g_cloudDetail = std::clamp(int(v), 0, 3); Log("LAB cloud detail %d (takes effect at the next render size change); fog constants scaled %ld times, k %.3f", g_cloudDetail, c_insCbScaled, g_insK); }
    else if (c == "cloudearly") SetCloudsEarly(v != 0);
    else if (c == "tileidx") SetTileListsOff(v != 0);
    else if (c == "hdskip") { g_hdSkip = int(v); Log("LAB half depth skip mask %d", g_hdSkip); }
    else if (c == "hrprobe") InterlockedExchange(&g_hrProbe, LONG(v));
    else if (c == "blurskip") { g_blurSkip = int(v); Log("LAB blur skip mask %d", g_blurSkip); }
    else if (c == "blurprobe") InterlockedExchange(&g_blurLog, LONG(v));
    else if (c == "mistrect") { g_mistRect = int(v); InterlockedExchange(&g_mistLog, 4); Log("LAB mist rect mode %d", g_mistRect); }
    else if (c == "mistfix") { g_halfDepthRect = int(v); InterlockedExchange(&g_hdmLog, 0); Log("LAB mist per eye %d", g_halfDepthRect); }
    else if (c == "volclear") { g_volClear = int(v); Log("LAB volume light per eye %d (0 off, 1 fix, 2 probe)", g_volClear); }
    else if (c == "idxvp") { g_idxVp = int(v); InterlockedExchange(&c_idxLogged, 0); Log("LAB tile index per eye %d (0 off, 1 fix, 2 probe)", g_idxVp); }
    else if (c == "ftrace") FrameTraceStart(int(v));
    else if (c == "entupd") SetEntityEveryFrame(v != 0);
    else if (c == "cssmooth") { g_csSmooth = int(v); Log("FIX cutscene camera smoothing %s", g_csSmooth ? "on" : "off"); }
    else if (c == "csptr") InterlockedExchange(&g_csPtrLog, LONG(v));
    else if (c == "hwwatch") { unsigned long long ad = 0; int ln = 8, hits = 30, sl = 0; sscanf(arg, "%llx %d %d %d", &ad, &ln, &hits, &sl); HwWatchSet(uintptr_t(ad), ln, hits, sl); }
    else if (c == "findcam") FindCam(int(v));
    else if (c == "cap60force") { g_cap60Force = int(v); Log("LAB cutscene 60 flag %s", g_cap60Force < 0 ? "left to the game" : g_cap60Force ? "forced 1" : "forced 0"); }
    else if (c == "ftdump") FrameTraceDump();
    else if (c == "waitgame") { XrSetWaitForGame(v != 0); Log("LAB headset waits for the game: %s", v != 0 ? "on" : "off"); }
    else if (c == "menuset") { int w = 0, h = 0, d = -1; if (sscanf(arg, "%d %d %d", &w, &h, &d) >= 2) { g_oneShotW = w; g_oneShotH = h; g_oneShotDlss = d; SendSettings("lab: as the game menu"); } }
    else if (c == "symview") { XrSetSymmetricView(v != 0); Log("LAB centred eye views %s", v != 0 ? "on" : "off"); }
    else if (c == "hposfix") { g_hposFix = int(v); Log("LAB view position offset fix %d (applied %ld)", int(v), c_hposFixed); }
    else if (c == "cloudreproj") { g_cloudReprojForm = int(v); Log("LAB cloud reprojection form %d (mapped %ld)", int(v), c_cloudReproj); }
    else if (c == "occl") { g_occlusionOffWanted = int(v); if (!g_occlusionOffWanted && g_pOcclusionOn) *g_pOcclusionOn = 1; Log("LAB occlusion off in stereo: %d", int(v)); }
    else if (c == "cloudreuse") { g_cloudReuse = int(v); Log("LAB cloud reuse bits %d", int(v)); }
    else if (c == "seqlog") {
        g_seqN = 0; g_seqOn = 1; Sleep(60); g_seqOn = 0; Sleep(20);
        const LONG n = std::min<LONG>(LONG(g_seqN), 256L);
        std::string line;
        LARGE_INTEGER qf; QueryPerformanceFrequency(&qf);
        for (LONG i = 0; i < n; ++i) {
            char b[64];
            sprintf_s(b, " %c%d@%llu/t%lu", g_seq[i].what, g_seq[i].arg, (unsigned long long)((g_seq[i].us - g_seq[0].us) * 1000000ull / uint64_t(qf.QuadPart)), g_seq[i].tid);
            line += b;
            if (line.size() > 900 || i == n - 1) { Log("SEQ%s", line.c_str()); line.clear(); }
        }
    }
    else { Log("unknown command: %s", line.c_str()); return; }
    Log("command: %s", line.c_str());
}

static double s_lastGame = -1, s_lastReal = 0;
static void StatLines(double dt) {
    static LONG64 lp = 0, ld = 0, ldi = 0, ldp = 0, lei = 0, lfin = 0, lsf = 0, lfe = 0;
    const LONG64 p = c_present;
    const double frames = double(p - lp) > 0 ? double(p - lp) : 1.0;
    double gpuAvg = 0, gpuMax = 0;
    GpuTimes(&gpuAvg, &gpuMax);
    const uint64_t tf = t_frames.exchange(0);
    const double nf = tf ? double(tf) : 1.0;
    Log("PERF %.1f fps | GPU %.2f ms per frame (max %.2f) | game thread: frame %.2f ms (max %.2f), mod cap wait %.2f ms (max %.2f), mod work %.2f ms; Present thread: mod copy %.2f ms (max %.2f), "
        "Present %.2f ms (max %.2f) | long frames %llu | draws per frame %.0f, indexed %.0f, dispatch %.0f, indirect %.0f | final composites %lld, copies refused %lld, no frame at Present %lld",
        (p - lp) / dt, gpuAvg, gpuMax, t_frameUs.exchange(0) / nf / 1000.0, t_frameMax.exchange(0) / 1000.0, t_capUs.exchange(0) / nf / 1000.0, t_capMax.exchange(0) / 1000.0,
        t_modUs.exchange(0) / nf / 1000.0, t_subUs.exchange(0) / frames / 1000.0, t_subMax.exchange(0) / 1000.0, t_presUs.exchange(0) / frames / 1000.0, t_presMax.exchange(0) / 1000.0, (unsigned long long)t_longFrames.exchange(0),
        (c_draw - ld) / frames, (c_drawIdx - ldi) / frames, (c_dispatch - ldp) / frames, (c_execInd - lei) / frames, c_final - lfin, c_submitFail - lsf, c_fifoEmpty - lfe);
    {
        static uint32_t lx = 0, lw = 0, lb = 0, lh = 0;
        const uint32_t x = c_xinput.load(), w = c_wgi.load(), b = c_wgiBlanked.load(), hd = c_rawHid.load();
        if (true) Log("PAD game reads in this period: XInput %u, Windows.Gaming.Input %u (blanked %u), raw HID packets %u, raw buffer calls %u (HID %u, other %u), HID file reads %u, Steam Input digital %u analog %u (blanked %u), key messages blocked %u (pad keys %u, last vk %#x), key states blocked %u, D-pad/LB/RB held in blanked reads: XInput %u WGI %u, menu %s, WGI hook %s", x - lx, w - lw, b - lb, hd - lh, c_rawBufCalls.exchange(0), c_rawBufHid.exchange(0), c_rawBufOther.exchange(0), c_hidReads.exchange(0), c_siDigital.exchange(0), c_siAnalog.exchange(0), c_siBlanked.exchange(0), c_msgBlocked.exchange(0), c_msgGamepadVk.exchange(0), g_lastBlockedVk.load(), c_keyStateBlocked.exchange(0), c_xinputBtnSeen.exchange(0), c_wgiBtnSeen.exchange(0), g_menuOpen.load() ? "open" : "closed", g_wgiHooked ? "on" : "off");
        lx = x; lw = w; lb = b; lh = hd;
        if (g_dsGameHas.load()) Log("DUALSENSE game reads in this period: %u (%u overlapped), blanked %u", c_dsGameReads.exchange(0), c_dsGamePending.exchange(0), c_dsBlanked.exchange(0));
    }
    if (g_rbMode) {
        const EyeCamRec& a = g_eyeCam[0], &b = g_eyeCam[1];
        Log("REBUILD copies %llu (no state %llu, bad format %llu), valid %d %d, eye x %u %u width %u | cameras: L pos %.3f %.3f %.3f fwd %.3f %.3f %.3f near %.3f far %.1f edges t %.4f b %.4f l %.4f r %.4f serial %llu drawn %d | R pos %.3f %.3f %.3f fwd %.3f %.3f %.3f near %.3f far %.1f edges t %.4f b %.4f l %.4f r %.4f serial %llu drawn %d | eye distance %.4f m",
            (unsigned long long)c_rbCopies.load(), (unsigned long long)c_rbNoState.load(), (unsigned long long)c_rbBadFormat.load(), int(g_rbValid[0]), int(g_rbValid[1]), g_rbOffX[0], g_rbOffX[1], g_rbEyeW,
            a.pos[0], a.pos[1], a.pos[2], a.F[0], a.F[1], a.F[2], a.e[0], a.e[1], a.e[2], a.e[3], a.e[4], a.e[5], (unsigned long long)a.serial, a.drawn,
            b.pos[0], b.pos[1], b.pos[2], b.F[0], b.F[1], b.F[2], b.e[0], b.e[1], b.e[2], b.e[3], b.e[4], b.e[5], (unsigned long long)b.serial, b.drawn,
            std::sqrt((a.pos[0] - b.pos[0]) * (a.pos[0] - b.pos[0]) + (a.pos[1] - b.pos[1]) * (a.pos[1] - b.pos[1]) + (a.pos[2] - b.pos[2]) * (a.pos[2] - b.pos[2])));
    }
    Log("TILES visible callbacks %u, two views in the same tile stripe at once %u, pending count not 0 on entry %u, lock %s", c_tileCalls.exchange(0), c_tileOverlap.exchange(0), c_tilePending.exchange(0), g_tileLock ? "on" : "off");
    Log("IDXVP mode %d: index boxes %u, viewport set %u, skipped %u", g_idxVp, c_idxBoxes.exchange(0), c_idxSet.exchange(0), c_idxSkip.exchange(0));
    if (g_fwdProbe) Log("FWDCOPY forward copies view 0 %u, view 1 %u, other %u, whole %u, job runs %u (fwdwhole %d)", c_fwdCopy[0].exchange(0), c_fwdCopy[1].exchange(0), c_fwdCopy[2].exchange(0), c_fwdWhole.exchange(0), c_fwdCalls.exchange(0), g_fwdWhole);
    if (g_spotProbe) Log("LSHADOW spot shadow renders view 0: a %u b %u lights %u | view 1: a %u b %u lights %u | skipped %u (lshskip %d, lshview %d)", c_lshA[0].exchange(0), c_lshB[0].exchange(0), c_lshLights[0].exchange(0), c_lshA[1].exchange(0), c_lshB[1].exchange(0), c_lshLights[1].exchange(0), c_lshSkipped.exchange(0), g_lshSkip, g_lshView);
    if (g_sunProbe) Log("SUNVIEW sun shadow renders view 0 %u, view 1 %u, skipped %u (sunskip %d)", c_sunView0.exchange(0), c_sunView1.exchange(0), c_sunSkipped.exchange(0), g_sunSkip);
    {  // High-res textures (build 150): what the game's streaming runs with, and the lab pokes
        uint8_t* dv = g_pDevice ? *g_pDevice : nullptr;
        if (dv) {
            if (g_streamPoke > 0 && g_streamPoke < 4096) *reinterpret_cast<int32_t*>(dv + 0x5ba694) = g_streamPoke;
            if (g_texBiasPoke < 98.0f) *reinterpret_cast<float*>(dv + 0x5ba698) = g_texBiasPoke;
        }
        double used = 0, budget = 0;
        const bool vr = VramMb(used, budget);
        // The size the mip choice (exe+0x1c79420) uses: the override texture's packed size at [device +0x5ba1d0] +0x34 if set
        // (width bits 0-13, height bits 15-28), else device +0x5ba188 / +0x5ba18c. It takes log2(height) - 6.
        int sw = -1, sh = -1, ow = 0, oh = 0;
        __try {
            if (dv) {
                sw = *reinterpret_cast<int32_t*>(dv + 0x5ba188);
                sh = *reinterpret_cast<int32_t*>(dv + 0x5ba18c);
                if (uint8_t* o = *reinterpret_cast<uint8_t**>(dv + 0x5ba1d0)) {
                    const uint32_t v = *reinterpret_cast<uint32_t*>(o + 0x34);
                    ow = int(v & 0x3fff);
                    oh = int((v >> 15) & 0x3fff);
                }
            }
        } __except (EXCEPTION_EXECUTE_HANDLER) {}
        Log("TEXSTREAM high-res textures %s: streaming memory %d MB, streaming level %.2f (device +0x5ba694, +0x5ba698) | video memory used %.0f MB of %.0f MB budget%s | "
            "samplers made %u, root signatures %u (static samplers changed in %u so far) | streaming budget %llu MB (%u calls) | streamer size %dx%d, override %dx%d | "
            "clamped: mip bias %u, min LOD %u",
            g_hiResTex ? "on" : "off", dv ? *reinterpret_cast<int32_t*>(dv + 0x5ba694) : -1, dv ? *reinterpret_cast<float*>(dv + 0x5ba698) : -9.0f, used, budget, vr ? "" : " (not read)",
            c_sampCalls.exchange(0), c_rootSigs.exchange(0), c_rootSigChanged.load(), (unsigned long long)(g_lastBudget.load() >> 20), c_budgetCalls.exchange(0), sw, sh, ow, oh,
            c_clampBias.load(), c_clampMinLod.load());
    }
    Log("LIGHTEYE mode %ld: whole-target light draws moved to the left eye %ld, right eye %ld, left to the game (one view or sink mirror) %ld",
        g_wholeVp, InterlockedExchange(&c_wholeFixed[0], 0), InterlockedExchange(&c_wholeFixed[1], 0), InterlockedExchange(&c_wholeLeft, 0));
    Log("MISTFIX mode %d: half depth mesh passes %ld, rectangles set %ld, whole-width views left alone %ld", g_halfDepthRect, InterlockedExchange(&c_hdmCalls, 0), InterlockedExchange(&c_hdmSet, 0), InterlockedExchange(&c_hdmWhole, 0));
    MeshProbeReport();
    {   // build 280: BT fix hooks go in once the command list vtable is known ([Fix] BtViewParam set)
        static int btIni = -2;
        if (btIni == -2) { btIni = IniInt(L"Fix", L"BtViewParam", -1); g_btFix = IniInt(L"Fix", L"BtBothEyes", 1); if (btIni >= 0) g_btParam = btIni; }
        if (btIni >= 0 && !g_rootOn && g_clVt) RootProbeInstall();
        BtReport();
    }
    if (c_lsCalls) Log("LSFIX mode %d, one eye %d: light sampling contexts %ld, rectangles set %ld, right view jobs skipped %ld", g_lsFix, int(g_lsOneEye), InterlockedExchange(&c_lsCalls, 0), InterlockedExchange(&c_lsSet, 0), InterlockedExchange(&c_lsSkipped, 0));
    Log("CSSMOOTH %s active %d, holds %d of 72, smoothed frames %ld, cuts %ld, phase fixes up %ld down %ld", g_csSmooth ? "on" : "off", g_csActive ? 1 : 0, g_csHolds, InterlockedExchange(&c_csSmoothFrames, 0), InterlockedExchange(&c_csSnaps, 0), InterlockedExchange(&c_csFixUp, 0), InterlockedExchange(&c_csFixDown, 0));
    Log("VOLCLEAR mode %d: volume light passes %u, amount clears %u, skipped %u", g_volClear, c_volPasses.exchange(0), c_volClears.exchange(0), c_volSkipped.exchange(0));
    lp = p; ld = c_draw; ldi = c_drawIdx; ldp = c_dispatch; lei = c_execInd; lfin = c_final; lsf = c_submitFail; lfe = c_fifoEmpty;
    if (g_gtrMax && XrTraceDone()) FrameTraceDump();
    if (XrRunning()) {
        char line[1024];
        XrStatsLine(line, sizeof(line), dt);
        Log("%s", line);
    }
    __try {
        const double now = Now();
        if (g_module) {
            const double game = *reinterpret_cast<double*>(g_module + 0x60 + 0x30);
            const float scale = *reinterpret_cast<float*>(g_module + 0x84);
            if (s_lastGame >= 0) {
                const double sp = (game - s_lastGame) / (now - s_lastReal);
                Log("SPEED game %.3f s per real s (scale %.3f, pause count %d), headset %.2f Hz, cap %.2f Hz%s", sp, scale, *reinterpret_cast<int32_t*>(g_module + 0x20),
                    XrPeriodNs() ? 1e9 / double(XrPeriodNs()) : 0.0, g_vr.load() && !g_limiter ? CapHz() : 0.0,
                    (sp > 0.05 && fabs(sp - 1.0) > 0.05 && scale > 0.99f && scale < 1.01f) ? "  WARNING: game speed is more than 5 percent off" : "");
            }
            s_lastGame = game;
            s_lastReal = now;
        }
        if (g_bcMode) Log("GPUMARK breadcrumbs written in this period %llu (newest number %u, buffer %s)", (unsigned long long)c_bcMarks.exchange(0), g_bcId.load(), g_bcState == 2 ? "ready" : "not made");
        if (g_upCap[0]) Log("UPLOAD upload pool highest use: kind 0 %.1f of %.1f MB, kind 1 %.1f of %.1f MB, kind 2 %.1f of %.1f MB (%d views)",
            g_upPeak[0].exchange(0) / 1048576.0, g_upCap[0] / 1048576.0, g_upPeak[1].exchange(0) / 1048576.0, g_upCap[1] / 1048576.0,
            g_upPeak[2].exchange(0) / 1048576.0, g_upCap[2] / 1048576.0, g_rectsFor);
        if (g_scratchCap) Log("SCRATCH frame block highest use %.1f MB of %.1f MB (%d views)", g_scratchPeak.exchange(0) / 1048576.0, g_scratchCap / 1048576.0, g_rectsFor);
        if (g_heldLayout && g_layoutReadsSeen) {
            Log("UILAYOUT highest differ share %u %% (content %u points), most differing %u of %u, last %u of %u, whole-target menu %d", g_layoutPeakPct, g_layoutPeakC,
                g_layoutPeakD, g_layoutPeakDC, g_layoutD, g_layoutC, g_layoutWhole ? 1 : 0);
            g_layoutPeakPct = g_layoutPeakC = g_layoutPeakD = g_layoutPeakDC = 0;
        }
        {  // build 264: pipelines made in this period (only when some were made, failed or rescued)
            static LONG lg = 0, ls = 0, lf = 0, lr = 0;
            const LONG g = c_psoGfx, st = c_psoStream, f = c_psoFail, r = c_psoRescued;
            if (g != lg || st != ls || f != lf || r != lr) Log("PSO pipelines made in this period: %ld graphics, %ld stream (total %ld, %ld) | failed %ld, rescued %ld (total %ld, %ld)", g - lg, st - ls, g, st, f - lf, r - lr, f, r);
            lg = g; ls = st; lf = f; lr = r;
        }
        uint8_t* dev = g_pDevice ? *g_pDevice : nullptr;
        uint8_t* app = g_pApp ? *g_pApp : nullptr;
        if (dev) Log("PACE cutscene 60 flag %d (ignored: the game's limiter is %s), game frame limit %d, VSync wanted %d, active %d, game active flag %d, main view %d, view modes %d %d, "
                     "camera calls by view %ld %ld, eye edges L %.3f %.3f %.3f %.3f R %.3f %.3f %.3f %.3f, camera %.2f %.2f %.2f",
                     *g_pCap60, g_limiter || !g_vr.load() ? "running" : "skipped", *g_pFpsLimit, dev[0x5ba04c], dev[0x5ba056], app ? app[0x68] : -1,
                     g_pMainViewIndex ? *g_pMainViewIndex : -9, (g_pViewModes && *g_pViewModes) ? (*g_pViewModes)[0] : -9, (g_pViewModes && *g_pViewModes) ? (*g_pViewModes)[1] : -9,
                     c_order[0], c_order[1], g_lastEdges[0][0], g_lastEdges[0][1], g_lastEdges[0][2], g_lastEdges[0][3], g_lastEdges[1][0], g_lastEdges[1][1], g_lastEdges[1][2],
                     g_lastEdges[1][3], g_lastCam[0], g_lastCam[1], g_lastCam[2]);
        if (g_csProbe) {
            Log("CSPROBE cutscene flag %d | main calls by caller: viewport %ld, single %ld, extra loop %ld | frames with 0/1/2/3+ main calls %ld %ld %ld %ld | "
                "eyes' game cameras differ in %ld of %ld frames: position max %.4f m (last %.4f), angle max %.3f deg (last %.3f), edges max %.6f, axis length off max %.4f | "
                "camera per frame: move max %.3f m, turn max %.2f deg | game near %.4f, tangents up %.3f down %.3f left %.3f right %.3f",
                g_pCap60 ? *g_pCap60 : -1, c_csRet[0], c_csRet[1], c_csRet[2], c_csPerFrame[0], c_csPerFrame[1], c_csPerFrame[2], c_csPerFrame[3],
                c_csDiffer, c_csFramesCmp, s_csPosMax, g_csLastPos, s_csAngMax, g_csLastAng, s_csEdgeMax, s_csLenMax, s_csMoveMax, s_csTurnMax,
                g_csNear, g_csTan[0], g_csTan[1], g_csTan[2], g_csTan[3]);
            for (auto* c : {&c_csRet[0], &c_csRet[1], &c_csRet[2], &c_csPerFrame[0], &c_csPerFrame[1], &c_csPerFrame[2], &c_csPerFrame[3]}) *c = 0;
            for (int w = 0; w < 2; ++w) {
                Log("CSPROBE render view records %s: %ld frames; view 0 not the mod's camera %ld (pos %.4f m, angle %.3f deg), view 1 %ld (pos %.4f m, angle %.3f deg)",
                    w ? "at the next frame's start" : "after the view build", c_csRecChk[w], c_csRecOff[w][0], s_csRecPos[w][0], s_csRecAng[w][0], c_csRecOff[w][1], s_csRecPos[w][1], s_csRecAng[w][1]);
                c_csRecChk[w] = 0; for (int i = 0; i < 2; ++i) { c_csRecOff[w][i] = 0; s_csRecPos[w][i] = s_csRecAng[w][i] = 0; }
            }
            c_csDiffer = c_csFramesCmp = 0; s_csPosMax = s_csAngMax = s_csEdgeMax = s_csLenMax = s_csMoveMax = s_csTurnMax = 0;
        }
        __try {
            uint8_t* mgr = g_lastMgr;
            if (mgr && *reinterpret_cast<int32_t*>(mgr + 0x1c0) >= 2)
                Log("VIEWS camera cut flags (view +0x74c): view 0 %d, view 1 %d", *reinterpret_cast<int32_t*>(mgr + 0x1d0 + 0x74c), *reinterpret_cast<int32_t*>(mgr + 0x1d0 + 0xf40 + 0x74c));
            uint8_t* rs = g_pRenderSystem ? *g_pRenderSystem : nullptr;
            uint8_t* pipe = rs ? *reinterpret_cast<uint8_t**>(*reinterpret_cast<uint8_t**>(rs + 0xe8) + 0x10) : nullptr;
            if (pipe) {
                uint8_t* cr = pipe + 0x34a60;
                uint8_t* t = *reinterpret_cast<uint8_t**>(cr + 0x40);
                const uint32_t a = t ? *reinterpret_cast<uint32_t*>(t + 0x34) : 0;
                Log("CLOUDS mode %u, output texture %ux%u, set %dx%d (eyes %dx%d each); per-view fix %d: runs %ld, draws %ld, rects %ld; march per view %d: runs %ld, half dispatches %ld, no view %ld; light compose compute %d", cr[0x5a8], a & 0x3fff, (a >> 15) & 0x3fff,
                    *reinterpret_cast<int32_t*>(cr + 0x268), *reinterpret_cast<int32_t*>(cr + 0x26c), g_renderW / 2, g_renderH, int(g_cloudFix), c_cloudRuns, c_cloudDraws, c_cloudRects, int(g_cloudCs), c_cloudCsRuns, c_cloudCsHalf, c_cloudCsNoView, g_pLcCompute ? *g_pLcCompute : -1);
            }
            (void)mgr;
        } __except (EXCEPTION_EXECUTE_HANDLER) { Log("CLOUDS not readable"); }
        if (g_poseValid) Log("HEAD left eye q %.3f %.3f %.3f %.3f pos %.3f %.3f %.3f | right eye q %.3f %.3f %.3f %.3f pos %.3f %.3f %.3f | serial %llu", g_pose[0].qx, g_pose[0].qy, g_pose[0].qz,
                             g_pose[0].qw, g_pose[0].px, g_pose[0].py, g_pose[0].pz, g_pose[1].qx, g_pose[1].qy, g_pose[1].qz, g_pose[1].qw, g_pose[1].px, g_pose[1].py, g_pose[1].pz,
                             (unsigned long long)g_poseSerial);
    } __except (EXCEPTION_EXECUTE_HANDLER) { Log("stat read faulted"); }
    if (g_vr.load()) {
        static int lastW = 0, lastH = 0;
        if (g_renderW != lastW || g_renderH != lastH) {
            lastW = g_renderW;
            lastH = g_renderH;
            const double want = 2.0 * g_eyeW * g_eyeH, got = double(g_renderW) * g_renderH;
            Log("RENDERSIZE game renders %dx%d (two eyes of %dx%d), asked for %dx%d per eye (headset recommends %dx%d, Resolution %d%%): %.0f%% of the pixels asked for%s",
                g_renderW, g_renderH, g_renderW / 2, g_renderH, g_eyeW, g_eyeH, g_recW, g_recH, g_resolutionNow, want > 0 ? 100.0 * got / want : 0.0,
                want > 0 && got > want * 1.1 ? "  WARNING: more than 10 percent extra" : "");
        }
        // The game's own menu (Display Resolution, DLSS) applies its own render size: put the eyes' size back (2026-11-28,
        // Steve: turning DLSS on in the menu dropped the eyes to 1280x1440). The player's other choices, DLSS included, are kept.
        static int resends = 0;
        if (g_eyeW > 0 && g_rectsFor == 2 && !g_keepRenderSize && g_askW <= 0 && (g_renderW != 2 * g_eyeW || g_renderH != g_eyeH)) {
            if (resends < 5 && Now() - g_lastSettingsSent > 3.0) { ++resends; SendSettings("the game changed the render size"); }
        } else resends = 0;
    }
}

static DWORD WINAPI CommandThread(void*) {
    const std::wstring path = g_dir + L"vrlab_command.txt";
    DeleteFileW(path.c_str());
    long done = 0;
    double lastStat = Now();
    for (;;) {
        Sleep(100);
        if (FILE* f = _wfopen(path.c_str(), L"rb")) {
            fseek(f, 0, SEEK_END);
            const long sz = ftell(f);
            if (sz < done) done = 0;
            if (sz > done) {
                std::string s(size_t(sz - done), '\0');
                fseek(f, done, SEEK_SET);
                fread(&s[0], 1, s.size(), f);
                done = sz;
                size_t p = 0;
                while (p < s.size()) {
                    size_t e = s.find_first_of("\r\n;", p);
                    if (e == std::string::npos) e = s.size();
                    if (e > p) Command(s.substr(p, e - p));
                    p = e + 1;
                }
            }
            fclose(f);
        }
        const double now = Now();
        if (now - lastStat >= 5.0) {
            StatLines(now - lastStat);
            lastStat = now;
        }
    }
}

// ---------------------------------------------------------------- offline: the mod blocks the network (loopback allowed)
static volatile LONG c_netBlocked = 0;
static bool NameIsLocal(const char* n) { return n && (!_stricmp(n, "localhost") || !strncmp(n, "127.", 4) || !strcmp(n, "::1")); }
static void NetLog(const char* what, const char* name) {
    const LONG k = InterlockedIncrement(&c_netBlocked);
    if (k <= 30) Log("OFFLINE blocked %s %s (%ld so far)", what, name ? name : "", k);
}
static bool AddrIsLocal(const sockaddr* a) {
    if (!a) return true;
    if (a->sa_family == AF_INET) return (reinterpret_cast<const sockaddr_in*>(a)->sin_addr.s_net) == 127;
    if (a->sa_family == AF_INET6) { const IN6_ADDR& x = reinterpret_cast<const sockaddr_in6*>(a)->sin6_addr; static const IN6_ADDR lo = IN6ADDR_LOOPBACK_INIT; return !memcmp(&x, &lo, 16); }
    return true;
}
using FnGai = int(WSAAPI*)(PCSTR, PCSTR, const ADDRINFOA*, PADDRINFOA*);
using FnGaiW = int(WSAAPI*)(PCWSTR, PCWSTR, const ADDRINFOW*, PADDRINFOW*);
using FnGhbn = hostent*(WSAAPI*)(const char*);
using FnConnect = int(WSAAPI*)(SOCKET, const sockaddr*, int);
using FnWsaConnect = int(WSAAPI*)(SOCKET, const sockaddr*, int, LPWSABUF, LPWSABUF, LPQOS, LPQOS);
using FnWhConnect = void*(WINAPI*)(void*, LPCWSTR, WORD, DWORD);
static FnGai o_gai; static FnGaiW o_gaiw; static FnGhbn o_ghbn; static FnConnect o_connect; static FnWsaConnect o_wsaconnect; static FnWhConnect o_whconnect;
static int WSAAPI H_Gai(PCSTR n, PCSTR s, const ADDRINFOA* h, PADDRINFOA* r) { if (n && !NameIsLocal(n)) { NetLog("getaddrinfo", n); return WSAHOST_NOT_FOUND; } return o_gai(n, s, h, r); }
static int WSAAPI H_GaiW(PCWSTR n, PCWSTR s, const ADDRINFOW* h, PADDRINFOW* r) {
    if (n) { char a[256]; WideCharToMultiByte(CP_UTF8, 0, n, -1, a, 256, nullptr, nullptr); if (!NameIsLocal(a)) { NetLog("GetAddrInfoW", a); return WSAHOST_NOT_FOUND; } }
    return o_gaiw(n, s, h, r);
}
static hostent* WSAAPI H_Ghbn(const char* n) { if (!NameIsLocal(n)) { NetLog("gethostbyname", n); WSASetLastError(WSAHOST_NOT_FOUND); return nullptr; } return o_ghbn(n); }
static int WSAAPI H_Connect(SOCKET so, const sockaddr* a, int l) { if (!AddrIsLocal(a)) { NetLog("connect", ""); WSASetLastError(WSAECONNREFUSED); return SOCKET_ERROR; } return o_connect(so, a, l); }
static int WSAAPI H_WsaConnect(SOCKET so, const sockaddr* a, int l, LPWSABUF b, LPWSABUF c, LPQOS d, LPQOS e) { if (!AddrIsLocal(a)) { NetLog("WSAConnect", ""); WSASetLastError(WSAECONNREFUSED); return SOCKET_ERROR; } return o_wsaconnect(so, a, l, b, c, d, e); }
static void* WINAPI H_WhConnect(void* ses, LPCWSTR host, WORD port, DWORD r) {
    char a[256] = {}; if (host) WideCharToMultiByte(CP_UTF8, 0, host, -1, a, 256, nullptr, nullptr);
    if (!NameIsLocal(a)) { NetLog("WinHttpConnect", a); SetLastError(12029); return nullptr; }
    return o_whconnect(ses, host, port, r);
}
static void HookExport(HMODULE m, const char* name, void* det, void** orig) {
    void* f = m ? reinterpret_cast<void*>(GetProcAddress(m, name)) : nullptr;
    MH_STATUS st = f ? MH_CreateHook(f, det, orig) : MH_ERROR_FUNCTION_NOT_FOUND;
    if (st == MH_OK) st = MH_EnableHook(f);
    Log("OFFLINE hook %s: %s", name, st == MH_OK ? "in place" : MH_StatusToString(st));
}
static HMODULE g_realWinhttpModule = nullptr;
static void BlockNetwork() {
    HMODULE ws = LoadLibraryW(L"ws2_32.dll");
    HookExport(ws, "getaddrinfo", H_Gai, reinterpret_cast<void**>(&o_gai));
    HookExport(ws, "GetAddrInfoW", H_GaiW, reinterpret_cast<void**>(&o_gaiw));
    HookExport(ws, "gethostbyname", H_Ghbn, reinterpret_cast<void**>(&o_ghbn));
    HookExport(ws, "connect", H_Connect, reinterpret_cast<void**>(&o_connect));
    HookExport(ws, "WSAConnect", H_WsaConnect, reinterpret_cast<void**>(&o_wsaconnect));
    HookExport(g_realWinhttpModule, "WinHttpConnect", H_WhConnect, reinterpret_cast<void**>(&o_whconnect));
}

// ---------------------------------------------------------------- start
template <class T> static bool Hook(int s, void* det, T* orig) {
    uint8_t* at = g_sigs[s].at;
    if (!at) { Log("hook %s NOT FOUND", g_sigs[s].name); return false; }
    MH_STATUS a = MH_CreateHook(at, det, reinterpret_cast<void**>(orig));
    MH_STATUS b = a == MH_OK ? MH_EnableHook(at) : a;
    Log("hook %s at exe+0x%llx: %s", g_sigs[s].name, (unsigned long long)(at - g_base), b == MH_OK ? "in place" : MH_StatusToString(b));
    return b == MH_OK;
}

static void LoadKnownRate() {
    std::wstring key = L"HeadsetHz_";
    for (const char* c = XrSystemName(); *c; ++c) key += (isalnum(static_cast<unsigned char>(*c)) ? wchar_t(*c) : L'_');
    g_hzKey = key;
    g_knownHz = IniInt(L"VR", g_hzKey.c_str(), 0);
    Log("PACE known full rate for this headset: %.0f Hz (ini %ls)", g_knownHz, g_hzKey.c_str());
}

// VR start: OpenXR instance first (eye size), then the session on the game's own queue once the game has made it.
static void StartVr() {
    if (!XrInit(g_dir.c_str(), g_ini.c_str())) {
        Log("VR DID NOT START: %s. The game runs flat.", XrError());
        VrFailNotice(XrError());
        return;
    }
    XrRecommended(&g_recW, &g_recH);
    int maxW = 0, maxH = 0;
    XrMaxEyeSize(&maxW, &maxH);
    int w = (g_recW * g_resolutionNow / 100) & ~1, h = (g_recH * g_resolutionNow / 100) & ~1;
    if (maxW > 0) w = std::min(w, maxW & ~1);
    if (maxH > 0) h = std::min(h, maxH & ~1);
    w = std::min(w, 8192);  // two eyes side by side must fit 16384
    h = std::min(h, 8192);
    g_eyeW = w;
    g_eyeH = h;
    LoadKnownRate();
    Log("VR eye size %dx%d (recommended %dx%d, Resolution %d%%), the game renders %dx%d", w, h, g_recW, g_recH, g_resolutionNow, 2 * w, h);
    ID3D12CommandQueue* q = nullptr;
    for (int i = 0; i < 1200 && !q; ++i) {  // up to 2 minutes for the game to make its device and queue (device +0x5ba298)
        uint8_t* dev = g_pDevice ? *g_pDevice : nullptr;
        ID3D12CommandQueue* cand = dev ? *reinterpret_cast<ID3D12CommandQueue**>(dev + 0x5ba298) : nullptr;
        bool direct = false;
        if (cand) {
            __try { direct = cand->GetDesc().Type == D3D12_COMMAND_LIST_TYPE_DIRECT; } __except (EXCEPTION_EXECUTE_HANDLER) { direct = false; }
        }
        if (direct) q = cand;
        else Sleep(100);
    }
    if (q && q != g_gameQueue.load()) Log("D3D the game's queue %p (first direct queue seen %p); GPU times follow the game's", q, g_gameQueue.load());
    if (q) g_gameQueue = q;
    if (!q) {
        Log("VR DID NOT START: the game's D3D12 queue was not found (device %p, queue seen %p)", g_pDevice ? *g_pDevice : nullptr, g_gameQueue.load());
        VrFailNotice("the game's graphics queue was not found");
        return;
    }
    ID3D12Device* dev = nullptr;
    if (SUCCEEDED(q->GetDevice(IID_PPV_ARGS(&dev)))) {
        LearnResourceVtables(dev);
        dev->Release();
    }
    if (!XrStartSession(q, w, h)) {
        Log("VR DID NOT START: %s. The game runs flat.", XrError());
        VrFailNotice(XrError());
        return;
    }
    ApplyPanels();
    g_vrStart = Now();
    g_limiter = 0;
    g_vr = true;
    g_settingsWanted = true;
    Log("VR started: runtime '%s', headset '%s', eyes %dx%d, flat panels on the %s layer", XrRuntimeName(), XrSystemName(), w, h, XrPictureSteady() ? "projection" : "quad");
}

// GPU crash record (build 266, Steve's RigA DEVICE_HUNG on build 265, 2026-12-20 19:24): D3D12 DRED auto breadcrumbs and page
// fault data, switched on before the game makes its device ([Fix] GpuCrashLog, default 1). When the game stops on a failed D3D12
// call (d3d_fatal), the removed reason, the unfinished command lists with the operations around the last one the GPU finished,
// and the page fault address are written to the log. Also logs the GPUs at start.
static int g_gpuCrashLog = 1;
static void EnableDred() {
    g_gpuCrashLog = IniInt(L"Fix", L"GpuCrashLog", 0);  // default 0: DRED on makes the game quit at start (RigB, build 266)
    if (!g_gpuCrashLog) { Log("GPUCRASH record off ([Fix] GpuCrashLog 0)"); return; }
    HMODULE d = LoadLibraryW(L"d3d12.dll");
    auto get = d ? reinterpret_cast<PFN_D3D12_GET_DEBUG_INTERFACE>(GetProcAddress(d, "D3D12GetDebugInterface")) : nullptr;
    ID3D12DeviceRemovedExtendedDataSettings1* s1 = nullptr;
    ID3D12DeviceRemovedExtendedDataSettings* s0 = nullptr;
    if (get && SUCCEEDED(get(__uuidof(ID3D12DeviceRemovedExtendedDataSettings1), reinterpret_cast<void**>(&s1))) && s1) {
        // 1 = breadcrumbs + page faults, 2 = + breadcrumb contexts, 3 = page faults only, 4 = breadcrumbs only
        const bool bc = g_gpuCrashLog != 3, pf = g_gpuCrashLog != 4, ctx = g_gpuCrashLog == 2;
        if (bc) s1->SetAutoBreadcrumbsEnablement(D3D12_DRED_ENABLEMENT_FORCED_ON);
        if (pf) s1->SetPageFaultEnablement(D3D12_DRED_ENABLEMENT_FORCED_ON);
        if (ctx) s1->SetBreadcrumbContextEnablement(D3D12_DRED_ENABLEMENT_FORCED_ON);
        s1->Release();
        Log("GPUCRASH record mode %d: DRED breadcrumbs %d, page faults %d, breadcrumb contexts %d", g_gpuCrashLog, bc, pf, ctx);
    } else if (get && SUCCEEDED(get(__uuidof(ID3D12DeviceRemovedExtendedDataSettings), reinterpret_cast<void**>(&s0))) && s0) {
        s0->SetAutoBreadcrumbsEnablement(D3D12_DRED_ENABLEMENT_FORCED_ON);
        s0->SetPageFaultEnablement(D3D12_DRED_ENABLEMENT_FORCED_ON);
        s0->Release();
        Log("GPUCRASH record on: DRED breadcrumbs and page faults");
    } else Log("GPUCRASH record: DRED settings not available, off");
}
static void LogAdapters() {
    IDXGIFactory1* f = nullptr;
    HMODULE dx = LoadLibraryW(L"dxgi.dll");
    using FnCf = HRESULT(WINAPI*)(REFIID, void**);
    auto cf = dx ? reinterpret_cast<FnCf>(GetProcAddress(dx, "CreateDXGIFactory1")) : nullptr;
    if (!cf || FAILED(cf(__uuidof(IDXGIFactory1), reinterpret_cast<void**>(&f))) || !f) return;
    IDXGIAdapter1* a = nullptr;
    for (UINT i = 0; f->EnumAdapters1(i, &a) != DXGI_ERROR_NOT_FOUND; ++i) {
        DXGI_ADAPTER_DESC1 d{};
        a->GetDesc1(&d);
        char name[128]; WideCharToMultiByte(CP_UTF8, 0, d.Description, -1, name, sizeof(name), nullptr, nullptr);
        Log("GPU adapter %u: %s, LUID %08lx%08lx, video memory %llu MB, flags %u", i, name, d.AdapterLuid.HighPart, d.AdapterLuid.LowPart, (unsigned long long)(d.DedicatedVideoMemory >> 20), d.Flags);
        a->Release();
    }
    f->Release();
}
static const char* DredOp(int op) {
    static const char* n[] = {"SetMarker", "BeginEvent", "EndEvent", "DrawInstanced", "DrawIndexedInstanced", "ExecuteIndirect", "Dispatch",
        "CopyBufferRegion", "CopyTextureRegion", "CopyResource", "CopyTiles", "ResolveSubresource", "ClearRenderTargetView", "ClearUnorderedAccessView",
        "ClearDepthStencilView", "ResourceBarrier", "ExecuteBundle", "Present", "ResolveQueryData", "BeginSubmission", "EndSubmission", "DecodeFrame",
        "ProcessFrames", "AtomicCopyBufferUint", "AtomicCopyBufferUint64", "ResolveSubresourceRegion", "WriteBufferImmediate", "DecodeFrame1",
        "SetProtectedResourceSession", "DecodeFrame2", "ProcessFrames1", "BuildRaytracingAccelerationStructure", "EmitRaytracingAccelerationStructurePostbuildInfo",
        "CopyRaytracingAccelerationStructure", "DispatchRays", "InitializeMetaCommand", "ExecuteMetaCommand", "EstimateMotion", "ResolveMotionVectorHeap",
        "SetPipelineState1", "InitializeExtensionCommand", "ExecuteExtensionCommand", "DispatchMesh", "EncodeFrame", "ResolveEncoderOutputMetadata"};
    return op >= 0 && op < int(sizeof(n) / sizeof(n[0])) ? n[op] : "?";
}
static void LogGpuCrash(uint32_t hrIn) {
    ID3D12Device* dev = g_gameDev;
    Log("GPUCRASH the game stopped on D3D12 error 0x%08x (device %p)", hrIn, dev);
    if (!dev) return;
    Log("GPUCRASH device removed reason 0x%08lx", (unsigned long)dev->GetDeviceRemovedReason());
    ID3D12DeviceRemovedExtendedData1* dred = nullptr;
    if (FAILED(dev->QueryInterface(__uuidof(ID3D12DeviceRemovedExtendedData1), reinterpret_cast<void**>(&dred))) || !dred) { Log("GPUCRASH no DRED data on this device"); return; }
    D3D12_DRED_AUTO_BREADCRUMBS_OUTPUT1 bc{};
    if (SUCCEEDED(dred->GetAutoBreadcrumbsOutput1(&bc))) {
        int lists = 0, done = 0, logged = 0;
        for (const D3D12_AUTO_BREADCRUMB_NODE1* n = bc.pHeadAutoBreadcrumbNode; n && lists < 4096; n = n->pNext, ++lists) {
            const UINT last = n->pLastBreadcrumbValue ? *n->pLastBreadcrumbValue : 0;
            if (last >= n->BreadcrumbCount) { ++done; continue; }
            if (logged >= 12) continue;
            ++logged;
            char ln[96] = "", qn[96] = "";
            if (n->pCommandListDebugNameW) WideCharToMultiByte(CP_UTF8, 0, n->pCommandListDebugNameW, -1, ln, sizeof(ln), nullptr, nullptr);
            else if (n->pCommandListDebugNameA) strncpy_s(ln, n->pCommandListDebugNameA, _TRUNCATE);
            if (n->pCommandQueueDebugNameW) WideCharToMultiByte(CP_UTF8, 0, n->pCommandQueueDebugNameW, -1, qn, sizeof(qn), nullptr, nullptr);
            else if (n->pCommandQueueDebugNameA) strncpy_s(qn, n->pCommandQueueDebugNameA, _TRUNCATE);
            Log("GPUCRASH unfinished list %p '%s' on queue %p '%s': finished %u of %u operations", n->pCommandList, ln, n->pCommandQueue, qn, last, n->BreadcrumbCount);
            std::string ops;
            const UINT a = last > 12 ? last - 12 : 0, b = std::min<UINT>(n->BreadcrumbCount, last + 6);
            for (UINT k = a; k < b; ++k) { char t[80]; sprintf_s(t, "%s%u:%s", k == last ? " >>" : " ", k, DredOp(int(n->pCommandHistory[k]))); ops += t; }
            Log("GPUCRASH   operations%s", ops.c_str());
            for (UINT c = 0; c < n->BreadcrumbContextsCount && c < 400; ++c) {
                const D3D12_DRED_BREADCRUMB_CONTEXT& x = n->pBreadcrumbContexts[c];
                if (x.BreadcrumbIndex + 12 < last || x.BreadcrumbIndex > last + 6 || !x.pContextString) continue;
                char t[200]; WideCharToMultiByte(CP_UTF8, 0, x.pContextString, -1, t, sizeof(t), nullptr, nullptr);
                Log("GPUCRASH   marker at %u: %s", x.BreadcrumbIndex, t);
            }
        }
        Log("GPUCRASH command lists recorded %d, finished %d, unfinished %d (first 12 logged)", lists, done, lists - done);
    } else Log("GPUCRASH breadcrumbs not available");
    D3D12_DRED_PAGE_FAULT_OUTPUT1 pf{};
    if (SUCCEEDED(dred->GetPageFaultAllocationOutput1(&pf))) {
        Log("GPUCRASH page fault address 0x%llx%s", (unsigned long long)pf.PageFaultVA, pf.PageFaultVA ? "" : " (none: not a page fault)");
        int k = 0;
        for (const D3D12_DRED_ALLOCATION_NODE1* a = pf.pHeadExistingAllocationNode; a && k < 8; a = a->pNext, ++k) {
            char t[96] = ""; if (a->ObjectNameW) WideCharToMultiByte(CP_UTF8, 0, a->ObjectNameW, -1, t, sizeof(t), nullptr, nullptr);
            Log("GPUCRASH   existing allocation at the address: type %d '%s'", int(a->AllocationType), t);
        }
        k = 0;
        for (const D3D12_DRED_ALLOCATION_NODE1* a = pf.pHeadRecentFreedAllocationNode; a && k < 8; a = a->pNext, ++k) {
            char t[96] = ""; if (a->ObjectNameW) WideCharToMultiByte(CP_UTF8, 0, a->ObjectNameW, -1, t, sizeof(t), nullptr, nullptr);
            Log("GPUCRASH   recently freed allocation at the address: type %d '%s'", int(a->AllocationType), t);
        }
    }
    dred->Release();
}
using FnD3dFatal = void(__fastcall*)(uint32_t);
static FnD3dFatal o_d3dFatal;
static volatile LONG g_gpuCrashLogged = 0;
static void __fastcall H_D3dFatal(uint32_t hr) {
    if (InterlockedExchange(&g_gpuCrashLogged, 1) == 0) {
        __try { LogGpuCrash(hr); } __except (EXCEPTION_EXECUTE_HANDLER) { Log("GPUCRASH reading the record faulted"); }
        __try { BcReport(); } __except (EXCEPTION_EXECUTE_HANDLER) { Log("GPUMARK reading the breadcrumbs faulted"); }
    }
    o_d3dFatal(hr);
}

static DWORD WINAPI StartThread(void*) {
    EnableDred();
    LogAdapters();
    auto* dos = reinterpret_cast<IMAGE_DOS_HEADER*>(g_base);
    auto* nt = reinterpret_cast<IMAGE_NT_HEADERS*>(g_base + dos->e_lfanew);
    IMAGE_SECTION_HEADER* sec = IMAGE_FIRST_SECTION(nt);
    for (int i = 0; i < nt->FileHeader.NumberOfSections; ++i)
        if (!memcmp(sec[i].Name, ".text", 5)) { g_textBeg = sec[i].VirtualAddress; g_textEnd = sec[i].VirtualAddress + sec[i].Misc.VirtualSize; }
    const double t0 = Now();
    int ok = 0;
    for (Sig& s : g_sigs) {
        int n = 0;
        uint8_t* m = Scan(s.pat, &n);
        if (n == 1) { s.at = m + s.adj; ++ok; }
        Log("signature %s: %d match%s%s", s.name, n, n == 1 ? "" : "es", n == 1 ? "" : " (NOT USED)");
    }
    Log("signatures: %d of %d match once (%.0f ms)", ok, int(S_COUNT), (Now() - t0) * 1000.0);
    if (g_sigs[S_CSS_VP].at) g_retCssVp = g_sigs[S_CSS_VP].at + 5;
    if (g_sigs[S_CSS_SINGLE].at) g_retCssSingle = g_sigs[S_CSS_SINGLE].at + 5;
    if (g_base && g_base[0x364d4f1] == 0xE8) g_retCssExtra = g_base + 0x364d4f1 + 5;  // static address (HOOK_MAP 4), checked by its call byte
    Log("CSPROBE extra view loop call at exe+0x364d4f1: %s", g_retCssExtra ? "found (call byte E8)" : "not found, not counted");
    if (uint8_t* l = g_sigs[S_LIMITER].at) {
        uint8_t* s = l + 6;
        g_pDevice = reinterpret_cast<uint8_t**>(Rip(s, 3, 7));
        g_pFpsLimit = reinterpret_cast<int32_t*>(Rip(s + 7, 2, 6));
        g_pCap60 = Rip(s + 13, 4, 8);
    }
    if (uint8_t* w = g_sigs[S_WNDPROC].at) g_pApp = reinterpret_cast<uint8_t**>(Rip(w + 20 + 22, 3, 7));
    if (uint8_t* m = g_sigs[S_VSPOLL].at) { g_pPendingSettings = Rip(m, 3, 7); g_pSettingsDirty = Rip(m + 7, 3, 7); }
    if (uint8_t* m = g_sigs[S_GRCALL].at) g_pRenderSystem = reinterpret_cast<uint8_t**>(Rip(m, 3, 7));
    if (uint8_t* m = g_sigs[S_PPOPT].at) g_pPpMask = reinterpret_cast<uint32_t*>(Rip(m, 2, 10));
    if (uint8_t* m = g_sigs[S_CULLMASK].at) g_cullMaskImm = reinterpret_cast<uint32_t*>(m + 1);
    if (uint8_t* m = g_sigs[S_FXBYTES].at) { g_pFxDirty = Rip(m, 2, 7); g_pFxAo = Rip(m + 7, 3, 7) - 2; }  // setne [dof]; AO is two bytes before
    if (uint8_t* m = g_sigs[S_VIEWMODES].at)
        for (int i = 0; i < 0x70; ++i) if (m[i] == 0x4C && m[i + 1] == 0x89 && m[i + 2] == 0x0D) g_pViewModes = reinterpret_cast<uint8_t**>(Rip(m + i, 3, 7));
    if (uint8_t* c = g_sigs[S_MVI].at) { uint8_t* setter = Rip(c, 1, 5); g_pMainViewIndex = reinterpret_cast<int32_t*>(setter + 6 + *reinterpret_cast<int32_t*>(setter + 2)); }
    auto off = [](const void* p) { return p ? (unsigned long long)(static_cast<const uint8_t*>(p) - g_base) : 0ull; };
    Log("globals: g_device +0x%llx, g_fps_limit +0x%llx, g_cap60_flag +0x%llx, g_app +0x%llx, settings request +0x%llx dirty +0x%llx, g_render_system +0x%llx, effect mask +0x%llx, "
        "view modes +0x%llx, main view index +0x%llx, effect bytes +0x%llx",
        off(g_pDevice), off(g_pFpsLimit), off(g_pCap60), off(g_pApp), off(g_pPendingSettings), off(g_pSettingsDirty), off(g_pRenderSystem), off(g_pPpMask), off(g_pViewModes),
        off(g_pMainViewIndex), off(g_pFxAo));
    o_setRects = reinterpret_cast<FnSetRects>(g_sigs[S_SETRECTS].at);
    HookD3D();
    Hook(S_CSS, H_Css, &o_css);
    Hook(S_GVU, H_Gvu, &o_gvu);
    Hook(S_PRESENT, H_Present, &o_present);
    Hook(S_LIMITER, H_Limiter, &o_limiter);
    Hook(S_GMU, H_Gmu, &o_gmu);
    Hook(S_WNDPROC, H_Wndproc, &o_wndproc);
    Hook(S_MAINRECT, H_MainRect, &o_mainRect);
    Hook(S_FINAL, H_Final, &o_final);
    Hook(S_SCRATCH, H_ScratchFatal, &o_scratchFatal);
    Hook(S_SCRATCHRESET, H_ScratchReset, &o_scratchReset);
    Hook(S_D3DFATAL, H_D3dFatal, &o_d3dFatal);
    BcInstall();
    SetEffectViewTables(std::clamp(IniInt(L"Fix", L"EffectViewTables", 7), 0, 15));  // before any save loads (F2)
    if (IniInt(L"Lab", L"ScanProbes", 0)) {  // build 269 probes, lab only (the parts-submit hook was under three crashes, see RE_NOTES)
        Hook(S_FWDSORT, H_FwdSort, &o_fwdSort);
        Hook(S_ITEMADD, H_ItemAdd, &o_itemAdd);
        Hook(S_PARTSUB, H_PartSub, &o_partSub);
    }
    // S_VISWALK is not hooked: build 269 with it (even passing through) crashed in exe+0x1c9ad70 three times; cause not found
    // Hook(S_SEENUPD, H_SeenUpd, &o_seenUpd);  // not installed: build 269 crashed in exe+0x1c9ad70 under it at the first load (cause not found)
    MkInstall();
    Hook(S_MENURENDER, H_MenuRender, &o_menuRender);  // lab probe only (heldrectsui), passes through otherwise
    g_introMode = std::clamp(IniInt(L"VR", L"SkipIntroLogos", 1), 0, 2);
    Log("INTRO start-up logos mode %d (%s)", g_introMode, g_introMode == 2 ? "skip all" : g_introMode == 1 ? "shown, A skips one" : "as the game does");
    if (g_introMode == 2) Hook(S_INTROLOGO, H_IntroState, &o_introState);
    else if (g_introMode == 1) Hook(S_INTROTICK, H_IntroTick, &o_introTick);
    {  // build 156: streaming budget probe, and the lab streaming values from the first load on
        g_streamPoke = IniInt(L"Lab", L"StreamMb", 0);
        const int lv = IniInt(L"Lab", L"StreamLevel100", 9900);
        g_texBiasPoke = lv / 100.0f;
        if (g_sigs[S_STREAMBUDGET].at && g_sigs[S_STREAMBUDGET].at[0x9c] == 0x8B && *reinterpret_cast<uint32_t*>(g_sigs[S_STREAMBUDGET].at + 0x9e) == 0x5ba694)
            Hook(S_STREAMBUDGET, H_StreamBudget, &o_streamBudget);
        else Log("hook stream_budget: not found or its +0x5ba694 read moved, not hooked");
        if (g_streamPoke || lv != 9900) Log("TEXTURES lab streaming: memory %d MB (0 = game's), level %.2f (99 = game's)", g_streamPoke, g_texBiasPoke);
    }
    XrSetScreenCrop(IniInt(L"VR", L"ScreenCrop169", 1));
    XrSetPauseWorld(IniInt(L"VR", L"PauseWorld", 0));
    XrSetPanelEdgeMask(IniInt(L"VR", L"PanelEdgeMask", 0));
    g_lensOff = IniInt(L"Fix", L"LensDistortionOff", 1);
    g_vignetteOff = std::clamp(IniInt(L"Fix", L"VignetteOff", 1), 0, 2);
    g_fxExtraOff = uint32_t(IniInt(L"Lab", L"EffectMaskExtraOff", 0));
    if (IniInt(L"Fix", L"RainBothEyes", 1)) SetRainBoth(true);
    g_csSmooth = IniInt(L"Fix", L"CutsceneCameraSmooth", 1);
    g_riderSmooth = std::clamp(IniInt(L"Fix", L"RiderSmooth", 1), 0, 2);
    if (g_sigs[S_GETPLAYER].at) g_getPlayer = reinterpret_cast<FnGetPlayer>(g_sigs[S_GETPLAYER].at);
    Log("FIX rider smoothing %d ([Fix] RiderSmooth; local player %s)", g_riderSmooth, g_getPlayer ? "found" : "NOT FOUND");
    if (int sc = IniInt(L"Fix", L"SequenceCarrySmooth", 1)) SeqSmoothSet(sc);
    else Log("FIX sequence carry smoothing 0 ([Fix] SequenceCarrySmooth=0 in the ini)");
    if (int sa = IniInt(L"Fix", L"SequenceCarryAttached", 1)) SeqAttachSet(sa);
    else Log("FIX sequence carry attached 0 ([Fix] SequenceCarryAttached=0 in the ini)");
    g_saCamSkip = IniInt(L"Fix", L"SequenceCarryAttachedSkipCamera", 1) ? 1 : 0;
    g_saRigid = IniInt(L"Fix", L"SequenceCarryAttachedRigid", 1) ? 1 : 0;
    Log("FIX sequence carry attached rigid %d ([Fix] SequenceCarryAttachedRigid)", g_saRigid);
    g_saLoose = IniInt(L"Fix", L"SequenceCarryLoose", 1) ? 1 : 0;
    g_caRide = IniInt(L"Fix", L"CutsceneSmoothInRides", 1) ? 1 : 0;
    Log("FIX sequence carry loose %d ([Fix] SequenceCarryLoose), cutscene smoothing in rides %d ([Fix] CutsceneSmoothInRides)", g_saLoose, g_caRide);
    if (int ca = IniInt(L"Fix", L"CutsceneSmoothAll", 1)) CaSet(ca); else Log("FIX cutscene smoothing of everything 0 ([Fix] CutsceneSmoothAll)");
    Log("FIX sequence carry attached, camera entities skipped %d ([Fix] SequenceCarryAttachedSkipCamera)", g_saCamSkip);
    if (IniInt(L"Fix", L"EntityUpdatesEveryFrame", 0)) SetEntityEveryFrame(true);
    else Log("FIX entity updates at their own interval ([Fix] EntityUpdatesEveryFrame=0)");
    if (IniInt(L"Fix", L"LightHistoryBothEyes", 1)) SetLightHistoryBoth(true);
    if (IniInt(L"Fix", L"FaceBothEyes", 0)) SetFaceFix(true);
    if (IniInt(L"Fix", L"ForwardCopyBothEyes", 1)) SetForwardCopyBoth(true);
    if (int mo = IniInt(L"Lab", L"MainOnlyGates", 0)) SetMainOnlyGates(mo);
    if (IniInt(L"Fix", L"ChiralBothViews", 1)) SetChiralBoth(true);  // BTs in both eyes (build 284, proven on RigB with Steve's BT save)
    g_pivotPitch = std::clamp(IniInt(L"Fix", L"PivotPitch", 2), 0, 2);  // build 290, GitHub issue 1
    g_mirrorMono = IniInt(L"Fix", L"MirrorMono", 2);  // 286: 1 = sink mirror flat in both eyes; 289: 2 = MirrorStereo default (3D, reflection per eye; proven on RigB with Steve's save)
    if (int ts = IniInt(L"Lab", L"TagSites", 0)) SetTagSites(ts);
    const bool probes = IniInt(L"Lab", L"Probes", 0) != 0;  // lab hooks (viewport, scissor, batch, shaft stubs): off in normal play
    if (probes || IniInt(L"Fix", L"LightShaftsOff", 1) == 0) { InstallShaftStub(); InstallShaft2(); }
    if (g_dumpShaders) Hook(S_FULLRECT, H_FullRect, &o_fullRect);
    g_shaft2 = IniInt(L"Fix", L"LightShaftsPerEye", 0);
    g_shaftFix = IniInt(L"Fix", L"LightShaftsOrigin", 0);
    if (IniInt(L"Fix", L"LightShaftsOff", 1)) SetLightShaftsOff(true);  // Steve 2026-11-26: off (one eye got them in the wrong place)  // off: no effect on the face on RigB (2026-11-23)
    g_cloudFix = IniInt(L"Fix", L"CloudSharpening", 0);
    if (g_cloudFix == 3) g_cloudFix = 0;  // the menu row now means full resolution clouds; mode 3 is lab-only (lab cloudfix 3)
    SetCloudFullRes(IniInt(L"Fix", L"CloudFullRes", 0) != 0);
    g_dlssMvFix = IniInt(L"Fix", L"DlssMotionFix", 1);
    g_dlssPerEye = g_iniDlssPerEye = IniInt(L"Fix", L"DlssPerEye", 0);
    g_dlssOddWidth = IniInt(L"Fix", L"DlssOddWidth", 1);  // 289: [Fix] default on (per-eye DLSS with an odd render width, Steve's Pimax; proven on RigB at 1101 px)
    g_stereoMode = IniInt(L"VR", L"StereoMode", 0) ? 1 : 0;
    g_showTestTab = IniInt(L"VR", L"ShowTestTab", 0) ? 1 : 0;  // build 245: FIXES and TEST tabs for headset testing only
    if (g_menuTab >= TabCount()) g_menuTab = 0;
    g_rbMvChoice = std::clamp(IniInt(L"Test", L"RebuiltDlssVectors", 0), 0, 2);
    XrSetPictureMode(std::clamp(IniInt(L"VR", L"Picture", 0), 0, 2));  // (the old key CloudsPerEye may still hold 3 from build 32; ignored)  // 3: the game's cloud reuse per eye (2026-11-27)
    g_cloudCs = IniInt(L"Fix", L"CloudMarchPerEye", 1);
    g_inscatterFix = IniInt(L"Fix", L"SkyInscatterPerEye", 1);
    if (IniInt(L"Fix", L"CloudsEarly", 1)) SetCloudsEarly(true);
    if (IniInt(L"Fix", L"TileListsOff", 0)) SetTileListsOff(true);
    g_centredViews = IniInt(L"VR", L"CentredViews", 1) ? 1 : 0;
    XrSetSymmetricView(g_centredViews != 0);
    XrSetWaitForGame(IniInt(L"VR", L"HeadsetWaitsForGame", 1) != 0);
    g_hposFix = IniInt(L"Fix", L"ViewPositionOffset", 0);  // off: no effect on the ground patches (2026-11-27)
    Hook(S_VIEWCONST, H_ViewConst, &o_viewConst);
    g_vpSizeFix = IniInt(L"Fix", L"ViewportSize", 1);
    Hook(S_VIEWCB, H_ViewCb, &o_viewCb);
    Hook(S_INSCB, H_InsCb, &o_insCb);
    for (auto& l : g_tileLocks) InitializeSRWLock(&l);
    g_tileLock = IniInt(L"Fix", L"TileLock", 1);
    Hook(S_TILEVIS, H_TileVis, &o_tileVis);
    g_idxVp = IniInt(L"Fix", L"TileIndexPerEye", 1);  // on by default from build 81 (Steve, 2026-12-01)
    InstallIdxVp();
    g_volClear = IniInt(L"Fix", L"VolumeLightPerEye", 0);  // lab only: the clear covers the bound viewport only (exe+0x199e770 clears context +0x500), so not needed
    InstallVolClear();
    InstallSunProbe();
    InstallSpotProbe();
    InstallLightEye();
    InstallFwdProbe();
    InstallSaveAccount();
    g_halfDepthRect = IniInt(L"Fix", L"MistPerEye", 1);  // on by default from build 111 (Steve's waterfall, 2026-12-01)
    InstallHalfDepthRect();
    InstallLightSamplingFix();
    InstallMeshProbe();
    if (uint8_t* at = g_sigs[S_FORCESUBJ].at) g_camIface = reinterpret_cast<uint8_t**>(Rip(at, 3, 7));
    if (uint8_t* at = g_sigs[S_GAMESTATE2].at) g_gameState = reinterpret_cast<uint8_t**>(Rip(at, 3, 7));
    Hook(S_SUBJCHECK, H_SubjCheck, &o_subjCheck);
    g_fpHudEvent = IniInt(L"Fix", L"FirstPersonHud", 0);  // off: skipping event 2 did not bring the HUD back (RigB 2026-11-30)
    Hook(S_CAMEVENT, H_CamEvent, &o_camEvent);
    Log("FP camera interface global %p (exe+0x%llx); view at start: %s, world scale %d%%", g_camIface,
        g_camIface ? (unsigned long long)(reinterpret_cast<uint8_t*>(g_camIface) - g_base) : 0ull, g_set.view ? "first person" : "third person", g_set.worldScale);
    if (g_set.view == 1) ApplyFirstPerson(true, "saved setting");
    g_cloudDetail = std::clamp(IniInt(L"VR", L"CloudDetail", 0), 0, 3);
    if (g_cloudFullRes && !IniInt(L"VR", L"CloudDetail", 0)) g_cloudDetail = 1;  // sky haze at twice the size with full clouds (build 49)
    g_cloudReprojForm = IniInt(L"Fix", L"CloudReprojForm", 1);
    if (uint8_t* at = g_sigs[S_CLOUDREPROJ].at) {
        if (at[0] == 0xFF && at[1] == 0x90) { memcpy(&g_cloudReprojSlot, at + 2, 4); RedirectCall(at, 6, reinterpret_cast<void*>(&CloudReprojStub), "cloud reprojection matrix"); }
    }
    if (uint8_t* at = g_sigs[S_RTDESC].at) {
        if (at[0] == 0xE8) { g_rtDescFn = Rip(at, 1, 5); RedirectCall(at, 5, reinterpret_cast<void*>(&RtDescStub), "cloud texture sizes"); }
    }  // on: the left eye no longer shows last frame's clouds (2026-11-26)
    g_occlusionOffWanted = IniInt(L"Fix", L"OcclusionOffInStereo", 1);
    if (uint8_t* m = g_sigs[S_OCCLUSION].at) {
        uint8_t* b = Rip(m, 2, 7);
        DWORD old;
        if (*b <= 1 && VirtualProtect(b, 1, PAGE_READWRITE, &old)) { g_pOcclusionOn = b; Log("FIX occlusion switch at exe+0x%llx = %u", (unsigned long long)(b - g_base), *b); }
    }  // on: sky difference 51.6 % -> 0.04 % on RigB (2026-11-23)
    if (uint8_t* m = g_sigs[S_LCGATE].at) { g_pLcCompute = Rip(m, 3, 7); Log("FACE light compose compute byte %u", *g_pLcCompute); }
    if (uint8_t* d = g_sigs[S_CLOUDDISPATCH].at) {
        g_retCloudDispatch = d + 5;
        uint8_t* target = Rip(d, 1, 5);
        MH_STATUS a = MH_CreateHook(target, reinterpret_cast<void*>(&H_EngineDispatch), reinterpret_cast<void**>(&o_engineDispatch));
        if (a == MH_OK) a = MH_EnableHook(target);
        Log("hook engine dispatch at exe+0x%llx: %s", (unsigned long long)(target - g_base), a == MH_OK ? "in place" : MH_StatusToString(a));
        if (a == MH_OK) Hook(S_CLOUDCS, H_CloudCs, &o_cloudCs);
        if (a == MH_OK && g_sigs[S_INSCATTERDISP].at) {
            g_retInscatterDispatch = g_sigs[S_INSCATTERDISP].at + 5;
            if (Rip(g_sigs[S_INSCATTERDISP].at, 1, 5) == target) Hook(S_INSCATTER, H_Inscatter, &o_inscatter);
            else Log("FIX sky inscatter: dispatch call goes elsewhere, not hooked");
        }
    }
    if (IniInt(L"Lab", L"Probes", 0)) {
    Hook(S_VPSET, H_VpSet, &o_vpSet);  // lab probes only ([Lab] Probes=1)
    Hook(S_SCISSOR, H_ScSet, &o_scSet);
    }
    if (uint8_t* c = IniInt(L"Lab", L"Probes", 0) ? g_sigs[S_BATCHCALL].at : nullptr) {
        g_retBatch = c + 5;
        g_retGeomVp = g_base + 0x1c65158;  // HOOK_MAP 15 vplog: the geometry pass's viewport call (lab only)
        uint8_t* t = Rip(c, 1, 5);
        MH_STATUS a = MH_CreateHook(t, reinterpret_cast<void*>(&H_Batch), reinterpret_cast<void**>(&o_batch));
        if (a == MH_OK) a = MH_EnableHook(t);
        Log("hook geometry batch draw at exe+0x%llx: %s", (unsigned long long)(t - g_base), a == MH_OK ? "in place" : MH_StatusToString(a));
    }
    if (g_sigs[S_CLOUDMARCH].at) g_retMarch = g_sigs[S_CLOUDMARCH].at + 5;
    if (g_sigs[S_CLOUDRESOLVE].at) g_retResolve = g_sigs[S_CLOUDRESOLVE].at + 5;
    if (g_sigs[S_CLOUDCOPY].at) g_retCopy = g_sigs[S_CLOUDCOPY].at + 5;
    if (uint8_t* c = g_sigs[S_CLOUDPIXRECT].at) {
        g_retPixRect = c + 5;
        uint8_t* c0 = c + 0x319;  // the mode 0 path's same call (HOOK_MAP 13.3: exe+0x1c59496 next to exe+0x1c5917d)
        if (c0[0] == 0xE8 && Rip(c0, 1, 5) == Rip(c, 1, 5)) g_retPixRect0 = c0 + 5;
        Log("FIX cloud pixel rectangle calls: found, mode 0 %s", g_retPixRect0 ? "found" : "not found");
    }
    if (g_retMarch && g_retResolve && g_retCopy && g_retPixRect) {
        Hook(S_CLOUDJOB, H_CloudJob, &o_cloudJob);
        Hook(S_CLOUDRENDER, H_CloudRender, &o_cloudRender);
        Hook(S_RECTDRAW, H_RectDraw, &o_rectDraw);
        Hook(S_PIX2VIEW, H_Pix2View, &o_pix2view);
    } else {
        Log("FIX clouds per view not available: a draw call was not found");
    }
    InstallInputHooks();
    CreateThread(nullptr, 0, CommandThread, nullptr, 0, nullptr);
    CreateThread(nullptr, 0, MenuThread, nullptr, 0, nullptr);
    StartVr();
    return 0;
}

static void RestoreWindowSettings() {
    const std::wstring cfg = g_dir + L"settings.cfg", bak = g_dir + L"settings.cfg.vrbak";
    if (GetFileAttributesW(bak.c_str()) == INVALID_FILE_ATTRIBUTES) {
        Log("GAMESET settings.cfg kept as settings.cfg.vrbak: %s", CopyFileW(cfg.c_str(), bak.c_str(), TRUE) ? "done" : "failed");
        return;
    }
    auto readLines = [](const std::wstring& path) {
        std::vector<std::string> lines;
        if (FILE* f = _wfopen(path.c_str(), L"rb")) {
            char buf[512];
            while (fgets(buf, sizeof(buf), f)) lines.emplace_back(buf);
            fclose(f);
        }
        return lines;
    };
    auto keyOf = [](const std::string& l) {
        const size_t a = l.find('"'), b = a == std::string::npos ? a : l.find('"', a + 1);
        return b == std::string::npos ? std::string() : l.substr(a + 1, b - a - 1);
    };
    static const char* const kOwn[] = {"rendering_width", "rendering_height", "window_mode", "window_left", "window_top", "window_right", "window_bottom"};
    std::vector<std::string> cur = readLines(cfg), old = readLines(bak);
    if (cur.empty() || old.empty()) {
        Log("GAMESET settings.cfg put back whole from settings.cfg.vrbak: %s", CopyFileW(bak.c_str(), cfg.c_str(), FALSE) ? "done" : "failed");
        return;
    }
    int changed = 0;
    for (std::string& l : cur) {
        const std::string k = keyOf(l);
        bool own = false;
        for (const char* o : kOwn) own |= k == o;
        if (!own) continue;
        for (const std::string& b : old)
            if (keyOf(b) == k && b != l) { l = b; ++changed; }
    }
    if (FILE* f = _wfopen(cfg.c_str(), L"wb")) {
        for (const std::string& l : cur) fputs(l.c_str(), f);
        fclose(f);
    }
    Log("GAMESET settings.cfg: render size and window lines put back from settings.cfg.vrbak (%d changed); the player's other settings kept", changed);
}

// HOOK_MAP 11: the render device's per-frame scratch block is 96 MB, sized by one constant (g_device_size_consts +8) that
// device_init reads once. Two views at the headset's field of view run out of it with the game's own settings. Raised here,
// in DllMain, before the game's main code (and its device) exists.
static void RaiseFrameScratch() {
    auto* dos = reinterpret_cast<IMAGE_DOS_HEADER*>(g_base);
    auto* nt = reinterpret_cast<IMAGE_NT_HEADERS*>(g_base + dos->e_lfanew);
    IMAGE_SECTION_HEADER* sec = IMAGE_FIRST_SECTION(nt);
    for (int i = 0; i < nt->FileHeader.NumberOfSections; ++i)
        if (!memcmp(sec[i].Name, ".text", 5)) { g_textBeg = sec[i].VirtualAddress; g_textEnd = sec[i].VirtualAddress + sec[i].Misc.VirtualSize; }
    const int mb = std::clamp(IniInt(L"VR", L"FrameScratchMB", 384), 96, 1536);
    int n = 0;
    uint8_t* m = Scan("C5 FA 6F 05 ?? ?? ?? ?? C5 FA 6F 15 ?? ?? ?? ?? C5 FA 7F 84 24 E0 02 00 00 C5 FA 6F 05 ?? ?? ?? ?? C5 FA 7F 84 24 10 03 00 00 C7 84 24 F0 02 00 00 00 00 00 02", &n);
    if (n != 1) { Log("SCRATCH device_init_sizes: %d matches, frame scratch left at the game's size", n); return; }
    uint32_t* size = reinterpret_cast<uint32_t*>(Rip(m, 4, 8) + 8);
    const uint32_t old = *size;
    if (old != 0x6000000) { Log("SCRATCH frame scratch constant is %#x, not the expected 0x6000000: left alone", old); return; }
    DWORD prot;
    if (!VirtualProtect(size, 4, PAGE_READWRITE, &prot)) { Log("SCRATCH could not unprotect the constant (%lu)", GetLastError()); return; }
    *size = uint32_t(mb) << 20;
    VirtualProtect(size, 4, prot, &prot);
    Log("SCRATCH frame scratch block %u MB -> %d MB (constant at exe+0x%llx)", old >> 20, mb, (unsigned long long)(reinterpret_cast<uint8_t*>(size) - g_base));
}

// Build 265 (Steve's RigA crash, 2026-12-20, build 253): the device's per-frame upload pool kind 0 is 124 MB (0x7c00000), set as an
// immediate in the device constructor (exe+0x199a6bf, mov [rdi+0x5c]) and again in device_init (exe+0x19a5468, a stack copy that is
// then written over device +0x48..+0x67). With two views at a heavy spot it filled up and the game stopped itself. Both immediates
// are raised here, in memory, before the device exists. [VR] UploadPoolMB (default 256, 124 = the game's size).
static void RaiseUploadPool() {
    int mb = std::clamp(IniInt(L"VR", L"UploadPoolMB", 256), 124, 1024);
    const int test = IniInt(L"Lab", L"UploadPoolTestMB", 0);   // lab only: a smaller pool to force the overflow on purpose
    if (test >= 16 && test <= 1024) mb = test;
    if (mb == 124) { Log("UPLOAD upload pool kind 0 left at the game's 124 MB (UploadPoolMB 124)"); return; }
    struct { const char* sig; int at; const char* what; } sites[2] = {
        { "C7 47 5C 00 00 C0 07 C7 47 60 00 00 00 02", 3, "device constructor" },
        { "C7 84 24 F4 02 00 00 00 00 C0 07", 7, "device_init" } };
    for (auto& st : sites) {
        int n = 0;
        uint8_t* m = Scan(st.sig, &n);
        if (n != 1) { Log("UPLOAD %s: %d matches, left alone", st.what, n); continue; }
        uint32_t* imm = reinterpret_cast<uint32_t*>(m + st.at);
        DWORD prot;
        if (*imm != 0x7c00000 || !VirtualProtect(imm, 4, PAGE_EXECUTE_READWRITE, &prot)) { Log("UPLOAD %s: unexpected value or protect failed, left alone", st.what); continue; }
        *imm = uint32_t(mb) << 20;
        VirtualProtect(imm, 4, prot, &prot);
        FlushInstructionCache(GetCurrentProcess(), imm, 4);
        Log("UPLOAD upload pool kind 0: 124 MB -> %d MB in %s (exe+0x%llx)", mb, st.what, (unsigned long long)(reinterpret_cast<uint8_t*>(imm) - g_base));
    }
}

BOOL WINAPI DllMain(HINSTANCE inst, DWORD why, LPVOID) {
    if (why != DLL_PROCESS_ATTACH) return TRUE;
    DisableThreadLibraryCalls(inst);
    wchar_t path[MAX_PATH];
    GetModuleFileNameW(inst, path, MAX_PATH);
    g_dir = path;
    g_dir.resize(g_dir.find_last_of(L'\\') + 1);
    // Chain-load a renamed winhttp_chain.dll from the game folder when present (another mod's proxy), else the system one.
    HMODULE real = LoadLibraryExW((g_dir + L"winhttp_chain.dll").c_str(), nullptr, LOAD_WITH_ALTERED_SEARCH_PATH);
    const bool chained = real != nullptr;
    if (!real) {
        wchar_t sys[MAX_PATH];
        GetSystemDirectoryW(sys, MAX_PATH);
        real = LoadLibraryExW((std::wstring(sys) + L"\\winhttp.dll").c_str(), nullptr, LOAD_WITH_ALTERED_SEARCH_PATH);
    }
    if (real) for (size_t i = 0; i < sizeof(kNames) / sizeof(kNames[0]); ++i) g_realWinhttp[i] = GetProcAddress(real, kNames[i]);

    wchar_t exe[MAX_PATH];
    GetModuleFileNameW(nullptr, exe, MAX_PATH);
    const wchar_t* exeName = wcsrchr(exe, L'\\');
    if (!exeName || _wcsicmp(exeName + 1, L"ds.exe") != 0) return TRUE;

    QueryPerformanceFrequency(&g_qpf);
    InitializeCriticalSection(&g_logCs);
    g_log = _wfopen((g_dir + L"DeathStrandingVR.log").c_str(), L"w");
    g_ini = g_dir + L"DeathStrandingVR.ini";
    g_base = reinterpret_cast<uint8_t*>(GetModuleHandleW(nullptr));
    g_realWinhttpModule = real;
    LoadSettings();
    SaveSettings();  // writes the defaults on a first run
    g_forceShadow = IniInt(L"Force", L"ShadowSize", -1);
    g_forceLod = IniInt(L"Force", L"ModelDetail", -1);
    g_hiResTex = IniInt(L"Fix", L"HighResTextures", 1) ? 1 : 0;  // on by default from build 155 (Steve, 2026-12-04)
    g_keepRenderSize = IniInt(L"Lab", L"KeepRenderSize", 0);
    g_vrEyes = IniInt(L"Lab", L"Eyes", 1);
    g_maskOff = IniInt(L"Lab", L"EffectMask", 1);
    g_noSettings = IniInt(L"Lab", L"NoSettings", 0);
    MH_Initialize();
    BlockNetwork();
    InstallSaveAccountEarly();
    Log("DeathStrandingVR %s (build %d) loaded, real winhttp %p (%s)", MOD_VERSION, BUILD_NUMBER, real, chained ? "winhttp_chain.dll" : "system");
    Log("SETTINGS resolution %d%%, HUD %d size %d left %d up %d distance %d, menu size %d left %d up %d distance %d, menu key %#x, known headset rate %.0f Hz, force shadows %d detail %d, keep render size %d, lab eyes %d mask %d no settings %d",
        g_set.resolution, g_set.hudMode, g_set.hudSize, g_set.hudX, g_set.hudY, g_set.hudDist, g_set.menuSize, g_set.menuX, g_set.menuY, g_set.menuDist, g_set.menuKey, g_knownHz,
        g_forceShadow, g_forceLod, g_keepRenderSize, int(g_vrEyes), int(g_maskOff), g_noSettings);
    CameraSwayOff();
    RaiseFrameScratch();
    RaiseUploadPool();
    // The game saves the render size and window mode the mod asks for into settings.cfg, and a later start in fullscreen at that
    // size quits at once (RigB 2026-11-20). The player's own file is kept once as settings.cfg.vrbak; at every start only the size
    // and window lines are put back from it, before the game reads the file, so the player's other graphics choices stay.
    {  // the player's game settings in the log (rig comparison: Steve's ground differs per eye, RigB's does not)
        FILE* f = _wfopen((g_dir + L"settings.cfg").c_str(), L"rb");
        if (f) {
            char line[256]; std::string all;
            while (fgets(line, sizeof(line), f)) { std::string l(line); while (!l.empty() && (l.back() == 10 || l.back() == 13)) l.pop_back(); all += " " + l; }
            fclose(f);
            Log("GAMECFG%s", all.c_str());
        }
    }
    RestoreWindowSettings();
    if (HANDLE t = CreateThread(nullptr, 0, StartThread, nullptr, 0, nullptr)) CloseHandle(t);
    return TRUE;
}
