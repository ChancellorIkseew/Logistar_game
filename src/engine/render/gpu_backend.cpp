#include "gpu_backend.hpp"
//
#include <algorithm>
#include <bit>
#include <cstring>
#include <fstream>
#include <stdexcept>
#include "engine/debug/logger.hpp"
#include "engine/math/math.hpp"

static debug::Logger logger("sdl_gpu");

static constexpr SDL_GPUTextureFormat TARGET_FORMAT = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
static constexpr uint32_t MIN_VERTEX_CAPACITY = 1u << 20; // 1 MiB

[[noreturn]] static void fail(const char* what) {
    throw std::runtime_error(std::string("SDL_GPU: ") + what + ": " + SDL_GetError());
}

// ---------------------------------------------------------------------------------------------
// Init / destroy
// ---------------------------------------------------------------------------------------------
GPUBackend::GPUBackend(SDL_GPUDevice* device, SDL_Window* window, const IntPoint size) :
    device(device), window(window), size(size), shaderFormats(SDL_GetGPUShaderFormats(device)) {
    // Index buffer for sprites is static: 6 indices per 4 vertices. 16 bit is enough (40000 vertices).
    static_assert(RenderGeometry::MAX_VERTICES <= 0x10000);
    std::vector<uint16_t> indices;
    indices.reserve(RenderGeometry::MAX_INDICES);
    for (uint16_t i = 0; i < RenderGeometry::MAX_SPRITES; ++i) {
        const uint16_t o = i * 4;
        indices.insert(indices.end(), { uint16_t(o + 0), uint16_t(o + 1), uint16_t(o + 2),
                                        uint16_t(o + 3), uint16_t(o + 0), uint16_t(o + 2) });
    }
    const Uint32 indexBytes = Uint32(indices.size() * sizeof(uint16_t));

    SDL_GPUBufferCreateInfo bufferInfo = {};
    bufferInfo.usage = SDL_GPU_BUFFERUSAGE_INDEX;
    bufferInfo.size = indexBytes;
    indexBuffer = SDL_CreateGPUBuffer(device, &bufferInfo);
    if (!indexBuffer) fail("index buffer");

    SDL_GPUTransferBufferCreateInfo transferInfo = {};
    transferInfo.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;
    transferInfo.size = indexBytes;
    SDL_GPUTransferBuffer* transfer = SDL_CreateGPUTransferBuffer(device, &transferInfo);
    if (!transfer) fail("transfer buffer");
    void* mapped = SDL_MapGPUTransferBuffer(device, transfer, false);
    if (!mapped) fail("map transfer buffer");
    std::memcpy(mapped, indices.data(), indexBytes);
    SDL_UnmapGPUTransferBuffer(device, transfer);

    SDL_GPUCommandBuffer* cmd = SDL_AcquireGPUCommandBuffer(device);
    SDL_GPUCopyPass* copy = SDL_BeginGPUCopyPass(cmd);
    SDL_GPUTransferBufferLocation src = { transfer, 0 };
    SDL_GPUBufferRegion dst = { indexBuffer, 0, indexBytes };
    SDL_UploadToGPUBuffer(copy, &src, &dst, false);
    SDL_EndGPUCopyPass(copy);
    SDL_SubmitGPUCommandBuffer(cmd);
    SDL_ReleaseGPUTransferBuffer(device, transfer);

    SDL_GPUSamplerCreateInfo samplerInfo = {};
    samplerInfo.min_filter = SDL_GPU_FILTER_LINEAR;
    samplerInfo.mag_filter = SDL_GPU_FILTER_LINEAR;
    samplerInfo.mipmap_mode = SDL_GPU_SAMPLERMIPMAPMODE_NEAREST;
    samplerInfo.address_mode_u = samplerInfo.address_mode_v = samplerInfo.address_mode_w = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
    lightmapSampler = SDL_CreateGPUSampler(device, &samplerInfo);
    if (!lightmapSampler) fail("lightmap sampler");

    createTargets(size);
    view[0] = view[5] = view[10] = view[15] = 1.f;
    logger.info("SDL_GPU device created, driver: {}", SDL_GetGPUDeviceDriver(device));
}

