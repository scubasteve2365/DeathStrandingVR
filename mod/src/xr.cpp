// Death Stranding VR. Copyright (c) 2026 scubasteve2365. MIT licence.
//
// OpenXR on the game's own D3D12 device and direct queue. Ported from Rift Apart VR's xr.cpp and picture.inc (same author,
// MIT) and reshaped so the game never waits for the headset (STANDARDS.md "Phase 1", TECHNIQUES.md "Never block the game on
// the headset"):
//  - Present thread (the game's): XrSubmitFrame copies the finished frame's two eye halves and its UI picture into one of
//    kSlots slots with a small compute pass on the game's queue. A slot the XR thread still uses is skipped and counted.
//  - XR thread (the mod's, highest priority): xrWaitFrame, xrBeginFrame, copies the newest finished slot into the runtime's
//    swapchains, adds the HUD and menu panels, xrEndFrame. With no new slot it sends the last one again.
//  - Game thread: XrLocate reads the newest head pose once per tick; its serial travels with the frame to the slot.
#include <windows.h>
#include <d3d12.h>
#include <d3dcompiler.h>
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <mutex>
#include <string>
#include <vector>
#define XR_NO_PROTOTYPES
#define XR_USE_PLATFORM_WIN32
#define XR_USE_GRAPHICS_API_D3D12
#include <openxr/openxr.h>
#include <openxr/openxr_platform.h>
#include "xr.h"
#include <wincodec.h>

extern void Log(_In_z_ _Printf_format_string_ const char* fmt, ...);

static PFN_xrGetInstanceProcAddr g_gipa;
static XrInstance g_inst = XR_NULL_HANDLE;
static XrSystemId g_sys = 0;
static XrSession g_sess = XR_NULL_HANDLE;
static XrSpace g_baseSpace = XR_NULL_HANDLE;           // the runtime's seated space as it is
static std::atomic<uint64_t> g_spaceBits{0};            // the recentered seated space (XrSpace handle)
static XrSpace CurSpace() { return reinterpret_cast<XrSpace>(g_spaceBits.load()); }
static XrSwapchain g_chain[2];
static std::vector<XrSwapchainImageD3D12KHR> g_images[2];
static int g_eyeW, g_eyeH;
static uint32_t g_recW, g_recH, g_maxW, g_maxH;
static char g_runtimeName[128], g_systemName[256], g_err[256];
static bool g_runtimeVd;
static std::atomic<XrTime> g_predicted{0};
static std::atomic<int> g_state{XR_SESSION_STATE_UNKNOWN};
static std::atomic<int64_t> g_periodNs{0};
static std::atomic<bool> g_running{false};
static int64_t g_format;

const char* XrError() { return g_err; }
const char* XrRuntimeName() { return g_runtimeName; }
const char* XrSystemName() { return g_systemName; }
bool XrRunning() { return g_running.load(); }
int XrState() { return g_state.load(); }
int64_t XrLastPredicted() { return g_predicted.load(); }
int64_t XrPeriodNs() { return g_periodNs.load(); }
void XrRecommended(int* w, int* h) { *w = static_cast<int>(g_recW); *h = static_cast<int>(g_recH); }
void XrMaxEyeSize(int* w, int* h) { *w = static_cast<int>(g_maxW); *h = static_cast<int>(g_maxH); }
// Steve's rule (2026-11-08): Virtual Desktop = projection (Steady), every other runtime = quad (Panel). Phase 1: Auto only.
static bool g_picFailed;
static std::atomic<bool> g_forceSteady{false};
static std::atomic<int> g_pictureMode{0};  // menu "Picture": 0 Auto (by runtime), 1 Steady (projection), 2 Panel (quad)
void XrPictureForceSteady(bool on) { g_forceSteady = on; Log("PICTURE lab: projection layer forced %d", on ? 1 : 0); }
void XrSetPictureMode(int m) {
    g_pictureMode = m;
    Log("PICTURE %s: flat panels on the %s layer", m == 1 ? "Steady" : m == 2 ? "Panel" : "Auto",
        (m == 1 || (m == 0 && g_runtimeVd)) ? "projection" : "quad");
}
int XrPictureMode() { return g_pictureMode.load(); }
bool XrPictureSteady() {
    const int m = g_pictureMode.load();
    const bool steady = m == 1 || (m == 0 && (g_runtimeVd || g_forceSteady.load()));
    return steady && !g_picFailed;
}

#define XRFN(name) static PFN_##name p_##name;
XRFN(xrCreateInstance)
XRFN(xrGetSystem)
XRFN(xrGetSystemProperties)
XRFN(xrGetInstanceProperties)
XRFN(xrEnumerateViewConfigurationViews)
XRFN(xrEnumerateEnvironmentBlendModes)
XRFN(xrCreateSession)
XRFN(xrCreateReferenceSpace)
XRFN(xrPollEvent)
XRFN(xrBeginSession)
XRFN(xrEndSession)
XRFN(xrWaitFrame)
XRFN(xrBeginFrame)
XRFN(xrEndFrame)
XRFN(xrLocateViews)
XRFN(xrEnumerateSwapchainFormats)
XRFN(xrCreateSwapchain)
XRFN(xrEnumerateSwapchainImages)
XRFN(xrAcquireSwapchainImage)
XRFN(xrWaitSwapchainImage)
XRFN(xrReleaseSwapchainImage)
XRFN(xrGetD3D12GraphicsRequirementsKHR)

template <class T>
static bool Fn(const char* name, T& out) {
    PFN_xrVoidFunction f = nullptr;
    const XrResult r = g_gipa(g_inst, name, &f);
    out = reinterpret_cast<T>(f);
    if (XR_FAILED(r) || !f) {
        Log("XR no function %s: %d", name, static_cast<int>(r));
        return false;
    }
    return true;
}

static uint64_t NowUs() {
    static LARGE_INTEGER f = [] { LARGE_INTEGER x; QueryPerformanceFrequency(&x); return x; }();
    LARGE_INTEGER c;
    QueryPerformanceCounter(&c);
    return static_cast<uint64_t>(c.QuadPart * 1000000 / f.QuadPart);
}

// ---- start logging (TECHNIQUES.md "OpenXR start failures": the logging part is Phase 1) ----
static std::string JsonString(const std::string& text, const char* key) {
    const std::string k = std::string("\"") + key + "\"";
    size_t i = text.find(k);
    if (i == std::string::npos) return {};
    i = text.find(':', i + k.size());
    if (i == std::string::npos) return {};
    i = text.find('"', i);
    if (i == std::string::npos) return {};
    const size_t e = text.find('"', i + 1);
    return e == std::string::npos ? std::string() : text.substr(i + 1, e - i - 1);
}
static std::string ReadSmall(const wchar_t* path) {
    std::string text;
    if (FILE* f = _wfopen(path, L"rb")) {
        char buf[4096];
        size_t n;
        while ((n = fread(buf, 1, sizeof(buf), f)) > 0 && text.size() < 65536) text.append(buf, n);
        fclose(f);
    }
    return text;
}
static void LogRuntimeAndLayers() {
    wchar_t rt[1024] = {};
    DWORD sz = sizeof(rt);
    if (RegGetValueW(HKEY_LOCAL_MACHINE, L"SOFTWARE\\Khronos\\OpenXR\\1", L"ActiveRuntime", RRF_RT_REG_SZ, nullptr, rt, &sz) == ERROR_SUCCESS) {
        const std::string text = ReadSmall(rt);
        char a[1024] = {};
        WideCharToMultiByte(CP_UTF8, 0, rt, -1, a, sizeof(a), nullptr, nullptr);
        Log("XR active runtime manifest %s (%s), library %s", a, text.empty() ? "MISSING" : "found", JsonString(text, "library_path").c_str());
    } else {
        Log("XR no active OpenXR runtime set in the registry");
    }
    char env[1024] = {};
    if (GetEnvironmentVariableA("XR_RUNTIME_JSON", env, sizeof(env))) Log("XR_RUNTIME_JSON %s", env);
    int count = 0;
    const struct { HKEY root; const char* name; } roots[] = {{HKEY_LOCAL_MACHINE, "HKLM"}, {HKEY_CURRENT_USER, "HKCU"}};
    for (const auto& r : roots) {
        HKEY key = nullptr;
        if (RegOpenKeyExW(r.root, L"SOFTWARE\\Khronos\\OpenXR\\1\\ApiLayers\\Implicit", 0, KEY_READ, &key) != ERROR_SUCCESS) continue;
        for (DWORD i = 0; i < 64; ++i) {
            wchar_t path[1024];
            DWORD pathLen = 1024, type = 0, value = 0, size = sizeof(value);
            if (RegEnumValueW(key, i, path, &pathLen, nullptr, &type, reinterpret_cast<BYTE*>(&value), &size) != ERROR_SUCCESS) break;
            ++count;
            const std::string text = ReadSmall(path);
            char pathA[1024] = {};
            WideCharToMultiByte(CP_UTF8, 0, path, -1, pathA, sizeof(pathA), nullptr, nullptr);
            Log("XR add-on %s %s: %s, library %s, manifest %s", r.name, JsonString(text, "name").c_str(), value != 0 ? "off in the registry" : text.empty() ? "manifest missing" : "on",
                JsonString(text, "library_path").c_str(), pathA);
        }
        RegCloseKey(key);
    }
    Log("XR add-ons listed by Windows: %d", count);
}

static void SetErr(const char* what, XrResult r) {
    snprintf(g_err, sizeof(g_err), "%s (OpenXR error %d)", what, static_cast<int>(r));
    Log("XR %s", g_err);
}

bool XrInit(const wchar_t* dir, const wchar_t* /*ini*/) {
    if (g_inst) return true;
    LogRuntimeAndLayers();
    const std::wstring path = std::wstring(dir) + L"openxr_loader.dll";
    HMODULE lib = LoadLibraryW(path.c_str());
    if (!lib) {
        snprintf(g_err, sizeof(g_err), "openxr_loader.dll is missing from the game folder (error %lu)", GetLastError());
        Log("XR %s", g_err);
        return false;
    }
    g_gipa = reinterpret_cast<PFN_xrGetInstanceProcAddr>(GetProcAddress(lib, "xrGetInstanceProcAddr"));
    if (!g_gipa || !Fn("xrCreateInstance", p_xrCreateInstance)) return false;
    XrInstanceCreateInfo ci{XR_TYPE_INSTANCE_CREATE_INFO};
    strcpy_s(ci.applicationInfo.applicationName, "DeathStrandingVR");
    strcpy_s(ci.applicationInfo.engineName, "Decima");
    ci.applicationInfo.apiVersion = XR_API_VERSION_1_0;
    const char* ext[] = {XR_KHR_D3D12_ENABLE_EXTENSION_NAME};
    ci.enabledExtensionCount = 1;
    ci.enabledExtensionNames = ext;
    XrResult r = p_xrCreateInstance(&ci, &g_inst);
    if (XR_FAILED(r)) {
        SetErr("could not start OpenXR: is SteamVR or Virtual Desktop running?", r);
        g_inst = XR_NULL_HANDLE;
        return false;
    }
    if (!Fn("xrGetSystem", p_xrGetSystem) || !Fn("xrGetSystemProperties", p_xrGetSystemProperties) || !Fn("xrEnumerateViewConfigurationViews", p_xrEnumerateViewConfigurationViews) ||
        !Fn("xrEnumerateEnvironmentBlendModes", p_xrEnumerateEnvironmentBlendModes) || !Fn("xrCreateSession", p_xrCreateSession) ||
        !Fn("xrCreateReferenceSpace", p_xrCreateReferenceSpace) || !Fn("xrPollEvent", p_xrPollEvent) || !Fn("xrBeginSession", p_xrBeginSession) ||
        !Fn("xrEndSession", p_xrEndSession) || !Fn("xrWaitFrame", p_xrWaitFrame) || !Fn("xrBeginFrame", p_xrBeginFrame) || !Fn("xrEndFrame", p_xrEndFrame) ||
        !Fn("xrLocateViews", p_xrLocateViews) || !Fn("xrEnumerateSwapchainFormats", p_xrEnumerateSwapchainFormats) || !Fn("xrCreateSwapchain", p_xrCreateSwapchain) ||
        !Fn("xrEnumerateSwapchainImages", p_xrEnumerateSwapchainImages) || !Fn("xrAcquireSwapchainImage", p_xrAcquireSwapchainImage) ||
        !Fn("xrWaitSwapchainImage", p_xrWaitSwapchainImage) || !Fn("xrReleaseSwapchainImage", p_xrReleaseSwapchainImage) ||
        !Fn("xrGetD3D12GraphicsRequirementsKHR", p_xrGetD3D12GraphicsRequirementsKHR)) {
        snprintf(g_err, sizeof(g_err), "the OpenXR runtime lacks D3D12 support");
        return false;
    }
    if (Fn("xrGetInstanceProperties", p_xrGetInstanceProperties)) {
        XrInstanceProperties ip{XR_TYPE_INSTANCE_PROPERTIES};
        if (XR_SUCCEEDED(p_xrGetInstanceProperties(g_inst, &ip))) {
            strncpy_s(g_runtimeName, ip.runtimeName, _TRUNCATE);
            g_runtimeVd = strstr(ip.runtimeName, "VirtualDesktop") != nullptr || strstr(ip.runtimeName, "Virtual Desktop") != nullptr;
            Log("XR runtime %s %u.%u.%u", ip.runtimeName, XR_VERSION_MAJOR(ip.runtimeVersion), XR_VERSION_MINOR(ip.runtimeVersion), XR_VERSION_PATCH(ip.runtimeVersion));
        }
    }
    XrSystemGetInfo si{XR_TYPE_SYSTEM_GET_INFO};
    si.formFactor = XR_FORM_FACTOR_HEAD_MOUNTED_DISPLAY;
    r = p_xrGetSystem(g_inst, &si, &g_sys);
    if (XR_FAILED(r)) {
        SetErr("no headset found: is it connected and on?", r);
        return false;
    }
    XrSystemProperties sp{XR_TYPE_SYSTEM_PROPERTIES};
    p_xrGetSystemProperties(g_inst, g_sys, &sp);
    strncpy_s(g_systemName, sp.systemName, _TRUNCATE);
    uint32_t n = 0;
    p_xrEnumerateViewConfigurationViews(g_inst, g_sys, XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO, 0, &n, nullptr);
    std::vector<XrViewConfigurationView> v(n, {XR_TYPE_VIEW_CONFIGURATION_VIEW});
    p_xrEnumerateViewConfigurationViews(g_inst, g_sys, XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO, n, &n, v.data());
    if (n < 2) {
        snprintf(g_err, sizeof(g_err), "the headset reports no stereo view");
        return false;
    }
    g_recW = v[0].recommendedImageRectWidth;
    g_recH = v[0].recommendedImageRectHeight;
    g_maxW = v[0].maxImageRectWidth;
    g_maxH = v[0].maxImageRectHeight;
    uint32_t nb = 0;
    XrEnvironmentBlendMode modes[8];
    p_xrEnumerateEnvironmentBlendModes(g_inst, g_sys, XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO, 8, &nb, modes);
    Log("XR headset '%s' vendor %u, recommended %ux%u per eye, max %ux%u, blend modes %u (first %d)", sp.systemName, sp.vendorId, g_recW, g_recH, g_maxW, g_maxH, nb, nb ? modes[0] : -1);
    Log("XR flat panels on the %s layer (Auto: runtime '%s')", g_runtimeVd ? "projection (Steady)" : "quad (Panel)", g_runtimeName);
    return true;
}

