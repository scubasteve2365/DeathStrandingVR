// Death Stranding VR. Copyright (c) 2026 scubasteve2365. MIT licence.
// Rebuilt Stereo (RESTEREO_PLAN.md), after Rift Apart VR's depth based alternate eye and Wo Long VR's port of it (same author,
// MIT; C:\VRLab\games\RiftApartVR\Alternate_Eye_Depth_Rebuild_Guide.md, C:\VRLab\games\WoLongVR\mod\src\rebuild.inc).
// Step 3 (build 63): each eye's depth and motion vectors, copied at the DLSS evaluate on the game's command list.
// Death Stranding hands DLSS its inputs in the evaluate's parameters (NGX, no tags): depth R32G8X24_TYPELESS, motion vectors
// R16G16_FLOAT, both at the render size of the whole two-eye picture. Their D3D12 states are read from the game's own barriers
// (g_watch slots 2 and 3, the last one recorded). D3D12 copies a depth-stencil resource only whole, so each copy is the whole
// texture; g_rbOffX says where that eye sits in it (native: its half, alternate eye: the left half).
// Included in main.cpp after the DLSS hooks.

static volatile int g_rbMode = 0;               // 0 off; 1 copy depth and motion per eye (lab `rebuild`)
static ID3D12Resource* g_rbDepth[2] = {}, *g_rbMv[2] = {};
static bool g_rbValid[2] = {false, false};
static uint32_t g_rbW = 0, g_rbH = 0, g_rbOffX[2] = {}, g_rbEyeW = 0;
static uint64_t g_rbSerial[2] = {};
static float g_rbMvScale[2] = {};  // the game's DLSS motion vector scale at the last copy (step 6)
static std::atomic<uint64_t> c_rbCopies{0}, c_rbNoState{0}, c_rbBadFormat{0};

static ID3D12Resource* RbTexture(ID3D12Device* dev, UINT w, UINT h, DXGI_FORMAT f, D3D12_RESOURCE_FLAGS fl, D3D12_RESOURCE_STATES st) {
    D3D12_HEAP_PROPERTIES hp{}; hp.Type = D3D12_HEAP_TYPE_DEFAULT;
    D3D12_RESOURCE_DESC d{}; d.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D; d.Width = w; d.Height = h; d.DepthOrArraySize = 1;
    d.MipLevels = 1; d.Format = f; d.SampleDesc.Count = 1; d.Flags = fl;
    ID3D12Resource* r = nullptr;
    if (FAILED(dev->CreateCommittedResource(&hp, D3D12_HEAP_FLAG_NONE, &d, st, nullptr, __uuidof(ID3D12Resource), (void**)&r))) return nullptr;
    return r;
}
static void RbBarrier(ID3D12GraphicsCommandList* l, ID3D12Resource* r, uint32_t from, uint32_t to) {
    if (from == to) return;  // a barrier from a state to itself removed the device in Rift Apart
    D3D12_RESOURCE_BARRIER b{}; b.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION; b.Transition.pResource = r;
    b.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
    b.Transition.StateBefore = (D3D12_RESOURCE_STATES)from; b.Transition.StateAfter = (D3D12_RESOURCE_STATES)to;
    o_barrier(l, 1, &b);  // past the mod's own hook: these are not the game's barriers
}
static void RbDumpAtCopy(int eye, ID3D12GraphicsCommandList* list);
// One eye's copy. depth/mv are the game's DLSS inputs; offX where this eye sits in them; serial its pose serial.
static void RbCopy(int eye, ID3D12GraphicsCommandList* list, ID3D12Resource* depth, ID3D12Resource* mv, uint32_t offX, uint32_t eyeW, uint64_t serial) {
    if (eye < 0 || eye > 1 || !list || !depth || !mv) return;
    if (!g_watchSeen[2].load() || !g_watchSeen[3].load() || g_watch[2].load() != depth || g_watch[3].load() != mv) { ++c_rbNoState; return; }
    const uint32_t ds = g_watchState[2].load(), ms = g_watchState[3].load();
    const D3D12_RESOURCE_DESC dd = depth->GetDesc(), md = mv->GetDesc();
    if (dd.Format != DXGI_FORMAT_R32G8X24_TYPELESS || md.Width != dd.Width || md.Height != dd.Height) { ++c_rbBadFormat; return; }
    if (!g_rbDepth[0] || g_rbW != dd.Width || g_rbH != dd.Height) {
        ID3D12Device* dev = nullptr;
        if (FAILED(depth->GetDevice(__uuidof(ID3D12Device), (void**)&dev))) return;
        g_rbW = (uint32_t)dd.Width; g_rbH = dd.Height;  // a size change leaves the old ones to the process (may be in flight)
        for (int e = 0; e < 2; e++) {
            g_rbDepth[e] = RbTexture(dev, g_rbW, g_rbH, dd.Format, D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL, D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE);
            g_rbMv[e] = RbTexture(dev, g_rbW, g_rbH, md.Format, D3D12_RESOURCE_FLAG_NONE, D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE);
            g_rbValid[e] = false;
        }
        dev->Release();
        Log("REBUILD per-eye depth and motion %ux%u (depth format %u, motion format %u), game states depth %#x motion %#x", g_rbW, g_rbH, (unsigned)dd.Format, (unsigned)md.Format, ds, ms);
    }
    if (!g_rbDepth[eye] || !g_rbMv[eye]) return;
    RbBarrier(list, depth, ds, D3D12_RESOURCE_STATE_COPY_SOURCE);
    RbBarrier(list, mv, ms, D3D12_RESOURCE_STATE_COPY_SOURCE);
    RbBarrier(list, g_rbDepth[eye], D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE, D3D12_RESOURCE_STATE_COPY_DEST);
    RbBarrier(list, g_rbMv[eye], D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE, D3D12_RESOURCE_STATE_COPY_DEST);
    list->CopyResource(g_rbDepth[eye], depth);
    list->CopyResource(g_rbMv[eye], mv);
    RbBarrier(list, g_rbDepth[eye], D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE);
    RbBarrier(list, g_rbMv[eye], D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE);
    RbBarrier(list, depth, D3D12_RESOURCE_STATE_COPY_SOURCE, ds);
    RbBarrier(list, mv, D3D12_RESOURCE_STATE_COPY_SOURCE, ms);
    g_rbValid[eye] = true;
    g_rbOffX[eye] = offX;
    g_rbEyeW = eyeW;
    g_rbSerial[eye] = serial;
    ++c_rbCopies;
    XrRbSetDepth(g_rbDepth, g_rbMv, g_rbOffX, g_rbEyeW, g_rbH, g_rbMvScale[0], g_rbMvScale[1]);  // steps 4 to 6 (rebuild_xr.inc)
    RbDumpAtCopy(eye, list);
}