GPUBackend::~GPUBackend() {
    SDL_WaitForGPUIdle(device);
    destroyTargets();
    for (auto& [key, sampler] : samplerCache)
        SDL_ReleaseGPUSampler(device, sampler);
    if (lightmapSampler)  SDL_ReleaseGPUSampler(device, lightmapSampler);
    if (indexBuffer)      SDL_ReleaseGPUBuffer(device, indexBuffer);
    if (vertexBuffer)     SDL_ReleaseGPUBuffer(device, vertexBuffer);
    if (vertexTransfer)   SDL_ReleaseGPUTransferBuffer(device, vertexTransfer);
    // The window must be released before it is destroyed. Device is destroyed by the context.
    SDL_ReleaseWindowFromGPUDevice(device, window);
}

void GPUBackend::createTargets(const IntPoint newSize) {
    size = IntPoint(std::max(newSize.x, 1), std::max(newSize.y, 1));
    SDL_GPUTextureCreateInfo info = {};
    info.type = SDL_GPU_TEXTURETYPE_2D;
    info.format = TARGET_FORMAT;
    info.usage = SDL_GPU_TEXTUREUSAGE_COLOR_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER;
    info.width = Uint32(size.x);
    info.height = Uint32(size.y);
    info.layer_count_or_depth = 1;
    info.num_levels = 1;
    sceneTexture = SDL_CreateGPUTexture(device, &info);
    lightmapTexture = SDL_CreateGPUTexture(device, &info);
    if (!sceneTexture || !lightmapTexture) fail("render targets");
    // New textures have undefined content.
    clearTexture(sceneTexture);
    clearTexture(lightmapTexture);
}

void GPUBackend::destroyTargets() {
    if (sceneTexture)    SDL_ReleaseGPUTexture(device, sceneTexture);
    if (lightmapTexture) SDL_ReleaseGPUTexture(device, lightmapTexture);
    sceneTexture = lightmapTexture = nullptr;
}

void GPUBackend::clearTexture(SDL_GPUTexture* clearedTexture) {
    SDL_GPUCommandBuffer* cmd = SDL_AcquireGPUCommandBuffer(device);
    SDL_GPUColorTargetInfo color = {};
    color.texture = clearedTexture;
    color.clear_color = { 0.f, 0.f, 0.f, 1.f };
    color.load_op = SDL_GPU_LOADOP_CLEAR;
    color.store_op = SDL_GPU_STOREOP_STORE;
    SDL_GPURenderPass* pass = SDL_BeginGPURenderPass(cmd, &color, 1, nullptr);
    SDL_EndGPURenderPass(pass);
    SDL_SubmitGPUCommandBuffer(cmd);
}

void GPUBackend::resize(const IntPoint newSize) {
    if (newSize.x <= 0 || newSize.y <= 0 || newSize == size)
        return;
    destroyTargets(); // Release is deferred by SDL until GPU stops using the textures.
    createTargets(newSize);
}

// ---------------------------------------------------------------------------------------------
// Recording
// ---------------------------------------------------------------------------------------------
void GPUBackend::beginFrame() {
    commands.clear();
    frameVertices.clear();
    target = RenderTarget::screen;
}

void GPUBackend::setView(const float (&matrix)[16]) {
    std::memcpy(view, matrix, sizeof(view));
}

void GPUBackend::setScissor(const bool enabled, const IntPoint pos, const IntPoint scissorSize) {
    scissorOn = enabled;
    scissor = SDL_Rect{ pos.x, pos.y, scissorSize.x, scissorSize.y };
}

void GPUBackend::drawSprites(const Vertex* vertices, const size_t spriteCount) {
    if (!program || !texture || spriteCount == 0)
        return;
    DrawCommand command;
    command.target = target;
    command.program = program;
    command.texture = texture;
    std::memcpy(command.view, view, sizeof(view));
    command.scissor = scissor;
    command.scissorOn = scissorOn;
    command.firstVertex = uint32_t(frameVertices.size());
    command.spriteCount = uint32_t(spriteCount);
    commands.push_back(command);
    frameVertices.insert(frameVertices.end(), vertices, vertices + spriteCount * 4);
}