// ---- head pose, recenter ----
struct PoseRec {
    uint64_t serial;
    XrSpace space;
    XrView views[2];
};
static const int kPoses = 32;
static PoseRec g_poses[kPoses];
static uint64_t g_poseSerial;
static std::mutex g_poseLock;
static std::atomic<bool> g_fakeOn{false};
static float g_fake[6];
static volatile float g_fakeSwing = 0.0f;
static volatile float g_fakeHalfIpd = 0.032f;  // lab: half the fake head's eye distance (fakesep, metres for both eyes)
void XrFakeSep(float m) { g_fakeHalfIpd = m * 0.5f; Log("FAKE eye separation %.3f m", m); }  // lab: pitch swings by this many degrees, 2 s period (head motion test)
void XrFakeSwing(float deg) { g_fakeSwing = deg; }
void XrFakeHead(bool on, float yaw, float pitch, float roll, float x, float y, float z) {
    g_fake[0] = yaw; g_fake[1] = pitch; g_fake[2] = roll; g_fake[3] = x; g_fake[4] = y; g_fake[5] = z;
    g_fakeOn = on;
    Log("FAKE head %d yaw %.1f pitch %.1f roll %.1f pos %.3f %.3f %.3f", on ? 1 : 0, yaw, pitch, roll, x, y, z);
}
static XrQuaternionf QMul(const XrQuaternionf& a, const XrQuaternionf& b) {
    return {a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y, a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
            a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w, a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z};
}
static XrVector3f QRot(const XrQuaternionf& q, const XrVector3f& v) {
    const float tx = 2 * (q.y * v.z - q.z * v.y), ty = 2 * (q.z * v.x - q.x * v.z), tz = 2 * (q.x * v.y - q.y * v.x);
    return {v.x + q.w * tx + (q.y * tz - q.z * ty), v.y + q.w * ty + (q.z * tx - q.x * tz), v.z + q.w * tz + (q.x * ty - q.y * tx)};
}
static XrQuaternionf YawQ(float yaw) { return {0, sinf(yaw * 0.5f), 0, cosf(yaw * 0.5f)}; }
static float YawOf(const XrQuaternionf& q) {
    const XrVector3f f = QRot(q, {0, 0, -1});
    return atan2f(-f.x, -f.z);
}
static void ApplyFake(XrView v[2]) {
    if (!g_fakeOn) return;
    const float k = 3.14159265f / 180.0f;
    const float pitch = g_fake[1] + g_fakeSwing * sinf(float(GetTickCount64() % 2000) * (6.2831853f / 2000.0f));
    const XrQuaternionf yq = YawQ(g_fake[0] * k), pq{sinf(pitch * k * 0.5f), 0, 0, cosf(pitch * k * 0.5f)}, rq{0, 0, sinf(g_fake[2] * k * 0.5f), cosf(g_fake[2] * k * 0.5f)};
    const XrQuaternionf q = QMul(QMul(yq, pq), rq);
    for (int e = 0; e < 2; ++e) {
        const XrVector3f side = QRot(q, {e == 0 ? -g_fakeHalfIpd : g_fakeHalfIpd, 0, 0});
        v[e].pose.orientation = q;
        v[e].pose.position = {g_fake[3] + side.x, g_fake[4] + side.y, g_fake[5] + side.z};
    }
}
static bool LocateIn(XrSpace space, XrTime t, XrView v[2]) {
    if (!g_sess || !space || !t) return false;
    XrViewLocateInfo li{XR_TYPE_VIEW_LOCATE_INFO};
    li.viewConfigurationType = XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO;
    li.displayTime = t;
    li.space = space;
    XrViewState vs{XR_TYPE_VIEW_STATE};
    uint32_t n = 0;
    v[0] = {XR_TYPE_VIEW};
    v[1] = {XR_TYPE_VIEW};
    if (XR_FAILED(p_xrLocateViews(g_sess, &li, &vs, 2, &n, v)) || n != 2) return false;
    if (!(vs.viewStateFlags & XR_VIEW_STATE_ORIENTATION_VALID_BIT)) return false;
    return true;
}

static std::atomic<bool> g_symmetricView{false};
void XrSetSymmetricView(bool on) { g_symmetricView = on; }
// Held game menu (Issue 3, Steve 2026-11-30): while the game shows a full-screen menu over a held scene picture, every tick
// gets the pose of the last frame the scene was really drawn with. The game camera then stops swimming under the menu, and
// the held picture goes to the runtime with the pose it was drawn with, so the room stays put instead of following the head.
static std::atomic<bool> g_holdOn{false};
static PoseRec g_held;
bool XrHoldPose(bool on, uint64_t serial) {
    std::lock_guard<std::mutex> l(g_poseLock);
    if (!on) { g_holdOn = false; return true; }
    const PoseRec& p = g_poses[serial % kPoses];
    const bool exact = serial && p.serial == serial;
    g_held = exact ? p : g_poses[g_poseSerial % kPoses];
    g_holdOn = g_held.serial != 0;
    return exact;
}
// While a held game menu is up, the UI goes on its own panel ahead of where the head faced when the menu opened (yaw only),
// fixed in the room, 2.4 m wide at 2 m (about 62 degrees), 16:9 like the HUD, whatever the HUD row says (Fixed, Follows head
// or Hidden): Steve's 3.5 m HUD panel left parts of the delivery menu out of sight (2026-11-30). [Fix] HeldMenuPanel, lab heldpanel.
static std::atomic<int> g_heldPanel{1};
void XrSetHeldMenuPanel(int on) { g_heldPanel = on; }
// Held game menu, whole UI (build 112): the delivery terminal is laid out over the whole two-eye UI target, its elements sized
// for a 16:9 canvas per eye (so the whole target is a 32:9 canvas) and anchored to the target's outer edges, with a 15.6 %
// margin each side (RigB, Steve's terminal save, 2026-12-03). While held, the UI copy keeps the middle of the target (margin
// g_uiCrop each side) and the panel takes that part's 32:9-based aspect. Set per frame by the game side (XrSetUiCrop).
static std::atomic<float> g_uiCrop{-1.0f};       // < 0: off (left half or whole target, as asked)
static std::atomic<float> g_heldPanelW{3.2f};
void XrSetUiCrop(float margin) { g_uiCrop = margin; }
// Held menu panel shape (build 200, Steve 2026-12-13, Quest 3 with build 159: "the HUD is very much stretched ultra wide once
// you get into part 1, same as the delivery menu screen"). His Act 1 snapshots (map, Codec call, Tab menu, all HELDMENU on)
// show the game draws these whole-target menus with square pixels on its UI target (5376x2880 on Quest 3: map ring 71x79 px,
// heart badge 56x59), so the copied part is 1.42:1, but the panel was 2.70:1 (the 32:9 rule of build 112): 1.9x too wide.
// Mode 0 (default): the panel takes the copied picture's own shape and fits inside g_heldPanelW x g_heldPanelH.
// Mode 1: build 112's 32:9-based shape. [Fix] HeldMenuAspect, lab heldaspect.
static std::atomic<int> g_heldAspectMode{0};
static std::atomic<float> g_heldPanelH{1.8f};
static std::atomic<float> g_uiCopyAspect{0.0f};  // width / height of the UI part copied for the held panel (0 = not known yet)
void XrSetHeldMenuAspect(int mode) { g_heldAspectMode = mode; }
void XrSetHeldMenuPanelHeight(float m) { g_heldPanelH = m; }
// Flat screen at 16:9 (build 113, Steve 2026-12-03): at the title the game's back buffer is 5120x1440 (32:9, the window two eyes
// wide) with the 16:9 picture in its middle, so the 4.2 m screen showed it at half size until loading switched to 1920x1080.
// A screen picture wider than 16:9 is cut to its middle 16:9. [VR] ScreenCrop169, lab screencrop.
static std::atomic<int> g_screenCrop{1};
void XrSetScreenCrop(int on) { g_screenCrop = on; }
void XrSetHeldMenuPanelWidth(float m) { g_heldPanelW = m; }
// Frozen world around the pause menu (build 192, Steve 2026-12-10, thread "Fix game menu flicker and 3D option"): when the flat
// screen comes up because the game paused during play (pause menu, photo mode, Tab menu), the last two-eye picture stays behind
// it, sent again with the poses it was drawn with, so it stays fixed in the room instead of a black void. The runtime keeps the
// last released image of each eye swapchain, and nothing writes the eye swapchains while the screen is up. Headset side only:
// the game and its pause path are unchanged. Edge masks are left out then (black bars over the world). [VR] PauseWorld, lab pauseworld.
// Off by default since build 193 (Steve 2026-12-13, Quest 3 with build 159: the frozen world showed as a double image, not in
// stereo; he asked to go back to the void). Kept as a lab/ini option only.
static std::atomic<int> g_pauseWorld{0};
static std::atomic<bool> g_pauseWorldNow{false};
static bool g_haveProj = false;  // XR thread: g_proj / g_pv hold a real two-eye frame
void XrSetPauseWorld(int on) { g_pauseWorld = on; }
void XrSetPauseWorldNow(bool on) { g_pauseWorldNow = on; }
static bool HeldMenuPanel(XrCompositionLayerQuad* q) {
    std::lock_guard<std::mutex> l(g_poseLock);
    if (!g_held.serial) return false;
    const XrVector3f a = g_held.views[0].pose.position, b = g_held.views[1].pose.position;
    const XrQuaternionf yq = YawQ(YawOf(g_held.views[0].pose.orientation));
    const XrVector3f off = QRot(yq, {0.0f, -0.05f, -2.0f});
    q->space = g_held.space;
    q->pose.orientation = yq;
    q->pose.position = {(a.x + b.x) * 0.5f + off.x, (a.y + b.y) * 0.5f + off.y, (a.z + b.z) * 0.5f + off.z};
    const float crop = g_uiCrop.load();
    const float own = g_uiCopyAspect.load();
    if (crop >= 0.0f && g_heldAspectMode.load() == 0 && own > 0.2f) {
        // The picture's own shape, as large as fits in the width x height box.
        const float wMax = g_heldPanelW.load(), hMax = g_heldPanelH.load();
        float w = wMax, h = wMax / own;
        if (h > hMax) { h = hMax; w = hMax * own; }
        q->size = {w, h};
    } else if (crop >= 0.0f) {
        const float w = g_heldPanelW.load(), aspect = 32.0f / 9.0f * (1.0f - 2.0f * crop);
        q->size = {w, w / aspect};
    } else {
        q->size = {2.4f, 2.4f * 9.0f / 16.0f};
    }
    return true;
}
bool XrLocate(XrEyePose out[2], uint64_t* serial) {
    XrSpace space = CurSpace();
    XrView v[2];
    const bool held = g_holdOn.load();
    if (held) {
        std::lock_guard<std::mutex> l(g_poseLock);
        space = g_held.space;
        v[0] = g_held.views[0];
        v[1] = g_held.views[1];
    } else {
        if (!LocateIn(space, g_predicted.load(), v)) return false;
        ApplyFake(v);
    }
    if (g_symmetricView && !held) {  // a held pose was stored already centred
        // Centred view per eye, wide enough to cover the headset's own (off-centre) one; the same field of view goes to the runtime
        // with the picture, so it lines the image up itself. The game then never sees an off-centre projection.
        for (int e = 0; e < 2; ++e) {
            const float h = std::max(std::fabs(v[e].fov.angleLeft), std::fabs(v[e].fov.angleRight));
            const float u = std::max(std::fabs(v[e].fov.angleUp), std::fabs(v[e].fov.angleDown));
            v[e].fov.angleLeft = -h; v[e].fov.angleRight = h; v[e].fov.angleUp = u; v[e].fov.angleDown = -u;
        }
    }
    for (int e = 0; e < 2; ++e) {
        out[e] = {v[e].pose.orientation.x, v[e].pose.orientation.y, v[e].pose.orientation.z, v[e].pose.orientation.w,
                  v[e].pose.position.x, v[e].pose.position.y, v[e].pose.position.z,
                  tanf(v[e].fov.angleLeft), tanf(v[e].fov.angleRight), tanf(v[e].fov.angleUp), tanf(v[e].fov.angleDown)};
    }
    std::lock_guard<std::mutex> l(g_poseLock);
    ++g_poseSerial;
    PoseRec& p = g_poses[g_poseSerial % kPoses];
    p.serial = g_poseSerial;
    p.space = space;
    p.views[0] = v[0];
    p.views[1] = v[1];
    *serial = g_poseSerial;
    return true;
}

static std::atomic<bool> g_menuPlaced{false};
static std::atomic<bool> g_runtimeRecentered{false};
bool XrTakeRuntimeRecenter() { return g_runtimeRecentered.exchange(false); }
void XrRecenter(const char* why) {
    XrView v[2];
    if (!LocateIn(g_baseSpace, g_predicted.load(), v)) {
        Log("RECENTER (%s) skipped: no head pose yet", why);
        return;
    }
    const XrVector3f c{(v[0].pose.position.x + v[1].pose.position.x) * 0.5f, (v[0].pose.position.y + v[1].pose.position.y) * 0.5f, (v[0].pose.position.z + v[1].pose.position.z) * 0.5f};
    const float yaw = YawOf(v[0].pose.orientation);
    XrReferenceSpaceCreateInfo rs{XR_TYPE_REFERENCE_SPACE_CREATE_INFO};
    rs.referenceSpaceType = XR_REFERENCE_SPACE_TYPE_LOCAL;
    rs.poseInReferenceSpace.orientation = YawQ(yaw);
    rs.poseInReferenceSpace.position = c;
    XrSpace s = XR_NULL_HANDLE;
    const XrResult r = p_xrCreateReferenceSpace(g_sess, &rs, &s);
    if (XR_FAILED(r)) {
        Log("RECENTER (%s) failed %d", why, static_cast<int>(r));
        return;
    }
    g_spaceBits = reinterpret_cast<uint64_t>(s);  // the old space stays valid for frames still in flight
    g_menuPlaced = false;
    Log("RECENTER (%s): head at %.3f %.3f %.3f, yaw %.1f degrees", why, c.x, c.y, c.z, yaw * 57.2958f);
}