// Lab `rbdump <path>`: at the next copy of each eye, copy that eye's depth (plane 0, 32-bit float) and motion vectors into
// readback buffers; two seconds later write them as raw files (<path>_d0.raw, _m0.raw, _d1.raw, _m1.raw) with a .txt giving
// width, height, row pitch, format and the eye's x offset and width. No fence: lab only, read long after the GPU finished.
static std::string g_rbDumpPath; static int g_rbDumpLeft = 0; static ULONGLONG g_rbDumpAt = 0;
static ID3D12Resource* g_rbRead[2][2] = {};
static D3D12_PLACED_SUBRESOURCE_FOOTPRINT g_rbFp[2][2];
static void RbDumpAtCopy(int eye, ID3D12GraphicsCommandList* list) {
    if (!g_rbDumpLeft || eye < 0 || eye > 1 || !g_rbDepth[eye] || !(g_rbDumpLeft & (1 << eye))) return;
    ID3D12Device* dev = nullptr; if (FAILED(g_rbDepth[eye]->GetDevice(__uuidof(ID3D12Device), (void**)&dev))) return;
    for (int k = 0; k < 2; k++) {
        ID3D12Resource* src = k == 0 ? g_rbDepth[eye] : g_rbMv[eye];
        D3D12_RESOURCE_DESC d = src->GetDesc(); UINT64 total = 0;
        dev->GetCopyableFootprints(&d, 0, 1, 0, &g_rbFp[eye][k], nullptr, nullptr, &total);
        D3D12_HEAP_PROPERTIES hp{}; hp.Type = D3D12_HEAP_TYPE_READBACK;
        D3D12_RESOURCE_DESC bd{}; bd.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER; bd.Width = total; bd.Height = 1; bd.DepthOrArraySize = 1; bd.MipLevels = 1;
        bd.SampleDesc.Count = 1; bd.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
        if (g_rbRead[eye][k] && g_rbRead[eye][k]->GetDesc().Width < total) g_rbRead[eye][k] = nullptr;  // leaked: lab only
        if (!g_rbRead[eye][k] && FAILED(dev->CreateCommittedResource(&hp, D3D12_HEAP_FLAG_NONE, &bd, D3D12_RESOURCE_STATE_COPY_DEST, nullptr, __uuidof(ID3D12Resource), (void**)&g_rbRead[eye][k]))) continue;
        RbBarrier(list, src, D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE, D3D12_RESOURCE_STATE_COPY_SOURCE);
        D3D12_TEXTURE_COPY_LOCATION a{}, b{};
        a.pResource = g_rbRead[eye][k]; a.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT; a.PlacedFootprint = g_rbFp[eye][k];
        b.pResource = src; b.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX; b.SubresourceIndex = 0;
        list->CopyTextureRegion(&a, 0, 0, 0, &b, nullptr);
        RbBarrier(list, src, D3D12_RESOURCE_STATE_COPY_SOURCE, D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE);
    }
    dev->Release();
    g_rbDumpLeft &= ~(1 << eye);
    if (!g_rbDumpLeft) g_rbDumpAt = GetTickCount64() + 2000;
}
static void RbDumpWrite() {
    if (!g_rbDumpAt || GetTickCount64() < g_rbDumpAt) return;
    g_rbDumpAt = 0;
    for (int e = 0; e < 2; e++) for (int k = 0; k < 2; k++) {
        ID3D12Resource* r = g_rbRead[e][k]; if (!r) continue;
        void* p = nullptr; D3D12_RANGE rg{0, (SIZE_T)r->GetDesc().Width};
        if (FAILED(r->Map(0, &rg, &p))) continue;
        std::string f = g_rbDumpPath + (k == 0 ? "_d" : "_m") + std::to_string(e);
        FILE* o = nullptr;
        if (!fopen_s(&o, (f + ".raw").c_str(), "wb") && o) { fwrite(p, 1, (size_t)r->GetDesc().Width, o); fclose(o); }
        if (!fopen_s(&o, (f + ".txt").c_str(), "w") && o) {
            fprintf(o, "%u %u %u %u %u %u %llu\n", g_rbFp[e][k].Footprint.Width, g_rbFp[e][k].Footprint.Height, g_rbFp[e][k].Footprint.RowPitch,
                    (unsigned)g_rbFp[e][k].Footprint.Format, g_rbOffX[e], g_rbEyeW, (unsigned long long)g_rbSerial[e]);
            fclose(o);
        }
        D3D12_RANGE none{0, 0}; r->Unmap(0, &none);
    }
    Log("REBUILD dump written: %s_*", g_rbDumpPath.c_str());
}