// ---------------------------------------------------------------------------------------------
// Frame execution
// ---------------------------------------------------------------------------------------------
void GPUBackend::uploadVertices(SDL_GPUCommandBuffer* cmd) {
    const Uint32 bytes = Uint32(frameVertices.size() * sizeof(Vertex));
    if (bytes > vertexCapacity) {
        if (vertexBuffer)   SDL_ReleaseGPUBuffer(device, vertexBuffer);
        if (vertexTransfer) SDL_ReleaseGPUTransferBuffer(device, vertexTransfer);
        vertexCapacity = std::max(MIN_VERTEX_CAPACITY, std::bit_ceil(bytes));

        SDL_GPUBufferCreateInfo bufferInfo = {};
        bufferInfo.usage = SDL_GPU_BUFFERUSAGE_VERTEX;
        bufferInfo.size = vertexCapacity;
        vertexBuffer = SDL_CreateGPUBuffer(device, &bufferInfo);
        SDL_GPUTransferBufferCreateInfo transferInfo = {};
        transferInfo.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;
        transferInfo.size = vertexCapacity;
        vertexTransfer = SDL_CreateGPUTransferBuffer(device, &transferInfo);
        if (!vertexBuffer || !vertexTransfer) fail("vertex buffers");
    }
    void* mapped = SDL_MapGPUTransferBuffer(device, vertexTransfer, true);
    if (!mapped) fail("map vertex transfer buffer");
    std::memcpy(mapped, frameVertices.data(), bytes);
    SDL_UnmapGPUTransferBuffer(device, vertexTransfer);

    SDL_GPUCopyPass* copy = SDL_BeginGPUCopyPass(cmd);
    SDL_GPUTransferBufferLocation src = { vertexTransfer, 0 };
    SDL_GPUBufferRegion dst = { vertexBuffer, 0, bytes };
    SDL_UploadToGPUBuffer(copy, &src, &dst, true);
    SDL_EndGPUCopyPass(copy);
}

void GPUBackend::drawRange(SDL_GPUCommandBuffer* cmd, SDL_GPURenderPass* pass,
    const size_t first, const size_t last, const RenderTarget passTarget)
{
    SDL_GPUBufferBinding vertexBinding = { vertexBuffer, 0 };
    SDL_BindGPUVertexBuffers(pass, 0, &vertexBinding, 1);
    SDL_GPUBufferBinding indexBinding = { indexBuffer, 0 };
    SDL_BindGPUIndexBuffer(pass, &indexBinding, SDL_GPU_INDEXELEMENTSIZE_16BIT);

    const SDL_Rect full = { 0, 0, size.x, size.y };
    SDL_GPUGraphicsPipeline* bound = nullptr;
    for (size_t i = first; i < last; ++i) {
        const DrawCommand& c = commands[i];
        SDL_Rect rect = full;
        if (c.scissorOn) {
            const int x0 = std::clamp(c.scissor.x, 0, size.x);
            const int y0 = std::clamp(c.scissor.y, 0, size.y);
            const int x1 = std::clamp(c.scissor.x + c.scissor.w, 0, size.x);
            const int y1 = std::clamp(c.scissor.y + c.scissor.h, 0, size.y);
            if (x1 <= x0 || y1 <= y0)
                continue; // Nothing is visible.
            rect = { x0, y0, x1 - x0, y1 - y0 };
        }
        if (c.program->pipeline != bound) {
            bound = c.program->pipeline;
            SDL_BindGPUGraphicsPipeline(pass, bound);
        }
        SDL_SetGPUScissor(pass, &rect);
        // Sampler slots: 0 = texture, 1 = lightmap. The lightmap can't be sampled while it is the render target.
        SDL_GPUTextureSamplerBinding samplers[2] = {
            { c.texture->texture, c.texture->sampler }, { lightmapTexture, lightmapSampler } };
        const Uint32 samplerCount = passTarget == RenderTarget::lightmap ? 0
            : std::min<uint32_t>(c.program->info.fragmentSamplers, 2);
        if (samplerCount > 0)
            SDL_BindGPUFragmentSamplers(pass, 0, samplers, samplerCount);
        SDL_PushGPUVertexUniformData(cmd, 0, c.view, sizeof(c.view));
        SDL_DrawGPUIndexedPrimitives(pass, c.spriteCount * 6, 1, 0, Sint32(c.firstVertex), 0);
    }
}

