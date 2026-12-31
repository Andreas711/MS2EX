#pragma once

// The new renderer: the graphics card puts the picture together from its parts (video/scene.h) instead of getting finished pixels.
// Without light and picture tube the result is the same, pixel for pixel, as what MovingPicture::draw gives.
//
// SDL_GPU, with Direct3D 12 or Vulkan. It needs the window for itself: there must be no SDL_Renderer for it at the same time.

#include "mslug2/video/scene.h"

#include <SDL3/SDL.h>

#include <array>
#include <cstdint>
#include <memory>
#include <span>
#include <string>
#include <vector>

namespace mslug2::platform {

class Card {
public:
    struct Look {
        bool light = false;     // fire, flashes and shots shine
        bool tube = false;      // like the screen of an arcade machine
    };
    // Where the picture is in the window; black around it. `soft`: the average of neighbouring pixels at their edges, for a
    // picture that is not a whole multiple.
    struct Area {
        float x = 0.0F, y = 0.0F, width = 0.0F, height = 0.0F;
        bool soft = false;
    };
    // Something over everything, as large as the window: ARGB8888, colours multiplied by their alpha. Uploaded only if it has changed.
    struct Overlay {
        const SDL_Surface* picture = nullptr;
        bool changed = false;
    };

    // nullptr if this computer cannot; SDL_GetError says why. Without a window it only draws for read_scene and read_window.
    // `driver`: "direct3d12" or "vulkan"; nullptr: whatever works.
    static std::unique_ptr<Card> open(SDL_Window* window, const char* driver = nullptr);
    ~Card();
    Card(const Card&) = delete;
    Card& operator=(const Card&) = delete;

    [[nodiscard]] std::string driver() const { return SDL_GetGPUDeviceDriver(device_); }
    // Whether show() waits until the screen takes the picture.
    bool wait_for_screen(bool wait);
    // False when the card does not answer any more.
    bool show(const video::Scene& scene, Look look, Area area, Overlay overlay);

    // For tests, 0xFFRRGGBB: the picture in its own size without any look, and what a window of this size would show.
    bool read_scene(const video::Scene& scene, std::vector<std::uint32_t>& out);
    bool read_window(const video::Scene& scene, Look look, Area area, Overlay overlay, int width, int height, std::vector<std::uint32_t>& out);
    // From now on every picture that is shown is read back as well.
    struct Kept { int width = 0, height = 0; std::vector<std::uint32_t> pixels{}; };
    void keep_pictures(Kept* kept) { kept_ = kept; }

private:
    Card() = default;

    struct Texture {
        SDL_GPUTexture* texture = nullptr;
        std::uint32_t width = 0U, height = 0U;
    };
    // Filled anew for each picture. It grows with what it has to hold.
    struct Buffer {
        SDL_GPUBuffer* buffer = nullptr;
        SDL_GPUTransferBuffer* transfer = nullptr;
        std::uint32_t size = 0U;
    };
    // What draws into the window, or for read_window: the format may be another one.
    struct Finish {
        SDL_GPUTextureFormat format = SDL_GPU_TEXTUREFORMAT_INVALID;
        SDL_GPUGraphicsPipeline *plain = nullptr, *look = nullptr, *overlay = nullptr;
    };
    bool make(SDL_Window* window, const char* driver);
    [[nodiscard]] SDL_GPUShader* shader(SDL_GPUShaderStage stage, std::span<const std::uint32_t> dxil, std::span<const std::uint32_t> spirv, unsigned textures, unsigned buffers, unsigned constants) const;
    [[nodiscard]] SDL_GPUGraphicsPipeline* pipeline(SDL_GPUShader* vertex, SDL_GPUShader* fragment, SDL_GPUTextureFormat format, bool blends) const;
    bool make_finish(Finish& finish, SDL_GPUTextureFormat format) const;
    bool fit(Texture& texture, std::uint32_t width, std::uint32_t height, SDL_GPUTextureFormat format = kFormat, bool target = true) const;
    bool put(SDL_GPUCopyPass* pass, Buffer& to, const void* from, std::size_t bytes) const;
    bool put(SDL_GPUCommandBuffer* commands, const video::Scene& scene);
    bool put(SDL_GPUCommandBuffer* commands, const SDL_Surface& surface);
    void draw_strips(SDL_GPUCommandBuffer* commands, const Texture& to, const video::Scene& scene, bool only_actors, bool with_front) const;
    void draw_front(SDL_GPUCommandBuffer* commands, SDL_GPURenderPass* pass, const video::Scene& scene) const;
    void draw_whole(SDL_GPUCommandBuffer* commands, SDL_GPUTexture* to, SDL_GPUGraphicsPipeline* with, std::span<SDL_GPUTexture* const> from, SDL_GPUSampler* sampler, std::span<const float> constants, const SDL_GPUViewport* where) const;
    bool draw(SDL_GPUCommandBuffer* commands, const video::Scene& scene, Look look, Area area, Overlay overlay, const Finish& finish, SDL_GPUTexture* to);
    bool read(SDL_GPUCommandBuffer* commands, const Texture& from, std::vector<std::uint32_t>& out) const;

    static constexpr SDL_GPUTextureFormat kFormat = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
    SDL_GPUDevice* device_ = nullptr;
    SDL_Window* window_ = nullptr;
    bool claimed_ = false, waits_ = false;
    SDL_GPUGraphicsPipeline *strips_pipeline_ = nullptr, *front_pipeline_ = nullptr, *light_pipeline_ = nullptr;
    Finish in_window_{}, in_test_{};
    SDL_GPUSampler *nearest_ = nullptr, *linear_ = nullptr;
    Buffer strips_{}, front_{}, overlay_pixels_{};
    Texture scene_{}, letters_{}, fire_{}, dark_{}, overlay_{}, test_{};
    std::array<Texture, 2> close_{}, middle_{}, far_{};
    Kept* kept_ = nullptr;
};

}  // namespace mslug2::platform
