#if !defined(_WIN32)

#include "vulkan_renderer.hpp"
#include "../../shaders/spv/shaders_spv.hpp"
#include <X11/Xlib.h>
#include <algorithm>
#include <cstring>
#include <iostream>

namespace xmas {

namespace {

struct PushScene3D {
    Mat4 model;
    Vec4 params;
};

struct PushUI2D {
    Vec4 mode;
};

} // namespace

bool VulkanRenderer::init(const NativeWindowHandle& window,
                          const DemoMeshes& meshes,
                          const FontAtlas& fontAtlas) {
    m_window   = window;
    m_headless = (window.display == nullptr || window.window == 0);
    m_pendingW = window.width  > 0 ? window.width  : 1280;
    m_pendingH = window.height > 0 ? window.height : 720;
    m_swapExtent = {m_pendingW, m_pendingH};

    if (!createInstance(m_headless)) return false;

    if (!m_headless) {
        VkXlibSurfaceCreateInfoKHR sci{};
        sci.sType  = VK_STRUCTURE_TYPE_XLIB_SURFACE_CREATE_INFO_KHR;
        sci.dpy    = reinterpret_cast<Display*>(window.display);
        sci.window = static_cast<Window>(window.window);
        if (vkCreateXlibSurfaceKHR(m_instance, &sci, nullptr, &m_surface) != VK_SUCCESS) {
            std::cerr << "[Vulkan] Failed to create Xlib surface.\n";
            return false;
        }
    }

    if (!pickPhysicalDevice()) return false;
    if (!createDevice()) return false;
    if (!createCommandPool()) return false;
    if (!uploadMeshes(meshes)) return false;
    if (!uploadFontAtlas(fontAtlas)) return false;
    if (!createPerFrameResources()) return false;
    if (!createDescriptors()) return false;

    if (!m_headless) {
        if (!createSwapchain(m_pendingW, m_pendingH)) return false;
        if (!createRenderPass(m_swapFormat, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR, m_renderPass)) return false;
        if (!createPipelines(m_renderPass)) return false;

        // Create swapchain framebuffers now that renderPass exists
        m_swapFramebuffers.resize(m_swapViews.size());
        for (size_t i = 0; i < m_swapViews.size(); ++i) {
            std::vector<VkImageView> atts;
            if (m_msaaSamples != VK_SAMPLE_COUNT_1_BIT) {
                atts = {m_msaaColor.view, m_depthImage.view, m_swapViews[i]};
            } else {
                atts = {m_swapViews[i], m_depthImage.view};
            }
            VkFramebufferCreateInfo fci{};
            fci.sType           = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
            fci.renderPass      = m_renderPass;
            fci.attachmentCount = static_cast<uint32_t>(atts.size());
            fci.pAttachments    = atts.data();
            fci.width           = m_swapExtent.width;
            fci.height          = m_swapExtent.height;
            fci.layers          = 1;
            if (vkCreateFramebuffer(m_device, &fci, nullptr, &m_swapFramebuffers[i]) != VK_SUCCESS) {
                std::cerr << "[Vulkan] Failed to create framebuffer.\n";
                return false;
            }
        }
    } else {
        m_swapFormat = VK_FORMAT_R8G8B8A8_UNORM;
        if (!createRenderPass(m_swapFormat, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, m_renderPass)) return false;
        if (!createPipelines(m_renderPass)) return false;
    }

    return true;
}

bool VulkanRenderer::createInstance(bool headless) {
    VkApplicationInfo app{};
    app.sType              = VK_STRUCTURE_TYPE_APPLICATION_INFO;
    app.pApplicationName   = "SilentNightXmasDemo";
    app.applicationVersion = VK_MAKE_VERSION(1, 0, 0);
    app.pEngineName        = "XmasDemoEngine";
    app.engineVersion      = VK_MAKE_VERSION(1, 0, 0);
    app.apiVersion         = VK_API_VERSION_1_1;

    std::vector<const char*> exts;
    if (!headless) {
        exts.push_back(VK_KHR_SURFACE_EXTENSION_NAME);
        exts.push_back(VK_KHR_XLIB_SURFACE_EXTENSION_NAME);
    }

    VkInstanceCreateInfo ici{};
    ici.sType                   = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    ici.pApplicationInfo        = &app;
    ici.enabledExtensionCount   = static_cast<uint32_t>(exts.size());
    ici.ppEnabledExtensionNames = exts.data();

    if (vkCreateInstance(&ici, nullptr, &m_instance) != VK_SUCCESS) {
        std::cerr << "[Vulkan] vkCreateInstance failed.\n";
        return false;
    }
    return true;
}

bool VulkanRenderer::pickPhysicalDevice() {
    uint32_t count = 0;
    vkEnumeratePhysicalDevices(m_instance, &count, nullptr);
    if (count == 0) {
        std::cerr << "[Vulkan] No Vulkan-capable GPUs found.\n";
        return false;
    }
    std::vector<VkPhysicalDevice> devs(count);
    vkEnumeratePhysicalDevices(m_instance, &count, devs.data());

    int bestScore = -1;
    for (auto d : devs) {
        uint32_t qCount = 0;
        vkGetPhysicalDeviceQueueFamilyProperties(d, &qCount, nullptr);
        std::vector<VkQueueFamilyProperties> qProps(qCount);
        vkGetPhysicalDeviceQueueFamilyProperties(d, &qCount, qProps.data());

        int foundFamily = -1;
        for (uint32_t i = 0; i < qCount; ++i) {
            if (!(qProps[i].queueFlags & VK_QUEUE_GRAPHICS_BIT)) continue;
            if (!m_headless) {
                VkBool32 present = VK_FALSE;
                vkGetPhysicalDeviceSurfaceSupportKHR(d, i, m_surface, &present);
                if (!present) continue;
            }
            foundFamily = static_cast<int>(i);
            break;
        }
        if (foundFamily < 0) continue;

        VkPhysicalDeviceProperties props{};
        vkGetPhysicalDeviceProperties(d, &props);
        int score = 10;
        if (props.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU)   score = 1000;
        else if (props.deviceType == VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU) score = 500;

        if (score > bestScore) {
            bestScore = score;
            m_physDevice = d;
            m_graphicsFamily = static_cast<uint32_t>(foundFamily);
        }
    }

    if (m_physDevice == VK_NULL_HANDLE) {
        std::cerr << "[Vulkan] No suitable GPU found.\n";
        return false;
    }

    VkPhysicalDeviceProperties props{};
    vkGetPhysicalDeviceProperties(m_physDevice, &props);
    std::cout << "[Vulkan] Using GPU: " << props.deviceName << "\n";

    VkSampleCountFlags counts = props.limits.framebufferColorSampleCounts
                              & props.limits.framebufferDepthSampleCounts;
    if (counts & VK_SAMPLE_COUNT_4_BIT)      m_msaaSamples = VK_SAMPLE_COUNT_4_BIT;
    else if (counts & VK_SAMPLE_COUNT_2_BIT) m_msaaSamples = VK_SAMPLE_COUNT_2_BIT;
    else                                     m_msaaSamples = VK_SAMPLE_COUNT_1_BIT;

    // Pick depth format
    const VkFormat depthCandidates[2] = {VK_FORMAT_D32_SFLOAT, VK_FORMAT_D24_UNORM_S8_UINT};
    for (VkFormat f : depthCandidates) {
        VkFormatProperties fp{};
        vkGetPhysicalDeviceFormatProperties(m_physDevice, f, &fp);
        if (fp.optimalTilingFeatures & VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT) {
            m_depthFormat = f;
            break;
        }
    }
    return true;
}

bool VulkanRenderer::createDevice() {
    float prio = 1.0f;
    VkDeviceQueueCreateInfo qci{};
    qci.sType            = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
    qci.queueFamilyIndex = m_graphicsFamily;
    qci.queueCount       = 1;
    qci.pQueuePriorities = &prio;

    std::vector<const char*> devExts;
    if (!m_headless) {
        devExts.push_back(VK_KHR_SWAPCHAIN_EXTENSION_NAME);
    }

    VkPhysicalDeviceFeatures feats{};
    VkDeviceCreateInfo dci{};
    dci.sType                   = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
    dci.queueCreateInfoCount    = 1;
    dci.pQueueCreateInfos       = &qci;
    dci.enabledExtensionCount   = static_cast<uint32_t>(devExts.size());
    dci.ppEnabledExtensionNames = devExts.data();
    dci.pEnabledFeatures        = &feats;

    if (vkCreateDevice(m_physDevice, &dci, nullptr, &m_device) != VK_SUCCESS) {
        std::cerr << "[Vulkan] vkCreateDevice failed.\n";
        return false;
    }
    vkGetDeviceQueue(m_device, m_graphicsFamily, 0, &m_graphicsQueue);
    return true;
}

bool VulkanRenderer::createCommandPool() {
    VkCommandPoolCreateInfo pci{};
    pci.sType            = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
    pci.flags            = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    pci.queueFamilyIndex = m_graphicsFamily;
    return vkCreateCommandPool(m_device, &pci, nullptr, &m_cmdPool) == VK_SUCCESS;
}

uint32_t VulkanRenderer::findMemoryType(uint32_t typeBits, VkMemoryPropertyFlags props) const {
    VkPhysicalDeviceMemoryProperties mp{};
    vkGetPhysicalDeviceMemoryProperties(m_physDevice, &mp);
    for (uint32_t i = 0; i < mp.memoryTypeCount; ++i) {
        if ((typeBits & (1u << i)) && ((mp.memoryTypes[i].propertyFlags & props) == props)) {
            return i;
        }
    }
    return 0;
}

bool VulkanRenderer::createBuffer(VkDeviceSize size, VkBufferUsageFlags usage,
                                  VkMemoryPropertyFlags props, BufferAlloc& out, bool map) {
    out.size = size;
    VkBufferCreateInfo bci{};
    bci.sType       = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
    bci.size        = size;
    bci.usage       = usage;
    bci.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    if (vkCreateBuffer(m_device, &bci, nullptr, &out.buffer) != VK_SUCCESS) return false;

    VkMemoryRequirements req{};
    vkGetBufferMemoryRequirements(m_device, out.buffer, &req);
    VkMemoryAllocateInfo mai{};
    mai.sType           = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    mai.allocationSize  = req.size;
    mai.memoryTypeIndex = findMemoryType(req.memoryTypeBits, props);
    if (vkAllocateMemory(m_device, &mai, nullptr, &out.memory) != VK_SUCCESS) return false;
    vkBindBufferMemory(m_device, out.buffer, out.memory, 0);
    if (map) {
        vkMapMemory(m_device, out.memory, 0, size, 0, &out.mapped);
    }
    return true;
}

void VulkanRenderer::destroyBuffer(BufferAlloc& b) {
    if (b.mapped) { vkUnmapMemory(m_device, b.memory); b.mapped = nullptr; }
    if (b.buffer) { vkDestroyBuffer(m_device, b.buffer, nullptr); b.buffer = VK_NULL_HANDLE; }
    if (b.memory) { vkFreeMemory(m_device, b.memory, nullptr); b.memory = VK_NULL_HANDLE; }
}

bool VulkanRenderer::createImage(uint32_t w, uint32_t h, VkFormat fmt, VkSampleCountFlagBits samples,
                                 VkImageUsageFlags usage, VkImageAspectFlags aspect, ImageAlloc& out) {
    VkImageCreateInfo ici{};
    ici.sType         = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
    ici.imageType     = VK_IMAGE_TYPE_2D;
    ici.format        = fmt;
    ici.extent        = {w, h, 1};
    ici.mipLevels     = 1;
    ici.arrayLayers   = 1;
    ici.samples       = samples;
    ici.tiling        = VK_IMAGE_TILING_OPTIMAL;
    ici.usage         = usage;
    ici.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    if (vkCreateImage(m_device, &ici, nullptr, &out.image) != VK_SUCCESS) return false;

    VkMemoryRequirements req{};
    vkGetImageMemoryRequirements(m_device, out.image, &req);
    VkMemoryAllocateInfo mai{};
    mai.sType           = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    mai.allocationSize  = req.size;
    mai.memoryTypeIndex = findMemoryType(req.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
    if (vkAllocateMemory(m_device, &mai, nullptr, &out.memory) != VK_SUCCESS) return false;
    vkBindImageMemory(m_device, out.image, out.memory, 0);

    VkImageViewCreateInfo vci{};
    vci.sType                           = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
    vci.image                           = out.image;
    vci.viewType                        = VK_IMAGE_VIEW_TYPE_2D;
    vci.format                          = fmt;
    vci.subresourceRange.aspectMask     = aspect;
    vci.subresourceRange.levelCount     = 1;
    vci.subresourceRange.layerCount     = 1;
    return vkCreateImageView(m_device, &vci, nullptr, &out.view) == VK_SUCCESS;
}

void VulkanRenderer::destroyImage(ImageAlloc& img) {
    if (img.view)   { vkDestroyImageView(m_device, img.view, nullptr); img.view = VK_NULL_HANDLE; }
    if (img.image)  { vkDestroyImage(m_device, img.image, nullptr);    img.image = VK_NULL_HANDLE; }
    if (img.memory) { vkFreeMemory(m_device, img.memory, nullptr);     img.memory = VK_NULL_HANDLE; }
}

VkCommandBuffer VulkanRenderer::beginSingleTimeCommands() {
    VkCommandBufferAllocateInfo ai{};
    ai.sType              = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    ai.commandPool        = m_cmdPool;
    ai.level              = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    ai.commandBufferCount = 1;
    VkCommandBuffer cmd = VK_NULL_HANDLE;
    vkAllocateCommandBuffers(m_device, &ai, &cmd);
    VkCommandBufferBeginInfo bi{};
    bi.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cmd, &bi);
    return cmd;
}

void VulkanRenderer::endSingleTimeCommands(VkCommandBuffer cmd) {
    vkEndCommandBuffer(cmd);
    VkSubmitInfo si{};
    si.sType              = VK_STRUCTURE_TYPE_SUBMIT_INFO;
    si.commandBufferCount = 1;
    si.pCommandBuffers    = &cmd;
    vkQueueSubmit(m_graphicsQueue, 1, &si, VK_NULL_HANDLE);
    vkQueueWaitIdle(m_graphicsQueue);
    vkFreeCommandBuffers(m_device, m_cmdPool, 1, &cmd);
}

bool VulkanRenderer::uploadMeshes(const DemoMeshes& meshes) {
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

    VkDeviceSize vbSize = allV.size() * sizeof(Vertex3D);
    VkDeviceSize ibSize = allI.size() * sizeof(uint32_t);

    BufferAlloc stageV{}, stageI{};
    if (!createBuffer(vbSize, VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
                      VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, stageV, true))
        return false;
    if (!createBuffer(ibSize, VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
                      VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, stageI, true))
        return false;

    std::memcpy(stageV.mapped, allV.data(), vbSize);
    std::memcpy(stageI.mapped, allI.data(), ibSize);

    if (!createBuffer(vbSize, VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,
                      VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, m_meshVB)) return false;
    if (!createBuffer(ibSize, VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_INDEX_BUFFER_BIT,
                      VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, m_meshIB)) return false;

    VkCommandBuffer cmd = beginSingleTimeCommands();
    VkBufferCopy cv{0, 0, vbSize};
    VkBufferCopy ci{0, 0, ibSize};
    vkCmdCopyBuffer(cmd, stageV.buffer, m_meshVB.buffer, 1, &cv);
    vkCmdCopyBuffer(cmd, stageI.buffer, m_meshIB.buffer, 1, &ci);
    endSingleTimeCommands(cmd);

    destroyBuffer(stageV);
    destroyBuffer(stageI);
    return true;
}

bool VulkanRenderer::uploadFontAtlas(const FontAtlas& atlas) {
    VkDeviceSize bytes = static_cast<VkDeviceSize>(atlas.rgba.size());
    BufferAlloc stage{};
    if (!createBuffer(bytes, VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
                      VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, stage, true))
        return false;
    std::memcpy(stage.mapped, atlas.rgba.data(), bytes);

    if (!createImage(atlas.width, atlas.height, VK_FORMAT_R8G8B8A8_UNORM, VK_SAMPLE_COUNT_1_BIT,
                     VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT,
                     VK_IMAGE_ASPECT_COLOR_BIT, m_fontImage)) return false;

    VkCommandBuffer cmd = beginSingleTimeCommands();
    VkImageMemoryBarrier b1{};
    b1.sType               = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
    b1.oldLayout           = VK_IMAGE_LAYOUT_UNDEFINED;
    b1.newLayout           = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
    b1.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    b1.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    b1.image               = m_fontImage.image;
    b1.subresourceRange    = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
    b1.dstAccessMask       = VK_ACCESS_TRANSFER_WRITE_BIT;
    vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT,
                         0, 0, nullptr, 0, nullptr, 1, &b1);

