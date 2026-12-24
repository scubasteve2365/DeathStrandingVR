// Death Stranding VR. Copyright (c) 2026 scubasteve2365. MIT licence.
// PS5 DualSense for the mod menu (build 294). ADDED BUT NOT TESTED WITH A REAL PAD. Based on Rift Apart VR's dualsense.inc.
// The game reads a DualSense itself over HID, not through XInput or Windows.Gaming.Input, so the mod's other pad reads never see
// it (player log, build 293: DualSense present, XInput 1167, 0 Windows.Gaming.Input pads).
// Reading: the mod opens the pad's HID device itself (shared, read only); Windows gives every open handle its own copy of each
// input report, so nothing is taken from the game. It only starts once the game has opened a DualSense itself, so with any other
// pad none of this runs.
// Report layouts (public: Linux hid-playstation, SDL's PS5 driver). LX sits at offset o:
//   USB 0x01 (64 bytes) o = 1, Bluetooth 0x31 (78 bytes) o = 2: [o] LX LY RX RY L2 R2, [o+7] hat (low 4 bits) and Square 0x10
//     Cross 0x20 Circle 0x40 Triangle 0x80, [o+8] L1 R1 L2 R2 Create Options L3 R3 (bit 0 up), [o+9] PS 1 Touchpad 2 Mute 4,
//     [o+32] and [o+36] touch points (bit 7 = no finger). 0x31 ends in a CRC32 over 0xA1 and the 74 bytes before it.
//   Bluetooth 0x01 before the full mode is on (10 bytes; Windows pads it to 78): [1] LX LY RX RY, [5] hat and face buttons,
//     [6] as [o+8], [7] PS and touchpad, [8] L2 [9] R2.
// While the menu is open, the game's own reads of the pad get a neutral report. Every report carries the whole state, so the
// game sees everything let go and picks up again afterwards.

struct DsLayout { int o; bool simple; };
static bool DsKind(const uint8_t* r, uint32_t n, DsLayout* k) {
    if (r[0] == 0x31 && n == 78) { *k = {2, false}; return true; }
    if (r[0] == 0x01 && (n == 10 || n == 78)) { *k = {1, true}; return true; }
    if (r[0] == 0x01 && n == 64) { *k = {1, false}; return true; }
    return false;
}
// Buttons in XInput bits: Cross = A, Circle = B, Square = X, Triangle = Y, Create = Back, Options = Start. Stick up is positive.
static bool DsDecode(const uint8_t* r, uint32_t n, uint16_t* buttons, int16_t* lx, int16_t* ly) {
    DsLayout k;
    if (!DsKind(r, n, &k)) return false;
    const uint8_t b0 = r[k.simple ? 5 : k.o + 7], b1 = r[k.simple ? 6 : k.o + 8];
    static const uint8_t kHat[8] = {1, 1 | 8, 8, 2 | 8, 2, 2 | 4, 4, 1 | 4};
    uint16_t b = (b0 & 0x0F) < 8 ? kHat[b0 & 0x0F] : 0;
    if (b0 & 0x10) b |= 0x4000;
    if (b0 & 0x20) b |= 0x1000;
    if (b0 & 0x40) b |= 0x2000;
    if (b0 & 0x80) b |= 0x8000;
    if (b1 & 0x01) b |= 0x0100;
    if (b1 & 0x02) b |= 0x0200;
    if (b1 & 0x10) b |= 0x0020;
    if (b1 & 0x20) b |= 0x0010;
    if (b1 & 0x40) b |= 0x0040;
    if (b1 & 0x80) b |= 0x0080;
    *buttons = b;
    *lx = int16_t((int(r[k.o]) - 128) * 256);
    *ly = int16_t((127 - int(r[k.o + 1])) * 256);
    return true;
}
static uint32_t DsCrc(const uint8_t* r, uint32_t n) {
    uint32_t c = 0xFFFFFFFFu;
    auto add = [&c](uint8_t v) { c ^= v; for (int i = 0; i < 8; ++i) c = (c >> 1) ^ (0xEDB88320u & (0u - (c & 1u))); };
    add(0xA1);
    for (uint32_t i = 0; i < n; ++i) add(r[i]);
    return ~c;
}
// A neutral report in place. Motion, timestamps and battery stay as they are.
static bool DsBlank(uint8_t* r, uint32_t n) {
    DsLayout k;
    if (!DsKind(r, n, &k)) return false;
    r[k.o] = r[k.o + 1] = r[k.o + 2] = r[k.o + 3] = 0x80;
    if (k.simple) {
        r[5] = 0x08;
        r[6] = 0;
        r[7] &= 0xFC;
        r[8] = r[9] = 0;
        return true;
    }
    r[k.o + 4] = r[k.o + 5] = 0;
    r[k.o + 7] = 0x08;
    r[k.o + 8] = r[k.o + 9] = 0;
    r[k.o + 32] |= 0x80;
    r[k.o + 36] |= 0x80;
    if (r[0] == 0x31) {
        const uint32_t c = DsCrc(r, 74);
        for (int i = 0; i < 4; ++i) r[74 + i] = uint8_t(c >> (8 * i));
    }
    return true;
}
// USB paths say vid_054c&pid_0ce6, Bluetooth paths VID&0002054c_PID&0ce6. 0df2 is the DualSense Edge.
static bool DsPath(const wchar_t* p) {
    if (!p) return false;
    std::wstring s(p);
    for (auto& c : s) if (c >= L'A' && c <= L'Z') c = wchar_t(c + 32);
    auto has = [&s](const wchar_t* t) { return s.find(t) != std::wstring::npos; };
    return (has(L"vid_054c") || has(L"vid&0002054c")) && (has(L"pid_0ce6") || has(L"pid&0ce6") || has(L"pid_0df2") || has(L"pid&0df2"));
}

