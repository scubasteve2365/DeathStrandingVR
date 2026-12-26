// Death Stranding VR. Copyright (c) 2026 scubasteve2365. MIT licence.
// OpenXR side, ported from Rift Apart VR's xr.cpp (same author, MIT) and reshaped for build 1:
// the game never waits for the headset. The game's Present thread copies each finished frame into a ring of slots
// (a busy slot is skipped and counted), and the mod's own XR thread hands the newest slot to the runtime.
#pragma once
#include <cstdint>

struct ID3D12CommandQueue;
struct ID3D12Resource;

struct XrEyePose {
    float qx, qy, qz, qw;     // orientation in the recentered seated space (OpenXR axes: x right, y up, -z forward)
    float px, py, pz;         // position, metres
    float tanLeft, tanRight, tanUp, tanDown;
};

// Loads openxr_loader.dll from dir, logs the runtime, its add-ons and the headset, and reads the recommended eye size.
bool XrInit(const wchar_t* dir, const wchar_t* ini);
const char* XrError();  // the last start error in plain words, empty when VR started
void XrRecommended(int* w, int* h);
void XrMaxEyeSize(int* w, int* h);
const char* XrRuntimeName();
const char* XrSystemName();
// Starts the session on the game's queue (and its device). eyeW x eyeH is the size of each eye image sent to the headset.
bool XrStartSession(ID3D12CommandQueue* queue, int eyeW, int eyeH);
// Held game menu: on = every later XrLocate returns the pose recorded for `serial` (the last frame the scene was drawn);
// false when that serial has left the pose ring (the newest pose is held instead). off = live head poses again.
bool XrHoldPose(bool on, uint64_t serial);
// While held: the UI on its own room-fixed panel ahead of the held head (1, default) or on the HUD panel as set (0).
void XrSetHeldMenuPanel(int on);
void XrSetUiCrop(float margin);
void XrSetScreenCrop(int on);
void XrSetPauseWorld(int on);       // [VR] PauseWorld: setting
void XrSetPauseWorldNow(bool on);   // game side, per Present: this flat screen is a pause over play
void XrSetPanelEdgeMask(int on);
void XrSetHeldMenuPanelWidth(float m);
void XrSetHeldMenuAspect(int mode);
void XrSetHeldMenuPanelHeight(float m);
// UI layout probe (build 272): with two views, the newest comparison of the UI target's two halves on a 128 x 64 grid: points
// with UI content, and of those the points where the halves differ (a menu laid out once over the whole target). reads = results
// so far (0 = none yet). XrSetUiLayoutProbe(0) stops the GPU pass.
bool XrUiLayout(uint32_t* content, uint32_t* diff, uint64_t* reads);
void XrSetUiLayoutProbe(int on);
bool XrRunning();        // session created
int XrState();           // OpenXR session state (5 = focused)
int64_t XrPeriodNs();    // display period the runtime reports, 0 before the first frame

// Game thread, once per tick before the views are built: the newest head pose for this tick, and its serial.
bool XrLocate(XrEyePose out[2], uint64_t* serial);

// Present thread: copy this frame's two eye halves of `scene` (rectangle sceneRect = left, top, right, bottom of both eyes
// together; the eyes are its left and right halves) and the whole of `ui` into a free slot, tagged with the pose serial.
// States are the resources' current D3D12 states. Returns false when no slot was free (counted, never waited on).
// Build 295 lab, markers in the world: icon cells in the right half of the UI picture and where they belong in the world.
struct XrMarkers {
    static const int kMax = 20;  // 5 x 5 cells; the last row always stays free (see XrMarksOver)
    struct Item { double pos[3], base[3]; float line; float cell[4]; };  // icon and ground point, ground line strength 0..1; cell centre and half size as fractions of the right half
    struct Cam { double pos[3]; float R[3], F[3], U[3], e[6]; };  // e: near, far, top, bottom, left, right (at near)
    int n = 0;
    float tanHalf[2] = {};  // half size of a cell as seen from the head, as a tangent
    Cam cam[2] = {};
    Item it[kMax] = {};
};
// Frames with marks: grid points (of 128 x 64) in the free cell rows of the right half that carry UI and differ from the left half.
// The mod draws nothing there, so anything found is a menu laid out over the whole UI target. reads counts the results.
bool XrMarksOver(uint32_t* over, uint64_t* reads);
bool XrSubmitFrame(ID3D12Resource* scene, uint32_t sceneState, const int sceneRect[4], ID3D12Resource* ui, uint32_t uiState, uint64_t serial, bool mono = false, bool uiLeftHalf = false, int altEye = -1, const XrMarkers* marks = nullptr, int uiPass = 0);
// uiPass 1: the per-eye HUD was drawn once over the whole target (its halves differ by design): no UI layout probe on this frame.
// uiPass 2: drawn the plain way only for that probe: the probe runs, the frame is not shown (the last one stays).
// altEye 0 or 1 (alternate eye): only that eye was drawn, in the left half of sceneRect; the other eye is sent with its last
// picture and the pose it was drawn with.
// uiLeftHalf: with two views the game draws its whole HUD once per eye, side by side; the panel takes the left copy.
// Present thread: no 3D world now (title, menus, loading): this picture (the game's back buffer) goes on a flat screen in the room.
bool XrSubmitScreen(ID3D12Resource* picture, uint32_t state);
// mono: one view only (loading, pause): both eyes get the whole rectangle.

