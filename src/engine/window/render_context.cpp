#include "render_context.hpp"
//
#include "opengl460_context.hpp"
#include "sdlgpu_context.hpp"

std::unique_ptr<RenderContext> createRenderContext(const GraphicsApi api) {
    switch (api) {
    case GraphicsApi::vulkan:     return std::make_unique<SDLGPUContext>("vulkan");
    case GraphicsApi::direct3d12: return std::make_unique<SDLGPUContext>("direct3d12");
    case GraphicsApi::opengl:     break;
    }
    return std::make_unique<OpenGL460Context>();
}