void GPUBackend::endFrame() {
    SDL_GPUCommandBuffer* cmd = SDL_AcquireGPUCommandBuffer(device);
    if (!cmd) {
        logger.error("Failed to acquire command buffer: {}", SDL_GetError());
        return;
    }
    SDL_GPUTexture* swapchain = nullptr;
    Uint32 swapchainW = 0, swapchainH = 0;
    if (!SDL_WaitAndAcquireGPUSwapchainTexture(cmd, window, &swapchain, &swapchainW, &swapchainH)) {
        logger.error("Failed to acquire swapchain texture: {}", SDL_GetError());
        SDL_CancelGPUCommandBuffer(cmd);
        return;
    }
    if (!swapchain) { // Window is minimized.
        SDL_SubmitGPUCommandBuffer(cmd);
        return;
    }

    if (!frameVertices.empty())
        uploadVertices(cmd);

    bool sceneCleared = false;
    size_t i = 0;
    while (i < commands.size()) {
        const RenderTarget passTarget = commands[i].target;
        size_t j = i;
        while (j < commands.size() && commands[j].target == passTarget)
            ++j;
        // Screen is cleared once per frame. Lightmap is cleared each time it becomes the target (same as in OpenGL).
        const bool isScreen = passTarget == RenderTarget::screen;
        SDL_GPUColorTargetInfo color = {};
        color.texture = isScreen ? sceneTexture : lightmapTexture;
        color.clear_color = { 0.f, 0.f, 0.f, 1.f };
        color.load_op = (isScreen && sceneCleared) ? SDL_GPU_LOADOP_LOAD : SDL_GPU_LOADOP_CLEAR;
        color.store_op = SDL_GPU_STOREOP_STORE;
        sceneCleared = sceneCleared || isScreen;
        SDL_GPURenderPass* pass = SDL_BeginGPURenderPass(cmd, &color, 1, nullptr);
        drawRange(cmd, pass, i, j, passTarget);
        SDL_EndGPURenderPass(pass);
        i = j;
    }
    if (!sceneCleared) { // Nothing was drawn on the screen: it still must be cleared.
        SDL_GPUColorTargetInfo color = {};
        color.texture = sceneTexture;
        color.clear_color = { 0.f, 0.f, 0.f, 1.f };
        color.load_op = SDL_GPU_LOADOP_CLEAR;
        color.store_op = SDL_GPU_STOREOP_STORE;
        SDL_EndGPURenderPass(SDL_BeginGPURenderPass(cmd, &color, 1, nullptr));
    }

    // Scene has window size, swapchain can differ (high DPI): blit scales it.
    SDL_GPUBlitInfo blit = {};
    blit.source.texture = sceneTexture;
    blit.source.w = Uint32(size.x);
    blit.source.h = Uint32(size.y);
    blit.destination.texture = swapchain;
    blit.destination.w = swapchainW;
    blit.destination.h = swapchainH;
    blit.load_op = SDL_GPU_LOADOP_DONT_CARE;
    blit.filter = SDL_GPU_FILTER_LINEAR;
    SDL_BlitGPUTexture(cmd, &blit);

    if (!SDL_SubmitGPUCommandBuffer(cmd))
        logger.error("Failed to submit command buffer: {}", SDL_GetError());
    commands.clear();
    frameVertices.clear();
}