    VkBufferImageCopy reg{};
    reg.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
    reg.imageExtent      = {atlas.width, atlas.height, 1};
    vkCmdCopyBufferToImage(cmd, stage.buffer, m_fontImage.image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &reg);

    VkImageMemoryBarrier b2 = b1;
    b2.oldLayout     = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
    b2.newLayout     = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    b2.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
    b2.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
    vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,
                         0, 0, nullptr, 0, nullptr, 1, &b2);
    endSingleTimeCommands(cmd);
    destroyBuffer(stage);

    VkSamplerCreateInfo sci{};
    sci.sType        = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
    sci.magFilter    = VK_FILTER_LINEAR;
    sci.minFilter    = VK_FILTER_LINEAR;
    sci.addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    sci.addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    sci.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    return vkCreateSampler(m_device, &sci, nullptr, &m_fontSampler) == VK_SUCCESS;
}

bool VulkanRenderer::createPerFrameResources() {
    VkCommandBufferAllocateInfo cai{};
    cai.sType              = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    cai.commandPool        = m_cmdPool;
    cai.level              = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    cai.commandBufferCount = MAX_FRAMES;
    if (vkAllocateCommandBuffers(m_device, &cai, m_cmdBufs.data()) != VK_SUCCESS) return false;

    VkSemaphoreCreateInfo sci{VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
    VkFenceCreateInfo fci{VK_STRUCTURE_TYPE_FENCE_CREATE_INFO, nullptr, VK_FENCE_CREATE_SIGNALED_BIT};

    for (uint32_t i = 0; i < MAX_FRAMES; ++i) {
        if (!createBuffer(sizeof(FrameUniforms), VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
                          VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                          m_uboBuffers[i], true)) return false;
        if (!createBuffer(MAX_2D_VERTS * sizeof(Vertex2D), VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,
                          VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                          m_uiVBs[i], true)) return false;
        if (vkCreateSemaphore(m_device, &sci, nullptr, &m_imgAvail[i]) != VK_SUCCESS) return false;
        if (vkCreateSemaphore(m_device, &sci, nullptr, &m_renderDone[i]) != VK_SUCCESS) return false;
        if (vkCreateFence(m_device, &fci, nullptr, &m_inFlight[i]) != VK_SUCCESS) return false;
    }
    return true;
}

bool VulkanRenderer::createDescriptors() {
    VkDescriptorSetLayoutBinding bindings[2]{};
    bindings[0].binding         = 0;
    bindings[0].descriptorType  = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
    bindings[0].descriptorCount = 1;
    bindings[0].stageFlags      = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;

    bindings[1].binding         = 1;
    bindings[1].descriptorType  = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    bindings[1].descriptorCount = 1;
    bindings[1].stageFlags      = VK_SHADER_STAGE_FRAGMENT_BIT;

    VkDescriptorSetLayoutCreateInfo lci{};
    lci.sType        = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
    lci.bindingCount = 2;
    lci.pBindings    = bindings;
    if (vkCreateDescriptorSetLayout(m_device, &lci, nullptr, &m_descLayout) != VK_SUCCESS) return false;

    VkDescriptorPoolSize sizes[2]{
        {VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,         MAX_FRAMES},
        {VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, MAX_FRAMES},
    };
    VkDescriptorPoolCreateInfo pci{};
    pci.sType         = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
    pci.maxSets       = MAX_FRAMES;
    pci.poolSizeCount = 2;
    pci.pPoolSizes    = sizes;
    if (vkCreateDescriptorPool(m_device, &pci, nullptr, &m_descPool) != VK_SUCCESS) return false;

    std::array<VkDescriptorSetLayout, MAX_FRAMES> layouts{m_descLayout, m_descLayout};
    VkDescriptorSetAllocateInfo ai{};
    ai.sType              = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
    ai.descriptorPool     = m_descPool;
    ai.descriptorSetCount = MAX_FRAMES;
    ai.pSetLayouts        = layouts.data();
    if (vkAllocateDescriptorSets(m_device, &ai, m_descSets.data()) != VK_SUCCESS) return false;

    for (uint32_t i = 0; i < MAX_FRAMES; ++i) {
        VkDescriptorBufferInfo bi{m_uboBuffers[i].buffer, 0, sizeof(FrameUniforms)};
        VkDescriptorImageInfo  ii{m_fontSampler, m_fontImage.view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
        VkWriteDescriptorSet writes[2]{};
        writes[0].sType           = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        writes[0].dstSet          = m_descSets[i];
        writes[0].dstBinding      = 0;
        writes[0].descriptorCount = 1;
        writes[0].descriptorType  = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
        writes[0].pBufferInfo     = &bi;

        writes[1].sType           = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        writes[1].dstSet          = m_descSets[i];
        writes[1].dstBinding      = 1;
        writes[1].descriptorCount = 1;
        writes[1].descriptorType  = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        writes[1].pImageInfo      = &ii;
        vkUpdateDescriptorSets(m_device, 2, writes, 0, nullptr);
    }
    return true;
}

bool VulkanRenderer::createSwapchain(uint32_t width, uint32_t height) {
    VkSurfaceCapabilitiesKHR caps{};
    vkGetPhysicalDeviceSurfaceCapabilitiesKHR(m_physDevice, m_surface, &caps);

    uint32_t fmtCount = 0;
    vkGetPhysicalDeviceSurfaceFormatsKHR(m_physDevice, m_surface, &fmtCount, nullptr);
    std::vector<VkSurfaceFormatKHR> fmts(fmtCount);
    vkGetPhysicalDeviceSurfaceFormatsKHR(m_physDevice, m_surface, &fmtCount, fmts.data());

    VkSurfaceFormatKHR chosen = fmts[0];
    for (const auto& f : fmts) {
        if ((f.format == VK_FORMAT_B8G8R8A8_UNORM || f.format == VK_FORMAT_R8G8B8A8_UNORM)
            && f.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) {
            chosen = f;
            break;
        }
    }
    m_swapFormat = chosen.format;

    if (caps.currentExtent.width != 0xFFFFFFFFu) {
        m_swapExtent = caps.currentExtent;
    } else {
        m_swapExtent.width  = std::clamp(width,  caps.minImageExtent.width,  caps.maxImageExtent.width);
        m_swapExtent.height = std::clamp(height, caps.minImageExtent.height, caps.maxImageExtent.height);
    }
    if (m_swapExtent.width == 0 || m_swapExtent.height == 0) return false;

    uint32_t imgCount = std::max(caps.minImageCount + 1, 2u);
    if (caps.maxImageCount > 0 && imgCount > caps.maxImageCount) imgCount = caps.maxImageCount;

    VkSwapchainCreateInfoKHR sci{};
    sci.sType            = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
    sci.surface          = m_surface;
    sci.minImageCount    = imgCount;
    sci.imageFormat      = chosen.format;
    sci.imageColorSpace  = chosen.colorSpace;
    sci.imageExtent      = m_swapExtent;
    sci.imageArrayLayers = 1;
    sci.imageUsage       = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
    sci.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
    sci.preTransform     = caps.currentTransform;
    sci.compositeAlpha   = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
    sci.presentMode      = VK_PRESENT_MODE_FIFO_KHR; // vsync smooth!
    sci.clipped          = VK_TRUE;

    if (vkCreateSwapchainKHR(m_device, &sci, nullptr, &m_swapchain) != VK_SUCCESS) {
        std::cerr << "[Vulkan] vkCreateSwapchainKHR failed.\n";
        return false;
    }

    uint32_t actualCount = 0;
    vkGetSwapchainImagesKHR(m_device, m_swapchain, &actualCount, nullptr);
    m_swapImages.resize(actualCount);
    vkGetSwapchainImagesKHR(m_device, m_swapchain, &actualCount, m_swapImages.data());

    m_swapViews.resize(actualCount);
    for (uint32_t i = 0; i < actualCount; ++i) {
        VkImageViewCreateInfo vci{};
        vci.sType            = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
        vci.image            = m_swapImages[i];
        vci.viewType         = VK_IMAGE_VIEW_TYPE_2D;
        vci.format           = m_swapFormat;
        vci.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
        if (vkCreateImageView(m_device, &vci, nullptr, &m_swapViews[i]) != VK_SUCCESS) return false;
    }

    if (m_msaaSamples != VK_SAMPLE_COUNT_1_BIT) {
        if (!createImage(m_swapExtent.width, m_swapExtent.height, m_swapFormat, m_msaaSamples,
                         VK_IMAGE_USAGE_TRANSIENT_ATTACHMENT_BIT | VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT,
                         VK_IMAGE_ASPECT_COLOR_BIT, m_msaaColor)) return false;
    }
    if (!createImage(m_swapExtent.width, m_swapExtent.height, m_depthFormat, m_msaaSamples,
                     VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT,
                     VK_IMAGE_ASPECT_DEPTH_BIT, m_depthImage)) return false;

    return true;
}

void VulkanRenderer::destroySwapchain() {
    for (auto fb : m_swapFramebuffers) vkDestroyFramebuffer(m_device, fb, nullptr);
    m_swapFramebuffers.clear();
    destroyImage(m_msaaColor);
    destroyImage(m_depthImage);
    for (auto v : m_swapViews) vkDestroyImageView(m_device, v, nullptr);
    m_swapViews.clear();
    m_swapImages.clear();
    if (m_swapchain) {
        vkDestroySwapchainKHR(m_device, m_swapchain, nullptr);
        m_swapchain = VK_NULL_HANDLE;
    }
}

bool VulkanRenderer::createRenderPass(VkFormat colorFmt, VkImageLayout finalLayout, VkRenderPass& outRP) {
    bool msaa = (m_msaaSamples != VK_SAMPLE_COUNT_1_BIT);
    std::vector<VkAttachmentDescription> atts;

    VkAttachmentDescription colorAtt{};
    colorAtt.format         = colorFmt;
    colorAtt.samples        = m_msaaSamples;
    colorAtt.loadOp         = VK_ATTACHMENT_LOAD_OP_CLEAR;
    colorAtt.storeOp        = msaa ? VK_ATTACHMENT_STORE_OP_DONT_CARE : VK_ATTACHMENT_STORE_OP_STORE;
    colorAtt.stencilLoadOp  = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
    colorAtt.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    colorAtt.initialLayout  = VK_IMAGE_LAYOUT_UNDEFINED;
    colorAtt.finalLayout    = msaa ? VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL : finalLayout;
    atts.push_back(colorAtt);

    VkAttachmentDescription depthAtt{};
    depthAtt.format         = m_depthFormat;
    depthAtt.samples        = m_msaaSamples;
    depthAtt.loadOp         = VK_ATTACHMENT_LOAD_OP_CLEAR;
    depthAtt.storeOp        = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    depthAtt.stencilLoadOp  = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
    depthAtt.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    depthAtt.initialLayout  = VK_IMAGE_LAYOUT_UNDEFINED;
    depthAtt.finalLayout    = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
    atts.push_back(depthAtt);

    VkAttachmentReference colorRef{0, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL};
    VkAttachmentReference depthRef{1, VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL};
    VkAttachmentReference resolveRef{2, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL};

    if (msaa) {
        VkAttachmentDescription resAtt{};
        resAtt.format         = colorFmt;
        resAtt.samples        = VK_SAMPLE_COUNT_1_BIT;
        resAtt.loadOp         = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
        resAtt.storeOp        = VK_ATTACHMENT_STORE_OP_STORE;
        resAtt.stencilLoadOp  = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
        resAtt.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
        resAtt.initialLayout  = VK_IMAGE_LAYOUT_UNDEFINED;
        resAtt.finalLayout    = finalLayout;
        atts.push_back(resAtt);
    }

    VkSubpassDescription sub{};
    sub.pipelineBindPoint       = VK_PIPELINE_BIND_POINT_GRAPHICS;
    sub.colorAttachmentCount    = 1;
    sub.pColorAttachments       = &colorRef;
    sub.pDepthStencilAttachment = &depthRef;
    sub.pResolveAttachments     = msaa ? &resolveRef : nullptr;

    VkSubpassDependency dep{};
    dep.srcSubpass    = VK_SUBPASS_EXTERNAL;
    dep.dstSubpass    = 0;
    dep.srcStageMask  = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT | VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT;
    dep.dstStageMask  = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT | VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT;
    dep.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;

    VkRenderPassCreateInfo rpci{};
    rpci.sType           = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
    rpci.attachmentCount = static_cast<uint32_t>(atts.size());
    rpci.pAttachments    = atts.data();
    rpci.subpassCount    = 1;
    rpci.pSubpasses      = &sub;
    rpci.dependencyCount = 1;
    rpci.pDependencies   = &dep;
    return vkCreateRenderPass(m_device, &rpci, nullptr, &outRP) == VK_SUCCESS;
}

VkShaderModule VulkanRenderer::createShaderModule(const uint32_t* code, size_t sizeBytes) {
    VkShaderModuleCreateInfo ci{};
    ci.sType    = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
    ci.codeSize = sizeBytes;
    ci.pCode    = code;
    VkShaderModule mod = VK_NULL_HANDLE;
    vkCreateShaderModule(m_device, &ci, nullptr, &mod);
    return mod;
}

bool VulkanRenderer::createPipelines(VkRenderPass rp) {
    VkDynamicState dynStates[2] = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};
    VkPipelineDynamicStateCreateInfo dyn{};
    dyn.sType             = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
    dyn.dynamicStateCount = 2;
    dyn.pDynamicStates    = dynStates;

    VkPipelineViewportStateCreateInfo vp{};
    vp.sType         = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
    vp.viewportCount = 1;
    vp.scissorCount  = 1;

    VkPipelineInputAssemblyStateCreateInfo ia{};
    ia.sType    = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
    ia.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;

    VkPipelineMultisampleStateCreateInfo ms{};
    ms.sType                = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
    ms.rasterizationSamples = m_msaaSamples;

    VkPipelineRasterizationStateCreateInfo rast{};
    rast.sType       = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
    rast.polygonMode = VK_POLYGON_MODE_FILL;
    rast.cullMode    = VK_CULL_MODE_NONE;
    rast.frontFace   = VK_FRONT_FACE_COUNTER_CLOCKWISE;
    rast.lineWidth   = 1.0f;

    VkPipelineColorBlendAttachmentState blendOpaque{};
    blendOpaque.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT
                               | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;

    VkPipelineColorBlendAttachmentState blendAlpha = blendOpaque;
    blendAlpha.blendEnable         = VK_TRUE;
    blendAlpha.srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA;
    blendAlpha.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
    blendAlpha.colorBlendOp        = VK_BLEND_OP_ADD;
    blendAlpha.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
    blendAlpha.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
    blendAlpha.alphaBlendOp        = VK_BLEND_OP_ADD;

    // ------------------------------------------------------------------------
    // 1. Sky Pipeline (fullscreen triangle, depth disabled)
    // ------------------------------------------------------------------------
    {
        VkPipelineLayoutCreateInfo lci{};
        lci.sType          = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
        lci.setLayoutCount = 1;
        lci.pSetLayouts    = &m_descLayout;
        if (vkCreatePipelineLayout(m_device, &lci, nullptr, &m_skyLayout) != VK_SUCCESS) return false;

        VkShaderModule vs = createShaderModule(spv::sky_vert, spv::sky_vert_size);
        VkShaderModule fs = createShaderModule(spv::sky_frag, spv::sky_frag_size);
        VkPipelineShaderStageCreateInfo stages[2]{
            {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0, VK_SHADER_STAGE_VERTEX_BIT, vs, "main", nullptr},
            {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0, VK_SHADER_STAGE_FRAGMENT_BIT, fs, "main", nullptr},
        };
        VkPipelineVertexInputStateCreateInfo vi{VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
        VkPipelineDepthStencilStateCreateInfo ds{VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO};
        VkPipelineColorBlendStateCreateInfo cb{VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO};
        cb.attachmentCount = 1;
        cb.pAttachments    = &blendOpaque;

        VkGraphicsPipelineCreateInfo pci{VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO};
        pci.stageCount          = 2;
        pci.pStages             = stages;
        pci.pVertexInputState   = &vi;
        pci.pInputAssemblyState = &ia;
        pci.pViewportState      = &vp;
        pci.pRasterizationState = &rast;
        pci.pMultisampleState   = &ms;
        pci.pDepthStencilState  = &ds;
        pci.pColorBlendState    = &cb;
        pci.pDynamicState       = &dyn;
        pci.layout              = m_skyLayout;
        pci.renderPass          = rp;
        VkResult r = vkCreateGraphicsPipelines(m_device, VK_NULL_HANDLE, 1, &pci, nullptr, &m_skyPipeline);
        vkDestroyShaderModule(m_device, vs, nullptr);
        vkDestroyShaderModule(m_device, fs, nullptr);
        if (r != VK_SUCCESS) return false;
    }

    // ------------------------------------------------------------------------
    // 2. 3D PBR Scene Pipeline (depth test/write ON, 80-byte push constants)
    // ------------------------------------------------------------------------
    {
        VkPushConstantRange pcr{};
        pcr.stageFlags = VK_SHADER_STAGE_VERTEX_BIT;
        pcr.offset     = 0;
        pcr.size       = sizeof(PushScene3D);

        VkPipelineLayoutCreateInfo lci{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
        lci.setLayoutCount         = 1;
        lci.pSetLayouts            = &m_descLayout;
        lci.pushConstantRangeCount = 1;
        lci.pPushConstantRanges    = &pcr;
        if (vkCreatePipelineLayout(m_device, &lci, nullptr, &m_sceneLayout) != VK_SUCCESS) return false;

        VkShaderModule vs = createShaderModule(spv::scene3d_vert, spv::scene3d_vert_size);
        VkShaderModule fs = createShaderModule(spv::scene3d_frag, spv::scene3d_frag_size);
        VkPipelineShaderStageCreateInfo stages[2]{
            {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0, VK_SHADER_STAGE_VERTEX_BIT, vs, "main", nullptr},
            {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0, VK_SHADER_STAGE_FRAGMENT_BIT, fs, "main", nullptr},
        };

        VkVertexInputBindingDescription bind{0, sizeof(Vertex3D), VK_VERTEX_INPUT_RATE_VERTEX};
        VkVertexInputAttributeDescription attrs[4]{
            {0, 0, VK_FORMAT_R32G32B32_SFLOAT, offsetof(Vertex3D, pos)},
            {1, 0, VK_FORMAT_R32G32B32_SFLOAT, offsetof(Vertex3D, normal)},
            {2, 0, VK_FORMAT_R32G32B32_SFLOAT, offsetof(Vertex3D, color)},
            {3, 0, VK_FORMAT_R32G32B32_SFLOAT, offsetof(Vertex3D, mat)},
        };
        VkPipelineVertexInputStateCreateInfo vi{VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
        vi.vertexBindingDescriptionCount   = 1;
        vi.pVertexBindingDescriptions      = &bind;
        vi.vertexAttributeDescriptionCount = 4;
        vi.pVertexAttributeDescriptions    = attrs;

        VkPipelineDepthStencilStateCreateInfo ds{VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO};
        ds.depthTestEnable  = VK_TRUE;
        ds.depthWriteEnable = VK_TRUE;
        ds.depthCompareOp   = VK_COMPARE_OP_LESS_OR_EQUAL;

        VkPipelineColorBlendStateCreateInfo cb{VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO};
        cb.attachmentCount = 1;
        cb.pAttachments    = &blendOpaque;

        VkGraphicsPipelineCreateInfo pci{VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO};
        pci.stageCount          = 2;
        pci.pStages             = stages;
        pci.pVertexInputState   = &vi;
        pci.pInputAssemblyState = &ia;
        pci.pViewportState      = &vp;
        pci.pRasterizationState = &rast;
        pci.pMultisampleState   = &ms;
        pci.pDepthStencilState  = &ds;
        pci.pColorBlendState    = &cb;
        pci.pDynamicState       = &dyn;
        pci.layout              = m_sceneLayout;
        pci.renderPass          = rp;
        VkResult r = vkCreateGraphicsPipelines(m_device, VK_NULL_HANDLE, 1, &pci, nullptr, &m_scenePipeline);
        vkDestroyShaderModule(m_device, vs, nullptr);
        vkDestroyShaderModule(m_device, fs, nullptr);
        if (r != VK_SUCCESS) return false;
    }

    // ------------------------------------------------------------------------
    // 3. 2D Snow-Capped Scroller Overlay Pipeline (alpha blending ON, depth OFF)
    // ------------------------------------------------------------------------
    {
        VkPushConstantRange pcr{};
        pcr.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
        pcr.offset     = 0;
        pcr.size       = sizeof(PushUI2D);

        VkPipelineLayoutCreateInfo lci{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
        lci.setLayoutCount         = 1;
        lci.pSetLayouts            = &m_descLayout;
        lci.pushConstantRangeCount = 1;
        lci.pPushConstantRanges    = &pcr;
        if (vkCreatePipelineLayout(m_device, &lci, nullptr, &m_uiLayout) != VK_SUCCESS) return false;

        VkShaderModule vs = createShaderModule(spv::scroller2d_vert, spv::scroller2d_vert_size);
        VkShaderModule fs = createShaderModule(spv::scroller2d_frag, spv::scroller2d_frag_size);
        VkPipelineShaderStageCreateInfo stages[2]{
            {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0, VK_SHADER_STAGE_VERTEX_BIT, vs, "main", nullptr},
            {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0, VK_SHADER_STAGE_FRAGMENT_BIT, fs, "main", nullptr},
        };

        VkVertexInputBindingDescription bind{0, sizeof(Vertex2D), VK_VERTEX_INPUT_RATE_VERTEX};
        VkVertexInputAttributeDescription attrs[3]{
            {0, 0, VK_FORMAT_R32G32_SFLOAT,       offsetof(Vertex2D, pos)},
            {1, 0, VK_FORMAT_R32G32_SFLOAT,       offsetof(Vertex2D, uv)},
            {2, 0, VK_FORMAT_R32G32B32A32_SFLOAT, offsetof(Vertex2D, color)},
        };
        VkPipelineVertexInputStateCreateInfo vi{VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
        vi.vertexBindingDescriptionCount   = 1;
        vi.pVertexBindingDescriptions      = &bind;
        vi.vertexAttributeDescriptionCount = 3;
        vi.pVertexAttributeDescriptions    = attrs;

        VkPipelineDepthStencilStateCreateInfo ds{VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO};
        VkPipelineColorBlendStateCreateInfo cb{VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO};
        cb.attachmentCount = 1;
        cb.pAttachments    = &blendAlpha;

        VkGraphicsPipelineCreateInfo pci{VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO};
        pci.stageCount          = 2;
        pci.pStages             = stages;
        pci.pVertexInputState   = &vi;
        pci.pInputAssemblyState = &ia;
        pci.pViewportState      = &vp;
        pci.pRasterizationState = &rast;
        pci.pMultisampleState   = &ms;
        pci.pDepthStencilState  = &ds;
        pci.pColorBlendState    = &cb;
        pci.pDynamicState       = &dyn;
        pci.layout              = m_uiLayout;
        pci.renderPass          = rp;
        VkResult r = vkCreateGraphicsPipelines(m_device, VK_NULL_HANDLE, 1, &pci, nullptr, &m_uiPipeline);
        vkDestroyShaderModule(m_device, vs, nullptr);
        vkDestroyShaderModule(m_device, fs, nullptr);
        if (r != VK_SUCCESS) return false;
    }

    return true;
}

bool VulkanRenderer::recreateSwapchain() {
    if (m_headless || m_pendingW == 0 || m_pendingH == 0) return false;
    vkDeviceWaitIdle(m_device);
    destroySwapchain();
    if (!createSwapchain(m_pendingW, m_pendingH)) return false;

    m_swapFramebuffers.resize(m_swapViews.size());
    for (size_t i = 0; i < m_swapViews.size(); ++i) {
        std::vector<VkImageView> atts;
        if (m_msaaSamples != VK_SAMPLE_COUNT_1_BIT) {
            atts = {m_msaaColor.view, m_depthImage.view, m_swapViews[i]};
        } else {
            atts = {m_swapViews[i], m_depthImage.view};
        }
        VkFramebufferCreateInfo fci{VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO};
        fci.renderPass      = m_renderPass;
        fci.attachmentCount = static_cast<uint32_t>(atts.size());
        fci.pAttachments    = atts.data();
        fci.width           = m_swapExtent.width;
        fci.height          = m_swapExtent.height;
        fci.layers          = 1;
        if (vkCreateFramebuffer(m_device, &fci, nullptr, &m_swapFramebuffers[i]) != VK_SUCCESS) return false;
    }
    m_needResize = false;
    return true;
}

void VulkanRenderer::resize(uint32_t width, uint32_t height) {
    m_pendingW   = width;
    m_pendingH   = height;
    m_needResize = true;
}

void VulkanRenderer::recordSceneCommands(VkCommandBuffer cmd, VkRenderPass rp, VkFramebuffer fb,
                                         VkExtent2D extent, uint32_t frameIdx, const FrameData& frame) {
    // Upload uniform buffer & 2D scroller vertices
    std::memcpy(m_uboBuffers[frameIdx].mapped, &frame.uniforms, sizeof(FrameUniforms));

    size_t bgCount   = std::min(frame.scrollerBgVerts.size(), MAX_2D_VERTS);
    size_t textCount = std::min(frame.scrollerTextVerts.size(), MAX_2D_VERTS - bgCount);
    auto* uiDst = reinterpret_cast<Vertex2D*>(m_uiVBs[frameIdx].mapped);
    if (bgCount > 0)   std::memcpy(uiDst, frame.scrollerBgVerts.data(), bgCount * sizeof(Vertex2D));
    if (textCount > 0) std::memcpy(uiDst + bgCount, frame.scrollerTextVerts.data(), textCount * sizeof(Vertex2D));

    VkClearValue clears[2]{};
    clears[0].color        = {{0.01f, 0.02f, 0.06f, 1.0f}};
    clears[1].depthStencil = {1.0f, 0};

    VkRenderPassBeginInfo rpbi{VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO};
    rpbi.renderPass      = rp;
    rpbi.framebuffer     = fb;
    rpbi.renderArea      = {{0, 0}, extent};
    rpbi.clearValueCount = 2;
    rpbi.pClearValues    = clears;
    vkCmdBeginRenderPass(cmd, &rpbi, VK_SUBPASS_CONTENTS_INLINE);

    // Negative viewport height (Vulkan 1.1+) makes NDC +Y UP identical to DirectX 12!
    VkViewport viewport{};
    viewport.x        = 0.0f;
    viewport.y        = static_cast<float>(extent.height);
    viewport.width    = static_cast<float>(extent.width);
    viewport.height   = -static_cast<float>(extent.height);
    viewport.minDepth = 0.0f;
    viewport.maxDepth = 1.0f;
    vkCmdSetViewport(cmd, 0, 1, &viewport);

    VkRect2D scissor{{0, 0}, extent};
    vkCmdSetScissor(cmd, 0, 1, &scissor);

    // 1. Night Sky & Twinkling Starfield + Aurora Pass
    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, m_skyPipeline);
    vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, m_skyLayout, 0, 1, &m_descSets[frameIdx], 0, nullptr);
    vkCmdDraw(cmd, 3, 1, 0, 0);

    // 2. 3D Golden Carousel, Santa, Sleigh, Reindeer, Presents & 3D Crystalline Snowflakes
    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, m_scenePipeline);
    vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, m_sceneLayout, 0, 1, &m_descSets[frameIdx], 0, nullptr);
    VkDeviceSize zeroOff = 0;
    vkCmdBindVertexBuffers(cmd, 0, 1, &m_meshVB.buffer, &zeroOff);
    vkCmdBindIndexBuffer(cmd, m_meshIB.buffer, 0, VK_INDEX_TYPE_UINT32);

    for (const auto& item : frame.draws) {
        const auto& range = m_meshRanges[static_cast<size_t>(item.mesh)];
        PushScene3D pc{item.model, item.params};
        vkCmdPushConstants(cmd, m_sceneLayout, VK_SHADER_STAGE_VERTEX_BIT, 0, sizeof(PushScene3D), &pc);
        vkCmdDrawIndexed(cmd, range.indexCount, 1, range.firstIndex, range.vertexOffset, 0);
    }

    // 3. 2D Snow-Capped Demoscene Scroller Pass
    if (bgCount + textCount > 0) {
        vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, m_uiPipeline);
        vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, m_uiLayout, 0, 1, &m_descSets[frameIdx], 0, nullptr);
        vkCmdBindVertexBuffers(cmd, 0, 1, &m_uiVBs[frameIdx].buffer, &zeroOff);

        if (bgCount > 0) {
            PushUI2D pc{{0.0f, 0.0f, 0.0f, 0.0f}};
            vkCmdPushConstants(cmd, m_uiLayout, VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(PushUI2D), &pc);
            vkCmdDraw(cmd, static_cast<uint32_t>(bgCount), 1, 0, 0);
        }
        if (textCount > 0) {
            PushUI2D pc{{1.0f, 0.0f, 0.0f, 0.0f}};
            vkCmdPushConstants(cmd, m_uiLayout, VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(PushUI2D), &pc);
            vkCmdDraw(cmd, static_cast<uint32_t>(textCount), 1, static_cast<uint32_t>(bgCount), 0);
        }
    }

    vkCmdEndRenderPass(cmd);
}