// ---- HUD and menu placement ----
static std::atomic<int> g_hudMode{0};
static std::atomic<float> g_hudW{1.6f}, g_hudX{0}, g_hudY{-0.1f}, g_hudD{1.8f};
static std::atomic<float> g_menuW{1.1f}, g_menuX{0}, g_menuY{-0.1f}, g_menuD{1.4f};
static std::atomic<bool> g_hudPremul{true};
void XrSetHud(int mode, float width, float x, float y, float distance) {
    g_hudMode = mode; g_hudW = width; g_hudX = x; g_hudY = y; g_hudD = distance;
}
// Build 245 (Steve, 2026-12-13): the menu stays anchored in the room while it is open. Every row change used to call this and
// re-place the menu in front of the head, so a value change with the head turned moved the menu. Now only a change of the menu's
// own size or placement moves it, and then from the spot it was opened at (g_menuAnchor), not from where the head points now.
static std::atomic<bool> g_menuReoffset{false};
void XrSetMenuPlace(float width, float x, float y, float distance) {
    if (width == g_menuW.load() && x == g_menuX.load() && y == g_menuY.load() && distance == g_menuD.load()) return;
    g_menuW = width; g_menuX = x; g_menuY = y; g_menuD = distance;
    g_menuReoffset = true;
}
void XrHudPremultiplied(bool on) { g_hudPremul = on; }

// ---- D3D12 ----
static ID3D12Device* g_dev;
static ID3D12CommandQueue* g_queue;
static std::atomic<bool> g_stamp{false};
void XrStamp(bool on) { g_stamp = on; }

// The game-side slots: two eye images and the UI picture of one finished frame.
static const int kSlots = 3;
struct Slot {
    ID3D12Resource* eye[2] = {};
    ID3D12Resource* ui = nullptr;
    int uiW = 0, uiH = 0;
    ID3D12CommandAllocator* alloc = nullptr;
    ID3D12GraphicsCommandList* list = nullptr;
    uint64_t gameDone = 0;   // value of g_gameFence when its copies finish
    uint64_t xrDone = 0;     // value of g_xrFence when the XR thread's copies out of it finish
    uint64_t serial = 0;
    uint64_t serialEye[2] = {};  // pose serial each eye's picture was drawn with (differ in alternate eye)
    uint64_t frame = 0;      // order of writing
    bool hasUi = false;
    bool screen = false;  // a flat screen picture (in ui), no eyes
    ID3D12Resource* layoutBuf = nullptr;  // UI layout probe result (GPU) and its readback copy
    ID3D12Resource* layoutRb = nullptr;
    bool layoutPending = false;
};
static Slot g_slots[kSlots];
static std::atomic<int> g_xrHolds{-1};  // slot the XR thread is copying from right now
static std::atomic<int> g_newest{-1};
static uint64_t g_slotFrame;
static ID3D12Fence* g_gameFence, *g_xrFence;
static uint64_t g_gameFenceValue, g_xrFenceValue;
static ID3D12RootSignature* g_blitRoot;
static ID3D12PipelineState* g_blitPso;
static ID3D12DescriptorHeap* g_blitHeap;
static UINT g_inc;
static const int kBlitDescPerSlot = 6;  // scene SRV, UI SRV, eye 0 UAV, eye 1 UAV, UI UAV, UI layout result UAV

static const char kBlitHlsl[] = R"(
cbuffer C : register(b0) { float4 srcRect; float4 sizes; uint4 misc; };
Texture2D src : register(t0);
RWTexture2D<float4> dst : register(u0);
SamplerState lin : register(s0);
float3 ToSrgb(float3 c) { return c <= 0.0031308 ? c * 12.92 : 1.055 * pow(abs(c), 1.0 / 2.4) - 0.055; }
[numthreads(8, 8, 1)]
void Main(uint3 id : SV_DispatchThreadID) {
    if (id.x >= (uint)sizes.z || id.y >= (uint)sizes.w) return;
    float2 p = srcRect.xy + (id.xy + 0.5) * srcRect.zw / sizes.zw;
    float4 c = src.SampleLevel(lin, p * sizes.xy, 0);
    if (misc.w) c.rgb = ToSrgb(saturate(c.rgb));
    if (misc.z) c.a = 1;
    if (misc.x && id.y < 16 && id.x < 16 * 20) {
        uint bit = id.x / 16;
        c = ((misc.y >> bit) & 1) ? float4(1, 1, 1, 1) : float4(0, 0, 0, 1);
    }
    dst[id.xy] = c;
}
)";

// UI layout probe (build 272, Steve 2026-12-21: the morphine delivery terminal was cut off although the prologue terminal and the
// incinerator terminal were whole). With two views the game draws its HUD once per eye: the two halves of the UI target are the
// same picture (build 112: diff 0.00). A full-screen menu such as the delivery terminal is laid out ONCE over the whole target, so
// its halves differ. Until now the mod only knew a held menu by the game no longer drawing the 3D scene (frame scratch under
// 30 MB); a terminal opened while the scene is still drawn was never seen and the panel kept the left half (cut off). This pass
// compares the halves on a 128 x 64 grid (left point against the same point in the right half) on the GPU, 64 threads, and writes
// {points with UI content, points that differ, frame tag}. The result is read back when the slot comes round again (3 frames).
static const char kLayoutHlsl[] = R"(
cbuffer C : register(b0) { float4 srcRect; float4 sizes; uint4 misc; };
Texture2D src : register(t0);
RWBuffer<uint> outb : register(u0);
groupshared uint gc[64];
groupshared uint gd[64];
[numthreads(64, 1, 1)]
void Main(uint3 t : SV_GroupThreadID) {
    uint w = misc.x, h = misc.y, half = w / 2;
    uint c = 0, d = 0;
    for (uint i = t.x; i < 128 * 64; i += 64) {
        uint gx = i % 128, gy = i / 128;
        uint x = (gx * 2 + 1) * half / 256, y = (gy * 2 + 1) * h / 128;
        if (y < misc.w) continue;  // build 296: marker cells in use above this line of the right half
        float4 a = src.Load(int3(x, y, 0));
        float4 b = src.Load(int3(x + half, y, 0));
        a = saturate(a); b = saturate(b);
        if ((misc.w > 0 ? b.a : max(a.a, b.a)) > 0.06) {
            ++c;
            float3 dc = abs(a.rgb * a.a - b.rgb * b.a);
            if (abs(a.a - b.a) > 0.25 || max(dc.r, max(dc.g, dc.b)) > 0.25) ++d;
        }
    }
    gc[t.x] = c;
    gd[t.x] = d;
    GroupMemoryBarrierWithGroupSync();
    if (t.x == 0) {
        uint sc = 0, sd = 0;
        for (uint k = 0; k < 64; ++k) { sc += gc[k]; sd += gd[k]; }
        outb[0] = sc; outb[1] = sd; outb[2] = misc.z; outb[3] = misc.w;
    }
}
)";
static ID3D12PipelineState* g_layoutPso;
static std::atomic<int> g_layoutProbe{1};                  // 0 off, else on (the game side decides what to do with it)
static std::atomic<uint64_t> g_layoutResult{0};            // content | diff << 16 | frame tag << 32, newest read back
static std::atomic<uint64_t> g_layoutReads{0};
void XrSetUiLayoutProbe(int on) { g_layoutProbe = on; }
static std::atomic<uint32_t> g_marksOver{0};               // build 296: see XrMarksOver
static std::atomic<uint64_t> g_marksOverReads{0};
bool XrMarksOver(uint32_t* over, uint64_t* reads) {
    *over = g_marksOver.load();
    *reads = g_marksOverReads.load();
    return *reads != 0;
}
bool XrUiLayout(uint32_t* content, uint32_t* diff, uint64_t* reads) {
    const uint64_t v = g_layoutResult.load();
    *content = static_cast<uint32_t>(v & 0xffff);
    *diff = static_cast<uint32_t>((v >> 16) & 0xffff);
    *reads = g_layoutReads.load();
    return *reads != 0;
}

using CompileFn = HRESULT(WINAPI*)(LPCVOID, SIZE_T, LPCSTR, const void*, void*, LPCSTR, LPCSTR, UINT, UINT, ID3DBlob**, ID3DBlob**);
static CompileFn Compiler() {
    static CompileFn fn = [] {
        HMODULE dc = LoadLibraryW(L"d3dcompiler_47.dll");
        return dc ? reinterpret_cast<CompileFn>(GetProcAddress(dc, "D3DCompile")) : nullptr;
    }();
    return fn;
}

static ID3D12Resource* MakeTex(int w, int h, DXGI_FORMAT f, D3D12_RESOURCE_FLAGS flags, D3D12_RESOURCE_STATES state) {
    D3D12_HEAP_PROPERTIES hp{};
    hp.Type = D3D12_HEAP_TYPE_DEFAULT;
    D3D12_RESOURCE_DESC td{};
    td.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
    td.Width = static_cast<UINT64>(w);
    td.Height = static_cast<UINT>(h);
    td.DepthOrArraySize = 1;
    td.MipLevels = 1;
    td.Format = f;
    td.SampleDesc.Count = 1;
    td.Flags = flags;
    ID3D12Resource* r = nullptr;
    if (FAILED(g_dev->CreateCommittedResource(&hp, D3D12_HEAP_FLAG_NONE, &td, state, nullptr, IID_PPV_ARGS(&r)))) return nullptr;
    return r;
}

static D3D12_CPU_DESCRIPTOR_HANDLE CpuDesc(int i);
static bool BlitSetup() {
    const CompileFn compile = Compiler();
    const HMODULE d12 = GetModuleHandleW(L"d3d12.dll");
    const auto serialize = d12 ? reinterpret_cast<PFN_D3D12_SERIALIZE_ROOT_SIGNATURE>(GetProcAddress(d12, "D3D12SerializeRootSignature")) : nullptr;
    if (!compile || !serialize) {
        Log("XR copy pass: no shader compiler");
        return false;
    }
    D3D12_DESCRIPTOR_RANGE srv{}, uav{};
    srv.RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
    srv.NumDescriptors = 1;
    uav.RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_UAV;
    uav.NumDescriptors = 1;
    D3D12_ROOT_PARAMETER params[3]{};
    params[0].ParameterType = D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS;
    params[0].Constants.Num32BitValues = 12;
    params[1].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
    params[1].DescriptorTable.NumDescriptorRanges = 1;
    params[1].DescriptorTable.pDescriptorRanges = &srv;
    params[2].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
    params[2].DescriptorTable.NumDescriptorRanges = 1;
    params[2].DescriptorTable.pDescriptorRanges = &uav;
    D3D12_STATIC_SAMPLER_DESC sampler{};
    sampler.Filter = D3D12_FILTER_MIN_MAG_MIP_LINEAR;
    sampler.AddressU = sampler.AddressV = sampler.AddressW = D3D12_TEXTURE_ADDRESS_MODE_CLAMP;
    sampler.MaxLOD = D3D12_FLOAT32_MAX;
    D3D12_ROOT_SIGNATURE_DESC rs{};
    rs.NumParameters = 3;
    rs.pParameters = params;
    rs.NumStaticSamplers = 1;
    rs.pStaticSamplers = &sampler;
    ID3DBlob* blob = nullptr, *err = nullptr;
    if (FAILED(serialize(&rs, D3D_ROOT_SIGNATURE_VERSION_1, &blob, &err)) || FAILED(g_dev->CreateRootSignature(0, blob->GetBufferPointer(), blob->GetBufferSize(), IID_PPV_ARGS(&g_blitRoot)))) {
        Log("XR copy pass root signature failed");
        return false;
    }
    ID3DBlob* cs = nullptr, *e = nullptr;
    if (FAILED(compile(kBlitHlsl, sizeof(kBlitHlsl) - 1, "eyecopy", nullptr, nullptr, "Main", "cs_5_0", 0, 0, &cs, &e))) {
        Log("XR copy pass shader: %s", e ? static_cast<const char*>(e->GetBufferPointer()) : "");
        return false;
    }
    D3D12_COMPUTE_PIPELINE_STATE_DESC pd{};
    pd.pRootSignature = g_blitRoot;
    pd.CS.pShaderBytecode = cs->GetBufferPointer();
    pd.CS.BytecodeLength = cs->GetBufferSize();
    if (FAILED(g_dev->CreateComputePipelineState(&pd, IID_PPV_ARGS(&g_blitPso)))) {
        Log("XR copy pass pipeline failed");
        return false;
    }
    {
        ID3DBlob* lcs = nullptr, *le = nullptr;
        D3D12_COMPUTE_PIPELINE_STATE_DESC lpd{};
        if (SUCCEEDED(compile(kLayoutHlsl, sizeof(kLayoutHlsl) - 1, "uilayout", nullptr, nullptr, "Main", "cs_5_0", 0, 0, &lcs, &le))) {
            lpd.pRootSignature = g_blitRoot;
            lpd.CS.pShaderBytecode = lcs->GetBufferPointer();
            lpd.CS.BytecodeLength = lcs->GetBufferSize();
            if (FAILED(g_dev->CreateComputePipelineState(&lpd, IID_PPV_ARGS(&g_layoutPso)))) g_layoutPso = nullptr;
        }
        Log("XR UI layout probe %s%s", g_layoutPso ? "ready" : "not available: ", g_layoutPso ? "" : (le ? static_cast<const char*>(le->GetBufferPointer()) : "pipeline failed"));
    }
    D3D12_DESCRIPTOR_HEAP_DESC hd{};
    hd.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
    hd.NumDescriptors = kSlots * kBlitDescPerSlot;
    hd.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;
    if (FAILED(g_dev->CreateDescriptorHeap(&hd, IID_PPV_ARGS(&g_blitHeap)))) return false;
    g_inc = g_dev->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
    for (int i = 0; i < kSlots; ++i) {
        Slot& s = g_slots[i];
        for (int e2 = 0; e2 < 2; ++e2) {
            s.eye[e2] = MakeTex(g_eyeW, g_eyeH, DXGI_FORMAT_R8G8B8A8_UNORM, D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS, D3D12_RESOURCE_STATE_COPY_SOURCE);
            if (!s.eye[e2]) {
                Log("XR slot texture %dx%d failed", g_eyeW, g_eyeH);
                return false;
            }
        }
        g_dev->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&s.alloc));
        g_dev->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, s.alloc, nullptr, IID_PPV_ARGS(&s.list));
        s.list->Close();
        if (g_layoutPso) {
            D3D12_RESOURCE_DESC bd{};
            bd.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
            bd.Width = 256;
            bd.Height = 1;
            bd.DepthOrArraySize = 1;
            bd.MipLevels = 1;
            bd.SampleDesc.Count = 1;
            bd.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
            D3D12_HEAP_PROPERTIES hp{};
            hp.Type = D3D12_HEAP_TYPE_DEFAULT;
            bd.Flags = D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS;
            if (FAILED(g_dev->CreateCommittedResource(&hp, D3D12_HEAP_FLAG_NONE, &bd, D3D12_RESOURCE_STATE_UNORDERED_ACCESS, nullptr, IID_PPV_ARGS(&s.layoutBuf)))) s.layoutBuf = nullptr;
            hp.Type = D3D12_HEAP_TYPE_READBACK;
            bd.Flags = D3D12_RESOURCE_FLAG_NONE;
            if (FAILED(g_dev->CreateCommittedResource(&hp, D3D12_HEAP_FLAG_NONE, &bd, D3D12_RESOURCE_STATE_COPY_DEST, nullptr, IID_PPV_ARGS(&s.layoutRb)))) s.layoutRb = nullptr;
            if (s.layoutBuf) {
                D3D12_UNORDERED_ACCESS_VIEW_DESC bu{};
                bu.Format = DXGI_FORMAT_R32_UINT;
                bu.ViewDimension = D3D12_UAV_DIMENSION_BUFFER;
                bu.Buffer.NumElements = 4;
                g_dev->CreateUnorderedAccessView(s.layoutBuf, nullptr, &bu, CpuDesc(i * kBlitDescPerSlot + 5));
            }
        }
    }
    return true;
}