Image GPUBackend::readPixels() {
    constexpr int CHANNELS = 4;
    const Uint32 bytes = Uint32(size.x) * Uint32(size.y) * CHANNELS;
    SDL_WaitForGPUIdle(device);

    SDL_GPUTransferBufferCreateInfo info = {};
    info.usage = SDL_GPU_TRANSFERBUFFERUSAGE_DOWNLOAD;
    info.size = bytes;
    SDL_GPUTransferBuffer* transfer = SDL_CreateGPUTransferBuffer(device, &info);
    if (!transfer) fail("screenshot transfer buffer");

    SDL_GPUCommandBuffer* cmd = SDL_AcquireGPUCommandBuffer(device);
    SDL_GPUCopyPass* copy = SDL_BeginGPUCopyPass(cmd);
    SDL_GPUTextureRegion src = {};
    src.texture = sceneTexture;
    src.w = Uint32(size.x);
    src.h = Uint32(size.y);
    src.d = 1;
    SDL_GPUTextureTransferInfo dst = {};
    dst.transfer_buffer = transfer;
    dst.pixels_per_row = Uint32(size.x);
    dst.rows_per_layer = Uint32(size.y);
    SDL_DownloadFromGPUTexture(copy, &src, &dst);
    SDL_EndGPUCopyPass(copy);
    SDL_GPUFence* fence = SDL_SubmitGPUCommandBufferAndAcquireFence(cmd);
    SDL_WaitForGPUFences(device, true, &fence, 1);
    SDL_ReleaseGPUFence(device, fence);

    std::vector<uint8_t> data(bytes);
    if (const void* mapped = SDL_MapGPUTransferBuffer(device, transfer, false)) {
        std::memcpy(data.data(), mapped, bytes);
        SDL_UnmapGPUTransferBuffer(device, transfer);
    }
    SDL_ReleaseGPUTransferBuffer(device, transfer);
    return Image(size.x, size.y, CHANNELS, std::move(data)); // Top row is first, no flip needed.
}

// ---------------------------------------------------------------------------------------------
// Textures
// ---------------------------------------------------------------------------------------------
static constexpr SDL_GPUFilter toMinFilter(const ScaleMode mode) noexcept {
    switch (mode) {
    case ScaleMode::nearest:
    case ScaleMode::nearest_hard_mip:
    case ScaleMode::nearest_smooth_mip: return SDL_GPU_FILTER_NEAREST;
    default:                            return SDL_GPU_FILTER_LINEAR;
    }
}

static constexpr SDL_GPUSamplerMipmapMode toMipMode(const ScaleMode mode) noexcept {
    switch (mode) {
    case ScaleMode::nearest_smooth_mip:
    case ScaleMode::linear_smooth_mip:
    case ScaleMode::anisotropic: return SDL_GPU_SAMPLERMIPMAPMODE_LINEAR;
    default:                     return SDL_GPU_SAMPLERMIPMAPMODE_NEAREST;
    }
}

static constexpr bool usesMipmaps(const ScaleMode mode) noexcept {
    return mode != ScaleMode::nearest && mode != ScaleMode::linear;
}

static constexpr SDL_GPUSamplerAddressMode toAddressMode(const WrapMode mode) noexcept {
    switch (mode) {
    case WrapMode::repeat:          return SDL_GPU_SAMPLERADDRESSMODE_REPEAT;
    case WrapMode::mirrored_repeat: return SDL_GPU_SAMPLERADDRESSMODE_MIRRORED_REPEAT;
    // SDL_GPU has no border color: clamp_to_border falls back to clamp_to_edge.
    default:                        return SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
    }
}

static constexpr uint32_t calcMipLevels(const int width, const int height) noexcept {
    const unsigned int maxDim = static_cast<unsigned int>(mh::max(width, height));
    return maxDim > 0 ? static_cast<uint32_t>(std::bit_width(maxDim)) : 1;
}

