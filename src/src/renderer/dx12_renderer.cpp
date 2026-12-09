#if defined(_WIN32)

#include "dx12_renderer.hpp"
#include "../../shaders/hlsl/shaders_hlsl.hpp"
#include <algorithm>
#include <cstring>
#include <iostream>
#include <vector>

namespace xmas {

namespace {

using Microsoft::WRL::ComPtr;

D3D12_HEAP_PROPERTIES makeHeapProps(D3D12_HEAP_TYPE type) {
    D3D12_HEAP_PROPERTIES p{};
    p.Type                 = type;
    p.CPUPageProperty      = D3D12_CPU_PAGE_PROPERTY_UNKNOWN;
    p.MemoryPoolPreference = D3D12_MEMORY_POOL_UNKNOWN;
    p.CreationNodeMask     = 1;
    p.VisibleNodeMask      = 1;
    return p;
}

D3D12_RESOURCE_DESC makeBufferDesc(UINT64 size) {
    D3D12_RESOURCE_DESC d{};
    d.Dimension          = D3D12_RESOURCE_DIMENSION_BUFFER;
    d.Alignment          = 0;
    d.Width              = size;
    d.Height             = 1;
    d.DepthOrArraySize   = 1;
    d.MipLevels          = 1;
    d.Format             = DXGI_FORMAT_UNKNOWN;
    d.SampleDesc.Count   = 1;
    d.Layout             = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
    return d;
}

D3D12_RESOURCE_BARRIER makeTransition(ID3D12Resource* res,
                                      D3D12_RESOURCE_STATES before,
                                      D3D12_RESOURCE_STATES after) {
    D3D12_RESOURCE_BARRIER b{};
    b.Type                   = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
    b.Transition.pResource   = res;
    b.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
    b.Transition.StateBefore = before;
    b.Transition.StateAfter  = after;
    return b;
}

bool compileHLSL(const char* source, const char* entry, const char* target, ComPtr<ID3DBlob>& outBlob) {
    ComPtr<ID3DBlob> err;
    UINT flags = D3DCOMPILE_ENABLE_STRICTNESS | D3DCOMPILE_OPTIMIZATION_LEVEL3;
    HRESULT hr = D3DCompile(source, std::strlen(source), nullptr, nullptr, nullptr,
                            entry, target, flags, 0, &outBlob, &err);
    if (FAILED(hr)) {
        if (err) {
            std::cerr << "[DX12] HLSL compile error (" << entry << "/" << target << "):\n"
                      << reinterpret_cast<const char*>(err->GetBufferPointer()) << "\n";
        }
        return false;
    }
    return true;
}

struct PushScene3D {
    Mat4 model;
    Vec4 params;
};

} // namespace

bool DX12Renderer::init(const NativeWindowHandle& window,
                        const DemoMeshes& meshes,
                        const FontAtlas& fontAtlas) {
    m_width  = window.width  > 0 ? window.width  : 1280;
    m_height = window.height > 0 ? window.height : 720;
    HWND hwnd = reinterpret_cast<HWND>(window.hwnd);
    if (!hwnd) {
        std::cerr << "[DX12] Invalid HWND.\n";
        return false;
    }

    if (!createDeviceAndSwapchain(hwnd, m_width, m_height)) return false;
    if (!createRenderTargetsAndDepth(m_width, m_height))    return false;
    if (!createRootSignatureAndPSOs())                      return false;
    if (!createPerFrameResources())                         return false;
    if (!uploadStaticResources(meshes, fontAtlas))          return false;
    return true;
}

bool DX12Renderer::createDeviceAndSwapchain(HWND hwnd, uint32_t width, uint32_t height) {
    if (FAILED(CreateDXGIFactory1(IID_PPV_ARGS(&m_factory)))) {
        std::cerr << "[DX12] CreateDXGIFactory1 failed.\n";
        return false;
    }

    // Pick first hardware adapter supporting D3D12
    ComPtr<IDXGIAdapter1> adapter;
    for (UINT i = 0; m_factory->EnumAdapters1(i, &adapter) != DXGI_ERROR_NOT_FOUND; ++i) {
        DXGI_ADAPTER_DESC1 desc{};
        adapter->GetDesc1(&desc);
        if (desc.Flags & DXGI_ADAPTER_FLAG_SOFTWARE) continue;
        if (SUCCEEDED(D3D12CreateDevice(adapter.Get(), D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(&m_device)))) {
            break;
        }
    }
    if (!m_device) {
        // Fallback to WARP software adapter if needed
        ComPtr<IDXGIAdapter> warp;
        m_factory->EnumWarpAdapter(IID_PPV_ARGS(&warp));
        if (FAILED(D3D12CreateDevice(warp.Get(), D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(&m_device)))) {
            std::cerr << "[DX12] D3D12CreateDevice failed.\n";
            return false;
        }
    }

    D3D12_COMMAND_QUEUE_DESC qd{};
    qd.Type = D3D12_COMMAND_LIST_TYPE_DIRECT;
    if (FAILED(m_device->CreateCommandQueue(&qd, IID_PPV_ARGS(&m_cmdQueue)))) return false;

    DXGI_SWAP_CHAIN_DESC1 scd{};
    scd.BufferCount      = FRAME_COUNT;
    scd.Width            = width;
    scd.Height           = height;
    scd.Format           = DXGI_FORMAT_R8G8B8A8_UNORM;
    scd.BufferUsage      = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    scd.SwapEffect       = DXGI_SWAP_EFFECT_FLIP_DISCARD;
    scd.SampleDesc.Count = 1;

    ComPtr<IDXGISwapChain1> sc1;
    if (FAILED(m_factory->CreateSwapChainForHwnd(m_cmdQueue.Get(), hwnd, &scd, nullptr, nullptr, &sc1))) {
        std::cerr << "[DX12] CreateSwapChainForHwnd failed.\n";
        return false;
    }
    m_factory->MakeWindowAssociation(hwnd, DXGI_MWA_NO_ALT_ENTER);
    if (FAILED(sc1.As(&m_swapChain))) return false;
    m_frameIndex = m_swapChain->GetCurrentBackBufferIndex();

    // Descriptor heaps
    D3D12_DESCRIPTOR_HEAP_DESC rtvHD{};
    rtvHD.NumDescriptors = FRAME_COUNT;
    rtvHD.Type           = D3D12_DESCRIPTOR_HEAP_TYPE_RTV;
    if (FAILED(m_device->CreateDescriptorHeap(&rtvHD, IID_PPV_ARGS(&m_rtvHeap)))) return false;
    m_rtvDescSize = m_device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);