static D3D12_CPU_DESCRIPTOR_HANDLE CpuDesc(int i) {
    D3D12_CPU_DESCRIPTOR_HANDLE h = g_blitHeap->GetCPUDescriptorHandleForHeapStart();
    h.ptr += static_cast<SIZE_T>(i) * g_inc;
    return h;
}
static D3D12_GPU_DESCRIPTOR_HANDLE GpuDesc(int i) {
    D3D12_GPU_DESCRIPTOR_HANDLE h = g_blitHeap->GetGPUDescriptorHandleForHeapStart();
    h.ptr += static_cast<UINT64>(i) * g_inc;
    return h;
}

// A view format the copy pass can read; srgb = the values come out linear and must be encoded again.
static DXGI_FORMAT ReadFormat(DXGI_FORMAT f, bool* srgb) {
    *srgb = false;
    switch (f) {
    case DXGI_FORMAT_R8G8B8A8_TYPELESS: return DXGI_FORMAT_R8G8B8A8_UNORM;
    case DXGI_FORMAT_B8G8R8A8_TYPELESS: return DXGI_FORMAT_B8G8R8A8_UNORM;
    case DXGI_FORMAT_B8G8R8X8_TYPELESS: return DXGI_FORMAT_B8G8R8X8_UNORM;
    case DXGI_FORMAT_R10G10B10A2_TYPELESS: return DXGI_FORMAT_R10G10B10A2_UNORM;
    case DXGI_FORMAT_R16G16B16A16_TYPELESS: return DXGI_FORMAT_R16G16B16A16_FLOAT;
    case DXGI_FORMAT_R32G32B32A32_TYPELESS: return DXGI_FORMAT_R32G32B32A32_FLOAT;
    case DXGI_FORMAT_R8G8B8A8_UNORM_SRGB:
    case DXGI_FORMAT_B8G8R8A8_UNORM_SRGB: *srgb = true; return f;
    default: return f;
    }
}

static void Barrier(ID3D12GraphicsCommandList* l, ID3D12Resource* r, D3D12_RESOURCE_STATES a, D3D12_RESOURCE_STATES b) {
    if (a == b) return;  // a barrier from a state to itself removes the device
    D3D12_RESOURCE_BARRIER bar{};
    bar.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
    bar.Transition.pResource = r;
    bar.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
    bar.Transition.StateBefore = a;
    bar.Transition.StateAfter = b;
    l->ResourceBarrier(1, &bar);
}

// Counters for the stats line.
static std::atomic<uint64_t> c_submitted{0}, c_skipped{0}, c_xrNew{0}, c_xrRepeat{0}, c_xrEmpty{0}, c_poseLost{0};
static std::atomic<uint64_t> c_submitUs{0}, c_submitUsMax{0}, c_waitUs{0}, c_waitUsMax{0}, c_endUs{0}, c_endUsMax{0}, c_xrCopyUs{0}, c_xrCopyUsMax{0}, c_xrFrames{0};
static void Max(std::atomic<uint64_t>& m, uint64_t v) {
    uint64_t o = m.load();
    while (v > o && !m.compare_exchange_weak(o, v)) {}
}
static std::atomic<uint64_t> g_lastSceneLog{0};

#include "rebuild_xr.inc"
#include "markers_xr.inc"