SDL_GPUSampler* GPUBackend::getSampler(const ScaleMode minFilter, const ScaleMode magFilter,
    const WrapMode wrapMode, const float maxAnisotropy)
{
    const bool anisotropic = (minFilter == ScaleMode::anisotropic || magFilter == ScaleMode::anisotropic)
        && maxAnisotropy > 1.f;
    const float aniso = anisotropic ? std::min(maxAnisotropy, 16.f) : 1.f;
    const SamplerKey key(minFilter, magFilter, wrapMode, aniso);
    if (const auto it = samplerCache.find(key); it != samplerCache.end())
        return it->second;

    SDL_GPUSamplerCreateInfo info = {};
    info.min_filter = toMinFilter(minFilter);
    info.mag_filter = (magFilter == ScaleMode::nearest || magFilter == ScaleMode::nearest_hard_mip
        || magFilter == ScaleMode::nearest_smooth_mip) ? SDL_GPU_FILTER_NEAREST : SDL_GPU_FILTER_LINEAR;
    info.mipmap_mode = toMipMode(minFilter);
    info.address_mode_u = info.address_mode_v = info.address_mode_w = toAddressMode(wrapMode);
    info.min_lod = 0.f;
    info.max_lod = usesMipmaps(minFilter) ? 1000.f : 0.f;
    info.enable_anisotropy = anisotropic;
    info.max_anisotropy = aniso;
    SDL_GPUSampler* sampler = SDL_CreateGPUSampler(device, &info);
    if (!sampler) fail("sampler");
    samplerCache.emplace(key, sampler);
    return sampler;
}

uintptr_t GPUBackend::createTexture(const Image& image, const ScaleMode minFilter,
    const ScaleMode magFilter, const WrapMode wrapMode, const float maxAnisotropy)
{
    // SDL_GPU has no 3 channel format: RGB is expanded to RGBA.
    SDL_GPUTextureFormat format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
    int channels = 4;
    switch (image.channels) {
    case 1: format = SDL_GPU_TEXTUREFORMAT_R8_UNORM;   channels = 1; break;
    case 2: format = SDL_GPU_TEXTUREFORMAT_R8G8_UNORM; channels = 2; break;
    default: break;
    }
    const size_t pixelCount = size_t(image.width) * size_t(image.height);
    std::vector<uint8_t> expanded;
    const uint8_t* pixels = image.data.data();
    if (image.channels == 3) {
        expanded.resize(pixelCount * 4);
        for (size_t p = 0; p < pixelCount; ++p) {
            expanded[p * 4 + 0] = image.data[p * 3 + 0];
            expanded[p * 4 + 1] = image.data[p * 3 + 1];
            expanded[p * 4 + 2] = image.data[p * 3 + 2];
            expanded[p * 4 + 3] = 0xFF;
        }
        pixels = expanded.data();
    }
    const Uint32 bytes = Uint32(pixelCount * channels);
    const bool hasMipmaps = usesMipmaps(minFilter);

    SDL_GPUTextureCreateInfo info = {};
    info.type = SDL_GPU_TEXTURETYPE_2D;
    info.format = format;
    info.usage = SDL_GPU_TEXTUREUSAGE_SAMPLER | (hasMipmaps ? SDL_GPU_TEXTUREUSAGE_COLOR_TARGET : 0);
    info.width = Uint32(image.width);
    info.height = Uint32(image.height);
    info.layer_count_or_depth = 1;
    info.num_levels = hasMipmaps ? calcMipLevels(image.width, image.height) : 1;
    SDL_GPUTexture* gpuTexture = SDL_CreateGPUTexture(device, &info);
    if (!gpuTexture) fail("texture");

    SDL_GPUTransferBufferCreateInfo transferInfo = {};
    transferInfo.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;
    transferInfo.size = bytes;
    SDL_GPUTransferBuffer* transfer = SDL_CreateGPUTransferBuffer(device, &transferInfo);
    if (!transfer) fail("texture transfer buffer");
    void* mapped = SDL_MapGPUTransferBuffer(device, transfer, false);
    if (!mapped) fail("map texture transfer buffer");
    std::memcpy(mapped, pixels, bytes);
    SDL_UnmapGPUTransferBuffer(device, transfer);

    SDL_GPUCommandBuffer* cmd = SDL_AcquireGPUCommandBuffer(device);
    SDL_GPUCopyPass* copy = SDL_BeginGPUCopyPass(cmd);
    SDL_GPUTextureTransferInfo src = {};
    src.transfer_buffer = transfer;
    src.pixels_per_row = Uint32(image.width);
    src.rows_per_layer = Uint32(image.height);
    SDL_GPUTextureRegion dst = {};
    dst.texture = gpuTexture;
    dst.w = Uint32(image.width);
    dst.h = Uint32(image.height);
    dst.d = 1;
    SDL_UploadToGPUTexture(copy, &src, &dst, false);
    SDL_EndGPUCopyPass(copy);
    if (hasMipmaps)
        SDL_GenerateMipmapsForGPUTexture(cmd, gpuTexture);
    SDL_SubmitGPUCommandBuffer(cmd);
    SDL_ReleaseGPUTransferBuffer(device, transfer);

    Texture* result = new Texture{ gpuTexture, getSampler(minFilter, magFilter, wrapMode, maxAnisotropy) };
    return reinterpret_cast<uintptr_t>(result);
}