    D3D12_DESCRIPTOR_HEAP_DESC dsvHD{};
    dsvHD.NumDescriptors = 1;
    dsvHD.Type           = D3D12_DESCRIPTOR_HEAP_TYPE_DSV;
    if (FAILED(m_device->CreateDescriptorHeap(&dsvHD, IID_PPV_ARGS(&m_dsvHeap)))) return false;

    D3D12_DESCRIPTOR_HEAP_DESC srvHD{};
    srvHD.NumDescriptors = 1;
    srvHD.Type           = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
    srvHD.Flags          = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;
    if (FAILED(m_device->CreateDescriptorHeap(&srvHD, IID_PPV_ARGS(&m_srvHeap)))) return false;

    for (uint32_t i = 0; i < FRAME_COUNT; ++i) {
        if (FAILED(m_device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT,
                                                    IID_PPV_ARGS(&m_cmdAllocators[i])))) return false;
    }
    if (FAILED(m_device->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT,
                                           m_cmdAllocators[0].Get(), nullptr, IID_PPV_ARGS(&m_cmdList))))
        return false;
    m_cmdList->Close();

    if (FAILED(m_device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&m_fence)))) return false;
    m_fenceValues[m_frameIndex] = 1;
    m_fenceEvent = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    return m_fenceEvent != nullptr;
}

bool DX12Renderer::createRenderTargetsAndDepth(uint32_t width, uint32_t height) {
    D3D12_CPU_DESCRIPTOR_HANDLE rtvHandle = m_rtvHeap->GetCPUDescriptorHandleForHeapStart();
    for (uint32_t i = 0; i < FRAME_COUNT; ++i) {
        if (FAILED(m_swapChain->GetBuffer(i, IID_PPV_ARGS(&m_renderTargets[i])))) return false;
        m_device->CreateRenderTargetView(m_renderTargets[i].Get(), nullptr, rtvHandle);
        rtvHandle.ptr += m_rtvDescSize;
    }

    D3D12_RESOURCE_DESC dd{};
    dd.Dimension          = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
    dd.Width              = width;
    dd.Height             = height;
    dd.DepthOrArraySize   = 1;
    dd.MipLevels          = 1;
    dd.Format             = DXGI_FORMAT_D32_FLOAT;
    dd.SampleDesc.Count   = 1;
    dd.Flags              = D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL;

    D3D12_CLEAR_VALUE clearVal{};
    clearVal.Format               = DXGI_FORMAT_D32_FLOAT;
    clearVal.DepthStencil.Depth   = 1.0f;
    clearVal.DepthStencil.Stencil = 0;

    auto hp = makeHeapProps(D3D12_HEAP_TYPE_DEFAULT);
    if (FAILED(m_device->CreateCommittedResource(&hp, D3D12_HEAP_FLAG_NONE, &dd,
                                                 D3D12_RESOURCE_STATE_DEPTH_WRITE, &clearVal,
                                                 IID_PPV_ARGS(&m_depthBuffer)))) return false;

    D3D12_DEPTH_STENCIL_VIEW_DESC dsvDesc{};
    dsvDesc.Format        = DXGI_FORMAT_D32_FLOAT;
    dsvDesc.ViewDimension = D3D12_DSV_DIMENSION_TEXTURE2D;
    m_device->CreateDepthStencilView(m_depthBuffer.Get(), &dsvDesc,
                                     m_dsvHeap->GetCPUDescriptorHandleForHeapStart());
    return true;
}