#ifndef DS_TEST_ONLY
// ---- the game's reads (called from H_CreateFileW and H_ReadFile, and the hooks below)
static std::atomic<HANDLE> g_dsHandles[16];
static std::atomic<bool> g_dsGameHas{false};
static std::atomic<uint32_t> c_dsGameReads{0}, c_dsGamePending{0}, c_dsBlanked{0};
static SRWLOCK g_dsPendLock = SRWLOCK_INIT;
struct DsPend { HANDLE h; uint8_t* buf; };
static std::unordered_map<LPOVERLAPPED, DsPend> g_dsPend;
static bool DsGameHandle(HANDLE h) {
    if (!g_dsGameHas.load(std::memory_order_relaxed)) return false;
    for (auto& s : g_dsHandles) if (s.load(std::memory_order_relaxed) == h) return true;
    return false;
}
static void DsNoteOpen(const wchar_t* path, DWORD access, DWORD share, DWORD flags, HANDLE h) {
    if (h == INVALID_HANDLE_VALUE) return;
    if (!DsPath(path)) {  // a closed pad handle's number used again for another file: forget it
        if (g_dsGameHas.load(std::memory_order_relaxed)) for (auto& s : g_dsHandles) { HANDLE e = h; s.compare_exchange_strong(e, nullptr); }
        return;
    }
    static std::atomic<int> logged{0};
    if (logged.fetch_add(1) < 12) Log("DUALSENSE game opened %ls, access %#lx share %#lx flags %#lx -> %p", path, access, share, flags, h);
    if (!DsGameHandle(h)) {
        bool put = false;
        for (auto& s : g_dsHandles) { HANDLE e = nullptr; if (s.compare_exchange_strong(e, h)) { put = true; break; } }
        static std::atomic<uint32_t> next{0};
        if (!put) g_dsHandles[next.fetch_add(1) % 16] = h;
    }
    g_dsGameHas = true;
}
static void DsBlankForGame(void* buf, DWORD n) {
    if ((g_menuOpen.load() || g_padSwallow.load()) && buf && n >= 10 && DsBlank(static_cast<uint8_t*>(buf), n)) ++c_dsBlanked;
}
// After the game's ReadFile on a DualSense handle. Keeps the last error the game will look at.
static void DsAfterRead(HANDLE h, void* buf, DWORD* got, LPOVERLAPPED ov, BOOL ok) {
    const DWORD err = GetLastError();
    ++c_dsGameReads;
    if (ok && got) DsBlankForGame(buf, *got);
    if (ov && (ok || err == ERROR_IO_PENDING)) {  // the game may still ask GetOverlappedResult for the size
        if (!ok) ++c_dsGamePending;
        AcquireSRWLockExclusive(&g_dsPendLock);
        if (g_dsPend.size() > 256) g_dsPend.clear();
        g_dsPend[ov] = {h, static_cast<uint8_t*>(buf)};
        ReleaseSRWLockExclusive(&g_dsPendLock);
    }
    SetLastError(err);
}
static void DsAfterOverlapped(HANDLE h, LPOVERLAPPED ov, DWORD* got, BOOL ok) {
    if (!ok || !ov || !got || !DsGameHandle(h)) return;
    const DWORD err = GetLastError();
    uint8_t* buf = nullptr;
    AcquireSRWLockExclusive(&g_dsPendLock);
    auto it = g_dsPend.find(ov);
    if (it != g_dsPend.end()) { if (it->second.h == h) buf = it->second.buf; g_dsPend.erase(it); }
    ReleaseSRWLockExclusive(&g_dsPendLock);
    DsBlankForGame(buf, *got);
    SetLastError(err);
}
using FnGetOv = BOOL(WINAPI*)(HANDLE, LPOVERLAPPED, LPDWORD, BOOL);
using FnGetOvEx = BOOL(WINAPI*)(HANDLE, LPOVERLAPPED, LPDWORD, DWORD, BOOL);
using FnGetInputReport = BOOLEAN(__stdcall*)(HANDLE, PVOID, ULONG);
static FnGetOv o_getOv;
static FnGetOvEx o_getOvEx;
static FnGetInputReport o_getInputReport;
static BOOL WINAPI H_GetOv(HANDLE h, LPOVERLAPPED ov, LPDWORD got, BOOL wait) { const BOOL ok = o_getOv(h, ov, got, wait); DsAfterOverlapped(h, ov, got, ok); return ok; }
static BOOL WINAPI H_GetOvEx(HANDLE h, LPOVERLAPPED ov, LPDWORD got, DWORD ms, BOOL alert) { const BOOL ok = o_getOvEx(h, ov, got, ms, alert); DsAfterOverlapped(h, ov, got, ok); return ok; }
static BOOLEAN __stdcall H_GetInputReport(HANDLE h, PVOID buf, ULONG n) {
    const BOOLEAN ok = o_getInputReport(h, buf, n);
    if (ok && DsGameHandle(h)) { const DWORD err = GetLastError(); ++c_dsGameReads; DsBlankForGame(buf, n); SetLastError(err); }
    return ok;
}

