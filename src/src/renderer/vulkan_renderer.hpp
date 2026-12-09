#pragma once

#if !defined(_WIN32)

#define VK_USE_PLATFORM_XLIB_KHR
#include <vulkan/vulkan.h>
#include "../common/renderer.hpp"
#include <array>
#include <vector>

namespace xmas {

class VulkanRenderer final : public IRenderer {
public:
    ~VulkanRenderer() override { shutdown(); }

    bool init(const NativeWindowHandle& window,
              const DemoMeshes& meshes,
              const FontAtlas& fontAtlas) override;
    void resize(uint32_t width, uint32_t height) override;
    void renderFrame(const FrameData& frame) override;
    bool captureFrameRGBA(const FrameData& frame, std::vector<uint8_t>& outRGBA,
                          uint32_t& outW, uint32_t& outH) override;
    void shutdown() override;

private:
    static constexpr uint32_t MAX_FRAMES = 2;
    static constexpr size_t   MAX_2D_VERTS = 16384;

    struct MeshRange {
        uint32_t firstIndex   = 0;
        uint32_t indexCount   = 0;
        int32_t  vertexOffset = 0;
    };

    struct BufferAlloc {
        VkBuffer       buffer = VK_NULL_HANDLE;
        VkDeviceMemory memory = VK_NULL_HANDLE;
        void*          mapped = nullptr;
        VkDeviceSize   size   = 0;
    };

    struct ImageAlloc {
        VkImage        image  = VK_NULL_HANDLE;
        VkDeviceMemory memory = VK_NULL_HANDLE;
        VkImageView    view   = VK_NULL_HANDLE;
    };

    bool createInstance(bool headless);
    bool pickPhysicalDevice();
    bool createDevice();
    bool createCommandPool();
    bool createSwapchain(uint32_t width, uint32_t height);
    void destroySwapchain();
    bool createRenderPass(VkFormat colorFmt, VkImageLayout finalLayout, VkRenderPass& outRP);
    bool createDescriptors();
    bool createPipelines(VkRenderPass rp);
    bool uploadMeshes(const DemoMeshes& meshes);
    bool uploadFontAtlas(const FontAtlas& atlas);
    bool createPerFrameResources();
    bool recreateSwapchain();

    uint32_t findMemoryType(uint32_t typeBits, VkMemoryPropertyFlags props) const;
    bool createBuffer(VkDeviceSize size, VkBufferUsageFlags usage,
                      VkMemoryPropertyFlags props, BufferAlloc& out, bool map = false);
    void destroyBuffer(BufferAlloc& b);
    bool createImage(uint32_t w, uint32_t h, VkFormat fmt, VkSampleCountFlagBits samples,
                     VkImageUsageFlags usage, VkImageAspectFlags aspect, ImageAlloc& out);
    void destroyImage(ImageAlloc& img);
    VkCommandBuffer beginSingleTimeCommands();
    void endSingleTimeCommands(VkCommandBuffer cmd);
    VkShaderModule createShaderModule(const uint32_t* code, size_t sizeBytes);
    void recordSceneCommands(VkCommandBuffer cmd, VkRenderPass rp, VkFramebuffer fb,
                             VkExtent2D extent, uint32_t frameIdx, const FrameData& frame);

    NativeWindowHandle m_window{};
    bool               m_headless = false;

    VkInstance               m_instance       = VK_NULL_HANDLE;
    VkSurfaceKHR             m_surface        = VK_NULL_HANDLE;
    VkPhysicalDevice         m_physDevice     = VK_NULL_HANDLE;
    VkDevice                 m_device         = VK_NULL_HANDLE;
    uint32_t                 m_graphicsFamily = 0;
    VkQueue                  m_graphicsQueue  = VK_NULL_HANDLE;
    VkSampleCountFlagBits    m_msaaSamples    = VK_SAMPLE_COUNT_1_BIT;
    VkFormat                 m_depthFormat    = VK_FORMAT_D32_SFLOAT;

    VkCommandPool            m_cmdPool        = VK_NULL_HANDLE;

    VkSwapchainKHR           m_swapchain      = VK_NULL_HANDLE;
    VkFormat                 m_swapFormat     = VK_FORMAT_B8G8R8A8_UNORM;
    VkExtent2D               m_swapExtent     = {1280, 720};
    std::vector<VkImage>     m_swapImages;
    std::vector<VkImageView> m_swapViews;
    std::vector<VkFramebuffer> m_swapFramebuffers;
    ImageAlloc               m_msaaColor{};
    ImageAlloc               m_depthImage{};

    VkRenderPass             m_renderPass     = VK_NULL_HANDLE;
    VkDescriptorSetLayout    m_descLayout     = VK_NULL_HANDLE;
    VkDescriptorPool         m_descPool       = VK_NULL_HANDLE;
    std::array<VkDescriptorSet, MAX_FRAMES> m_descSets{};

    VkPipelineLayout         m_skyLayout      = VK_NULL_HANDLE;
    VkPipeline               m_skyPipeline    = VK_NULL_HANDLE;
    VkPipelineLayout         m_sceneLayout    = VK_NULL_HANDLE;
    VkPipeline               m_scenePipeline  = VK_NULL_HANDLE;
    VkPipelineLayout         m_uiLayout       = VK_NULL_HANDLE;
    VkPipeline               m_uiPipeline     = VK_NULL_HANDLE;

    BufferAlloc              m_meshVB{};
    BufferAlloc              m_meshIB{};
    std::array<MeshRange, static_cast<size_t>(MeshId::Count)> m_meshRanges{};

    ImageAlloc               m_fontImage{};
    VkSampler                m_fontSampler    = VK_NULL_HANDLE;

    std::array<BufferAlloc, MAX_FRAMES>     m_uboBuffers{};
    std::array<BufferAlloc, MAX_FRAMES>     m_uiVBs{};
    std::array<VkCommandBuffer, MAX_FRAMES> m_cmdBufs{};
    std::array<VkSemaphore, MAX_FRAMES>     m_imgAvail{};
    std::array<VkSemaphore, MAX_FRAMES>     m_renderDone{};
    std::array<VkFence, MAX_FRAMES>         m_inFlight{};
    uint32_t                                m_currentFrame = 0;
    bool                                    m_needResize   = false;
    uint32_t                                m_pendingW     = 1280;
    uint32_t                                m_pendingH     = 720;
};

} // namespace xmas

#endif // !defined(_WIN32)