void GPUBackend::destroyTexture(const uintptr_t handle) {
    Texture* result = reinterpret_cast<Texture*>(handle);
    SDL_ReleaseGPUTexture(device, result->texture);
    delete result;
}

// ---------------------------------------------------------------------------------------------
// Shaders
// ---------------------------------------------------------------------------------------------
SDL_GPUShader* GPUBackend::loadShader(const std::filesystem::path& glslPath,
    const SDL_GPUShaderStage stage, const uint32_t samplers)
{
    SDL_GPUShaderFormat format;
    const char* folder;
    const char* extension;
    if (shaderFormats & SDL_GPU_SHADERFORMAT_SPIRV) {
        format = SDL_GPU_SHADERFORMAT_SPIRV; folder = "spirv"; extension = ".spv";
    }
    else if (shaderFormats & SDL_GPU_SHADERFORMAT_DXIL) {
        format = SDL_GPU_SHADERFORMAT_DXIL; folder = "dxil"; extension = ".dxil";
    }
    else {
        throw std::runtime_error("SDL_GPU: device supports neither SPIR-V nor DXIL shaders.");
    }
    const std::filesystem::path path = glslPath.parent_path() / "gpu" / folder / (glslPath.stem().string() + extension);
    std::ifstream file(path, std::ios::binary | std::ios::ate);
    if (!file)
        throw std::runtime_error("SDL_GPU: shader not found: '" + path.string() + "'. Run scripts/compile_shaders.ps1.");
    std::vector<uint8_t> code(size_t(file.tellg()));
    file.seekg(0);
    file.read(reinterpret_cast<char*>(code.data()), std::streamsize(code.size()));

    SDL_GPUShaderCreateInfo info = {};
    info.code = code.data();
    info.code_size = code.size();
    info.entrypoint = "main";
    info.format = format;
    info.stage = stage;
    info.num_samplers = samplers;
    info.num_uniform_buffers = stage == SDL_GPU_SHADERSTAGE_VERTEX ? 1 : 0; // Vertex: camera view matrix.
    SDL_GPUShader* shader = SDL_CreateGPUShader(device, &info);
    if (!shader)
        throw std::runtime_error("SDL_GPU: failed to create shader '" + path.string() + "': " + SDL_GetError());
    return shader;
}

static constexpr SDL_GPUBlendFactor toBlend(const BlendFactor factor) noexcept {
    switch (factor) {
    case BlendFactor::zero:                return SDL_GPU_BLENDFACTOR_ZERO;
    case BlendFactor::one:                 return SDL_GPU_BLENDFACTOR_ONE;
    case BlendFactor::src_alpha:           return SDL_GPU_BLENDFACTOR_SRC_ALPHA;
    case BlendFactor::one_minus_src_alpha: return SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA;
    }
    return SDL_GPU_BLENDFACTOR_ONE;
}

