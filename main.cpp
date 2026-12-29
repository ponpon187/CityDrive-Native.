// Stage 1: native Vulkan swapchain; touch changes the clear colour.
#define VK_USE_PLATFORM_ANDROID_KHR
#include <vulkan/vulkan.h>
#include <android_native_app_glue.h>
#include <android/log.h>
#include <vector>
#define OK(x) do { if ((x) != VK_SUCCESS) { __android_log_print(ANDROID_LOG_ERROR, "core", "fail line %d", __LINE__); return false; } } while (0)

struct Gfx {
  VkInstance inst{}; VkSurfaceKHR surf{}; VkPhysicalDevice gpu{}; VkDevice dev{}; VkQueue q{};
  VkSwapchainKHR sc{}; std::vector<VkImage> img; VkCommandPool pool{}; VkCommandBuffer cb{};
  VkSemaphore got{}, done{}; bool ready = false; float tint = 0.3f;

  bool init(ANativeWindow* w) {
    const char* ie[] = {"VK_KHR_surface", "VK_KHR_android_surface"};
    VkInstanceCreateInfo ic{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
    ic.enabledExtensionCount = 2; ic.ppEnabledExtensionNames = ie; OK(vkCreateInstance(&ic, nullptr, &inst));
    VkAndroidSurfaceCreateInfoKHR sci{VK_STRUCTURE_TYPE_ANDROID_SURFACE_CREATE_INFO_KHR};
    sci.window = w; OK(vkCreateAndroidSurfaceKHR(inst, &sci, nullptr, &surf));
    uint32_t n = 1; vkEnumeratePhysicalDevices(inst, &n, &gpu); if (!n) return false;
    float pr = 1; const char* de[] = {"VK_KHR_swapchain"};
    VkDeviceQueueCreateInfo qc{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO}; qc.queueCount = 1; qc.pQueuePriorities = &pr;
    VkDeviceCreateInfo dc{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO};
    dc.queueCreateInfoCount = 1; dc.pQueueCreateInfos = &qc; dc.enabledExtensionCount = 1; dc.ppEnabledExtensionNames = de;
    OK(vkCreateDevice(gpu, &dc, nullptr, &dev)); vkGetDeviceQueue(dev, 0, 0, &q);
    VkBool32 sup = 0; vkGetPhysicalDeviceSurfaceSupportKHR(gpu, 0, surf, &sup); if (!sup) return false;
    VkSurfaceCapabilitiesKHR c; OK(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(gpu, surf, &c));
    uint32_t fn = 1; VkSurfaceFormatKHR f{}; vkGetPhysicalDeviceSurfaceFormatsKHR(gpu, surf, &fn, &f);
    VkSwapchainCreateInfoKHR s{VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR};
    s.surface = surf; s.minImageCount = c.minImageCount + 1;
    if (c.maxImageCount && s.minImageCount > c.maxImageCount) s.minImageCount = c.maxImageCount;
    s.imageFormat = f.format; s.imageColorSpace = f.colorSpace; s.imageExtent = c.currentExtent; s.imageArrayLayers = 1;
    s.imageUsage = VK_IMAGE_USAGE_TRANSFER_DST_BIT; s.preTransform = c.currentTransform;
    s.compositeAlpha = (VkCompositeAlphaFlagBitsKHR)(c.supportedCompositeAlpha & (~c.supportedCompositeAlpha + 1));
    s.presentMode = VK_PRESENT_MODE_FIFO_KHR; s.clipped = VK_TRUE;
    OK(vkCreateSwapchainKHR(dev, &s, nullptr, &sc));
    vkGetSwapchainImagesKHR(dev, sc, &n, nullptr); img.resize(n); vkGetSwapchainImagesKHR(dev, sc, &n, img.data());
    VkCommandPoolCreateInfo pc{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
    pc.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT; OK(vkCreateCommandPool(dev, &pc, nullptr, &pool));
    VkCommandBufferAllocateInfo a{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
    a.commandPool = pool; a.commandBufferCount = 1; OK(vkAllocateCommandBuffers(dev, &a, &cb));
    VkSemaphoreCreateInfo m{VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
    OK(vkCreateSemaphore(dev, &m, nullptr, &got)); OK(vkCreateSemaphore(dev, &m, nullptr, &done));
    return ready = true;
  }
  void barrier(VkImage i, VkImageLayout from, VkImageLayout to, VkAccessFlags sa, VkAccessFlags da) {
    VkImageMemoryBarrier b{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER};
    b.image = i; b.oldLayout = from; b.newLayout = to; b.srcAccessMask = sa; b.dstAccessMask = da;
    b.srcQueueFamilyIndex = b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    b.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
    vkCmdPipelineBarrier(cb, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 0, nullptr, 0, nullptr, 1, &b);
  }
  bool draw() {
    uint32_t i; VkResult r = vkAcquireNextImageKHR(dev, sc, UINT64_MAX, got, VK_NULL_HANDLE, &i);
    if (r != VK_SUCCESS && r != VK_SUBOPTIMAL_KHR) return false;
    VkCommandBufferBeginInfo bi{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO}; vkBeginCommandBuffer(cb, &bi);
    barrier(img[i], VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 0, VK_ACCESS_TRANSFER_WRITE_BIT);
    VkClearColorValue col{{0.05f, tint, 0.6f, 1.0f}}; VkImageSubresourceRange rg{VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
    vkCmdClearColorImage(cb, img[i], VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &col, 1, &rg);
    barrier(img[i], VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR, VK_ACCESS_TRANSFER_WRITE_BIT, 0);
    vkEndCommandBuffer(cb);
    VkPipelineStageFlags st = VK_PIPELINE_STAGE_TRANSFER_BIT;
    VkSubmitInfo su{VK_STRUCTURE_TYPE_SUBMIT_INFO};
    su.waitSemaphoreCount = 1; su.pWaitSemaphores = &got; su.pWaitDstStageMask = &st;
    su.commandBufferCount = 1; su.pCommandBuffers = &cb; su.signalSemaphoreCount = 1; su.pSignalSemaphores = &done;
    OK(vkQueueSubmit(q, 1, &su, VK_NULL_HANDLE));
    VkPresentInfoKHR p{VK_STRUCTURE_TYPE_PRESENT_INFO_KHR};
    p.waitSemaphoreCount = 1; p.pWaitSemaphores = &done; p.swapchainCount = 1; p.pSwapchains = &sc; p.pImageIndices = &i;
    r = vkQueuePresentKHR(q, &p); vkQueueWaitIdle(q);
    return r == VK_SUCCESS || r == VK_SUBOPTIMAL_KHR;
  }
  void destroy() {
    if (dev) { vkDeviceWaitIdle(dev); vkDestroySemaphore(dev, got, nullptr); vkDestroySemaphore(dev, done, nullptr);
      vkDestroyCommandPool(dev, pool, nullptr); vkDestroySwapchainKHR(dev, sc, nullptr); vkDestroyDevice(dev, nullptr); }
    if (inst) { vkDestroySurfaceKHR(inst, surf, nullptr); vkDestroyInstance(inst, nullptr); }
    float t = tint; *this = Gfx{}; tint = t;
  }
};

void android_main(android_app* app) {
  Gfx g; app->userData = &g;
  app->onAppCmd = [](android_app* a, int32_t c) {
    Gfx& g = *(Gfx*)a->userData;
    if (c == APP_CMD_INIT_WINDOW && !g.init(a->window)) g.destroy();
    if (c == APP_CMD_TERM_WINDOW) g.destroy();
  };
  app->onInputEvent = [](android_app* a, AInputEvent* e) -> int32_t {
    if (AInputEvent_getType(e) != AINPUT_EVENT_TYPE_MOTION) return 0;
    ((Gfx*)a->userData)->tint = AMotionEvent_getX(e, 0) / ANativeWindow_getWidth(a->window);
    return 1;
  };
  while (true) {
    int ev; android_poll_source* src;
    while (ALooper_pollOnce(g.ready ? 0 : -1, nullptr, &ev, (void**)&src) >= 0) {
      if (src) src->process(app, src);
      if (app->destroyRequested) { g.destroy(); return; }
    }
    if (g.ready && !g.draw()) { g.destroy(); if (app->window && !g.init(app->window)) g.destroy(); }
  }
}
