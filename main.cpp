#include <iostream>
#include <vulkan/vulkan_raii.hpp>
#include <GLFW/glfw3.h>
#include <cstdint>
#include <array>
/*
                            JET ENGINE

           .---------------------------------------------.
          /                                               \____
 AIR --> |  \|/    /|/|/|       .--------.      |\|\           |
 AIR --> |---O-----------------<  ~ * ~   >--------------------| ==> EXHAUST
 AIR --> |  /|\    \|\|\|       '--------'      |/|/       ____|
          \______________________________________________/

            FAN    COMPRESSOR    COMBUSTOR      TURBINE   NOZZLE
*/
int main()
{   
    //ist glfw da
    if (glfwInit() == GLFW_FALSE) {
        std::cout << "fehler bei gflw";
        return 1;
    }
    else {
        std::cout << "glfw bereit\n";
    }

    //vulkan setup plus prüfung ob vulkan da ist
    if (glfwVulkanSupported()) {
        std::cout << "Vulkan verfuegbar";
    }
    else
    {
        std::cout << "Vulkan fehlt";
        return 1;
    }

    //vulkan app inof festlegen plus erstellen 
    vk::ApplicationInfo appInfo{};
    appInfo.pApplicationName = "JetSimulation";
    appInfo.apiVersion = VK_API_VERSION_1_4;

    vk::InstanceCreateInfo createInfo{};
    createInfo.pApplicationInfo = &appInfo;

    //glfw zeigt welche vulkan plugins grbeaucht werden 
    std::uint32_t extensionCount = 0;
    auto extensionNames = glfwGetRequiredInstanceExtensions(&extensionCount);
   
    createInfo.enabledExtensionCount = extensionCount;
    createInfo.ppEnabledExtensionNames = extensionNames;
    //vulkan context plus instanz
    vk::raii::Context context{};

    vk::raii::Instance instance{ context, createInfo };
    std::cout << "\nVulkan-Instanz erstellt.\n";

    //wie viele grafikarten gibt es 
    auto gpus = instance.enumeratePhysicalDevices();
    std::cout << "\nGefundene Grafikkarten: " << gpus.size() << '\n';

    //glfw window erzeugen
    int width = 1280;
    int height = 720;
    glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);//keinen context erzeugen
    GLFWwindow* window = glfwCreateWindow(width, height, "JetSimulation", nullptr, nullptr);

    if (window == nullptr)
    {
        std::cout << "Fenster konnte nicht erstellt werden.\n";
        glfwTerminate();
        return 1;
    }
    //vulkan surface erstellen damit vulkan weiß welches fenster die modelle anzeigen soll
    VkSurfaceKHR surfaceHandle{};

    if (glfwCreateWindowSurface(*instance, window, nullptr, &surfaceHandle) != VK_SUCCESS)
    {
        std::cout << "Vulkan-Oberflaeche konnte nicht erstellt werden.\n";
        glfwDestroyWindow(window);
        glfwTerminate();
        return 1;
    }

    vk::raii::SurfaceKHR surface{ instance, surfaceHandle };
    std::cout << "Vulkan ist mit dem Fenster verbunden.\n";

    //namen der grafikarte ausgeben plus queues
    int queueFamilyIndex = -1;
    if (!gpus.empty())
    {
        auto gpuInfo = gpus.front().getProperties();
        std::cout << "Grafikkarte: " << gpuInfo.deviceName.data() << "\n";

        auto queueFamilies = gpus.front().getQueueFamilyProperties();
        std::cout << "Queue-Familien: " << queueFamilies.size() << "\n";
        //geht queue familien durch prüft zuerst ob sie zeichnen kann dann ob sie auch bilder anzeigen kann
        for (std::uint32_t i = 0; i < queueFamilies.size(); ++i)
        {
            if ((queueFamilies[i].queueFlags & vk::QueueFlagBits::eGraphics) &&
                gpus.front().getSurfaceSupportKHR(i, *surface))
            {
                queueFamilyIndex = i;
                break;
            }
        }
    }

    if (queueFamilyIndex == -1)
    {
        std::cout << "Keine passende Queue-Familie gefunden.\n";
        surface.clear();
        glfwDestroyWindow(window);
        glfwTerminate();
        return 1;
    }

    std::cout << "Passende Queue-Familie: " << queueFamilyIndex << '\n';

    float queuePriority = 1.0;

    //queue object wo infos gespeichert werden der queue 
    vk::DeviceQueueCreateInfo queueInfo{};
    queueInfo.queueFamilyIndex = static_cast<std::uint32_t>(queueFamilyIndex);

    //fordern genau eine queue mit prio 1 an je niedriger desto besser 
    queueInfo.queueCount = 1;
    queueInfo.pQueuePriorities = &queuePriority;

    //vulkan gerät erstlellen plus queue einstellugnen mitgeben
    vk::DeviceCreateInfo deviceInfo{};
    deviceInfo.queueCreateInfoCount = 1;
    deviceInfo.pQueueCreateInfos = &queueInfo;

    //swapchein aktivieren stellt vulkan bilder zum zeichenen bereit und zeigt bilder im window an 
    const char* deviceExtensions[] = { vk::KHRSwapchainExtensionName };
    deviceInfo.enabledExtensionCount = 1;
    deviceInfo.ppEnabledExtensionNames = deviceExtensions;

    //auf welcher grafikarte soll erstellt werden 
    vk::raii::Device device{ gpus.front(), deviceInfo };
    std::cout << "Vulkan-Geraet erstellt.\n";
    
    //var hat familie plus queue gespeichert --> später nutzbar
    auto graphicsQueue = device.getQueue(queueInfo.queueFamilyIndex, 0);
    
    //welche bildformate bietet grafikarte an 
    auto surfaceFormats = gpus.front().getSurfaceFormatsKHR(*surface);
    std::cout << "Verfuegbare Bildformate: " << surfaceFormats.size() << '\n';

    //bildformat wählen 
    auto surfaceFormat = surfaceFormats.front();
    for (std::uint32_t i = 0; i < surfaceFormats.size(); ++i)
    {
        auto entry = surfaceFormats[i];
        if (entry.format == vk::Format::eB8G8R8A8Srgb &&
            entry.colorSpace == vk::ColorSpaceKHR::eSrgbNonlinear)
        {
            surfaceFormat = entry;
        }
        std::cout << '[' << i << "] "
            << vk::to_string(entry.format) << " / "
            << vk::to_string(entry.colorSpace) << '\n';
    }
    std::cout << "Gewaehltes Bildformat: "
        << vk::to_string(surfaceFormat.format) << '\n';
    //größe und anzahl der swapchein bilder
    auto capabilities = gpus.front().getSurfaceCapabilitiesKHR(*surface);

    std::cout << "Min. Swapchain-Bilder: " << capabilities.minImageCount << '\n';
    std::cout << "Max. Swapchain-Bilder: " << capabilities.maxImageCount << '\n';

    //festlegen größe und anzahl der bilder o-o
    auto requestedImageCount = capabilities.minImageCount;

    if (capabilities.maxImageCount == 0 ||
        requestedImageCount < capabilities.maxImageCount)
    {
        ++requestedImageCount;
    }

    const auto swapchainExtent = capabilities.currentExtent;

    std::cout << "Angeforderte Bilder: " << requestedImageCount << '\n';
    std::cout << "Bildgroesse: " << swapchainExtent.width
        << " x " << swapchainExtent.height << '\n';

    //present mode bestimmt wann fertige bilder angezeigt werden 
    const auto presentMode = vk::PresentModeKHR::eFifo;//first in first out
    std::cout << "Present Mode: " << vk::to_string(presentMode) << '\n';
    
    //einstellungen für die swapchain sammeln
    vk::SwapchainCreateInfoKHR swapchainInfo{};
    swapchainInfo.surface = *surface;
    swapchainInfo.minImageCount = requestedImageCount;
    swapchainInfo.imageFormat = surfaceFormat.format;
    swapchainInfo.imageColorSpace = surfaceFormat.colorSpace;
    swapchainInfo.imageExtent = swapchainExtent;
    swapchainInfo.imageArrayLayers = 1;

    //bilder zum zeichnen und zum direkten einfärben verwenden
    swapchainInfo.imageUsage = vk::ImageUsageFlagBits::eColorAttachment |
        vk::ImageUsageFlagBits::eTransferDst;
    swapchainInfo.imageSharingMode = vk::SharingMode::eExclusive;
    swapchainInfo.preTransform = capabilities.currentTransform;
    swapchainInfo.compositeAlpha = vk::CompositeAlphaFlagBitsKHR::eOpaque;
    swapchainInfo.presentMode = presentMode;
    swapchainInfo.clipped = vk::True;

    //swapchain erstellen und die bilder von vulkan holen
    vk::raii::SwapchainKHR swapchain{ device, swapchainInfo };
    auto swapchainImages = swapchain.getImages();
    std::cout << "Swapchain-Bilder: " << swapchainImages.size() << '\n';

    //command pool für unsere queue familie erstellen
    vk::CommandPoolCreateInfo poolInfo{};
    poolInfo.queueFamilyIndex = queueInfo.queueFamilyIndex;
    vk::raii::CommandPool commandPool{ device, poolInfo };

    //einen command buffer holen um die gpu befehle aufzuzeichnen
    vk::CommandBufferAllocateInfo allocInfo{};
    allocInfo.commandPool = *commandPool;
    allocInfo.level = vk::CommandBufferLevel::ePrimary;
    allocInfo.commandBufferCount = 1;
    vk::raii::CommandBuffers commandBuffers{ device, allocInfo };
    auto& commands = commandBuffers.front();

    //signale dafür wann das bild frei ist und wann die gpu mit der farbe fertig ist
    vk::raii::Semaphore imageAvailable{ device, vk::SemaphoreCreateInfo{} };
    vk::raii::Semaphore colorReady{ device, vk::SemaphoreCreateInfo{} };
    //nächstes bild anfordern und den index speichern
    const auto acquired = swapchain.acquireNextImage(UINT64_MAX, *imageAvailable);
    const auto imageIndex = acquired.value;
    const auto image = swapchainImages[imageIndex];

    //festlegen welcher teil vom bild welche farbe bekommt
    const vk::ImageSubresourceRange colorRange{
        vk::ImageAspectFlagBits::eColor, 0, 1, 0, 1
    };
    const vk::ClearColorValue color{ std::array<float, 4>{ 1.00f, 0.00f, 0.0f, 1.0f } };
    const vk::PipelineStageFlags transferStage = vk::PipelineStageFlagBits::eTransfer;

    //anfangen die befehle für die gpu aufzuzeichnen
    commands.begin(vk::CommandBufferBeginInfo{});

    //bild fürs schreiben vorbereiten
    vk::ImageMemoryBarrier barrier{};
    barrier.oldLayout = vk::ImageLayout::eUndefined;
    barrier.newLayout = vk::ImageLayout::eTransferDstOptimal;
    barrier.dstAccessMask = vk::AccessFlagBits::eTransferWrite;
    barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barrier.image = image;
    barrier.subresourceRange = colorRange;
    commands.pipelineBarrier(transferStage, transferStage, {}, {}, {}, barrier);

    commands.clearColorImage(image, vk::ImageLayout::eTransferDstOptimal, color, colorRange);

    //eingefärbtes bild für die anzeige vorbereiten
    barrier.oldLayout = vk::ImageLayout::eTransferDstOptimal;
    barrier.newLayout = vk::ImageLayout::ePresentSrcKHR;
    barrier.srcAccessMask = vk::AccessFlagBits::eTransferWrite;
    barrier.dstAccessMask = {};
    commands.pipelineBarrier(transferStage, vk::PipelineStageFlagBits::eBottomOfPipe,
        {}, {}, {}, barrier);
    commands.end();

    //befehle abschicken sobald das bild frei ist
    vk::SubmitInfo submitInfo{};
    submitInfo.setWaitSemaphores(*imageAvailable);
    submitInfo.setWaitDstStageMask(transferStage);
    submitInfo.setCommandBuffers(*commands);
    submitInfo.setSignalSemaphores(*colorReady);
    graphicsQueue.submit(submitInfo, nullptr);

    //bild zur anzeige einreihen sobald die farbe fertig ist
    vk::PresentInfoKHR presentInfo{};
    presentInfo.setWaitSemaphores(*colorReady);
    presentInfo.setSwapchains(*swapchain);
    presentInfo.setImageIndices(imageIndex);
    const auto presentResult = graphicsQueue.presentKHR(presentInfo);
    std::cout << "Erstes Bild eingereiht: " << vk::to_string(presentResult) << '\n';
    
    //window schließen suface clearen wenn geschlossen 
    while (!glfwWindowShouldClose(window))
    {
        glfwWaitEvents();
    }
    graphicsQueue.waitIdle();
    swapchain.clear();
    surface.clear();
    glfwDestroyWindow(window);
    glfwTerminate();
}