// ---- the mod's own read: one thread per pad path (a pad on USB and paired over Bluetooth has two; only one is live)
struct DsPad {
    std::wstring path;                // written by the scan thread while busy is false
    std::atomic<bool> busy{false};
    std::atomic<uint64_t> state{0};   // buttons, LX, LY in one load
    std::atomic<ULONGLONG> at{0};
};
static DsPad g_dsPads[4];
static bool DsRead(WORD* buttons, short* lx, short* ly) {
    const ULONGLONG now = GetTickCount64();
    ULONGLONG best = 0;
    *buttons = 0;
    for (auto& p : g_dsPads) {
        const ULONGLONG at = p.at.load();
        if (!at || now > at + 500) continue;
        const uint64_t s = p.state.load();
        *buttons |= WORD(s);
        if (at > best) { best = at; *lx = short(uint16_t(s >> 16)); *ly = short(uint16_t(s >> 32)); }
    }
    return best != 0;
}
static DWORD WINAPI DsPadThread(void* arg) {
    DsPad& p = *static_cast<DsPad*>(arg);
    static std::atomic<int> logged{0};
    const HANDLE h = (o_createFileW ? o_createFileW : &CreateFileW)(p.path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
    if (h == INVALID_HANDLE_VALUE) {
        if (logged.fetch_add(1) < 20) Log("DUALSENSE could not open %ls: error %lu", p.path.c_str(), GetLastError());
        Sleep(5000);
        p.busy = false;
        return 0;
    }
    if (logged.fetch_add(1) < 20) Log("DUALSENSE mod reads %ls", p.path.c_str());
    uint8_t r[1024];
    DWORD n = 0, seenN = 0;
    int seenId = -1;
    while ((o_readFile ? o_readFile : &ReadFile)(h, r, sizeof r, &n, nullptr)) {
        uint16_t b = 0;
        int16_t lx = 0, ly = 0;
        const bool known = n >= 10 && DsDecode(r, n, &b, &lx, &ly);
        if (n && (r[0] != seenId || n != seenN)) {
            seenId = r[0];
            seenN = n;
            if (logged.fetch_add(1) < 20) Log("DUALSENSE report %#x, %lu bytes: %s", r[0], n, known ? "read" : "unknown layout, ignored");
        }
        if (!known) continue;
        p.state = uint64_t(b) | uint64_t(uint16_t(lx)) << 16 | uint64_t(uint16_t(ly)) << 32;
        p.at = GetTickCount64();
    }
    if (logged.fetch_add(1) < 20) Log("DUALSENSE read ended: error %lu", GetLastError());
    p.at = 0;
    CloseHandle(h);
    Sleep(1000);
    p.busy = false;
    return 0;
}
static DWORD WINAPI DsScanThread(void*) {
    GUID hid;
    HidD_GetHidGuid(&hid);
    for (;; Sleep(2000)) {
        if (!g_dsGameHas.load()) continue;
        HDEVINFO set = SetupDiGetClassDevsW(&hid, nullptr, nullptr, DIGCF_PRESENT | DIGCF_DEVICEINTERFACE);
        if (set == INVALID_HANDLE_VALUE) continue;
        SP_DEVICE_INTERFACE_DATA d{};
        d.cbSize = sizeof d;
        for (DWORD i = 0; SetupDiEnumDeviceInterfaces(set, nullptr, &hid, i, &d); ++i) {
            DWORD need = 0;
            SetupDiGetDeviceInterfaceDetailW(set, &d, nullptr, 0, &need, nullptr);
            if (need < sizeof(SP_DEVICE_INTERFACE_DETAIL_DATA_W)) continue;
            std::vector<uint64_t> mem(need / 8 + 2);
            auto* det = reinterpret_cast<SP_DEVICE_INTERFACE_DETAIL_DATA_W*>(mem.data());
            det->cbSize = sizeof(SP_DEVICE_INTERFACE_DETAIL_DATA_W);
            if (!SetupDiGetDeviceInterfaceDetailW(set, &d, det, need, nullptr, nullptr) || !DsPath(det->DevicePath)) continue;
            DsPad* slot = nullptr;
            bool have = false;
            for (auto& p : g_dsPads) {
                if (!p.busy.load()) { if (!slot) slot = &p; }
                else if (p.path == det->DevicePath) have = true;
            }
            if (have || !slot) continue;
            slot->path = det->DevicePath;
            slot->busy = true;
            if (HANDLE t = CreateThread(nullptr, 0, DsPadThread, slot, 0, nullptr)) CloseHandle(t);
            else slot->busy = false;
        }
        SetupDiDestroyDeviceInfoList(set);
    }
}
static void InstallDualSense() {
    const struct { const wchar_t* dll; const char* fn; void* det; void** orig; } hs[] = {
        {L"kernelbase.dll", "GetOverlappedResult", reinterpret_cast<void*>(&H_GetOv), reinterpret_cast<void**>(&o_getOv)},
        {L"kernelbase.dll", "GetOverlappedResultEx", reinterpret_cast<void*>(&H_GetOvEx), reinterpret_cast<void**>(&o_getOvEx)},
        {L"hid.dll", "HidD_GetInputReport", reinterpret_cast<void*>(&H_GetInputReport), reinterpret_cast<void**>(&o_getInputReport)}};
    std::string line;
    for (const auto& x : hs) {
        HMODULE m = GetModuleHandleW(x.dll);
        void* f = m ? reinterpret_cast<void*>(GetProcAddress(m, x.fn)) : nullptr;
        MH_STATUS st = f ? MH_CreateHook(f, x.det, x.orig) : MH_ERROR_FUNCTION_NOT_FOUND;
        if (st == MH_OK) st = MH_EnableHook(f);
        line += std::string(" ") + x.fn + " " + MH_StatusToString(st);
    }
    Log("DUALSENSE support (not tested with a real pad):%s", line.c_str());
    if (HANDLE t = CreateThread(nullptr, 0, DsScanThread, nullptr, 0, nullptr)) CloseHandle(t);
}
#endif
