#pragma once

#if defined(_WIN32)

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <d3d12.h>
#include <dxgi1_6.h>
#include <d3dcompiler.h>
#include <wrl/client.h>
#include "../common/renderer.hpp"
#include <array>

namespace xmas {

class DX12Renderer final : public IRenderer {
public:
    ~DX12Renderer() override { shutdown(); }

    bool init(const NativeWindowHandle& window,
              const DemoMeshes& meshes,
              const FontAtlas& fontAtlas) override;
    void resize(uint32_t width, uint32_t height) override;
    void renderFrame(const FrameData& frame) override;
    void shutdown() override;

private:
    static constexpr uint32_t FRAME_COUNT  = 2;
    static constexpr size_t   MAX_2D_VERTS = 16384;

    struct MeshRange {
        uint32_t firstIndex   = 0;
        uint32_t indexCount   = 0;
        int32_t  vertexOffset = 0;
    };

    bool createDeviceAndSwapchain(HWND hwnd, uint32_t width, uint32_t height);
    bool createRenderTargetsAndDepth(uint32_t width, uint32_t height);
    bool createRootSignatureAndPSOs();
    bool uploadStaticResources(const DemoMeshes& meshes, const FontAtlas& fontAtlas);
    bool createPerFrameResources();
    void waitForGPU();
    void moveToNextFrame();

    Microsoft::WRL::ComPtr<IDXGIFactory4>        m_factory;
    Microsoft::WRL::ComPtr<ID3D12Device>         m_device;
    Microsoft::WRL::ComPtr<ID3D12CommandQueue>   m_cmdQueue;
    Microsoft::WRL::ComPtr<IDXGISwapChain3>      m_swapChain;

    Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> m_rtvHeap;
    Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> m_dsvHeap;
    Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> m_srvHeap;
    uint32_t                                     m_rtvDescSize = 0;

    Microsoft::WRL::ComPtr<ID3D12Resource>       m_renderTargets[FRAME_COUNT];
    Microsoft::WRL::ComPtr<ID3D12Resource>       m_depthBuffer;
    Microsoft::WRL::ComPtr<ID3D12CommandAllocator> m_cmdAllocators[FRAME_COUNT];
    Microsoft::WRL::ComPtr<ID3D12GraphicsCommandList> m_cmdList;

    Microsoft::WRL::ComPtr<ID3D12RootSignature>  m_rootSig;
    Microsoft::WRL::ComPtr<ID3D12PipelineState>  m_skyPSO;
    Microsoft::WRL::ComPtr<ID3D12PipelineState>  m_scenePSO;
    Microsoft::WRL::ComPtr<ID3D12PipelineState>  m_uiPSO;

    Microsoft::WRL::ComPtr<ID3D12Resource>       m_meshVB;
    Microsoft::WRL::ComPtr<ID3D12Resource>       m_meshIB;
    D3D12_VERTEX_BUFFER_VIEW                     m_meshVBV{};
    D3D12_INDEX_BUFFER_VIEW                      m_meshIBV{};
    std::array<MeshRange, static_cast<size_t>(MeshId::Count)> m_meshRanges{};

    Microsoft::WRL::ComPtr<ID3D12Resource>       m_fontTex;

    Microsoft::WRL::ComPtr<ID3D12Resource>       m_uboBuffers[FRAME_COUNT];
    void*                                        m_uboMapped[FRAME_COUNT] = {};
    Microsoft::WRL::ComPtr<ID3D12Resource>       m_uiVBs[FRAME_COUNT];
    void*                                        m_uiMapped[FRAME_COUNT]  = {};
    D3D12_VERTEX_BUFFER_VIEW                     m_uiVBVs[FRAME_COUNT]{};

    Microsoft::WRL::ComPtr<ID3D12Fence>          m_fence;
    HANDLE                                       m_fenceEvent = nullptr;
    uint64_t                                     m_fenceValues[FRAME_COUNT] = {};
    uint32_t                                     m_frameIndex = 0;

    uint32_t                                     m_width  = 1280;
    uint32_t                                     m_height = 720;
};

} // namespace xmas

#endif // defined(_WIN32)