// Alternate eye: each eye's last drawn picture and its pose serial (game queue only).
static ID3D12Resource* g_heldEyeTex[2] = {};
static uint64_t g_heldSerial[2] = {};
static std::atomic<uint64_t> c_altFrames{0}, c_altHeldMissing{0};
bool XrSubmitFrame(ID3D12Resource* scene, uint32_t sceneState, const int rect[4], ID3D12Resource* ui, uint32_t uiState, uint64_t serial, bool mono, bool uiLeftHalf, int altEye, const XrMarkers* marks, int uiPass) {
    if (!g_running.load() || !g_blitPso || (!scene && !ui)) return false;
    const bool screen = scene == nullptr;
    const uint64_t t0 = NowUs();
    // A free slot: not the newest (the XR thread may be about to take it), not held, and done on the GPU.
    const int newest = g_newest.load(), held = g_xrHolds.load();
    int pick = -1;
    for (int k = 1; k <= kSlots; ++k) {
        const int i = ((newest < 0 ? 0 : newest) + k) % kSlots;
        if (i == newest || i == held) continue;
        if (g_xrFence->GetCompletedValue() < g_slots[i].xrDone || g_gameFence->GetCompletedValue() < g_slots[i].gameDone) continue;
        pick = i;
        break;
    }
    if (pick < 0) {
        ++c_skipped;
        return false;
    }
    Slot& s = g_slots[pick];
    if (s.layoutPending && s.layoutRb) {
        // This slot's last copies are done on the GPU (checked above): its UI layout result can be read.
        s.layoutPending = false;
        const D3D12_RANGE rr{0, 16};
        void* p = nullptr;
        if (SUCCEEDED(s.layoutRb->Map(0, &rr, &p)) && p) {
            const uint32_t* v = static_cast<const uint32_t*>(p);
            if (v[3]) { g_marksOver = v[1]; ++g_marksOverReads; } else {
            g_layoutResult = static_cast<uint64_t>(std::min<uint32_t>(v[0], 0xffff)) | (static_cast<uint64_t>(std::min<uint32_t>(v[1], 0xffff)) << 16) |
                             (static_cast<uint64_t>(v[2]) << 32);
            ++g_layoutReads;
            }
            const D3D12_RANGE none{0, 0};
            s.layoutRb->Unmap(0, &none);
        }
    }
    const D3D12_RESOURCE_DESC sd = screen ? ui->GetDesc() : scene->GetDesc();
    bool srgb = false;
    const DXGI_FORMAT rf = ReadFormat(sd.Format, &srgb);
    if (!screen && NowUs() - g_lastSceneLog.load() > 30000000) {
        g_lastSceneLog = NowUs();
        Log("XR scene picture %llux%u format %d (read as %d%s), state %#x, eyes from %d,%d to %d,%d; UI %p state %#x", sd.Width, sd.Height, sd.Format, rf, srgb ? ", sRGB" : "", sceneState,
            rect[0], rect[1], rect[2], rect[3], ui, uiState);
    }
    D3D12_SHADER_RESOURCE_VIEW_DESC sv{};
    sv.Format = rf;
    sv.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
    sv.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
    sv.Texture2D.MipLevels = 1;
    const int base = pick * kBlitDescPerSlot;
    D3D12_UNORDERED_ACCESS_VIEW_DESC uv{};
    uv.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    uv.ViewDimension = D3D12_UAV_DIMENSION_TEXTURE2D;
    if (!screen) {
        g_dev->CreateShaderResourceView(scene, &sv, CpuDesc(base + 0));
        g_dev->CreateUnorderedAccessView(s.eye[0], nullptr, &uv, CpuDesc(base + 2));
        g_dev->CreateUnorderedAccessView(s.eye[1], nullptr, &uv, CpuDesc(base + 3));
    }
    D3D12_RESOURCE_DESC ud{};
    bool uiSrgb = false;
    int uiX0 = 0, uiSrcW = 0;
    if (ui) {
        ud = ui->GetDesc();
        // The HUD panel needs no more than about 2560 pixels across: a smaller copy saves GPU time and memory every frame.
        const float crop = (uiLeftHalf || screen) ? -1.0f : g_uiCrop.load();
        uiX0 = crop >= 0.0f ? static_cast<int>(ud.Width * crop) : 0;
        uiSrcW = uiLeftHalf ? static_cast<int>(ud.Width) / 2 : static_cast<int>(ud.Width) - 2 * uiX0;
        if (screen && g_screenCrop.load()) {
            const int w169 = static_cast<int>(static_cast<int64_t>(ud.Height) * 16 / 9);
            if (w169 + 8 < static_cast<int>(ud.Width)) { uiX0 = (static_cast<int>(ud.Width) - w169) / 2; uiSrcW = w169; }
        }
        int ow = uiSrcW, oh = static_cast<int>(ud.Height);
        if (!uiLeftHalf && !screen && crop >= 0.0f && oh > 0) {
            const float a = static_cast<float>(uiSrcW) / static_cast<float>(oh);
            if (std::fabs(a - g_uiCopyAspect.load()) > 0.001f) {
                g_uiCopyAspect = a;
                Log("XR held menu panel: UI part %dx%d from %llux%u, aspect %.3f, mode %d (0 = own shape, 1 = 32:9 rule)", uiSrcW, oh, ud.Width, ud.Height, a, g_heldAspectMode.load());
            }
        }
        if (ow > 2560) {
            oh = static_cast<int>(static_cast<int64_t>(oh) * 2560 / ow);
            ow = 2560;
        }
        if (!s.ui || s.uiW != ow || s.uiH != oh) {
            if (s.ui) s.ui->Release();  // this slot is idle on the GPU (checked above)
            s.ui = MakeTex(ow, oh, DXGI_FORMAT_R8G8B8A8_UNORM, D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS, D3D12_RESOURCE_STATE_COPY_SOURCE);
            s.uiW = ow;
            s.uiH = oh;
            Log("XR slot %d UI texture %dx%d from the game's %llux%u (format %d)", pick, s.uiW, s.uiH, ud.Width, ud.Height, ud.Format);
        }
        if (s.ui) {
            D3D12_SHADER_RESOURCE_VIEW_DESC usv = sv;
            usv.Format = ReadFormat(ud.Format, &uiSrgb);
            g_dev->CreateShaderResourceView(ui, &usv, CpuDesc(base + 1));
            g_dev->CreateUnorderedAccessView(s.ui, nullptr, &uv, CpuDesc(base + 4));
        }
    }
    s.alloc->Reset();
    ID3D12GraphicsCommandList* l = s.list;
    l->Reset(s.alloc, nullptr);
    const auto readState = D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE;
    const auto sceneBefore = static_cast<D3D12_RESOURCE_STATES>(sceneState);
    const bool sceneOk = screen || (sceneBefore & readState) != 0;
    if (!sceneOk) Barrier(l, scene, sceneBefore, readState);
    const bool doUi = ui && s.ui;
    const auto uiBefore = static_cast<D3D12_RESOURCE_STATES>(uiState);
    const bool uiOk = doUi && (uiBefore & readState) != 0;
    if (doUi && !uiOk) Barrier(l, ui, uiBefore, readState);
    if (!screen) for (int e = 0; e < 2; ++e) Barrier(l, s.eye[e], D3D12_RESOURCE_STATE_COPY_SOURCE, D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
    if (doUi) Barrier(l, s.ui, D3D12_RESOURCE_STATE_COPY_SOURCE, D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
    l->SetDescriptorHeaps(1, &g_blitHeap);
    l->SetComputeRootSignature(g_blitRoot);
    l->SetPipelineState(g_blitPso);
    const float halfW = (rect[2] - rect[0]) * (mono ? 1.0f : 0.5f), hh = static_cast<float>(rect[3] - rect[1]);
    const bool alt = !screen && !mono && (altEye == 0 || altEye == 1);
    for (int e = 0; e < (screen ? 0 : 2); ++e) {
        if (alt && e != altEye) continue;
        struct { float rect[4], sizes[4]; uint32_t misc[4]; } c{};
        c.rect[0] = rect[0] + (mono || alt ? 0.0f : e * halfW);
        c.rect[1] = static_cast<float>(rect[1]);
        c.rect[2] = halfW;
        c.rect[3] = hh;
        c.sizes[0] = 1.0f / static_cast<float>(sd.Width);
        c.sizes[1] = 1.0f / static_cast<float>(sd.Height);
        c.sizes[2] = static_cast<float>(g_eyeW);
        c.sizes[3] = static_cast<float>(g_eyeH);
        c.misc[0] = g_stamp.load() ? 1 : 0;
        c.misc[1] = static_cast<uint32_t>(serial);
        c.misc[2] = 1;
        c.misc[3] = srgb ? 1 : 0;
        l->SetComputeRoot32BitConstants(0, 12, &c, 0);
        l->SetComputeRootDescriptorTable(1, GpuDesc(base + 0));
        l->SetComputeRootDescriptorTable(2, GpuDesc(base + 2 + e));
        l->Dispatch((g_eyeW + 7) / 8, (g_eyeH + 7) / 8, 1);
    }
    if (doUi) {
        struct { float rect[4], sizes[4]; uint32_t misc[4]; } c{};
        c.rect[0] = static_cast<float>(uiX0);
        c.rect[2] = static_cast<float>(uiSrcW);
        c.rect[3] = static_cast<float>(ud.Height);
        c.misc[2] = screen ? 1 : 0;  // the back buffer's alpha means nothing: opaque
        c.sizes[0] = 1.0f / static_cast<float>(ud.Width);
        c.sizes[1] = 1.0f / static_cast<float>(ud.Height);
        c.sizes[2] = static_cast<float>(s.uiW);
        c.sizes[3] = static_cast<float>(s.uiH);
        c.misc[3] = uiSrgb ? 1 : 0;
        l->SetComputeRoot32BitConstants(0, 12, &c, 0);
        l->SetComputeRootDescriptorTable(1, GpuDesc(base + 1));
        l->SetComputeRootDescriptorTable(2, GpuDesc(base + 4));
        l->Dispatch((s.uiW + 7) / 8, (s.uiH + 7) / 8, 1);
        // UI layout probe: two views only (the UI target holds one copy of the HUD per eye, side by side).
        if (!screen && !mono && uiPass != 1 && g_layoutPso && s.layoutBuf && s.layoutRb && g_layoutProbe.load() && ud.Width >= 64 && ud.Height >= 64) {
            struct { float rect[4], sizes[4]; uint32_t misc[4]; } lc{};
            lc.misc[0] = static_cast<uint32_t>(ud.Width);
            lc.misc[1] = static_cast<uint32_t>(ud.Height);
            lc.misc[2] = static_cast<uint32_t>(serial);
            lc.misc[3] = marks ? static_cast<uint32_t>((marks->n + 4) / 5 * ud.Height / 5) : 0;  // first line below the marker cells in use
            l->SetPipelineState(g_layoutPso);
            l->SetComputeRoot32BitConstants(0, 12, &lc, 0);
            l->SetComputeRootDescriptorTable(1, GpuDesc(base + 1));
            l->SetComputeRootDescriptorTable(2, GpuDesc(base + 5));
            l->Dispatch(1, 1, 1);
            Barrier(l, s.layoutBuf, D3D12_RESOURCE_STATE_UNORDERED_ACCESS, D3D12_RESOURCE_STATE_COPY_SOURCE);
            l->CopyBufferRegion(s.layoutRb, 0, s.layoutBuf, 0, 16);
            Barrier(l, s.layoutBuf, D3D12_RESOURCE_STATE_COPY_SOURCE, D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
            s.layoutPending = true;
            l->SetPipelineState(g_blitPso);
        }
    }
    if (!screen) for (int e = 0; e < 2; ++e) Barrier(l, s.eye[e], D3D12_RESOURCE_STATE_UNORDERED_ACCESS, D3D12_RESOURCE_STATE_COPY_SOURCE);
    if (doUi) Barrier(l, s.ui, D3D12_RESOURCE_STATE_UNORDERED_ACCESS, D3D12_RESOURCE_STATE_COPY_SOURCE);
    s.serialEye[0] = s.serialEye[1] = serial;
    if (alt) {
        // keep the drawn eye; give the slot the other eye's last picture
        const int o = 1 - altEye;
        for (int e = 0; e < 2; ++e)
            if (!g_heldEyeTex[e]) g_heldEyeTex[e] = MakeTex(g_eyeW, g_eyeH, DXGI_FORMAT_R8G8B8A8_UNORM, D3D12_RESOURCE_FLAG_NONE, D3D12_RESOURCE_STATE_COPY_SOURCE);
        if (g_heldEyeTex[altEye]) {
            Barrier(l, g_heldEyeTex[altEye], D3D12_RESOURCE_STATE_COPY_SOURCE, D3D12_RESOURCE_STATE_COPY_DEST);
            l->CopyResource(g_heldEyeTex[altEye], s.eye[altEye]);
            Barrier(l, g_heldEyeTex[altEye], D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_COPY_SOURCE);
            g_heldSerial[altEye] = serial;
        }
        if (g_heldEyeTex[o] && g_heldSerial[o]) {
            Barrier(l, s.eye[o], D3D12_RESOURCE_STATE_COPY_SOURCE, D3D12_RESOURCE_STATE_COPY_DEST);
            l->CopyResource(s.eye[o], g_heldEyeTex[o]);
            Barrier(l, s.eye[o], D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_COPY_SOURCE);
            s.serialEye[o] = g_heldSerial[o];
            // Rebuilt stereo step 5 (lab rbalt): the eye not drawn rebuilt for this tick from its own last picture and the
            // drawn eye; it then goes with this frame's pose.
            if (rbx::RunAlt(l, pick, s.eye, g_eyeW, g_eyeH, serial, altEye, g_heldEyeTex[o], g_heldSerial[o])) s.serialEye[o] = serial;
        } else ++c_altHeldMissing;
        ++c_altFrames;
    } else g_heldSerial[0] = g_heldSerial[1] = 0;
    if (!screen && !mono && !alt) rbx::Run(l, pick, s.eye, g_eyeW, g_eyeH, serial, altEye);
    if (marks && !screen && !mono && doUi) {  // build 295 lab: marker icons, last, over the finished (or rebuilt) eyes
        const bool eyeOk[2] = {s.serialEye[0] == serial, s.serialEye[1] == serial};
        D3D12_SHADER_RESOURCE_VIEW_DESC msv = sv;
        bool msrgb = false;
        msv.Format = ReadFormat(ud.Format, &msrgb);
        mkx::Run(l, pick, s.eye, g_eyeW, g_eyeH, ui, msv, msrgb, *marks, eyeOk);
    }
    if (!sceneOk) Barrier(l, scene, readState, sceneBefore);
    if (doUi && !uiOk) Barrier(l, ui, readState, uiBefore);
    l->Close();
    ID3D12CommandList* lists[] = {l};
    g_queue->ExecuteCommandLists(1, lists);
    s.gameDone = ++g_gameFenceValue;
    g_queue->Signal(g_gameFence, s.gameDone);
    if (uiPass == 2) return true;  // probe only: the newest picture stays the one before
    s.serial = serial;
    s.frame = ++g_slotFrame;
    s.hasUi = doUi;
    s.screen = screen;
    g_newest = pick;
    ++c_submitted;
    const uint64_t us = NowUs() - t0;
    c_submitUs += us;
    Max(c_submitUsMax, us);
    return true;
}

bool XrSubmitScreen(ID3D12Resource* picture, uint32_t state) {
    static const int none[4] = {0, 0, 0, 0};
    return XrSubmitFrame(nullptr, 0, none, picture, state, 0, false, false);
}

// ---- XR thread side ----
struct UiChain {
    XrSwapchain chain = XR_NULL_HANDLE;
    std::vector<XrSwapchainImageD3D12KHR> images;
    int w = 0, h = 0;
};
static UiChain g_hudChain, g_menuChain, g_screenChain;
static const int kXrRing = 3;
static ID3D12CommandAllocator* g_xrAlloc[kXrRing];
static ID3D12GraphicsCommandList* g_xrList[kXrRing];
static uint64_t g_xrRingValue[kXrRing];
static int g_xrRingIndex;
static HANDLE g_fenceEvent;

// A panel swapchain is made once, at least `makeW` x `makeH`; later pictures of any size up to that go in its top-left corner
// (the layer's image rectangle says how much). Build 13 made the HUD's at the title's size, refused the larger in-game HUD and
// so kept showing the title's last HUD (the black "connecting" box on Steve's Quest 3, 2026-11-20).
static bool EnsureChain(UiChain& c, int w, int h, int makeW = 0, int makeH = 0) {
    if (c.chain) return w <= c.w && h <= c.h;
    w = std::max(w, makeW);
    h = std::max(h, makeH);
    XrSwapchainCreateInfo ci{XR_TYPE_SWAPCHAIN_CREATE_INFO};
    ci.usageFlags = XR_SWAPCHAIN_USAGE_COLOR_ATTACHMENT_BIT | XR_SWAPCHAIN_USAGE_TRANSFER_DST_BIT;
    ci.format = g_format;
    ci.sampleCount = 1;
    ci.width = w;
    ci.height = h;
    ci.faceCount = 1;
    ci.arraySize = 1;
    ci.mipCount = 1;
    const XrResult r = p_xrCreateSwapchain(g_sess, &ci, &c.chain);
    if (XR_FAILED(r)) {
        Log("XR panel swapchain %dx%d failed %d", w, h, static_cast<int>(r));
        c.chain = XR_NULL_HANDLE;
        return false;
    }
    uint32_t n = 0;
    p_xrEnumerateSwapchainImages(c.chain, 0, &n, nullptr);
    c.images.assign(n, {XR_TYPE_SWAPCHAIN_IMAGE_D3D12_KHR});
    p_xrEnumerateSwapchainImages(c.chain, n, &n, reinterpret_cast<XrSwapchainImageBaseHeader*>(c.images.data()));
    c.w = w;
    c.h = h;
    Log("XR panel swapchain %dx%d", w, h);
    return true;
}

static ID3D12Resource* Acquire(XrSwapchain chain, const std::vector<XrSwapchainImageD3D12KHR>& images) {
    uint32_t idx = 0;
    if (XR_FAILED(p_xrAcquireSwapchainImage(chain, nullptr, &idx))) return nullptr;
    XrSwapchainImageWaitInfo wi{XR_TYPE_SWAPCHAIN_IMAGE_WAIT_INFO};
    wi.timeout = 100000000;
    p_xrWaitSwapchainImage(chain, &wi);
    return images[idx].texture;
}
static void Release(XrSwapchain chain) {
    XrSwapchainImageReleaseInfo ri{XR_TYPE_SWAPCHAIN_IMAGE_RELEASE_INFO};
    p_xrReleaseSwapchainImage(chain, &ri);
}
static void CopyInto(ID3D12GraphicsCommandList* l, ID3D12Resource* dst, ID3D12Resource* src) {
    Barrier(l, dst, D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_COPY_DEST);
    D3D12_TEXTURE_COPY_LOCATION d{}, s{};
    d.pResource = dst;
    d.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
    s.pResource = src;
    s.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
    l->CopyTextureRegion(&d, 0, 0, 0, &s, nullptr);
    Barrier(l, dst, D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_RENDER_TARGET);
}

// Mod menu picture (made on the CPU by the menu code).
static std::mutex g_menuLock;
static std::vector<uint32_t> g_menuPixels;
static int g_menuPw, g_menuPh;
static std::atomic<bool> g_menuVisible{false}, g_menuDirty{false};
static ID3D12Resource* g_menuUpload;
static XrPosef g_menuPose{{0, 0, 0, 1}, {0, 0, 0}};
static XrSpace g_menuSpace;
static XrVector3f g_menuAnchorPos{0, 0, 0};  // head centre when the menu was placed, in g_menuSpace
static XrQuaternionf g_menuAnchorYaw{0, 0, 0, 1};
void XrMenuShow(const uint32_t* rgba, int width, int height) {
    {
        std::lock_guard<std::mutex> l(g_menuLock);
        g_menuPixels.assign(rgba, rgba + static_cast<size_t>(width) * height);
        g_menuPw = width;
        g_menuPh = height;
    }
    g_menuDirty = true;
    if (!g_menuVisible.exchange(true)) g_menuPlaced = false;
}
void XrMenuHide() { g_menuVisible = false; }

#include "picture.inc"

// The head's centre and facing in `space` at the frame's time.
static bool HeadIn(XrSpace space, XrTime t, XrVector3f* pos, XrQuaternionf* q) {
    XrView v[2];
    if (!LocateIn(space, t, v)) return false;
    ApplyFake(v);
    *pos = {(v[0].pose.position.x + v[1].pose.position.x) * 0.5f, (v[0].pose.position.y + v[1].pose.position.y) * 0.5f, (v[0].pose.position.z + v[1].pose.position.z) * 0.5f};
    *q = v[0].pose.orientation;
    return true;
}

static bool MenuRecord(ID3D12GraphicsCommandList* l, XrCompositionLayerQuad* out, XrTime t, bool* acquired) {
    *acquired = false;
    if (!g_menuVisible) return false;
    int w, h;
    {
        std::lock_guard<std::mutex> lk(g_menuLock);
        w = g_menuPw;
        h = g_menuPh;
    }
    if (!w || !EnsureChain(g_menuChain, w, h)) return false;
    if (!g_menuUpload) {
        D3D12_HEAP_PROPERTIES hp{};
        hp.Type = D3D12_HEAP_TYPE_UPLOAD;
        D3D12_RESOURCE_DESC rd{};
        rd.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
        rd.Width = static_cast<UINT64>(w) * h * 4;
        rd.Height = 1;
        rd.DepthOrArraySize = 1;
        rd.MipLevels = 1;
        rd.SampleDesc.Count = 1;
        rd.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
        if (FAILED(g_dev->CreateCommittedResource(&hp, D3D12_HEAP_FLAG_NONE, &rd, D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, IID_PPV_ARGS(&g_menuUpload)))) {
            Log("MENU upload buffer failed");
            return false;
        }
        g_menuDirty = true;
    }
    if (!g_menuPlaced) {
        XrVector3f hp;
        XrQuaternionf hq;
        const XrSpace space = CurSpace();
        if (HeadIn(space, t, &hp, &hq)) {
            const float yaw = YawOf(hq);
            const XrQuaternionf yq = YawQ(yaw);
            const XrVector3f off = QRot(yq, {g_menuX.load(), g_menuY.load(), -g_menuD.load()});
            g_menuPose.orientation = yq;
            g_menuPose.position = {hp.x + off.x, hp.y + off.y, hp.z + off.z};
            g_menuSpace = space;
            g_menuAnchorPos = hp;
            g_menuAnchorYaw = yq;
            g_menuPlaced = true;
            g_menuReoffset = false;
        }
    } else if (g_menuReoffset.exchange(false)) {
        const XrVector3f off = QRot(g_menuAnchorYaw, {g_menuX.load(), g_menuY.load(), -g_menuD.load()});
        g_menuPose.position = {g_menuAnchorPos.x + off.x, g_menuAnchorPos.y + off.y, g_menuAnchorPos.z + off.z};
        Log("MENU moved to its new placement from where it was opened (%.2f %.2f %.2f)", g_menuPose.position.x, g_menuPose.position.y, g_menuPose.position.z);
    }
    if (!g_menuPlaced) return false;
    if (g_menuDirty.exchange(false) || (XrPictureSteady() && !PanelHave(kPanelMenu))) {
        void* mapped = nullptr;
        if (SUCCEEDED(g_menuUpload->Map(0, nullptr, &mapped))) {
            std::lock_guard<std::mutex> lk(g_menuLock);
            memcpy(mapped, g_menuPixels.data(), g_menuPixels.size() * 4);
            g_menuUpload->Unmap(0, nullptr);
        }
        ID3D12Resource* dst = Acquire(g_menuChain.chain, g_menuChain.images);
        if (!dst) return false;
        *acquired = true;
        Barrier(l, dst, D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_COPY_DEST);
        D3D12_TEXTURE_COPY_LOCATION d{}, s{};
        d.pResource = dst;
        d.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
        s.pResource = g_menuUpload;
        s.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
        s.PlacedFootprint.Footprint.Format = static_cast<DXGI_FORMAT>(g_format);
        s.PlacedFootprint.Footprint.Width = w;
        s.PlacedFootprint.Footprint.Height = h;
        s.PlacedFootprint.Footprint.Depth = 1;
        s.PlacedFootprint.Footprint.RowPitch = w * 4;
        l->CopyTextureRegion(&d, 0, 0, 0, &s, nullptr);
        Barrier(l, dst, D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_RENDER_TARGET);
        PanelMirror(l, kPanelMenu, dst, w, h);
    }
    *out = {XR_TYPE_COMPOSITION_LAYER_QUAD};
    out->layerFlags = XR_COMPOSITION_LAYER_BLEND_TEXTURE_SOURCE_ALPHA_BIT;
    out->space = g_menuSpace;
    out->eyeVisibility = XR_EYE_VISIBILITY_BOTH;
    out->subImage.swapchain = g_menuChain.chain;
    out->subImage.imageRect.extent = {w, h};
    out->pose = g_menuPose;
    const float mw = g_menuW.load();
    out->size = {mw, mw * h / static_cast<float>(w)};
    return true;
}

// Panel edge masks (build 113, Steve 2026-12-03): the left eye sees further left than the right eye and the right eye further
// right, so a wide flat panel (the flat screen, the held game menu) ends at a different place in each eye at its sides. While such
// a panel is up, each eye gets a black quad, on the panel's plane, over the part the other eye cannot see: the left eye beyond the
// right eye's left edge, the right eye beyond the left eye's right edge. Both eyes then see the same panel edges (a floating
// window). Edges from the headset's own field of view (not the centred one), in the row through the eye centre. [VR] PanelEdgeMask.
// Off by default since build 193 (Steve 2026-12-13): the right eye's strip slid onto the wide flat screen at about 3 degrees of
// head turn and flickered (build 191 log, 4 of 9 samples, up to 0.6 m); with the strips gone in 192/159 the flicker was gone.
static std::atomic<int> g_edgeMask{0};
void XrSetPanelEdgeMask(int on) { g_edgeMask = on; }
static UiChain g_maskChain;
static ID3D12Resource* g_maskUpload;
static bool g_maskFilled = false;
static XrCompositionLayerQuad g_maskQuad[2];
static bool EdgeMasks(ID3D12GraphicsCommandList* l, const XrCompositionLayerQuad& panel, XrTime t, bool* acquired) {
    *acquired = false;
    if (!g_edgeMask.load() || !EnsureChain(g_maskChain, 8, 8)) return false;
    if (!g_maskFilled) {
        if (!g_maskUpload) {
            D3D12_HEAP_PROPERTIES hp{};
            hp.Type = D3D12_HEAP_TYPE_UPLOAD;
            D3D12_RESOURCE_DESC rd{};
            rd.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
            rd.Width = 256 * 8;
            rd.Height = 1;
            rd.DepthOrArraySize = 1;
            rd.MipLevels = 1;
            rd.SampleDesc.Count = 1;
            rd.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
            if (FAILED(g_dev->CreateCommittedResource(&hp, D3D12_HEAP_FLAG_NONE, &rd, D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, IID_PPV_ARGS(&g_maskUpload)))) return false;
            uint32_t* m = nullptr;
            if (FAILED(g_maskUpload->Map(0, nullptr, reinterpret_cast<void**>(&m)))) return false;
            for (int i = 0; i < 64 * 8; ++i) m[i] = 0xFF000000u;  // opaque black, rows 256 bytes apart
            g_maskUpload->Unmap(0, nullptr);
        }
        ID3D12Resource* dst = Acquire(g_maskChain.chain, g_maskChain.images);
        if (!dst) return false;
        *acquired = true;
        Barrier(l, dst, D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_COPY_DEST);
        D3D12_TEXTURE_COPY_LOCATION d{}, sl{};
        d.pResource = dst;
        d.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
        sl.pResource = g_maskUpload;
        sl.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
        sl.PlacedFootprint.Footprint.Format = static_cast<DXGI_FORMAT>(g_format);
        sl.PlacedFootprint.Footprint.Width = 8;
        sl.PlacedFootprint.Footprint.Height = 8;
        sl.PlacedFootprint.Footprint.Depth = 1;
        sl.PlacedFootprint.Footprint.RowPitch = 256;
        D3D12_BOX box{0, 0, 0, 8, 8, 1};
        l->CopyTextureRegion(&d, 0, 0, 0, &sl, &box);
        Barrier(l, dst, D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_RENDER_TARGET);
        g_maskFilled = true;
        Log("XR panel edge masks ready");
    }
    XrView v[2];
    if (!LocateIn(panel.space, t, v)) return false;
    ApplyFake(v);
    const XrQuaternionf q = panel.pose.orientation;
    const XrVector3f c = panel.pose.position, n = QRot(q, {0, 0, 1}), ux = QRot(q, {1, 0, 0});
    // x on the panel's axis where eye e's edge ray (tan along x) meets the panel's plane.
    auto edgeX = [&](int e, float tanX, float* out) {
        const XrVector3f d = QRot(v[e].pose.orientation, {tanX, 0, -1});
        const XrVector3f o = v[e].pose.position;
        const float dn = d.x * n.x + d.y * n.y + d.z * n.z;
        if (std::fabs(dn) < 1e-4f) return false;
        const float k = ((c.x - o.x) * n.x + (c.y - o.y) * n.y + (c.z - o.z) * n.z) / dn;
        if (k <= 0) return false;
        const XrVector3f x = {o.x + d.x * k - c.x, o.y + d.y * k - c.y, o.z + d.z * k - c.z};
        *out = x.x * ux.x + x.y * ux.y + x.z * ux.z;
        return true;
    };
    float rightEyeLeft, leftEyeRight;
    if (!edgeX(1, tanf(v[1].fov.angleLeft), &rightEyeLeft) || !edgeX(0, tanf(v[0].fov.angleRight), &leftEyeRight)) return false;
    static uint64_t lastLog = 0;
    if (NowUs() - lastLog > 5000000) {
        lastLog = NowUs();
        Log("XR panel edge masks: panel %.2f m wide, left eye hidden left of %.3f m, right eye hidden right of %.3f m (fov L %.3f..%.3f R %.3f..%.3f)", panel.size.width,
            rightEyeLeft, leftEyeRight, tanf(v[0].fov.angleLeft), tanf(v[0].fov.angleRight), tanf(v[1].fov.angleLeft), tanf(v[1].fov.angleRight));
    }
    const float big = 40.0f;
    for (int e = 0; e < 2; ++e) {
        XrCompositionLayerQuad& m = g_maskQuad[e];
        m = {XR_TYPE_COMPOSITION_LAYER_QUAD};
        m.space = panel.space;
        m.eyeVisibility = e == 0 ? XR_EYE_VISIBILITY_LEFT : XR_EYE_VISIBILITY_RIGHT;
        m.subImage.swapchain = g_maskChain.chain;
        m.subImage.imageRect.extent = {8, 8};
        m.pose.orientation = q;
        const float cx = e == 0 ? rightEyeLeft - big * 0.5f : leftEyeRight + big * 0.5f;
        m.pose.position = {c.x + ux.x * cx, c.y + ux.y * cx, c.z + ux.z * cx};
        m.size = {big, big};
    }
    return true;
}

// HUD quad pose: Fixed in the recentered room, or Follows head (held in front of the face).
static bool HudPose(const PoseRec& p, XrTime t, XrCompositionLayerQuad* q, int uiW, int uiH) {
    const int mode = g_hudMode.load();
    if (mode == 2) return false;
    const float x = g_hudX.load(), y = g_hudY.load(), d = g_hudD.load(), w = g_hudW.load();
    q->space = p.space;
    if (mode == 1) {
        XrVector3f hp;
        XrQuaternionf hq;
        if (!HeadIn(p.space, t, &hp, &hq)) {
            hq = p.views[0].pose.orientation;
            hp = p.views[0].pose.position;
        }
        const XrVector3f off = QRot(hq, {x, y, -d});
        q->pose.orientation = hq;
        q->pose.position = {hp.x + off.x, hp.y + off.y, hp.z + off.z};
    } else {
        q->pose.orientation = {0, 0, 0, 1};
        q->pose.position = {x, y, -d};
    }
    // The game lays its 2D HUD out on a 16:9 canvas whatever the eye rectangle's shape, so the picture is shown at 16:9
    // (Steve, 2026-11-23: at the picture's own aspect the HUD looked squashed sideways).
    (void)uiH; (void)uiW;
    q->size = {w, w * 9.0f / 16.0f};
    return true;
}

// Snapshot of the slot sent next (lab): the two eyes and the UI picture as BMP files.
static std::mutex g_snapLock;
static std::wstring g_snapBase;
void XrSnapshot(const wchar_t* base) {
    std::lock_guard<std::mutex> l(g_snapLock);
    g_snapBase = base;
}
static void WriteBmp(const std::wstring& path, const uint8_t* data, UINT pitch, UINT w, UINT h) {
    FILE* f = _wfopen(path.c_str(), L"wb");
    if (!f) return;
    const uint32_t row = w * 3 + (4 - (w * 3) % 4) % 4;
    BITMAPFILEHEADER fh{};
    BITMAPINFOHEADER ih{};
    fh.bfType = 0x4d42;
    fh.bfOffBits = sizeof(fh) + sizeof(ih);
    fh.bfSize = fh.bfOffBits + row * h;
    ih.biSize = sizeof(ih);
    ih.biWidth = static_cast<LONG>(w);
    ih.biHeight = -static_cast<LONG>(h);
    ih.biPlanes = 1;
    ih.biBitCount = 24;
    fwrite(&fh, sizeof(fh), 1, f);
    fwrite(&ih, sizeof(ih), 1, f);
    std::vector<uint8_t> line(row);
    uint64_t alphaSum = 0;
    for (UINT yy = 0; yy < h; ++yy) {
        const uint8_t* s = data + static_cast<size_t>(yy) * pitch;
        for (UINT xx = 0; xx < w; ++xx) {
            line[xx * 3] = s[xx * 4 + 2];
            line[xx * 3 + 1] = s[xx * 4 + 1];
            line[xx * 3 + 2] = s[xx * 4];
            alphaSum += s[xx * 4 + 3];
        }
        fwrite(line.data(), row, 1, f);
    }
    fclose(f);
    Log("SNAP wrote %ux%u, mean alpha %.1f", w, h, static_cast<double>(alphaSum) / (static_cast<double>(w) * h));
}
// Player snapshot (menu): both eyes side by side as one JPEG, so RigA's watcher can fetch it (it allows .jpg from the game folder).
static bool WriteJpeg(const std::wstring& path, const std::vector<uint8_t>& bgr, UINT w, UINT h);
static bool WriteJpegSbs(const std::wstring& path, const uint8_t* l, const uint8_t* r, UINT pitch, UINT w, UINT h) {
    std::vector<uint8_t> bgr(size_t(w) * 2 * 3 * h);
    for (UINT y = 0; y < h; ++y) {
        uint8_t* o = bgr.data() + size_t(y) * w * 2 * 3;
        for (int e = 0; e < 2; ++e) {
            const uint8_t* src = (e ? r : l) + size_t(y) * pitch;
            for (UINT x = 0; x < w; ++x, o += 3) { o[0] = src[x * 4 + 2]; o[1] = src[x * 4 + 1]; o[2] = src[x * 4]; }
        }
    }
    return WriteJpeg(path, bgr, w * 2, h);
}
// The game's 2D layer (menus, HUD) laid over the left eye at the UI picture's size, so a player snapshot also shows menus
// (Steve, 2026-11-30: the delivery menu was missing from every snapshot). Both are RGBA8; the UI is premultiplied unless
// the HUD premultiplied switch is off. Each UI pixel is blended over the left eye pixel at the matching spot.
static bool WriteJpegUi(const std::wstring& path, const uint8_t* eye, UINT eyePitch, UINT ew, UINT eh, const uint8_t* ui, UINT uiPitch, UINT uw, UINT uh, bool premul) {
    std::vector<uint8_t> bgr(size_t(uw) * 3 * uh);
    for (UINT y = 0; y < uh; ++y) {
        const uint8_t* u = ui + size_t(y) * uiPitch;
        const uint8_t* e = eye + size_t(std::min<UINT>(eh - 1, static_cast<UINT>(uint64_t(y) * eh / uh))) * eyePitch;
        uint8_t* o = bgr.data() + size_t(y) * uw * 3;
        for (UINT x = 0; x < uw; ++x, o += 3) {
            const uint8_t* ep = e + size_t(std::min<UINT>(ew - 1, static_cast<UINT>(uint64_t(x) * ew / uw))) * 4;
            const uint8_t* up = u + size_t(x) * 4;
            const unsigned a = up[3];
            for (int c = 0; c < 3; ++c) {
                const unsigned src = premul ? up[2 - c] * 255u : up[2 - c] * a;
                o[c] = static_cast<uint8_t>(std::min(255u, (src + ep[2 - c] * (255u - a) + 127u) / 255u));
            }
        }
    }
    return WriteJpeg(path, bgr, uw, uh);
}
static bool WriteJpeg(const std::wstring& path, const std::vector<uint8_t>& bgr, UINT w, UINT h) {
    const HRESULT ci = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    IWICImagingFactory* f = nullptr;
    IWICStream* st = nullptr;
    IWICBitmapEncoder* enc = nullptr;
    IWICBitmapFrameEncode* fr = nullptr;
    IPropertyBag2* props = nullptr;
    bool ok = SUCCEEDED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&f))) && SUCCEEDED(f->CreateStream(&st)) &&
              SUCCEEDED(st->InitializeFromFilename(path.c_str(), GENERIC_WRITE)) && SUCCEEDED(f->CreateEncoder(GUID_ContainerFormatJpeg, nullptr, &enc)) &&
              SUCCEEDED(enc->Initialize(st, WICBitmapEncoderNoCache)) && SUCCEEDED(enc->CreateNewFrame(&fr, &props));
    if (ok && props) {
        PROPBAG2 opt{};
        opt.pstrName = const_cast<LPOLESTR>(L"ImageQuality");
        VARIANT v;
        VariantInit(&v);
        v.vt = VT_R4;
        v.fltVal = 0.92f;
        props->Write(1, &opt, &v);
    }
    WICPixelFormatGUID fmt = GUID_WICPixelFormat24bppBGR;
    ok = ok && SUCCEEDED(fr->Initialize(props)) && SUCCEEDED(fr->SetSize(w, h)) && SUCCEEDED(fr->SetPixelFormat(&fmt)) &&
         SUCCEEDED(fr->WritePixels(h, w * 3, UINT(bgr.size()), const_cast<BYTE*>(bgr.data()))) && SUCCEEDED(fr->Commit()) && SUCCEEDED(enc->Commit());
    if (props) props->Release();
    if (fr) fr->Release();
    if (enc) enc->Release();
    if (st) st->Release();
    if (f) f->Release();
    if (SUCCEEDED(ci)) CoUninitialize();
    return ok;
}

