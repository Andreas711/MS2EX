#include "card.h"

#include <algorithm>
#include <cstring>

namespace mslug2::platform {

namespace {

#include "card_shaders.inc"

constexpr std::uint32_t kLines = static_cast<std::uint32_t>(video::kScreenHeight);
constexpr float kLight = 1.6F;

}  // namespace

std::unique_ptr<Card> Card::open(SDL_Window* window, const char* driver) {
    std::array<const char*, 2> drivers{driver, nullptr};
    std::size_t count = 1U;
#ifdef SDL_PLATFORM_WINDOWS
    if (driver == nullptr && SDL_GetHint(SDL_HINT_GPU_DRIVER) == nullptr) {
        drivers = {"direct3d12", "vulkan"};
        count = 2U;
    }
#endif
    std::string error;      // the first: what is cleaned up and the next try would hide it
    for (std::size_t i = 0U; i < count; ++i) {
        std::unique_ptr<Card> card(new Card);
        if (card->make(window, drivers[i])) return card;
        if (error.empty()) error = SDL_GetError();
    }
    SDL_SetError("%s", error.c_str());
    return nullptr;
}

bool Card::make(SDL_Window* window, const char* driver) {
    device_ = SDL_CreateGPUDevice(SDL_GPU_SHADERFORMAT_DXIL | SDL_GPU_SHADERFORMAT_SPIRV, false, driver);
    if (device_ == nullptr) return false;
    if (window != nullptr) {
        if (!SDL_ClaimWindowForGPUDevice(device_, window)) return false;
        window_ = window;
        claimed_ = true;
        (void)SDL_SetGPUAllowedFramesInFlight(device_, 1U);     // no picture waits behind another one
        if (!wait_for_screen(false)) return false;
    }
    auto* const strip = shader(SDL_GPU_SHADERSTAGE_VERTEX, kVertexStripDxil, kVertexStripSpirv, 0U, 1U, 1U);
    auto* const whole = shader(SDL_GPU_SHADERSTAGE_VERTEX, kVertexWholeDxil, kVertexWholeSpirv, 0U, 0U, 0U);
    const auto with = [&](SDL_GPUShader* vertex, SDL_GPUShader* fragment) {
        auto* const made = pipeline(vertex, fragment, kFormat, false);
        SDL_ReleaseGPUShader(device_, fragment);
        return made;
    };
    strips_pipeline_ = with(strip, shader(SDL_GPU_SHADERSTAGE_FRAGMENT, kFragmentStripDxil, kFragmentStripSpirv, 0U, 1U, 1U));
    front_pipeline_ = with(whole, shader(SDL_GPU_SHADERSTAGE_FRAGMENT, kFragmentFrontDxil, kFragmentFrontSpirv, 0U, 1U, 1U));
    light_pipeline_ = with(whole, shader(SDL_GPU_SHADERSTAGE_FRAGMENT, kFragmentLightDxil, kFragmentLightSpirv, 1U, 0U, 1U));
    SDL_ReleaseGPUShader(device_, strip);
    SDL_ReleaseGPUShader(device_, whole);
    if (strips_pipeline_ == nullptr || front_pipeline_ == nullptr || light_pipeline_ == nullptr) return false;
    if (!(window_ != nullptr ? make_finish(in_window_, SDL_GetGPUSwapchainTextureFormat(device_, window_)) : make_finish(in_test_, kFormat))) return false;
    SDL_GPUSamplerCreateInfo sampler{};
    sampler.address_mode_u = sampler.address_mode_v = sampler.address_mode_w = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
    sampler.min_filter = sampler.mag_filter = SDL_GPU_FILTER_NEAREST;
    nearest_ = SDL_CreateGPUSampler(device_, &sampler);
    sampler.min_filter = sampler.mag_filter = SDL_GPU_FILTER_LINEAR;
    linear_ = SDL_CreateGPUSampler(device_, &sampler);
    return nearest_ != nullptr && linear_ != nullptr;
}

Card::~Card() {
    if (device_ == nullptr) return;
    (void)SDL_WaitForGPUIdle(device_);
    for (auto* const pipeline : {strips_pipeline_, front_pipeline_, light_pipeline_, in_window_.plain, in_window_.look, in_window_.overlay, in_test_.plain, in_test_.look, in_test_.overlay})
        if (pipeline != nullptr) SDL_ReleaseGPUGraphicsPipeline(device_, pipeline);
    for (auto* const sampler : {nearest_, linear_})
        if (sampler != nullptr) SDL_ReleaseGPUSampler(device_, sampler);
    for (const auto& buffer : {strips_, front_, overlay_pixels_}) {
        if (buffer.buffer != nullptr) SDL_ReleaseGPUBuffer(device_, buffer.buffer);
        if (buffer.transfer != nullptr) SDL_ReleaseGPUTransferBuffer(device_, buffer.transfer);
    }
    for (const auto& texture : {scene_, letters_, fire_, dark_, overlay_, test_, close_[0], close_[1], middle_[0], middle_[1], far_[0], far_[1]})
        if (texture.texture != nullptr) SDL_ReleaseGPUTexture(device_, texture.texture);
    if (claimed_) SDL_ReleaseWindowFromGPUDevice(device_, window_);
    SDL_DestroyGPUDevice(device_);
}

SDL_GPUShader* Card::shader(SDL_GPUShaderStage stage, std::span<const std::uint32_t> dxil, std::span<const std::uint32_t> spirv, unsigned textures, unsigned buffers, unsigned constants) const {
    const bool direct3d = (SDL_GetGPUShaderFormats(device_) & SDL_GPU_SHADERFORMAT_DXIL) != 0U;
    const auto code = direct3d ? dxil : spirv;
    SDL_GPUShaderCreateInfo info{};
    info.code = reinterpret_cast<const Uint8*>(code.data());
    info.code_size = code.size_bytes();
    info.entrypoint = "main";
    info.format = direct3d ? SDL_GPU_SHADERFORMAT_DXIL : SDL_GPU_SHADERFORMAT_SPIRV;
    info.stage = stage;
    info.num_samplers = textures;
    info.num_storage_buffers = buffers;
    info.num_uniform_buffers = constants;
    return SDL_CreateGPUShader(device_, &info);
}

SDL_GPUGraphicsPipeline* Card::pipeline(SDL_GPUShader* vertex, SDL_GPUShader* fragment, SDL_GPUTextureFormat format, bool blends) const {
    if (vertex == nullptr || fragment == nullptr) return nullptr;
    SDL_GPUColorTargetDescription target{};
    target.format = format;
    if (blends) {
        target.blend_state.enable_blend = true;
        target.blend_state.src_color_blendfactor = target.blend_state.src_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE;
        target.blend_state.dst_color_blendfactor = target.blend_state.dst_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA;
        target.blend_state.color_blend_op = target.blend_state.alpha_blend_op = SDL_GPU_BLENDOP_ADD;
    }
    SDL_GPUGraphicsPipelineCreateInfo info{};
    info.vertex_shader = vertex;
    info.fragment_shader = fragment;
    info.primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;
    info.target_info.color_target_descriptions = &target;
    info.target_info.num_color_targets = 1U;
    return SDL_CreateGPUGraphicsPipeline(device_, &info);
}

bool Card::make_finish(Finish& finish, SDL_GPUTextureFormat format) const {
    finish.format = format;
    auto* const whole = shader(SDL_GPU_SHADERSTAGE_VERTEX, kVertexWholeDxil, kVertexWholeSpirv, 0U, 0U, 0U);
    auto* const plain = shader(SDL_GPU_SHADERSTAGE_FRAGMENT, kFragmentPlainDxil, kFragmentPlainSpirv, 1U, 0U, 0U);
    auto* const look = shader(SDL_GPU_SHADERSTAGE_FRAGMENT, kFragmentLookDxil, kFragmentLookSpirv, 5U, 0U, 1U);
    finish.plain = pipeline(whole, plain, format, false);
    finish.look = pipeline(whole, look, format, false);
    finish.overlay = pipeline(whole, plain, format, true);
    for (auto* const shader : {whole, plain, look}) SDL_ReleaseGPUShader(device_, shader);
    return finish.plain != nullptr && finish.look != nullptr && finish.overlay != nullptr;
}

bool Card::fit(Texture& texture, std::uint32_t width, std::uint32_t height, SDL_GPUTextureFormat format, bool target) const {
    if (texture.texture != nullptr && texture.width == width && texture.height == height) return true;
    if (texture.texture != nullptr) SDL_ReleaseGPUTexture(device_, texture.texture);
    SDL_GPUTextureCreateInfo info{};
    info.format = format;
    info.usage = SDL_GPU_TEXTUREUSAGE_SAMPLER | (target ? SDL_GPU_TEXTUREUSAGE_COLOR_TARGET : 0U);
    info.width = width;
    info.height = height;
    info.layer_count_or_depth = 1U;
    info.num_levels = 1U;
    texture = {SDL_CreateGPUTexture(device_, &info), width, height};
    return texture.texture != nullptr;
}

bool Card::put(SDL_GPUCopyPass* pass, Buffer& to, const void* from, std::size_t bytes) const {
    const auto size = static_cast<std::uint32_t>(bytes);
    if (size > to.size) {
        if (to.buffer != nullptr) SDL_ReleaseGPUBuffer(device_, to.buffer);
        if (to.transfer != nullptr) SDL_ReleaseGPUTransferBuffer(device_, to.transfer);
        to.size = std::max(size + size / 2U, 1U << 20U);
        SDL_GPUBufferCreateInfo buffer{};
        buffer.usage = SDL_GPU_BUFFERUSAGE_GRAPHICS_STORAGE_READ;
        buffer.size = to.size;
        to.buffer = SDL_CreateGPUBuffer(device_, &buffer);
        SDL_GPUTransferBufferCreateInfo transfer{};
        transfer.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;
        transfer.size = to.size;
        to.transfer = SDL_CreateGPUTransferBuffer(device_, &transfer);
        if (to.buffer == nullptr || to.transfer == nullptr) {
            to.size = 0U;
            return false;
        }
    }
    void* const place = SDL_MapGPUTransferBuffer(device_, to.transfer, true);
    if (place == nullptr) return false;
    std::memcpy(place, from, bytes);
    SDL_UnmapGPUTransferBuffer(device_, to.transfer);
    const SDL_GPUTransferBufferLocation source{to.transfer, 0U};
    const SDL_GPUBufferRegion region{to.buffer, 0U, size};
    SDL_UploadToGPUBuffer(pass, &source, &region, true);
    return true;
}

bool Card::put(SDL_GPUCommandBuffer* commands, const video::Scene& scene) {
    auto* const pass = SDL_BeginGPUCopyPass(commands);
    const bool good = put(pass, strips_, scene.strips.data(), scene.strips.size() * sizeof(video::Scene::Strip)) && put(pass, front_, scene.front.data(), scene.front.size() * sizeof(std::uint32_t));
    SDL_EndGPUCopyPass(pass);
    return good;
}

bool Card::put(SDL_GPUCommandBuffer* commands, const SDL_Surface& surface) {
    const auto width = static_cast<std::uint32_t>(surface.w), height = static_cast<std::uint32_t>(surface.h);
    if (!fit(overlay_, width, height, SDL_GPU_TEXTUREFORMAT_B8G8R8A8_UNORM, false)) return false;
    const auto size = width * height * 4U;
    if (overlay_pixels_.size != size) {
        if (overlay_pixels_.transfer != nullptr) SDL_ReleaseGPUTransferBuffer(device_, overlay_pixels_.transfer);
        SDL_GPUTransferBufferCreateInfo transfer{};
        transfer.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;
        transfer.size = size;
        overlay_pixels_ = {nullptr, SDL_CreateGPUTransferBuffer(device_, &transfer), size};
    }
    auto* const place = overlay_pixels_.transfer != nullptr ? static_cast<std::uint8_t*>(SDL_MapGPUTransferBuffer(device_, overlay_pixels_.transfer, true)) : nullptr;
    if (place == nullptr) {
        overlay_pixels_.size = 0U;
        return false;
    }
    for (std::uint32_t y = 0U; y < height; ++y) std::memcpy(place + std::size_t{y} * width * 4U, static_cast<const std::uint8_t*>(surface.pixels) + static_cast<std::size_t>(surface.pitch) * y, std::size_t{width} * 4U);
    SDL_UnmapGPUTransferBuffer(device_, overlay_pixels_.transfer);
    auto* const pass = SDL_BeginGPUCopyPass(commands);
    const SDL_GPUTextureTransferInfo source{overlay_pixels_.transfer, 0U, width, height};
    SDL_GPUTextureRegion region{};
    region.texture = overlay_.texture;
    region.w = width;
    region.h = height;
    region.d = 1U;
    SDL_UploadToGPUTexture(pass, &source, &region, true);
    SDL_EndGPUCopyPass(pass);
    return true;
}

void Card::draw_front(SDL_GPUCommandBuffer* commands, SDL_GPURenderPass* pass, const video::Scene& scene) const {
    const std::array<float, 8> constants{static_cast<float>(scene.width), static_cast<float>(video::kScreenHeight * scene.scale), static_cast<float>(scene.front_left), static_cast<float>(scene.front_columns), static_cast<float>(scene.scale)};
    SDL_BindGPUGraphicsPipeline(pass, front_pipeline_);
    SDL_BindGPUFragmentStorageBuffers(pass, 0U, &front_.buffer, 1U);
    SDL_PushGPUFragmentUniformData(commands, 0U, constants.data(), sizeof constants);
    SDL_DrawGPUPrimitives(pass, 3U, 1U, 0U, 0U);
}

void Card::draw_strips(SDL_GPUCommandBuffer* commands, const Texture& to, const video::Scene& scene, bool only_actors, bool with_front) const {
    SDL_GPUColorTargetInfo target{};
    target.texture = to.texture;
    target.clear_color = {0.0F, 0.0F, 0.0F, 1.0F};
    target.load_op = SDL_GPU_LOADOP_CLEAR;
    target.store_op = SDL_GPU_STOREOP_STORE;
    target.cycle = true;
    auto* const pass = SDL_BeginGPURenderPass(commands, &target, 1U, nullptr);
    const std::array<float, 4> size{static_cast<float>(scene.width), static_cast<float>(video::kScreenHeight * scene.scale), static_cast<float>(scene.scale)};
    const std::array<float, 8> which{only_actors ? 1.0F : 0.0F};
    SDL_BindGPUGraphicsPipeline(pass, strips_pipeline_);
    SDL_BindGPUVertexStorageBuffers(pass, 0U, &strips_.buffer, 1U);
    SDL_BindGPUFragmentStorageBuffers(pass, 0U, &strips_.buffer, 1U);
    SDL_PushGPUVertexUniformData(commands, 0U, size.data(), sizeof size);
    SDL_PushGPUFragmentUniformData(commands, 0U, which.data(), sizeof which);
    SDL_DrawGPUPrimitives(pass, 6U, static_cast<std::uint32_t>(scene.strips.size()), 0U, 0U);
    if (with_front) draw_front(commands, pass, scene);
    SDL_EndGPURenderPass(pass);
}

void Card::draw_whole(SDL_GPUCommandBuffer* commands, SDL_GPUTexture* to, SDL_GPUGraphicsPipeline* with, std::span<SDL_GPUTexture* const> from, SDL_GPUSampler* sampler, std::span<const float> constants, const SDL_GPUViewport* where) const {
    SDL_GPUColorTargetInfo target{};
    target.texture = to;
    target.clear_color = {0.0F, 0.0F, 0.0F, 1.0F};
    target.load_op = SDL_GPU_LOADOP_CLEAR;
    target.store_op = SDL_GPU_STOREOP_STORE;
    auto* const pass = SDL_BeginGPURenderPass(commands, &target, 1U, nullptr);
    if (where != nullptr) SDL_SetGPUViewport(pass, where);
    std::array<SDL_GPUTextureSamplerBinding, 5> bindings{};
    for (std::size_t i = 0U; i < from.size(); ++i) bindings[i] = {from[i], sampler};
    SDL_BindGPUGraphicsPipeline(pass, with);
    SDL_BindGPUFragmentSamplers(pass, 0U, bindings.data(), static_cast<std::uint32_t>(from.size()));
    if (!constants.empty()) SDL_PushGPUFragmentUniformData(commands, 0U, constants.data(), static_cast<std::uint32_t>(constants.size_bytes()));
    SDL_DrawGPUPrimitives(pass, 3U, 1U, 0U, 0U);
    SDL_EndGPURenderPass(pass);
}

bool Card::draw(SDL_GPUCommandBuffer* commands, const video::Scene& scene, Look look, Area area, Overlay overlay, const Finish& finish, SDL_GPUTexture* to) {
    const auto width = static_cast<std::uint32_t>(scene.width), height = kLines * static_cast<std::uint32_t>(scene.scale);
    const auto columns = std::max(width / static_cast<std::uint32_t>(scene.scale), 8U);
    if (!put(commands, scene) || !fit(scene_, width, height)) return false;
    if (overlay.picture != nullptr && (overlay.changed || overlay_.width != static_cast<std::uint32_t>(overlay.picture->w) || overlay_.height != static_cast<std::uint32_t>(overlay.picture->h)) && !put(commands, *overlay.picture)) return false;
    draw_strips(commands, scene_, scene, false, !look.light);
    if (look.light) {
        if (!fit(letters_, width, height) || !fit(fire_, columns, kLines)) return false;
        for (auto& half : close_) if (!fit(half, columns / 2U, kLines / 2U)) return false;
        for (auto& quarter : middle_) if (!fit(quarter, columns / 4U, kLines / 4U)) return false;
        for (auto& eighth : far_) if (!fit(eighth, columns / 8U, kLines / 8U)) return false;
        // The text is apart: nothing shines through it.
        SDL_GPUColorTargetInfo target{};
        target.texture = letters_.texture;
        target.load_op = SDL_GPU_LOADOP_CLEAR;
        target.store_op = SDL_GPU_STOREOP_STORE;
        target.cycle = true;
        auto* const pass = SDL_BeginGPURenderPass(commands, &target, 1U, nullptr);
        draw_front(commands, pass, scene);
        SDL_EndGPURenderPass(pass);
        draw_strips(commands, fire_, scene, true, false);
        const auto blur = [&](const Texture& into, const Texture& from, float x, float y, bool first) {
            const std::array<float, 4> constants{x, y, first ? 1.0F : 0.0F, 0.0F};
            draw_whole(commands, into.texture, light_pipeline_, std::array{from.texture}, linear_, constants, nullptr);
        };
        blur(close_[1], fire_, 1.0F / static_cast<float>(fire_.width), 0.0F, true);
        blur(close_[0], close_[1], 0.0F, 1.0F / static_cast<float>(close_[1].height), false);
        blur(middle_[1], close_[0], 1.0F / static_cast<float>(middle_[1].width), 0.0F, false);
        blur(middle_[0], middle_[1], 0.0F, 1.0F / static_cast<float>(middle_[1].height), false);
        blur(far_[1], middle_[0], 1.0F / static_cast<float>(far_[1].width), 0.0F, false);
        blur(far_[0], far_[1], 0.0F, 1.0F / static_cast<float>(far_[1].height), false);
    }
    const SDL_GPUViewport where{area.x, area.y, area.width, area.height, 0.0F, 1.0F};
    if (look.light || look.tube) {
        if (!look.light) {      // nothing in their places
            if (!fit(dark_, 4U, 4U)) return false;
            SDL_GPUColorTargetInfo target{};
            target.texture = dark_.texture;
            target.load_op = SDL_GPU_LOADOP_CLEAR;
            target.store_op = SDL_GPU_STOREOP_STORE;
            SDL_EndGPURenderPass(SDL_BeginGPURenderPass(commands, &target, 1U, nullptr));
        }
        const std::array<float, 4> constants{static_cast<float>(scene.width) / static_cast<float>(scene.scale), static_cast<float>(kLines), look.light ? kLight : 0.0F, look.tube ? 1.0F : 0.0F};
        const std::array from = look.light ? std::array{scene_.texture, letters_.texture, close_[0].texture, middle_[0].texture, far_[0].texture} : std::array{scene_.texture, dark_.texture, dark_.texture, dark_.texture, dark_.texture};
        draw_whole(commands, to, finish.look, from, linear_, constants, &where);
    } else {
        draw_whole(commands, to, finish.plain, std::array{scene_.texture}, area.soft ? linear_ : nearest_, {}, &where);
    }
    if (overlay.picture != nullptr) {
        SDL_GPUColorTargetInfo target{};
        target.texture = to;
        target.load_op = SDL_GPU_LOADOP_LOAD;
        target.store_op = SDL_GPU_STOREOP_STORE;
        auto* const pass = SDL_BeginGPURenderPass(commands, &target, 1U, nullptr);
        const SDL_GPUTextureSamplerBinding binding{overlay_.texture, nearest_};
        SDL_BindGPUGraphicsPipeline(pass, finish.overlay);
        SDL_BindGPUFragmentSamplers(pass, 0U, &binding, 1U);
        SDL_DrawGPUPrimitives(pass, 3U, 1U, 0U, 0U);
        SDL_EndGPURenderPass(pass);
    }
    return true;
}

bool Card::wait_for_screen(bool wait) {
    auto mode = SDL_GPU_PRESENTMODE_VSYNC;      // every card has it
    if (!wait) {
        if (SDL_WindowSupportsGPUPresentMode(device_, window_, SDL_GPU_PRESENTMODE_IMMEDIATE)) mode = SDL_GPU_PRESENTMODE_IMMEDIATE;
        else if (SDL_WindowSupportsGPUPresentMode(device_, window_, SDL_GPU_PRESENTMODE_MAILBOX)) mode = SDL_GPU_PRESENTMODE_MAILBOX;
    }
    waits_ = wait;
    return SDL_SetGPUSwapchainParameters(device_, window_, SDL_GPU_SWAPCHAINCOMPOSITION_SDR, mode);
}

bool Card::show(const video::Scene& scene, Look look, Area area, Overlay overlay) {
    auto* const commands = SDL_AcquireGPUCommandBuffer(device_);
    if (commands == nullptr) return false;
    SDL_GPUTexture* picture = nullptr;
    std::uint32_t width = 0U, height = 0U;
    if (!SDL_WaitAndAcquireGPUSwapchainTexture(commands, window_, &picture, &width, &height)) {
        (void)SDL_CancelGPUCommandBuffer(commands);
        return false;
    }
    const bool good = picture == nullptr || draw(commands, scene, look, area, overlay, in_window_, picture);
    if (!SDL_SubmitGPUCommandBuffer(commands) || !good) return false;
    if (kept_ != nullptr) {
        kept_->width = static_cast<int>(width);
        kept_->height = static_cast<int>(height);
        overlay.changed = true;
        if (picture == nullptr || !read_window(scene, look, area, overlay, kept_->width, kept_->height, kept_->pixels)) return false;
    }
    if (picture == nullptr) SDL_Delay(2U);      // the window is minimized: nothing else would wait
    else if (waits_) return SDL_WaitForGPUSwapchain(device_, window_);
    return true;
}

bool Card::read(SDL_GPUCommandBuffer* commands, const Texture& from, std::vector<std::uint32_t>& out) const {
    SDL_GPUTransferBufferCreateInfo info{};
    info.usage = SDL_GPU_TRANSFERBUFFERUSAGE_DOWNLOAD;
    info.size = from.width * from.height * 4U;
    auto* const transfer = SDL_CreateGPUTransferBuffer(device_, &info);
    if (transfer == nullptr) {
        (void)SDL_SubmitGPUCommandBuffer(commands);
        return false;
    }
    auto* const pass = SDL_BeginGPUCopyPass(commands);
    SDL_GPUTextureRegion region{};
    region.texture = from.texture;
    region.w = from.width;
    region.h = from.height;
    region.d = 1U;
    const SDL_GPUTextureTransferInfo to{transfer, 0U, from.width, from.height};
    SDL_DownloadFromGPUTexture(pass, &region, &to);
    SDL_EndGPUCopyPass(pass);
    auto* const fence = SDL_SubmitGPUCommandBufferAndAcquireFence(commands);
    bool good = fence != nullptr && SDL_WaitForGPUFences(device_, true, &fence, 1U);
    if (fence != nullptr) SDL_ReleaseGPUFence(device_, fence);
    if (const auto* const pixels = good ? static_cast<const std::uint32_t*>(SDL_MapGPUTransferBuffer(device_, transfer, false)) : nullptr; pixels != nullptr) {
        out.resize(std::size_t{from.width} * from.height);
        std::transform(pixels, pixels + out.size(), out.begin(), [](std::uint32_t pixel) { return (pixel & 0xFF00FF00U) | (pixel & 0xFFU) << 16U | (pixel >> 16U & 0xFFU); });
        SDL_UnmapGPUTransferBuffer(device_, transfer);
    } else {
        good = false;
    }
    SDL_ReleaseGPUTransferBuffer(device_, transfer);
    return good;
}

bool Card::read_scene(const video::Scene& scene, std::vector<std::uint32_t>& out) {
    auto* const commands = SDL_AcquireGPUCommandBuffer(device_);
    if (commands == nullptr) return false;
    if (!put(commands, scene) || !fit(scene_, static_cast<std::uint32_t>(scene.width), kLines * static_cast<std::uint32_t>(scene.scale))) {
        (void)SDL_CancelGPUCommandBuffer(commands);
        return false;
    }
    draw_strips(commands, scene_, scene, false, true);
    return read(commands, scene_, out);
}

bool Card::read_window(const video::Scene& scene, Look look, Area area, Overlay overlay, int width, int height, std::vector<std::uint32_t>& out) {
    if ((in_test_.plain == nullptr && !make_finish(in_test_, kFormat)) || !fit(test_, static_cast<std::uint32_t>(width), static_cast<std::uint32_t>(height))) return false;
    auto* const commands = SDL_AcquireGPUCommandBuffer(device_);
    if (commands == nullptr) return false;
    if (!draw(commands, scene, look, area, overlay, in_test_, test_.texture)) {
        (void)SDL_CancelGPUCommandBuffer(commands);
        return false;
    }
    return read(commands, test_, out);
}

}  // namespace mslug2::platform