// Recenter: the seated space is re-placed at the head's position and facing (yaw only). The HUD and menu follow.
void XrRecenter(const char* why);
bool XrTakeRuntimeRecenter();  // true once after the runtime recentered its own seated space

// HUD panel: mode 0 Fixed (in the room), 1 Follows head, 2 Hidden. Width in metres; x, y offsets and distance in metres.
void XrSetHud(int mode, float width, float x, float y, float distance);
// Mod menu panel placement, relative to where the head faces when the menu opens.
void XrSetMenuPlace(float width, float x, float y, float distance);
// Any thread: the mod menu's picture, RGBA, top row first. Placed ahead of the head when it opens.
void XrMenuShow(const uint32_t* rgba, int width, int height);
void XrMenuHide();

// Lab: frame number stamp in both eye images (bits as black and white blocks in the top-left corner).
void XrStamp(bool on);
// Lab: dump the next slot sent to the headset: <base>_L.bmp, <base>_R.bmp, <base>_ui.bmp (log line names the serial).
void XrSnapshot(const wchar_t* base);
// Lab: fake head pose (degrees, metres) for tests without a headset.
void XrFakeHead(bool on, float yaw, float pitch, float roll, float x, float y, float z);
// UI alpha: 0 straight (unpremultiplied), 1 premultiplied.
void XrHudPremultiplied(bool on);

// Performance block, every few seconds from the stats thread. Fills a line; counters reset on read.
void XrStatsLine(char* out, int size, double seconds);
// The layer in use for flat panels: true = projection (Steady), false = quad (Panel). Auto: projection on Virtual Desktop.
bool XrPictureSteady();
// Lab: use the projection layer for panels on any runtime (RigB's Headset Window shows only projection layers).
void XrPictureForceSteady(bool on);
void XrSetPictureMode(int m);  // 0 Auto, 1 Steady (projection), 2 Panel (quad)
int XrPictureMode();
void XrFakeSwing(float deg);
void XrFakeSep(float m);
void XrSetSymmetricView(bool on);
void XrSetWaitForGame(bool on);
// Lab frame trace (build 130): one record per headset frame; dump writes a CSV.
void XrTraceStart(int n);
bool XrTraceDone();
bool XrTraceDump(const wchar_t* path);
int64_t XrLastPredicted();

// Rebuilt Stereo, step 4 lab (rebuild_xr.inc): main.cpp hands in each eye's camera every tick (position, right, forward, up,
// and near, far, top, bottom, left, right edges at the near plane, as the game's camera block holds them) with its pose
// serial, and the per-eye depth copies (rebuild.inc). rbtest: 0 off, 1 score the rebuilt eye against the real one, 2 also show
// it. src: the eye drawn from (0 left). lag: cameras from this many serials before the frame's. farMode 1: depth with the
// camera's far plane, 0: infinite reverse Z. tol: depth agreement (0.93 = 7 %).
void XrRbSetCam(int eye, const double pos[3], const float R[3], const float F[3], const float U[3], const float e[6], uint64_t serial);
void XrRbSetDepth(ID3D12Resource* const depth[2], ID3D12Resource* const mv[2], const uint32_t offX[2], uint32_t eyeW, uint32_t h, float mvScaleX, float mvScaleY);
// Step 6 lab options (rebuild_xr.inc XrRbOption): false when the name is not known.
bool XrRbOption(const char* name, float v);
// Step 7: rebuilt motion vectors for eye `eye`'s DLSS, recorded on the game's list l before that evaluate (see rebuild_xr.inc).
struct ID3D12GraphicsCommandList;
ID3D12Resource* XrRbFixMv(ID3D12GraphicsCommandList* l, int eye, uint64_t serial, bool alt, bool write);
void XrRbSetMvFix(int mode);
void XrRbSetTest(int mode, int src, int lag, int farMode, float tol);
// Step 5 in alternate eye: on = the eye not drawn is rebuilt from its own last picture (and the drawn eye where that has
// nothing, or where the drawn eye is nearer by more than the factor `nearer`, 1.07) instead of sent as held.
void XrRbSetAlt(int on, float nearer);