static void SnapshotSlot(const Slot& s, const std::wstring& base) {
    ID3D12Resource* src[3] = {s.eye[0], s.eye[1], s.hasUi ? s.ui : nullptr};
    const wchar_t* sfx[3] = {L"_L.bmp", L"_R.bmp", L"_ui.bmp"};
    ID3D12CommandAllocator* alloc = nullptr;
    ID3D12GraphicsCommandList* l = nullptr;
    g_dev->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&alloc));
    g_dev->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, alloc, nullptr, IID_PPV_ARGS(&l));
    ID3D12Resource* bufs[3] = {};
    D3D12_PLACED_SUBRESOURCE_FOOTPRINT fp[3]{};
    for (int i = 0; i < 3; ++i) {
        if (!src[i]) continue;
        const D3D12_RESOURCE_DESC d = src[i]->GetDesc();
        UINT64 total = 0;
        g_dev->GetCopyableFootprints(&d, 0, 1, 0, &fp[i], nullptr, nullptr, &total);
        D3D12_HEAP_PROPERTIES hp{};
        hp.Type = D3D12_HEAP_TYPE_READBACK;
        D3D12_RESOURCE_DESC bd{};
        bd.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
        bd.Width = total;
        bd.Height = 1;
        bd.DepthOrArraySize = 1;
        bd.MipLevels = 1;
        bd.SampleDesc.Count = 1;
        bd.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
        g_dev->CreateCommittedResource(&hp, D3D12_HEAP_FLAG_NONE, &bd, D3D12_RESOURCE_STATE_COPY_DEST, nullptr, IID_PPV_ARGS(&bufs[i]));
        D3D12_TEXTURE_COPY_LOCATION dst{}, s2{};
        dst.pResource = bufs[i];
        dst.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
        dst.PlacedFootprint = fp[i];
        s2.pResource = src[i];
        s2.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
        l->CopyTextureRegion(&dst, 0, 0, 0, &s2, nullptr);
    }
    l->Close();
    ID3D12CommandList* lists[] = {l};
    g_queue->ExecuteCommandLists(1, lists);
    const uint64_t v = ++g_xrFenceValue;
    g_queue->Signal(g_xrFence, v);
    g_xrFence->SetEventOnCompletion(v, g_fenceEvent);
    WaitForSingleObject(g_fenceEvent, 3000);
    Log("SNAP slot serial %llu", static_cast<unsigned long long>(s.serial));
    const bool jpeg = base.size() > 4 && base.compare(base.size() - 4, 4, L".jpg") == 0;
    if (jpeg) {
        void* pl = nullptr, *pr = nullptr;
        if (bufs[0] && bufs[1] && SUCCEEDED(bufs[0]->Map(0, nullptr, &pl)) && SUCCEEDED(bufs[1]->Map(0, nullptr, &pr))) {
            const bool ok = WriteJpegSbs(base, static_cast<uint8_t*>(pl), static_cast<uint8_t*>(pr), fp[0].Footprint.RowPitch, fp[0].Footprint.Width, fp[0].Footprint.Height);
            char a[MAX_PATH];
            WideCharToMultiByte(CP_UTF8, 0, base.c_str(), -1, a, sizeof(a), nullptr, nullptr);
            Log("SNAP %s %s (both eyes side by side)", ok ? "wrote" : "FAILED to write", a);
            // The menu/HUD layer over the left eye, next to it as <name>_ui.jpg (only when the slot carries a UI picture).
            std::wstring uiPath;
            void* pu = nullptr;
            if (ok && bufs[2] && SUCCEEDED(bufs[2]->Map(0, nullptr, &pu))) {
                uiPath = base.substr(0, base.size() - 4) + L"_ui.jpg";
                const bool uok = WriteJpegUi(uiPath, static_cast<uint8_t*>(pl), fp[0].Footprint.RowPitch, fp[0].Footprint.Width, fp[0].Footprint.Height,
                                             static_cast<uint8_t*>(pu), fp[2].Footprint.RowPitch, fp[2].Footprint.Width, fp[2].Footprint.Height, g_hudPremul.load());
                char b[MAX_PATH];
                WideCharToMultiByte(CP_UTF8, 0, uiPath.c_str(), -1, b, sizeof(b), nullptr, nullptr);
                Log("SNAP %s %s (menu/HUD layer %ux%u over the left eye)", uok ? "wrote" : "FAILED to write", b, fp[2].Footprint.Width, fp[2].Footprint.Height);
                if (!uok) uiPath.clear();
            }
            if (ok) {  // the index RigA's watcher reads (lab.py riga_snaps)
                const size_t slash = base.find_last_of(L'\\');
                const std::wstring dir = base.substr(0, slash + 1), name = base.substr(slash + 1);
                if (FILE* ix = _wfopen((dir + L"index.txt").c_str(), L"ab")) {
                    char n[MAX_PATH];
                    WideCharToMultiByte(CP_UTF8, 0, name.c_str(), -1, n, sizeof(n), nullptr, nullptr);
                    fprintf(ix, "%s\r\n", n);
                    if (!uiPath.empty()) {
                        WideCharToMultiByte(CP_UTF8, 0, uiPath.substr(slash + 1).c_str(), -1, n, sizeof(n), nullptr, nullptr);
                        fprintf(ix, "%s\r\n", n);
                    }
                    fclose(ix);
                }
            }
        }
        for (int i = 0; i < 3; ++i) if (bufs[i]) { bufs[i]->Unmap(0, nullptr); bufs[i]->Release(); bufs[i] = nullptr; }
    }
    for (int i = 0; i < 3; ++i) {
        if (!bufs[i]) continue;
        void* p = nullptr;
        if (SUCCEEDED(bufs[i]->Map(0, nullptr, &p))) {
            WriteBmp(base + sfx[i], static_cast<uint8_t*>(p), fp[i].Footprint.RowPitch, fp[i].Footprint.Width, fp[i].Footprint.Height);
            bufs[i]->Unmap(0, nullptr);
        }
        bufs[i]->Release();
    }
    l->Release();
    alloc->Release();
}

