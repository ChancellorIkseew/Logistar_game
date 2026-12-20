#pragma once
#include "render_context.hpp"
#include <SDL3/SDL.h>
#include "engine/render/gpu_backend.hpp"

// SDL_GPU context. Driver is chosen by name: "vulkan", "direct3d12" (null = SDL picks the best).
// Shaders are precompiled for SPIR-V (Vulkan) and DXIL (Direct3D 12).
struct SDLGPUContext final : RenderContext {
    explicit SDLGPUContext(const char* driverName) : driverName(driverName) {}

    bool init(SDL_Window* sdlWindow) final {
#ifdef NDEBUG
        constexpr bool debugMode = false;
#else
        constexpr bool debugMode = true;
#endif
        device = SDL_CreateGPUDevice(SDL_GPU_SHADERFORMAT_SPIRV | SDL_GPU_SHADERFORMAT_DXIL, debugMode, driverName);
        if (!device)
            return false;
        window = sdlWindow;
        // Window is released from the device by GPUBackend, because it must happen before window destruction.
        return SDL_ClaimWindowForGPUDevice(device, window);
    }
    void setVSyncMode(const VSyncMode mode) final {
        SDL_GPUPresentMode present = SDL_GPU_PRESENTMODE_VSYNC;
        switch (mode) {
        case VSyncMode::immediate: present = SDL_GPU_PRESENTMODE_IMMEDIATE; break;
        case VSyncMode::adaptive:  present = SDL_GPU_PRESENTMODE_MAILBOX;   break;
        default: break;
        }
        if (!SDL_WindowSupportsGPUPresentMode(device, window, present))
            present = SDL_GPU_PRESENTMODE_VSYNC; // Always supported.
        SDL_SetGPUSwapchainParameters(device, window, SDL_GPU_SWAPCHAINCOMPOSITION_SDR, present);
    }
    void swapBuffers() final {} // Presenting is done by GPUBackend::endFrame().
    int getSDLFlag() const final {
        return 0;
    }
    const char* getName() const final {
        return driverName ? driverName : "SDL_GPU";
    }
    std::unique_ptr<RenderBackend> createBackend(const IntPoint size) final {
        return std::make_unique<GPUBackend>(device, window, size);
    }
    ~SDLGPUContext() final {
        if (device) SDL_DestroyGPUDevice(device);
    }
private:
    const char* driverName;
    SDL_GPUDevice* device = nullptr;
    SDL_Window* window = nullptr;
};
