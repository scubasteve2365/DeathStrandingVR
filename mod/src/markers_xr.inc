// Markers in the world (build 295, lab): each icon cell of the right HUD copy put into an eye picture at its world position.
// Included by xr.cpp. A billboard that faces the head and stands upright in the world, the same angular size at any distance.
namespace mkx {
static const char kHlsl[] = R"(
cbuffer C : register(b0) { float4 m0, m1, m2; float4 cell; uint4 box; float4 opt; };
Texture2D src : register(t0);
RWTexture2D<float4> dst : register(u0);
SamplerState lin : register(s0);
float3 ToSrgb(float3 c) { return c <= 0.0031308 ? c * 12.92 : 1.055 * pow(abs(c), 1.0 / 2.4) - 0.055; }
[numthreads(8, 8, 1)]
void Main(uint3 id : SV_DispatchThreadID) {
    if (id.x >= box.z || id.y >= box.w) return;
    uint2 px = id.xy + box.xy;
    float4 sum = 0;
    [unroll] for (int j = 0; j < 4; ++j) [unroll] for (int i = 0; i < 4; ++i) {
        float3 s = float3((px + (float2(i, j) + 0.5) / 4) / float2(m0.w, m1.w), 1);
        float3 h = float3(dot(m0.xyz, s), dot(m1.xyz, s), dot(m2.xyz, s));
        float2 uv = h.xy / h.z;
        if (abs(uv.x) < 1 && abs(uv.y) < 1 && opt.z > 0) {  // the ground line: strongest at the icon, gone at the ground
            float a = opt.z * (1 - abs(uv.x)) * saturate(0.15 + 0.425 * (uv.y + 1));
            sum += float4(float3(0.12, 0.5, 1.0) * a, a * 0.6);
        } else if (abs(uv.x) < 1 && abs(uv.y) < 1) {
            float4 c = saturate(src.SampleLevel(lin, cell.xy + float2(uv.x, -uv.y) * cell.zw, 0));
            if (opt.y > 0) c.rgb = ToSrgb(c.rgb);
            if (opt.x == 0) c.rgb *= c.a;
            sum += c;
        }
    }
    sum /= 16;
    if (sum.a <= 0.002 && max(sum.r, max(sum.g, sum.b)) <= 0.002) return;
    float4 d = dst[px];
    dst[px] = float4(sum.rgb + d.rgb * (1 - sum.a), d.a);
}
)";
static ID3D12RootSignature* g_mroot;
static ID3D12PipelineState* g_mpso;
static ID3D12DescriptorHeap* g_mheap;  // per slot: UI SRV, eye 0 UAV, eye 1 UAV
static bool g_tried;
static bool Setup() {
    if (g_tried) return g_mpso != nullptr;
    g_tried = true;
    const CompileFn compile = Compiler();
    const HMODULE d12 = GetModuleHandleW(L"d3d12.dll");
    const auto serialize = d12 ? reinterpret_cast<PFN_D3D12_SERIALIZE_ROOT_SIGNATURE>(GetProcAddress(d12, "D3D12SerializeRootSignature")) : nullptr;
    if (!compile || !serialize) return false;
    D3D12_DESCRIPTOR_RANGE r[2]{};
    r[0].RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV; r[0].NumDescriptors = 1;
    r[1].RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_UAV; r[1].NumDescriptors = 1;
    D3D12_ROOT_PARAMETER p[3]{};
    p[0].ParameterType = D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS;
    p[0].Constants.Num32BitValues = 24;
    for (int i = 0; i < 2; ++i) {
        p[1 + i].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
        p[1 + i].DescriptorTable.NumDescriptorRanges = 1;
        p[1 + i].DescriptorTable.pDescriptorRanges = &r[i];
    }
    D3D12_STATIC_SAMPLER_DESC sm{};
    sm.Filter = D3D12_FILTER_MIN_MAG_MIP_LINEAR;
    sm.AddressU = sm.AddressV = sm.AddressW = D3D12_TEXTURE_ADDRESS_MODE_CLAMP;
    sm.MaxLOD = D3D12_FLOAT32_MAX;
    D3D12_ROOT_SIGNATURE_DESC rs{};
    rs.NumParameters = 3; rs.pParameters = p; rs.NumStaticSamplers = 1; rs.pStaticSamplers = &sm;
    ID3DBlob* blob = nullptr, *err = nullptr, *cs = nullptr, *e = nullptr;
    if (FAILED(serialize(&rs, D3D_ROOT_SIGNATURE_VERSION_1, &blob, &err)) || FAILED(g_dev->CreateRootSignature(0, blob->GetBufferPointer(), blob->GetBufferSize(), IID_PPV_ARGS(&g_mroot)))) {
        Log("MARK root signature failed");
        return false;
    }
    if (FAILED(compile(kHlsl, sizeof(kHlsl) - 1, "markers", nullptr, nullptr, "Main", "cs_5_0", 0, 0, &cs, &e))) {
        Log("MARK shader: %s", e ? static_cast<const char*>(e->GetBufferPointer()) : "");
        return false;
    }
    D3D12_DESCRIPTOR_HEAP_DESC hd{};
    hd.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
    hd.NumDescriptors = kSlots * 3;
    hd.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;
    if (FAILED(g_dev->CreateDescriptorHeap(&hd, IID_PPV_ARGS(&g_mheap)))) return false;
    D3D12_FEATURE_DATA_FORMAT_SUPPORT fs{DXGI_FORMAT_R8G8B8A8_UNORM};
    g_dev->CheckFeatureSupport(D3D12_FEATURE_FORMAT_SUPPORT, &fs, sizeof(fs));
    if (!(fs.Support2 & D3D12_FORMAT_SUPPORT2_UAV_TYPED_LOAD)) {
        Log("MARK this card cannot read back the eye pictures in a compute pass");
        return false;
    }
    D3D12_COMPUTE_PIPELINE_STATE_DESC pd{};
    pd.pRootSignature = g_mroot;
    pd.CS.pShaderBytecode = cs->GetBufferPointer();
    pd.CS.BytecodeLength = cs->GetBufferSize();
    if (FAILED(g_dev->CreateComputePipelineState(&pd, IID_PPV_ARGS(&g_mpso)))) {
        g_mpso = nullptr;
        Log("MARK pipeline failed");
        return false;
    }
    Log("MARK eye pass ready");
    return true;
}
static float Dot(const float* a, const float* b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }

// The eye pictures are in COPY_SOURCE before and after; the game's UI picture is readable.
static void Run(ID3D12GraphicsCommandList* l, int slot, ID3D12Resource* const eye[2], int w, int h, ID3D12Resource* ui, const D3D12_SHADER_RESOURCE_VIEW_DESC& usv, bool srgb,
                const XrMarkers& m, const bool eyeOk[2]) {
    if (!m.n || !Setup()) return;
    const auto cpu = [&](int i) { auto d = g_mheap->GetCPUDescriptorHandleForHeapStart(); d.ptr += SIZE_T(slot * 3 + i) * g_inc; return d; };
    const auto gpu = [&](int i) { auto d = g_mheap->GetGPUDescriptorHandleForHeapStart(); d.ptr += UINT64(slot * 3 + i) * g_inc; return d; };
    D3D12_UNORDERED_ACCESS_VIEW_DESC uv{};
    uv.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    uv.ViewDimension = D3D12_UAV_DIMENSION_TEXTURE2D;
    g_dev->CreateShaderResourceView(ui, &usv, cpu(0));
    for (int e = 0; e < 2; ++e) g_dev->CreateUnorderedAccessView(eye[e], nullptr, &uv, cpu(1 + e));
    l->SetDescriptorHeaps(1, &g_mheap);
    l->SetComputeRootSignature(g_mroot);
    l->SetPipelineState(g_mpso);
    l->SetComputeRootDescriptorTable(1, gpu(0));
    static uint64_t s_log = 0;
    const bool logNow = NowUs() - s_log > 10000000;
    if (logNow) s_log = NowUs();
    for (int e = 0; e < 2; ++e) {
        if (!eyeOk[e]) continue;
        const auto& c = m.cam[e];
        Barrier(l, eye[e], D3D12_RESOURCE_STATE_COPY_SOURCE, D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
        l->SetComputeRootDescriptorTable(2, gpu(1 + e));
        const float n = c.e[0], top = c.e[2] / n, bot = c.e[3] / n, lft = c.e[4] / n, rgt = c.e[5] / n;
        for (int i = 0; i < m.n; ++i) {
            const auto& it = m.it[i];
            float mid[3], rel[3];  // from between the eyes (the billboard's facing and size), from this eye
            for (int k = 0; k < 3; ++k) {
                mid[k] = float(it.pos[k] - (m.cam[0].pos[k] + m.cam[1].pos[k]) * 0.5);
                rel[k] = float(it.pos[k] - c.pos[k]);
            }
            const float dist = std::sqrt(Dot(mid, mid));
            if (dist < 0.2f) continue;
            float br[3] = {mid[1], -mid[0], 0.0f};  // level, across the line of sight
            float len = std::sqrt(Dot(br, br));
            if (len < 0.05f * dist) { memcpy(br, c.R, 12); len = 1.0f; }
            for (float& x : br) x /= len;
            if (Dot(br, c.R) < 0) for (float& x : br) x = -x;
            float bu[3] = {(br[1] * mid[2] - br[2] * mid[1]) / dist, (br[2] * mid[0] - br[0] * mid[2]) / dist, (br[0] * mid[1] - br[1] * mid[0]) / dist};
            if (Dot(bu, c.U) < 0) for (float& x : bu) x = -x;
            const auto quad = [&](const float* ax, float ml, const float* ay, float mh, const float* at, float line) {
                float M[3][3];  // (u, v, 1) on the billboard to (sx z, sy z, z) in the eye picture, sx and sy 0..1
                const float* basis[3] = {ax, ay, at};
                const float mul[3] = {ml, mh, 1.0f};
                for (int k = 0; k < 3; ++k) {
                    const float X = Dot(basis[k], c.R) * mul[k], Y = Dot(basis[k], c.U) * mul[k], Z = Dot(basis[k], c.F) * mul[k];
                    M[0][k] = (X - lft * Z) / (rgt - lft);
                    M[1][k] = (top * Z - Y) / (top - bot);
                    M[2][k] = Z;
                }
                float x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f;
                bool behind = false;
                for (int q = 0; q < 4; ++q) {
                    const float u = (q & 1) ? 1.0f : -1.0f, v = (q & 2) ? 1.0f : -1.0f, z = M[2][0] * u + M[2][1] * v + M[2][2];
                    if (z < 0.05f * dist) { behind = true; break; }
                    const float X = (M[0][0] * u + M[0][1] * v + M[0][2]) / z * w, Y = (M[1][0] * u + M[1][1] * v + M[1][2]) / z * h;
                    x0 = std::min(x0, X); x1 = std::max(x1, X); y0 = std::min(y0, Y); y1 = std::max(y1, Y);
                }
                if (behind || x1 < 0 || y1 < 0 || x0 > w || y0 > h) return;
                const int bx0 = int(std::max(x0, 0.0f)), by0 = int(std::max(y0, 0.0f)), bx1 = std::min(w, int(std::min(x1, float(w))) + 1), by1 = std::min(h, int(std::min(y1, float(h))) + 1);
                if (bx1 <= bx0 || by1 <= by0) return;
                for (auto& row : M) row[2] /= dist, row[0] /= dist, row[1] /= dist;  // same picture (scale divides out), better numbers
                const float a = M[0][0], b = M[0][1], cc = M[0][2], d = M[1][0], ee = M[1][1], f = M[1][2], g = M[2][0], hq = M[2][1], ii = M[2][2];
                const float det = a * (ee * ii - f * hq) - b * (d * ii - f * g) + cc * (d * hq - ee * g);
                if (std::fabs(det) < 1e-12f) return;
                struct { float m0[4], m1[4], m2[4], cell[4]; uint32_t box[4]; float opt[4]; } k{};
                k.m0[0] = (ee * ii - f * hq) / det; k.m0[1] = (cc * hq - b * ii) / det; k.m0[2] = (b * f - cc * ee) / det; k.m0[3] = float(w);
                k.m1[0] = (f * g - d * ii) / det; k.m1[1] = (a * ii - cc * g) / det; k.m1[2] = (cc * d - a * f) / det; k.m1[3] = float(h);
                k.m2[0] = (d * hq - ee * g) / det; k.m2[1] = (b * g - a * hq) / det; k.m2[2] = (a * ee - b * d) / det;
                // cells are fractions of the right half of the UI picture
                k.cell[0] = 0.5f + 0.5f * it.cell[0]; k.cell[1] = it.cell[1]; k.cell[2] = 0.5f * it.cell[2]; k.cell[3] = it.cell[3];
                k.box[0] = uint32_t(bx0); k.box[1] = uint32_t(by0); k.box[2] = uint32_t(bx1 - bx0); k.box[3] = uint32_t(by1 - by0);
                k.opt[0] = g_hudPremul.load() ? 1.0f : 0.0f;
                k.opt[1] = srgb ? 1.0f : 0.0f;
                k.opt[2] = line;
                l->SetComputeRoot32BitConstants(0, 24, &k, 0);
                l->Dispatch((k.box[2] + 7) / 8, (k.box[3] + 7) / 8, 1);
            };
            if (it.line > 0.02f) {
                const float zup[3] = {0.0f, 0.0f, 1.0f}, h2 = float(it.pos[2] - it.base[2]) * 0.5f;
                const float lm[3] = {rel[0], rel[1], rel[2] - h2};
                if (h2 > 0.01f) quad(br, dist * 0.0022f, zup, h2, lm, it.line);
            }
            quad(br, dist * m.tanHalf[0], bu, dist * m.tanHalf[1], rel, 0.0f);
            if (logNow && i < 12) {
                const float z = Dot(rel, c.F);
                Log("MARK eye %d icon %d centre %.1f,%.1f px of %dx%d, %.1f m", e, i, (Dot(rel, c.R) / z - lft) / (rgt - lft) * w, (top - Dot(rel, c.U) / z) / (top - bot) * h, w, h, dist);
            }
        }
        Barrier(l, eye[e], D3D12_RESOURCE_STATE_UNORDERED_ACCESS, D3D12_RESOURCE_STATE_COPY_SOURCE);
    }
}
}  // namespace mkx