static void PollEvents() {
    XrEventDataBuffer ev{XR_TYPE_EVENT_DATA_BUFFER};
    while (p_xrPollEvent(g_inst, &ev) == XR_SUCCESS) {
        if (ev.type == XR_TYPE_EVENT_DATA_REFERENCE_SPACE_CHANGE_PENDING) {
            const auto& c = *reinterpret_cast<XrEventDataReferenceSpaceChangePending*>(&ev);
            if (c.referenceSpaceType == XR_REFERENCE_SPACE_TYPE_LOCAL) {
                Log("XR the runtime recentered its seated space");
                g_runtimeRecentered = true;
            }
        } else if (ev.type == XR_TYPE_EVENT_DATA_SESSION_STATE_CHANGED) {
            const auto& s = *reinterpret_cast<XrEventDataSessionStateChanged*>(&ev);
            g_state = s.state;
            Log("XR session state %d", static_cast<int>(s.state));
            if (s.state == XR_SESSION_STATE_READY) {
                XrSessionBeginInfo bi{XR_TYPE_SESSION_BEGIN_INFO};
                bi.primaryViewConfigurationType = XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO;
                Log("XR xrBeginSession %d", static_cast<int>(p_xrBeginSession(g_sess, &bi)));
            } else if (s.state == XR_SESSION_STATE_STOPPING) {
                p_xrEndSession(g_sess);
            }
        } else if (ev.type == XR_TYPE_EVENT_DATA_INSTANCE_LOSS_PENDING) {
            Log("XR the runtime is closing (instance loss pending)");
        }
        ev = {XR_TYPE_EVENT_DATA_BUFFER};
    }
}

static XrCompositionLayerProjectionView g_pv[2];
static XrCompositionLayerQuad g_screenQuad;
static bool g_screenShown;
static int g_screenW = 1, g_screenH = 1;
static XrCompositionLayerProjection g_proj;
static XrCompositionLayerQuad g_hudQuad, g_menuQuad;
static bool g_haveSent;
static int g_sentUiW, g_sentUiH;

// Pace the headset to the game (2026-11-28, Steve: fpsVR showed 72 while the game ran 45 to 50): wait for a new game frame
// before starting the next headset frame, so SteamVR sees the game's real rate, counts the misses and uses its own smoothing.
// A 50 ms timeout keeps the session alive during loads and menus. Off: the old way, the last picture sent again.
static std::atomic<bool> g_waitForGame{true};
void XrSetWaitForGame(bool on) { g_waitForGame = on; }
static uint64_t g_lastFrameSent = 0;

// Lab frame trace (build 130): one record per headset frame, for judder hunts. Started by XrTraceStart, written out by XrTraceDump.
struct XrTraceRec {
    uint64_t tLoop, tGameReady, tWaitRet, tEnd;  // QPC microseconds
    int64_t predicted, period;                    // OpenXR nanoseconds
    uint64_t slotFrame, serial;                   // the slot picked (frame number in write order, pose serial)
    uint32_t newestAge;                           // slot frames written since the one picked (more than 0: newer frames were waiting)
    uint8_t fresh, shouldRender, screen;
};
static XrTraceRec* g_xtr = nullptr;
static std::atomic<int> g_xtrN{0}, g_xtrMax{0};
void XrTraceStart(int n) {
    g_xtrMax = 0;
    if (!g_xtr) g_xtr = static_cast<XrTraceRec*>(calloc(20000, sizeof(XrTraceRec)));
    g_xtrN = 0;
    g_xtrMax = std::clamp(n, 0, 20000);
}
bool XrTraceDone() { return g_xtrMax.load() > 0 && g_xtrN.load() >= g_xtrMax.load(); }
bool XrTraceDump(const wchar_t* path) {
    const int n = std::min(g_xtrN.load(), g_xtrMax.load());
    FILE* f = _wfopen(path, L"w");
    if (!f) return false;
    fprintf(f, "i,tLoop,tGameReady,tWaitRet,tEnd,predicted,period,slotFrame,serial,newestAge,fresh,shouldRender,screen\n");
    for (int i = 0; i < n; ++i) {
        const XrTraceRec& r = g_xtr[i];
        fprintf(f, "%d,%llu,%llu,%llu,%llu,%lld,%lld,%llu,%llu,%u,%u,%u,%u\n", i, (unsigned long long)r.tLoop, (unsigned long long)r.tGameReady, (unsigned long long)r.tWaitRet,
                (unsigned long long)r.tEnd, (long long)r.predicted, (long long)r.period, (unsigned long long)r.slotFrame, (unsigned long long)r.serial, r.newestAge, r.fresh, r.shouldRender, r.screen);
    }
    fclose(f);
    g_xtrMax = 0;
    return true;
}