bool DX12Renderer::createRootSignatureAndPSOs() {
    // Root Signature:
    //   [0] CBV b0 (FrameUniforms)
    //   [1] 20 x 32-bit Root Constants b1 (Mat4 model + Vec4 params, or Vec4 mode for UI)
    //   [2] DescriptorTable SRV t0 (fontAtlas)
    //   Static Linear Clamp Sampler s0
    D3D12_DESCRIPTOR_RANGE srvRange{};
    srvRange.RangeType          = D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
    srvRange.NumDescriptors     = 1;
    srvRange.BaseShaderRegister = 0;

    D3D12_ROOT_PARAMETER params[3]{};
    params[0].ParameterType             = D3D12_ROOT_PARAMETER_TYPE_CBV;
    params[0].Descriptor.ShaderRegister = 0;
    params[0].ShaderVisibility          = D3D12_SHADER_VISIBILITY_ALL;

    params[1].ParameterType            = D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS;
    params[1].Constants.ShaderRegister = 1;
    params[1].Constants.Num32BitValues = sizeof(PushScene3D) / 4; // 20 DWORDs
    params[1].ShaderVisibility         = D3D12_SHADER_VISIBILITY_ALL;

    params[2].ParameterType                       = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
    params[2].DescriptorTable.NumDescriptorRanges = 1;
    params[2].DescriptorTable.pDescriptorRanges   = &srvRange;
    params[2].ShaderVisibility                    = D3D12_SHADER_VISIBILITY_PIXEL;

    D3D12_STATIC_SAMPLER_DESC samp{};
    samp.Filter           = D3D12_FILTER_MIN_MAG_MIP_LINEAR;
    samp.AddressU         = D3D12_TEXTURE_ADDRESS_MODE_CLAMP;
    samp.AddressV         = D3D12_TEXTURE_ADDRESS_MODE_CLAMP;
    samp.AddressW         = D3D12_TEXTURE_ADDRESS_MODE_CLAMP;
    samp.ComparisonFunc   = D3D12_COMPARISON_FUNC_NEVER;
    samp.MaxLOD           = D3D12_FLOAT32_MAX;
    samp.ShaderRegister   = 0;
    samp.ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;

    D3D12_ROOT_SIGNATURE_DESC rsd{};
    rsd.NumParameters     = 3;
    rsd.pParameters       = params;
    rsd.NumStaticSamplers = 1;
    rsd.pStaticSamplers   = &samp;
    rsd.Flags             = D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT;

    ComPtr<ID3DBlob> sigBlob, errBlob;
    if (FAILED(D3D12SerializeRootSignature(&rsd, D3D_ROOT_SIGNATURE_VERSION_1, &sigBlob, &errBlob))) {
        if (errBlob) std::cerr << reinterpret_cast<const char*>(errBlob->GetBufferPointer()) << "\n";
        return false;
    }
    if (FAILED(m_device->CreateRootSignature(0, sigBlob->GetBufferPointer(), sigBlob->GetBufferSize(),
                                             IID_PPV_ARGS(&m_rootSig)))) return false;

    auto defaultRast = []() {
        D3D12_RASTERIZER_DESC r{};
        r.FillMode              = D3D12_FILL_MODE_SOLID;
        r.CullMode              = D3D12_CULL_MODE_NONE;
        r.FrontCounterClockwise = TRUE;
        r.DepthClipEnable       = TRUE;
        return r;
    };
    auto opaqueBlend = []() {
        D3D12_BLEND_DESC b{};
        b.RenderTarget[0].RenderTargetWriteMask = D3D12_COLOR_WRITE_ENABLE_ALL;
        return b;
    };
    auto alphaBlend = []() {
        D3D12_BLEND_DESC b{};
        auto& rt = b.RenderTarget[0];
        rt.BlendEnable           = TRUE;
        rt.SrcBlend              = D3D12_BLEND_SRC_ALPHA;
        rt.DestBlend             = D3D12_BLEND_INV_SRC_ALPHA;
        rt.BlendOp               = D3D12_BLEND_OP_ADD;
        rt.SrcBlendAlpha         = D3D12_BLEND_ONE;
        rt.DestBlendAlpha        = D3D12_BLEND_INV_SRC_ALPHA;
        rt.BlendOpAlpha          = D3D12_BLEND_OP_ADD;
        rt.RenderTargetWriteMask = D3D12_COLOR_WRITE_ENABLE_ALL;
        return b;
    };

    // 1. Sky PSO
    {
        ComPtr<ID3DBlob> vs, ps;
        if (!compileHLSL(hlsl::sky_hlsl, "VSMain", "vs_5_0", vs)) return false;
        if (!compileHLSL(hlsl::sky_hlsl, "PSMain", "ps_5_0", ps)) return false;

        D3D12_GRAPHICS_PIPELINE_STATE_DESC pso{};
        pso.pRootSignature        = m_rootSig.Get();
        pso.VS                    = {vs->GetBufferPointer(), vs->GetBufferSize()};
        pso.PS                    = {ps->GetBufferPointer(), ps->GetBufferSize()};
        pso.BlendState            = opaqueBlend();
        pso.SampleMask            = UINT_MAX;
        pso.RasterizerState       = defaultRast();
        pso.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
        pso.NumRenderTargets      = 1;
        pso.RTVFormats[0]         = DXGI_FORMAT_R8G8B8A8_UNORM;
        pso.DSVFormat             = DXGI_FORMAT_D32_FLOAT;
        pso.SampleDesc.Count      = 1;
        if (FAILED(m_device->CreateGraphicsPipelineState(&pso, IID_PPV_ARGS(&m_skyPSO)))) return false;
    }

    // 2. 3D Scene PSO
    {
        ComPtr<ID3DBlob> vs, ps;
        if (!compileHLSL(hlsl::scene3d_hlsl, "VSMain", "vs_5_0", vs)) return false;
        if (!compileHLSL(hlsl::scene3d_hlsl, "PSMain", "ps_5_0", ps)) return false;

        D3D12_INPUT_ELEMENT_DESC layout[] = {
            {"POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, offsetof(Vertex3D, pos),    D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0},
            {"NORMAL",   0, DXGI_FORMAT_R32G32B32_FLOAT, 0, offsetof(Vertex3D, normal), D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0},
            {"COLOR",    0, DXGI_FORMAT_R32G32B32_FLOAT, 0, offsetof(Vertex3D, color),  D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0},
            {"TEXCOORD", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, offsetof(Vertex3D, mat),    D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0},
        };

        D3D12_DEPTH_STENCIL_DESC ds{};
        ds.DepthEnable    = TRUE;
        ds.DepthWriteMask = D3D12_DEPTH_WRITE_MASK_ALL;
        ds.DepthFunc      = D3D12_COMPARISON_FUNC_LESS_EQUAL;

        D3D12_GRAPHICS_PIPELINE_STATE_DESC pso{};
        pso.InputLayout           = {layout, _countof(layout)};
        pso.pRootSignature        = m_rootSig.Get();
        pso.VS                    = {vs->GetBufferPointer(), vs->GetBufferSize()};
        pso.PS                    = {ps->GetBufferPointer(), ps->GetBufferSize()};
        pso.BlendState            = opaqueBlend();
        pso.SampleMask            = UINT_MAX;
        pso.RasterizerState       = defaultRast();
        pso.DepthStencilState     = ds;
        pso.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
        pso.NumRenderTargets      = 1;
        pso.RTVFormats[0]         = DXGI_FORMAT_R8G8B8A8_UNORM;
        pso.DSVFormat             = DXGI_FORMAT_D32_FLOAT;
        pso.SampleDesc.Count      = 1;
        if (FAILED(m_device->CreateGraphicsPipelineState(&pso, IID_PPV_ARGS(&m_scenePSO)))) return false;
    }

    // 3. 2D Snow-Capped Scroller PSO
    {
        ComPtr<ID3DBlob> vs, ps;
        if (!compileHLSL(hlsl::scroller2d_hlsl, "VSMain", "vs_5_0", vs)) return false;
        if (!compileHLSL(hlsl::scroller2d_hlsl, "PSMain", "ps_5_0", ps)) return false;

        D3D12_INPUT_ELEMENT_DESC layout[] = {
            {"POSITION", 0, DXGI_FORMAT_R32G32_FLOAT,       0, offsetof(Vertex2D, pos),   D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0},
            {"TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT,       0, offsetof(Vertex2D, uv),    D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0},
            {"COLOR",    0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, offsetof(Vertex2D, color), D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0},
        };

        D3D12_GRAPHICS_PIPELINE_STATE_DESC pso{};
        pso.InputLayout           = {layout, _countof(layout)};
        pso.pRootSignature        = m_rootSig.Get();
        pso.VS                    = {vs->GetBufferPointer(), vs->GetBufferSize()};
        pso.PS                    = {ps->GetBufferPointer(), ps->GetBufferSize()};
        pso.BlendState            = alphaBlend();
        pso.SampleMask            = UINT_MAX;
        pso.RasterizerState       = defaultRast();
        pso.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
        pso.NumRenderTargets      = 1;
        pso.RTVFormats[0]         = DXGI_FORMAT_R8G8B8A8_UNORM;
        pso.DSVFormat             = DXGI_FORMAT_D32_FLOAT;
        pso.SampleDesc.Count      = 1;
        if (FAILED(m_device->CreateGraphicsPipelineState(&pso, IID_PPV_ARGS(&m_uiPSO)))) return false;
    }

    return true;
}

bool DX12Renderer::createPerFrameResources() {
    auto uploadHeap = makeHeapProps(D3D12_HEAP_TYPE_UPLOAD);
    UINT64 uboSize  = (sizeof(FrameUniforms) + 255u) & ~255ull;
    UINT64 uiSize   = MAX_2D_VERTS * sizeof(Vertex2D);
    D3D12_RANGE emptyRange{0, 0};

    for (uint32_t i = 0; i < FRAME_COUNT; ++i) {
        auto uboDesc = makeBufferDesc(uboSize);
        if (FAILED(m_device->CreateCommittedResource(&uploadHeap, D3D12_HEAP_FLAG_NONE, &uboDesc,
                                                     D3D12_RESOURCE_STATE_GENERIC_READ, nullptr,
                                                     IID_PPV_ARGS(&m_uboBuffers[i])))) return false;
        m_uboBuffers[i]->Map(0, &emptyRange, &m_uboMapped[i]);

        auto uiDesc = makeBufferDesc(uiSize);
        if (FAILED(m_device->CreateCommittedResource(&uploadHeap, D3D12_HEAP_FLAG_NONE, &uiDesc,
                                                     D3D12_RESOURCE_STATE_GENERIC_READ, nullptr,
                                                     IID_PPV_ARGS(&m_uiVBs[i])))) return false;
        m_uiVBs[i]->Map(0, &emptyRange, &m_uiMapped[i]);

        m_uiVBVs[i].BufferLocation = m_uiVBs[i]->GetGPUVirtualAddress();
        m_uiVBVs[i].SizeInBytes    = static_cast<UINT>(uiSize);
        m_uiVBVs[i].StrideInBytes  = sizeof(Vertex2D);
    }
    return true;
}

bool DX12Renderer::uploadStaticResources(const DemoMeshes& meshes, const FontAtlas& fontAtlas) {
    std::vector<Vertex3D> allV;
    std::vector<uint32_t> allI;
    for (size_t i = 0; i < meshes.meshes.size(); ++i) {
        const auto& m = meshes.meshes[i];
        m_meshRanges[i].vertexOffset = static_cast<int32_t>(allV.size());
        m_meshRanges[i].firstIndex   = static_cast<uint32_t>(allI.size());
        m_meshRanges[i].indexCount   = static_cast<uint32_t>(m.indices.size());
        allV.insert(allV.end(), m.vertices.begin(), m.vertices.end());
        allI.insert(allI.end(), m.indices.begin(),  m.indices.end());
    }

    UINT64 vbSize = allV.size() * sizeof(Vertex3D);
    UINT64 ibSize = allI.size() * sizeof(uint32_t);

    auto defHeap = makeHeapProps(D3D12_HEAP_TYPE_DEFAULT);
    auto upHeap  = makeHeapProps(D3D12_HEAP_TYPE_UPLOAD);

    auto vbDesc = makeBufferDesc(vbSize);
    auto ibDesc = makeBufferDesc(ibSize);
    ComPtr<ID3D12Resource> stageVB, stageIB, stageTex;

    if (FAILED(m_device->CreateCommittedResource(&defHeap, D3D12_HEAP_FLAG_NONE, &vbDesc,
                                                 D3D12_RESOURCE_STATE_COPY_DEST, nullptr, IID_PPV_ARGS(&m_meshVB)))) return false;
    if (FAILED(m_device->CreateCommittedResource(&defHeap, D3D12_HEAP_FLAG_NONE, &ibDesc,
                                                 D3D12_RESOURCE_STATE_COPY_DEST, nullptr, IID_PPV_ARGS(&m_meshIB)))) return false;
    if (FAILED(m_device->CreateCommittedResource(&upHeap, D3D12_HEAP_FLAG_NONE, &vbDesc,
                                                 D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, IID_PPV_ARGS(&stageVB)))) return false;
    if (FAILED(m_device->CreateCommittedResource(&upHeap, D3D12_HEAP_FLAG_NONE, &ibDesc,
                                                 D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, IID_PPV_ARGS(&stageIB)))) return false;

    void* ptr = nullptr;
    stageVB->Map(0, nullptr, &ptr); std::memcpy(ptr, allV.data(), vbSize); stageVB->Unmap(0, nullptr);
    stageIB->Map(0, nullptr, &ptr); std::memcpy(ptr, allI.data(), ibSize); stageIB->Unmap(0, nullptr);

    // Font Atlas Texture2D
    D3D12_RESOURCE_DESC td{};
    td.Dimension        = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
    td.Width            = fontAtlas.width;
    td.Height           = fontAtlas.height;
    td.DepthOrArraySize = 1;
    td.MipLevels        = 1;
    td.Format           = DXGI_FORMAT_R8G8B8A8_UNORM;
    td.SampleDesc.Count = 1;
    if (FAILED(m_device->CreateCommittedResource(&defHeap, D3D12_HEAP_FLAG_NONE, &td,
                                                 D3D12_RESOURCE_STATE_COPY_DEST, nullptr, IID_PPV_ARGS(&m_fontTex)))) return false;

    UINT rowPitch = (fontAtlas.width * 4 + D3D12_TEXTURE_DATA_PITCH_ALIGNMENT - 1) & ~(D3D12_TEXTURE_DATA_PITCH_ALIGNMENT - 1);
    UINT64 texUploadSize = static_cast<UINT64>(rowPitch) * fontAtlas.height;
    auto texUpDesc = makeBufferDesc(texUploadSize);
    if (FAILED(m_device->CreateCommittedResource(&upHeap, D3D12_HEAP_FLAG_NONE, &texUpDesc,
                                                 D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, IID_PPV_ARGS(&stageTex)))) return false;

    stageTex->Map(0, nullptr, &ptr);
    for (uint32_t y = 0; y < fontAtlas.height; ++y) {
        std::memcpy(reinterpret_cast<uint8_t*>(ptr) + y * rowPitch,
                    fontAtlas.rgba.data() + y * fontAtlas.width * 4,
                    fontAtlas.width * 4);
    }
    stageTex->Unmap(0, nullptr);

    // Create SRV for font atlas
    D3D12_SHADER_RESOURCE_VIEW_DESC srv{};
    srv.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
    srv.Format                  = DXGI_FORMAT_R8G8B8A8_UNORM;
    srv.ViewDimension           = D3D12_SRV_DIMENSION_TEXTURE2D;
    srv.Texture2D.MipLevels     = 1;
    m_device->CreateShaderResourceView(m_fontTex.Get(), &srv, m_srvHeap->GetCPUDescriptorHandleForHeapStart());

    // Execute upload command list
    m_cmdAllocators[0]->Reset();
    m_cmdList->Reset(m_cmdAllocators[0].Get(), nullptr);

    m_cmdList->CopyBufferRegion(m_meshVB.Get(), 0, stageVB.Get(), 0, vbSize);
    m_cmdList->CopyBufferRegion(m_meshIB.Get(), 0, stageIB.Get(), 0, ibSize);

    D3D12_TEXTURE_COPY_LOCATION dstLoc{};
    dstLoc.pResource        = m_fontTex.Get();
    dstLoc.Type             = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
    dstLoc.SubresourceIndex = 0;

    D3D12_TEXTURE_COPY_LOCATION srcLoc{};
    srcLoc.pResource                          = stageTex.Get();
    srcLoc.Type                               = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
    srcLoc.PlacedFootprint.Footprint.Format   = DXGI_FORMAT_R8G8B8A8_UNORM;
    srcLoc.PlacedFootprint.Footprint.Width    = fontAtlas.width;
    srcLoc.PlacedFootprint.Footprint.Height   = fontAtlas.height;
    srcLoc.PlacedFootprint.Footprint.Depth    = 1;
    srcLoc.PlacedFootprint.Footprint.RowPitch = rowPitch;
    m_cmdList->CopyTextureRegion(&dstLoc, 0, 0, 0, &srcLoc, nullptr);

    D3D12_RESOURCE_BARRIER barriers[3] = {
        makeTransition(m_meshVB.Get(),  D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_VERTEX_AND_CONSTANT_BUFFER),
        makeTransition(m_meshIB.Get(),  D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_INDEX_BUFFER),
        makeTransition(m_fontTex.Get(), D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE),
    };
    m_cmdList->ResourceBarrier(3, barriers);
    m_cmdList->Close();

    ID3D12CommandList* lists[] = {m_cmdList.Get()};
    m_cmdQueue->ExecuteCommandLists(1, lists);
    waitForGPU();

    m_meshVBV.BufferLocation = m_meshVB->GetGPUVirtualAddress();
    m_meshVBV.SizeInBytes    = static_cast<UINT>(vbSize);
    m_meshVBV.StrideInBytes  = sizeof(Vertex3D);

    m_meshIBV.BufferLocation = m_meshIB->GetGPUVirtualAddress();
    m_meshIBV.SizeInBytes    = static_cast<UINT>(ibSize);
    m_meshIBV.Format         = DXGI_FORMAT_R32_UINT;
    return true;
}

void DX12Renderer::resize(uint32_t width, uint32_t height) {
    if (width == 0 || height == 0) return;
    waitForGPU();
    for (uint32_t i = 0; i < FRAME_COUNT; ++i) {
        m_renderTargets[i].Reset();
        m_fenceValues[i] = m_fenceValues[m_frameIndex];
    }
    m_depthBuffer.Reset();
    m_swapChain->ResizeBuffers(FRAME_COUNT, width, height, DXGI_FORMAT_R8G8B8A8_UNORM, 0);
    m_width  = width;
    m_height = height;
    m_frameIndex = m_swapChain->GetCurrentBackBufferIndex();
    createRenderTargetsAndDepth(width, height);
}

void DX12Renderer::renderFrame(const FrameData& frame) {
    const uint32_t fi = m_frameIndex;

    std::memcpy(m_uboMapped[fi], &frame.uniforms, sizeof(FrameUniforms));
    size_t bgCount   = std::min(frame.scrollerBgVerts.size(), MAX_2D_VERTS);
    size_t textCount = std::min(frame.scrollerTextVerts.size(), MAX_2D_VERTS - bgCount);
    auto* uiDst = reinterpret_cast<Vertex2D*>(m_uiMapped[fi]);
    if (bgCount > 0)   std::memcpy(uiDst, frame.scrollerBgVerts.data(), bgCount * sizeof(Vertex2D));
    if (textCount > 0) std::memcpy(uiDst + bgCount, frame.scrollerTextVerts.data(), textCount * sizeof(Vertex2D));

    m_cmdAllocators[fi]->Reset();
    m_cmdList->Reset(m_cmdAllocators[fi].Get(), nullptr);

    auto toRT = makeTransition(m_renderTargets[fi].Get(),
                               D3D12_RESOURCE_STATE_PRESENT,
                               D3D12_RESOURCE_STATE_RENDER_TARGET);
    m_cmdList->ResourceBarrier(1, &toRT);

    D3D12_CPU_DESCRIPTOR_HANDLE rtv = m_rtvHeap->GetCPUDescriptorHandleForHeapStart();
    rtv.ptr += static_cast<SIZE_T>(fi) * m_rtvDescSize;
    D3D12_CPU_DESCRIPTOR_HANDLE dsv = m_dsvHeap->GetCPUDescriptorHandleForHeapStart();

    const float clearColor[4] = {0.01f, 0.02f, 0.06f, 1.0f};
    m_cmdList->ClearRenderTargetView(rtv, clearColor, 0, nullptr);
    m_cmdList->ClearDepthStencilView(dsv, D3D12_CLEAR_FLAG_DEPTH, 1.0f, 0, 0, nullptr);
    m_cmdList->OMSetRenderTargets(1, &rtv, FALSE, &dsv);

    D3D12_VIEWPORT vp{0.0f, 0.0f, static_cast<float>(m_width), static_cast<float>(m_height), 0.0f, 1.0f};
    D3D12_RECT scissor{0, 0, static_cast<LONG>(m_width), static_cast<LONG>(m_height)};
    m_cmdList->RSSetViewports(1, &vp);
    m_cmdList->RSSetScissorRects(1, &scissor);

    ID3D12DescriptorHeap* heaps[] = {m_srvHeap.Get()};
    m_cmdList->SetDescriptorHeaps(1, heaps);
    m_cmdList->SetGraphicsRootSignature(m_rootSig.Get());
    m_cmdList->SetGraphicsRootConstantBufferView(0, m_uboBuffers[fi]->GetGPUVirtualAddress());
    m_cmdList->SetGraphicsRootDescriptorTable(2, m_srvHeap->GetGPUDescriptorHandleForHeapStart());
    m_cmdList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

    // 1. Night Sky & Twinkling Starfield + Aurora Pass
    m_cmdList->SetPipelineState(m_skyPSO.Get());
    m_cmdList->DrawInstanced(3, 1, 0, 0);

    // 2. 3D Golden Carousel, Santa, Sleigh, Reindeer, Presents & 3D Crystalline Snowflakes
    m_cmdList->SetPipelineState(m_scenePSO.Get());
    m_cmdList->IASetVertexBuffers(0, 1, &m_meshVBV);
    m_cmdList->IASetIndexBuffer(&m_meshIBV);
    for (const auto& item : frame.draws) {
        const auto& r = m_meshRanges[static_cast<size_t>(item.mesh)];
        PushScene3D pc{item.model, item.params};
        m_cmdList->SetGraphicsRoot32BitConstants(1, sizeof(PushScene3D) / 4, &pc, 0);
        m_cmdList->DrawIndexedInstanced(r.indexCount, 1, r.firstIndex, r.vertexOffset, 0);
    }

    // 3. 2D Snow-Capped Demoscene Scroller Pass
    if (bgCount + textCount > 0) {
        m_cmdList->SetPipelineState(m_uiPSO.Get());
        m_cmdList->IASetVertexBuffers(0, 1, &m_uiVBVs[fi]);
        if (bgCount > 0) {
            Vec4 mode{0.0f, 0.0f, 0.0f, 0.0f};
            m_cmdList->SetGraphicsRoot32BitConstants(1, 4, &mode, 0);
            m_cmdList->DrawInstanced(static_cast<UINT>(bgCount), 1, 0, 0);
        }
        if (textCount > 0) {
            Vec4 mode{1.0f, 0.0f, 0.0f, 0.0f};
            m_cmdList->SetGraphicsRoot32BitConstants(1, 4, &mode, 0);
            m_cmdList->DrawInstanced(static_cast<UINT>(textCount), 1, static_cast<UINT>(bgCount), 0);
        }
    }

    auto toPres = makeTransition(m_renderTargets[fi].Get(),
                                 D3D12_RESOURCE_STATE_RENDER_TARGET,
                                 D3D12_RESOURCE_STATE_PRESENT);
    m_cmdList->ResourceBarrier(1, &toPres);
    m_cmdList->Close();

    ID3D12CommandList* lists[] = {m_cmdList.Get()};
    m_cmdQueue->ExecuteCommandLists(1, lists);
    m_swapChain->Present(1, 0);

    moveToNextFrame();
}

void DX12Renderer::waitForGPU() {
    if (!m_cmdQueue || !m_fence || !m_fenceEvent) return;
    const uint64_t val = m_fenceValues[m_frameIndex];
    m_cmdQueue->Signal(m_fence.Get(), val);
    m_fence->SetEventOnCompletion(val, m_fenceEvent);
    WaitForSingleObjectEx(m_fenceEvent, INFINITE, FALSE);
    m_fenceValues[m_frameIndex]++;
}

void DX12Renderer::moveToNextFrame() {
    const uint64_t curVal = m_fenceValues[m_frameIndex];
    m_cmdQueue->Signal(m_fence.Get(), curVal);
    m_frameIndex = m_swapChain->GetCurrentBackBufferIndex();
    if (m_fence->GetCompletedValue() < m_fenceValues[m_frameIndex]) {
        m_fence->SetEventOnCompletion(m_fenceValues[m_frameIndex], m_fenceEvent);
        WaitForSingleObjectEx(m_fenceEvent, INFINITE, FALSE);
    }
    m_fenceValues[m_frameIndex] = curVal + 1;
}

void DX12Renderer::shutdown() {
    waitForGPU();
    if (m_fenceEvent) { CloseHandle(m_fenceEvent); m_fenceEvent = nullptr; }
}

std::unique_ptr<IRenderer> createPlatformRenderer() {
    return std::make_unique<DX12Renderer>();
}

} // namespace xmas

#endif // defined(_WIN32)