uintptr_t GPUBackend::createProgram(const std::filesystem::path& vertexPath,
    const std::filesystem::path& fragmentPath, const Pipeline& pipeline)
{
    SDL_GPUShader* vertexShader = loadShader(vertexPath, SDL_GPU_SHADERSTAGE_VERTEX, 0);
    SDL_GPUShader* fragmentShader = nullptr;
    try {
        fragmentShader = loadShader(fragmentPath, SDL_GPU_SHADERSTAGE_FRAGMENT, pipeline.fragmentSamplers);
    }
    catch (...) {
        SDL_ReleaseGPUShader(device, vertexShader);
        throw;
    }

    SDL_GPUVertexBufferDescription bufferDescription = {};
    bufferDescription.slot = 0;
    bufferDescription.pitch = sizeof(Vertex);
    bufferDescription.input_rate = SDL_GPU_VERTEXINPUTRATE_VERTEX;

    // Locations match shaders: 0 position, 1 texcoord, 2 color (BGRA bytes, swizzled in shader), 3 local texcoord.
    SDL_GPUVertexAttribute attributes[4] = {};
    attributes[0] = { 0, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2,     Uint32(offsetof(Vertex, x)) };
    attributes[1] = { 1, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2,     Uint32(offsetof(Vertex, u)) };
    attributes[2] = { 2, 0, SDL_GPU_VERTEXELEMENTFORMAT_UBYTE4_NORM, Uint32(offsetof(Vertex, color)) };
    attributes[3] = { 3, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2,     Uint32(offsetof(Vertex, tx)) };

    SDL_GPUColorTargetDescription colorTarget = {};
    colorTarget.format = TARGET_FORMAT;
    colorTarget.blend_state.enable_blend = true;
    colorTarget.blend_state.src_color_blendfactor = toBlend(pipeline.srcBlend);
    colorTarget.blend_state.dst_color_blendfactor = toBlend(pipeline.dstBlend);
    colorTarget.blend_state.color_blend_op = SDL_GPU_BLENDOP_ADD;
    colorTarget.blend_state.src_alpha_blendfactor = toBlend(pipeline.srcBlend);
    colorTarget.blend_state.dst_alpha_blendfactor = toBlend(pipeline.dstBlend);
    colorTarget.blend_state.alpha_blend_op = SDL_GPU_BLENDOP_ADD;

    SDL_GPUGraphicsPipelineCreateInfo info = {};
    info.vertex_shader = vertexShader;
    info.fragment_shader = fragmentShader;
    info.vertex_input_state.vertex_buffer_descriptions = &bufferDescription;
    info.vertex_input_state.num_vertex_buffers = 1;
    info.vertex_input_state.vertex_attributes = attributes;
    info.vertex_input_state.num_vertex_attributes = 4;
    info.primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;
    info.rasterizer_state.fill_mode = SDL_GPU_FILLMODE_FILL;
    info.rasterizer_state.cull_mode = SDL_GPU_CULLMODE_NONE;
    info.rasterizer_state.front_face = SDL_GPU_FRONTFACE_COUNTER_CLOCKWISE;
    info.multisample_state.sample_count = SDL_GPU_SAMPLECOUNT_1;
    info.target_info.color_target_descriptions = &colorTarget;
    info.target_info.num_color_targets = 1;

    SDL_GPUGraphicsPipeline* gpuPipeline = SDL_CreateGPUGraphicsPipeline(device, &info);
    SDL_ReleaseGPUShader(device, vertexShader);
    SDL_ReleaseGPUShader(device, fragmentShader);
    if (!gpuPipeline) fail("graphics pipeline");
    return reinterpret_cast<uintptr_t>(new Program{ gpuPipeline, pipeline });
}

void GPUBackend::destroyProgram(const uintptr_t handle) {
    Program* result = reinterpret_cast<Program*>(handle);
    SDL_ReleaseGPUGraphicsPipeline(device, result->pipeline);
    delete result;
}