static DWORD WINAPI XrWorker(void*) {
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_HIGHEST);
    bool hudFilled = false;
    for (;;) {
        PollEvents();
        const int st = g_state;
        if (st != XR_SESSION_STATE_READY && st != XR_SESSION_STATE_SYNCHRONIZED && st != XR_SESSION_STATE_VISIBLE && st != XR_SESSION_STATE_FOCUSED) {
            Sleep(10);
            continue;
        }
        XrTraceRec tr{};
        tr.tLoop = NowUs();
        if (g_waitForGame.load() && g_haveSent) {
            const uint64_t g0 = NowUs();
            for (;;) {
                const int n = g_newest.load();
                if (n >= 0 && g_slots[n].frame != g_lastFrameSent) break;
                if (NowUs() - g0 > 50000) break;
                Sleep(1);
            }
        }
        XrFrameState fs{XR_TYPE_FRAME_STATE};
        const uint64_t w0 = NowUs();
        tr.tGameReady = w0;
        XrResult r = p_xrWaitFrame(g_sess, nullptr, &fs);
        const uint64_t waited = NowUs() - w0;
        tr.tWaitRet = NowUs();
        tr.predicted = fs.predictedDisplayTime;
        tr.period = fs.predictedDisplayPeriod;
        tr.shouldRender = fs.shouldRender ? 1 : 0;
        c_waitUs += waited;
        Max(c_waitUsMax, waited);
        if (XR_FAILED(r)) {
            Log("XR xrWaitFrame failed %d", static_cast<int>(r));
            Sleep(100);
            continue;
        }
        g_predicted = fs.predictedDisplayTime;
        g_periodNs = fs.predictedDisplayPeriod;
        ++c_xrFrames;
        r = p_xrBeginFrame(g_sess, nullptr);
        if (XR_FAILED(r)) {
            Log("XR xrBeginFrame failed %d", static_cast<int>(r));
            continue;
        }
        XrFrameEndInfo ei{XR_TYPE_FRAME_END_INFO};
        ei.displayTime = fs.predictedDisplayTime;
        ei.environmentBlendMode = XR_ENVIRONMENT_BLEND_MODE_OPAQUE;
        const XrCompositionLayerBaseHeader* layers[6];
        uint32_t layerCount = 0;
        const uint64_t c0 = NowUs();
        // The newest finished slot.
        int pick = g_newest.load();
        bool fresh = false;
        PoseRec pose{};
        PoseRec poseEye[2]{};
        if (pick >= 0) {
            // Hold it, then check it is still the newest: the game only writes slots that are neither newest nor held.
            do {
                pick = g_newest.load();
                g_xrHolds = pick;
            } while (g_newest.load() != pick);
            Slot& s = g_slots[pick];
            // Same queue: the game's copy into the slot runs before the XR thread's copy out of it.
            fresh = s.frame != g_lastFrameSent;
            if (fresh && !s.screen) {
                std::lock_guard<std::mutex> l(g_poseLock);
                const PoseRec& p = g_poses[s.serial % kPoses];
                if (p.serial == s.serial) {
                    pose = p;
                    for (int e = 0; e < 2; ++e) {  // alternate eye: the held eye goes with the pose it was drawn with
                        const PoseRec& q = g_poses[s.serialEye[e] % kPoses];
                        poseEye[e] = (s.serialEye[e] && q.serial == s.serialEye[e]) ? q : p;
                    }
                } else {
                    fresh = false;
                    ++c_poseLost;
                }
            }
            if (fresh) g_lastFrameSent = s.frame;
            tr.slotFrame = s.frame;
            tr.serial = s.serial;
            tr.screen = s.screen ? 1 : 0;
            tr.newestAge = static_cast<uint32_t>(*reinterpret_cast<volatile uint64_t*>(&g_slotFrame) - s.frame);
        }
        tr.fresh = fresh ? 1 : 0;
        if (fs.shouldRender && (fresh || g_haveSent)) {
            ID3D12CommandAllocator* alloc = g_xrAlloc[g_xrRingIndex];
            ID3D12GraphicsCommandList* l = g_xrList[g_xrRingIndex];
            if (g_xrFence->GetCompletedValue() < g_xrRingValue[g_xrRingIndex]) {
                g_xrFence->SetEventOnCompletion(g_xrRingValue[g_xrRingIndex], g_fenceEvent);
                WaitForSingleObject(g_fenceEvent, 100);
            }
            alloc->Reset();
            l->Reset(alloc, nullptr);
            bool eyeAcq = false, hudAcq = false, menuAcq = false;
            bool screenAcq = false;
            if (fresh && g_slots[pick].screen) {
                // Title, menus, loading: the game's own picture on a flat screen fixed in the room.
                Slot& s = g_slots[pick];
                if (s.ui && EnsureChain(g_screenChain, s.uiW, s.uiH, 2560, 1600)) {
                    ID3D12Resource* dst = Acquire(g_screenChain.chain, g_screenChain.images);
                    if (dst) {
                        CopyInto(l, dst, s.ui);
                        PanelMirror(l, kPanelScreen, dst, g_screenChain.w, g_screenChain.h);
                        screenAcq = true;
                        g_screenW = s.uiW;
                        g_screenH = s.uiH;
                    }
                }
                if (!g_screenShown) Log("XR flat screen on (no 3D world): %dx%d", s.uiW, s.uiH);
                g_screenShown = true;
                g_haveSent = true;
                ++c_xrNew;
            } else if (fresh) {
                Slot& s = g_slots[pick];
                if (g_screenShown) Log("XR flat screen off: 3D world in both eyes");
                g_screenShown = false;
                for (int e = 0; e < 2; ++e) {
                    ID3D12Resource* dst = Acquire(g_chain[e], g_images[e]);
                    if (dst) CopyInto(l, dst, s.eye[e]);
                    g_pv[e] = {XR_TYPE_COMPOSITION_LAYER_PROJECTION_VIEW};
                    g_pv[e].pose = poseEye[e].views[e].pose;
                    g_pv[e].fov = poseEye[e].views[e].fov;
                    g_pv[e].subImage.swapchain = g_chain[e];
                    g_pv[e].subImage.imageRect.extent = {g_eyeW, g_eyeH};
                }
                eyeAcq = true;
                g_proj = {XR_TYPE_COMPOSITION_LAYER_PROJECTION};
                g_proj.space = pose.space;
                g_proj.viewCount = 2;
                g_proj.views = g_pv;
                g_haveProj = true;
                if (s.hasUi && s.ui && EnsureChain(g_hudChain, s.uiW, s.uiH, 2560, 2880)) {
                    ID3D12Resource* dst = Acquire(g_hudChain.chain, g_hudChain.images);
                    if (dst) {
                        CopyInto(l, dst, s.ui);
                        PanelMirror(l, kPanelHud, dst, g_hudChain.w, g_hudChain.h);
                        hudAcq = true;
                        hudFilled = true;
                        g_sentUiW = s.uiW;
                        g_sentUiH = s.uiH;
                    }
                }
                g_haveSent = true;
                ++c_xrNew;
            } else {
                ++c_xrRepeat;
            }
            bool haveScreen = false;
            XrPosef viewPoses[2] = {g_pv[0].pose, g_pv[1].pose};
            XrFovf viewFovs[2] = {g_pv[0].fov, g_pv[1].fov};
            XrSpace frameSpace = g_proj.space;
            // Frozen world behind a pause screen: drawn first, under the screen and the menu.
            const bool worldBehind = g_screenShown && g_haveProj && g_pauseWorld.load() && g_pauseWorldNow.load();
            {
                static int lastWorld = -1;
                if (g_screenShown && lastWorld != (worldBehind ? 1 : 0)) {
                    lastWorld = worldBehind ? 1 : 0;
                    Log("XR flat screen %s", worldBehind ? "over the frozen 3D world (pause during play)" : "in the void (no world behind)");
                } else if (!g_screenShown) lastWorld = -1;
            }
            if (worldBehind) layers[layerCount++] = reinterpret_cast<XrCompositionLayerBaseHeader*>(&g_proj);
            if (g_screenShown) {
                // No world: the screen, placed ahead of where the seated space faces, 2.5 m away, 4.2 m wide (about 80 degrees;
                // Steve, 2026-11-25: the splash screens and the title menu were too small at 2.8 m).
                frameSpace = CurSpace();
                g_screenQuad = {XR_TYPE_COMPOSITION_LAYER_QUAD};
                g_screenQuad.space = frameSpace;
                g_screenQuad.eyeVisibility = XR_EYE_VISIBILITY_BOTH;
                g_screenQuad.subImage.swapchain = g_screenChain.chain;
                // One texel short on the right and bottom (build 192): the picture sits top-left in a bigger swapchain, and the
                // compositor's bilinear filter at the rect's edge reads half a texel past it, where each swapchain image still holds
                // a different older picture (the 2560-wide title, then 1920x1080): a flickering line at the right and bottom edges.
                g_screenQuad.subImage.imageRect.extent = {std::max(1, g_screenW - 1), std::max(1, g_screenH - 1)};
                g_screenQuad.pose = {{0, 0, 0, 1}, {0, 0, -2.5f}};
                g_screenQuad.size = {4.2f, 4.2f * g_screenH / static_cast<float>(std::max(1, g_screenW))};
                haveScreen = g_screenChain.chain != XR_NULL_HANDLE;
                XrView v[2];
                if (LocateIn(frameSpace, fs.predictedDisplayTime, v)) {
                    ApplyFake(v);
                    for (int e = 0; e < 2; ++e) { viewPoses[e] = v[e].pose; viewFovs[e] = v[e].fov; }
                }
            } else {
                layers[layerCount++] = reinterpret_cast<XrCompositionLayerBaseHeader*>(&g_proj);
            }
            // HUD.
            bool haveHud = false;
            if (hudFilled && !g_screenShown) {
                g_hudQuad = {XR_TYPE_COMPOSITION_LAYER_QUAD};
                g_hudQuad.layerFlags = XR_COMPOSITION_LAYER_BLEND_TEXTURE_SOURCE_ALPHA_BIT | (g_hudPremul.load() ? 0 : XR_COMPOSITION_LAYER_UNPREMULTIPLIED_ALPHA_BIT);
                g_hudQuad.eyeVisibility = XR_EYE_VISIBILITY_BOTH;
                g_hudQuad.subImage.swapchain = g_hudChain.chain;
                g_hudQuad.subImage.imageRect.extent = {g_sentUiW, g_sentUiH};
                PoseRec cur{};
                cur.space = g_proj.space;
                cur.views[0].pose = g_pv[0].pose;
                haveHud = HudPose(cur, fs.predictedDisplayTime, &g_hudQuad, g_sentUiW, g_sentUiH);
                if (g_holdOn.load() && g_heldPanel.load()) haveHud = HeldMenuPanel(&g_hudQuad);
            }
            const bool haveMenu = MenuRecord(l, &g_menuQuad, fs.predictedDisplayTime, &menuAcq);
            bool maskAcq = false, haveMasks = false;
            if (haveScreen && !worldBehind) haveMasks = EdgeMasks(l, g_screenQuad, fs.predictedDisplayTime, &maskAcq);
            else if (!worldBehind && haveHud && g_holdOn.load() && g_heldPanel.load()) haveMasks = EdgeMasks(l, g_hudQuad, fs.predictedDisplayTime, &maskAcq);
            bool steady = false;
            if (XrPictureSteady()) {
                PanelsBegin();
                if (haveScreen) PanelAdd(kPanelScreen, g_screenQuad);
                if (haveHud) PanelAdd(kPanelHud, g_hudQuad);
                if (haveMenu) PanelAdd(kPanelMenu, g_menuQuad);
                steady = PanelsRender(l, viewPoses, viewFovs, frameSpace);
            }
            if (steady) {
                layers[layerCount++] = reinterpret_cast<XrCompositionLayerBaseHeader*>(&g_picLayer);
            } else {
                if (haveScreen) layers[layerCount++] = reinterpret_cast<XrCompositionLayerBaseHeader*>(&g_screenQuad);
                if (haveHud) layers[layerCount++] = reinterpret_cast<XrCompositionLayerBaseHeader*>(&g_hudQuad);
                if (haveMenu) layers[layerCount++] = reinterpret_cast<XrCompositionLayerBaseHeader*>(&g_menuQuad);
            }
            if (haveMasks) for (int e = 0; e < 2; ++e) layers[layerCount++] = reinterpret_cast<XrCompositionLayerBaseHeader*>(&g_maskQuad[e]);
            l->Close();
            ID3D12CommandList* lists[] = {l};
            g_queue->ExecuteCommandLists(1, lists);
            const uint64_t v = ++g_xrFenceValue;
            g_queue->Signal(g_xrFence, v);
            g_xrRingValue[g_xrRingIndex] = v;
            g_xrRingIndex = (g_xrRingIndex + 1) % kXrRing;
            if (pick >= 0 && fresh) g_slots[pick].xrDone = v;
            g_xrHolds = -1;
            if (eyeAcq) for (int e = 0; e < 2; ++e) Release(g_chain[e]);
            if (hudAcq) Release(g_hudChain.chain);
            if (screenAcq) Release(g_screenChain.chain);
            if (menuAcq) Release(g_menuChain.chain);
            if (maskAcq) Release(g_maskChain.chain);
            PanelsRelease();
            if (fresh) {
                std::wstring base;
                {
                    std::lock_guard<std::mutex> lk(g_snapLock);
                    base.swap(g_snapBase);
                }
                if (!base.empty()) SnapshotSlot(g_slots[pick], base);
            }
        } else {
            g_xrHolds = -1;
            ++c_xrEmpty;
        }
        const uint64_t copied = NowUs() - c0;
        c_xrCopyUs += copied;
        Max(c_xrCopyUsMax, copied);
        ei.layerCount = layerCount;
        ei.layers = layers;
        const uint64_t e0 = NowUs();
        r = p_xrEndFrame(g_sess, &ei);
        const uint64_t ended = NowUs() - e0;
        c_endUs += ended;
        Max(c_endUsMax, ended);
        if (XR_FAILED(r)) Log("XR xrEndFrame failed %d", static_cast<int>(r));
        tr.tEnd = NowUs();
        const int ti = g_xtrN.load();
        if (ti < g_xtrMax.load() && g_xtr) { g_xtr[ti] = tr; g_xtrN = ti + 1; }
    }
}

bool XrStartSession(ID3D12CommandQueue* queue, int eyeW, int eyeH) {
    g_queue = queue;
    if (FAILED(queue->GetDevice(IID_PPV_ARGS(&g_dev)))) {
        snprintf(g_err, sizeof(g_err), "no D3D12 device from the game's queue");
        return false;
    }
    XrGraphicsRequirementsD3D12KHR req{XR_TYPE_GRAPHICS_REQUIREMENTS_D3D12_KHR};
    XrResult r = p_xrGetD3D12GraphicsRequirementsKHR(g_inst, g_sys, &req);
    const LUID ours = g_dev->GetAdapterLuid();
    Log("XR graphics requirements %d, runtime adapter %08lx%08lx, game adapter %08lx%08lx%s", static_cast<int>(r), req.adapterLuid.HighPart, req.adapterLuid.LowPart, ours.HighPart, ours.LowPart,
        (req.adapterLuid.LowPart != ours.LowPart || req.adapterLuid.HighPart != ours.HighPart) ? " (differ; expected on RigB's fake headset)" : "");
    XrGraphicsBindingD3D12KHR b{XR_TYPE_GRAPHICS_BINDING_D3D12_KHR};
    b.device = g_dev;
    b.queue = g_queue;
    XrSessionCreateInfo sc{XR_TYPE_SESSION_CREATE_INFO};
    sc.next = &b;
    sc.systemId = g_sys;
    r = p_xrCreateSession(g_inst, &sc, &g_sess);
    if (XR_FAILED(r)) {
        SetErr("the headset session could not start", r);
        return false;
    }
    XrReferenceSpaceCreateInfo rs{XR_TYPE_REFERENCE_SPACE_CREATE_INFO};
    rs.referenceSpaceType = XR_REFERENCE_SPACE_TYPE_LOCAL;
    rs.poseInReferenceSpace.orientation.w = 1;
    p_xrCreateReferenceSpace(g_sess, &rs, &g_baseSpace);
    XrSpace first = XR_NULL_HANDLE;
    p_xrCreateReferenceSpace(g_sess, &rs, &first);
    g_spaceBits = reinterpret_cast<uint64_t>(first);
    uint32_t nf = 0;
    p_xrEnumerateSwapchainFormats(g_sess, 0, &nf, nullptr);
    std::vector<int64_t> fmts(nf);
    p_xrEnumerateSwapchainFormats(g_sess, nf, &nf, fmts.data());
    int64_t format = 0;
    for (int64_t f : fmts) if (f == DXGI_FORMAT_R8G8B8A8_UNORM_SRGB) format = f;
    if (!format) for (int64_t f : fmts) if (f == DXGI_FORMAT_R8G8B8A8_UNORM) format = f;
    Log("XR swapchain format %lld (%u offered)", format, nf);
    if (!format) {
        snprintf(g_err, sizeof(g_err), "the runtime offers no 8-bit RGBA picture format");
        return false;
    }
    g_format = format;
    g_eyeW = eyeW;
    g_eyeH = eyeH;
    for (int e = 0; e < 2; ++e) {
        XrSwapchainCreateInfo ci{XR_TYPE_SWAPCHAIN_CREATE_INFO};
        ci.usageFlags = XR_SWAPCHAIN_USAGE_COLOR_ATTACHMENT_BIT | XR_SWAPCHAIN_USAGE_TRANSFER_DST_BIT;
        ci.format = format;
        ci.sampleCount = 1;
        ci.width = eyeW;
        ci.height = eyeH;
        ci.faceCount = 1;
        ci.arraySize = 1;
        ci.mipCount = 1;
        r = p_xrCreateSwapchain(g_sess, &ci, &g_chain[e]);
        if (XR_FAILED(r)) {
            SetErr("the eye pictures could not be made", r);
            return false;
        }
        uint32_t n = 0;
        p_xrEnumerateSwapchainImages(g_chain[e], 0, &n, nullptr);
        g_images[e].assign(n, {XR_TYPE_SWAPCHAIN_IMAGE_D3D12_KHR});
        p_xrEnumerateSwapchainImages(g_chain[e], n, &n, reinterpret_cast<XrSwapchainImageBaseHeader*>(g_images[e].data()));
    }
    for (int i = 0; i < kXrRing; ++i) {
        g_dev->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&g_xrAlloc[i]));
        g_dev->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, g_xrAlloc[i], nullptr, IID_PPV_ARGS(&g_xrList[i]));
        g_xrList[i]->Close();
    }
    g_dev->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&g_gameFence));
    g_dev->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&g_xrFence));
    g_fenceEvent = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    if (!BlitSetup()) {
        snprintf(g_err, sizeof(g_err), "the mod's eye copy could not be set up");
        return false;
    }
    g_running = true;
    if (HANDLE t = CreateThread(nullptr, 0, XrWorker, nullptr, 0, nullptr)) CloseHandle(t);
    Log("XR session created, eye pictures %dx%d, %d slots, XR thread started", eyeW, eyeH, kSlots);
    return true;
}

void XrStatsLine(char* out, int size, double seconds) {
    const uint64_t frames = c_xrFrames.exchange(0), subm = c_submitted.exchange(0);
    const double nf = frames ? static_cast<double>(frames) : 1.0, ns = subm ? static_cast<double>(subm) : 1.0;
    snprintf(out, size,
             "XRSTAT state %d, period %.2f ms, headset frames %.1f/s (new %llu, repeated %llu, empty %llu), game frames sent %.1f/s, skipped (no free slot) %llu, pose lost %llu | "
             "xrWaitFrame %.2f ms (max %.2f), xrEndFrame %.2f ms (max %.2f), XR copies %.2f ms (max %.2f), game-side copy %.2f ms (max %.2f)",
             g_state.load(), g_periodNs.load() / 1e6, frames / seconds, static_cast<unsigned long long>(c_xrNew.exchange(0)), static_cast<unsigned long long>(c_xrRepeat.exchange(0)),
             static_cast<unsigned long long>(c_xrEmpty.exchange(0)), subm / seconds, static_cast<unsigned long long>(c_skipped.exchange(0)), static_cast<unsigned long long>(c_poseLost.exchange(0)),
             c_waitUs.exchange(0) / nf / 1000.0, c_waitUsMax.exchange(0) / 1000.0, c_endUs.exchange(0) / nf / 1000.0, c_endUsMax.exchange(0) / 1000.0, c_xrCopyUs.exchange(0) / nf / 1000.0,
             c_xrCopyUsMax.exchange(0) / 1000.0, c_submitUs.exchange(0) / ns / 1000.0, c_submitUsMax.exchange(0) / 1000.0);
}