void VulkanRenderer::renderFrame(const FrameData& frame) {
    if (m_headless) return;
    if (m_needResize) {
        if (!recreateSwapchain()) return;
    }

    vkWaitForFences(m_device, 1, &m_inFlight[m_currentFrame], VK_TRUE, UINT64_MAX);

    uint32_t imgIdx = 0;
    VkResult acq = vkAcquireNextImageKHR(m_device, m_swapchain, UINT64_MAX,
                                         m_imgAvail[m_currentFrame], VK_NULL_HANDLE, &imgIdx);
    if (acq == VK_ERROR_OUT_OF_DATE_KHR) {
        recreateSwapchain();
        return;
    } else if (acq != VK_SUCCESS && acq != VK_SUBOPTIMAL_KHR) {
        return;
    }

    vkResetFences(m_device, 1, &m_inFlight[m_currentFrame]);
    VkCommandBuffer cmd = m_cmdBufs[m_currentFrame];
    vkResetCommandBuffer(cmd, 0);

    VkCommandBufferBeginInfo bi{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    vkBeginCommandBuffer(cmd, &bi);
    recordSceneCommands(cmd, m_renderPass, m_swapFramebuffers[imgIdx], m_swapExtent, m_currentFrame, frame);
    vkEndCommandBuffer(cmd);

    VkPipelineStageFlags waitStage = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    VkSubmitInfo si{VK_STRUCTURE_TYPE_SUBMIT_INFO};
    si.waitSemaphoreCount   = 1;
    si.pWaitSemaphores      = &m_imgAvail[m_currentFrame];
    si.pWaitDstStageMask    = &waitStage;
    si.commandBufferCount   = 1;
    si.pCommandBuffers      = &cmd;
    si.signalSemaphoreCount = 1;
    si.pSignalSemaphores    = &m_renderDone[m_currentFrame];
    vkQueueSubmit(m_graphicsQueue, 1, &si, m_inFlight[m_currentFrame]);

    VkPresentInfoKHR pi{VK_STRUCTURE_TYPE_PRESENT_INFO_KHR};
    pi.waitSemaphoreCount = 1;
    pi.pWaitSemaphores    = &m_renderDone[m_currentFrame];
    pi.swapchainCount     = 1;
    pi.pSwapchains        = &m_swapchain;
    pi.pImageIndices      = &imgIdx;
    VkResult pres = vkQueuePresentKHR(m_graphicsQueue, &pi);
    if (pres == VK_ERROR_OUT_OF_DATE_KHR || pres == VK_SUBOPTIMAL_KHR || m_needResize) {
        recreateSwapchain();
    }

    m_currentFrame = (m_currentFrame + 1) % MAX_FRAMES;
}

bool VulkanRenderer::captureFrameRGBA(const FrameData& frame, std::vector<uint8_t>& outRGBA,
                                      uint32_t& outW, uint32_t& outH) {
    outW = m_swapExtent.width;
    outH = m_swapExtent.height;
    if (outW == 0 || outH == 0) return false;

    vkDeviceWaitIdle(m_device);

    // Create dedicated offscreen RGBA8 target + MSAA + depth + readback buffer
    ImageAlloc offColor{}, offMsaa{}, offDepth{};
    VkRenderPass offRP = VK_NULL_HANDLE;
    VkFramebuffer offFB = VK_NULL_HANDLE;

    bool ok = true;
    VkFormat fmt = VK_FORMAT_R8G8B8A8_UNORM;
    ok &= createImage(outW, outH, fmt, VK_SAMPLE_COUNT_1_BIT,
                      VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT,
                      VK_IMAGE_ASPECT_COLOR_BIT, offColor);
    if (m_msaaSamples != VK_SAMPLE_COUNT_1_BIT) {
        ok &= createImage(outW, outH, fmt, m_msaaSamples,
                          VK_IMAGE_USAGE_TRANSIENT_ATTACHMENT_BIT | VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT,
                          VK_IMAGE_ASPECT_COLOR_BIT, offMsaa);
    }
    ok &= createImage(outW, outH, m_depthFormat, m_msaaSamples,
                      VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT,
                      VK_IMAGE_ASPECT_DEPTH_BIT, offDepth);

    // Use existing renderPass if headless (already RGBA8 -> TRANSFER_SRC), else create compatible one
    bool ownRP = !m_headless;
    if (ownRP) {
        ok &= createRenderPass(fmt, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, offRP);
    } else {
        offRP = m_renderPass;
    }

    if (ok) {
        std::vector<VkImageView> atts;
        if (m_msaaSamples != VK_SAMPLE_COUNT_1_BIT) atts = {offMsaa.view, offDepth.view, offColor.view};
        else atts = {offColor.view, offDepth.view};
        VkFramebufferCreateInfo fci{VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO};
        fci.renderPass      = offRP;
        fci.attachmentCount = static_cast<uint32_t>(atts.size());
        fci.pAttachments    = atts.data();
        fci.width           = outW;
        fci.height          = outH;
        fci.layers          = 1;
        ok = (vkCreateFramebuffer(m_device, &fci, nullptr, &offFB) == VK_SUCCESS);
    }

    BufferAlloc readback{};
    VkDeviceSize byteSize = static_cast<VkDeviceSize>(outW) * outH * 4;
    if (ok) {
        ok = createBuffer(byteSize, VK_BUFFER_USAGE_TRANSFER_DST_BIT,
                          VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                          readback, true);
    }

    if (ok) {
        VkCommandBuffer cmd = beginSingleTimeCommands();
        recordSceneCommands(cmd, offRP, offFB, {outW, outH}, 0, frame);

        VkBufferImageCopy copy{};
        copy.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
        copy.imageExtent      = {outW, outH, 1};
        vkCmdCopyImageToBuffer(cmd, offColor.image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                               readback.buffer, 1, &copy);
        endSingleTimeCommands(cmd);

        outRGBA.resize(byteSize);
        std::memcpy(outRGBA.data(), readback.mapped, byteSize);
    }

    destroyBuffer(readback);
    if (offFB) vkDestroyFramebuffer(m_device, offFB, nullptr);
    if (ownRP && offRP) vkDestroyRenderPass(m_device, offRP, nullptr);
    destroyImage(offDepth);
    destroyImage(offMsaa);
    destroyImage(offColor);
    return ok;
}

void VulkanRenderer::shutdown() {
    if (m_device) {
        vkDeviceWaitIdle(m_device);
        for (uint32_t i = 0; i < MAX_FRAMES; ++i) {
            if (m_inFlight[i])   vkDestroyFence(m_device, m_inFlight[i], nullptr);
            if (m_imgAvail[i])   vkDestroySemaphore(m_device, m_imgAvail[i], nullptr);
            if (m_renderDone[i]) vkDestroySemaphore(m_device, m_renderDone[i], nullptr);
            destroyBuffer(m_uboBuffers[i]);
            destroyBuffer(m_uiVBs[i]);
        }
        destroySwapchain();
        if (m_skyPipeline)   vkDestroyPipeline(m_device, m_skyPipeline, nullptr);
        if (m_skyLayout)     vkDestroyPipelineLayout(m_device, m_skyLayout, nullptr);
        if (m_scenePipeline) vkDestroyPipeline(m_device, m_scenePipeline, nullptr);
        if (m_sceneLayout)   vkDestroyPipelineLayout(m_device, m_sceneLayout, nullptr);
        if (m_uiPipeline)    vkDestroyPipeline(m_device, m_uiPipeline, nullptr);
        if (m_uiLayout)      vkDestroyPipelineLayout(m_device, m_uiLayout, nullptr);
        if (m_renderPass)    vkDestroyRenderPass(m_device, m_renderPass, nullptr);
        if (m_descPool)      vkDestroyDescriptorPool(m_device, m_descPool, nullptr);
        if (m_descLayout)    vkDestroyDescriptorSetLayout(m_device, m_descLayout, nullptr);
        if (m_fontSampler)   vkDestroySampler(m_device, m_fontSampler, nullptr);
        destroyImage(m_fontImage);
        destroyBuffer(m_meshVB);
        destroyBuffer(m_meshIB);
        if (m_cmdPool)       vkDestroyCommandPool(m_device, m_cmdPool, nullptr);
        vkDestroyDevice(m_device, nullptr);
        m_device = VK_NULL_HANDLE;
    }
    if (m_surface)  { vkDestroySurfaceKHR(m_instance, m_surface, nullptr); m_surface = VK_NULL_HANDLE; }
    if (m_instance) { vkDestroyInstance(m_instance, nullptr); m_instance = VK_NULL_HANDLE; }
}

std::unique_ptr<IRenderer> createPlatformRenderer() {
    return std::make_unique<VulkanRenderer>();
}

} // namespace xmas

#endif // !defined(_WIN32)
