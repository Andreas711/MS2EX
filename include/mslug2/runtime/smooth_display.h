#pragma once

// The display that is not the original's: more pictures per second than the game makes, a wider view, or both. The game itself
// runs exactly as without it.
//
// Gliding: the game computes a new picture every second display period, about 30 times a second; between two of them the
// sprites and scroll planes are shown on their way from one place to the next, at any rate and at parts of a pixel.
//
// What is shown at a moment is what the original shows at that moment: the same sprites, animation, colours and text. Only
// positions differ: a sprite passes the middle between its two places when the original jumps from one to the other, so it is
// never further than half a step away, and nothing is shown later than in the original. For that the next picture has to be
// known half a step early: a copy of the session (GameSession::save) runs one period ahead of the real one, silently.
//
// Wide: as much of the scene as a window of any shape has room for. The game keeps its scroll planes filled beyond the original's
// edges, and SpriteLog keeps the strips of its sprites that it leaves out there. Its own rules still end at the original's edges:
// that is where enemies appear. Where the scenery ends, more of the other side is shown (MovingPicture::best_view).

#include "mslug2/runtime/game_session.h"
#include "mslug2/video/moving_picture.h"

#include <array>
#include <cstdint>
#include <memory>
#include <span>
#include <vector>

namespace mslug2::runtime {

// Whether this column of a scroll plane, right of the original's picture, shows what stood there 512 pixels earlier because the
// plane's map ends before it (video::is_old_column). `position`: the chip's word for it.
[[nodiscard]] bool shows_old_column(std::span<const std::uint8_t> p1, const recomp::SpriteLog::PlaneColumn& column, std::uint16_t position);

class SmoothDisplay {
public:
    struct Options {
        bool glide = true;      // pictures between the game's own; without it one picture shows the whole period
        bool wide = false;
    };
    // Both must outlive this. `rules`: those of the session, if it has any.
    SmoothDisplay(GameSession& session, hal::Storage& storage, const ModRules* rules, Options options);
    SmoothDisplay(GameSession& session, hal::Storage& storage, const ModRules* rules) : SmoothDisplay(session, storage, rules, Options{}) {}
    ~SmoothDisplay();
    SmoothDisplay(const SmoothDisplay&) = delete;
    SmoothDisplay& operator=(const SmoothDisplay&) = delete;

    // GameSession::run_period, and what is needed to show the period smoothly. `frame` gets the exact picture only while
    // available() is false.
    void run_period(const hal::PadState& input, hal::FrameBuffer& frame);
    void exact_picture(hal::FrameBuffer& frame) const;      // the original's, not wide
    [[nodiscard]] bool glides() const { return options_.glide; }
    [[nodiscard]] bool wide() const { return options_.wide; }
    // The window's width divided by its height: a wide picture has that shape, if it is neither narrower than the original's nor
    // wider than kWidest. The one drawn may be narrower still, where the scenery has two ends; it is to be stretched then.
    static constexpr int kWidest = 448;
    static constexpr double kWideShape = 400.0 / video::kScreenHeight;      // 16:9
    void set_shape(double shape) { shape_ = shape; }
    [[nodiscard]] int width(int scale = 1) const;       // of a picture for this shape, enlarged
    // After power_on or restore: nothing moves from what was shown before to the next picture.
    void cut() { fresh_ = true; }

    // Draws the picture `phase` periods (0 to 1) after the last period began, enlarged `scale` times, as MovingPicture::draw does.
    // Several threads can draw parts of it at once after one of them has called prepare(). view().width: its enlarged width.
    using View = video::MovingPicture::View;
    void prepare(double phase, int scale);
    [[nodiscard]] const View& view() const { return view_; }
    void draw(int first, int last, std::span<std::uint32_t> out) const;
    // The same as a list of its parts, menu included (video/scene.h).
    void read_scene(video::Scene& out) const;
    // A menu over the picture, on a layer (host_text.h) that must stay until the call with nullptr. The session's own menu does not
    // need this; the other one hides it. It keeps its shape and stays in the middle of a wide picture.
    void show_menu(const hal::FrameBuffer* layer) { shown_menu_ = layer; }
    // This picture or, for tests, the next one, with everything where the original has it.
    [[nodiscard]] View unmoved_view(int scale) const;
    void read_unmoved_scene(View view, int scale, video::Scene& out) const;
    void draw_unmoved(bool next, View view, int scale, int first, int last, std::span<std::uint32_t> out) const;
    // False after a stop: `frame` has the picture.
    [[nodiscard]] bool available() const { return available_; }

    // How much of what moved from the last picture to this one was recognized; for tools.
    struct Statistics { std::uint64_t moved = 0, jumped = 0, appeared = 0, still = 0; };
    // For tests: MovingPicture::mark_backdrop.
    const auto& ends() const { return recorded_[now_].picture.ends(); }
    void mark_backdrop(std::uint32_t color) { recorded_[now_].picture.mark_backdrop(color); }
    [[nodiscard]] const Statistics& statistics() const { return statistics_; }

private:
    // The chip's places, and after them the strips beside the picture. Without the chip: those of video::DirectPicture.
    static constexpr std::size_t kChipPlaces = static_cast<std::size_t>(video::MovingPicture::kPlaces);
    static constexpr std::size_t kPlaces = static_cast<std::size_t>(video::MovingPicture::kAllPlaces);
    static_assert(recomp::SpriteLog::kPlaces == kChipPlaces && recomp::SpriteLog::kStrips == static_cast<std::size_t>(video::MovingPicture::kStrips));
    static_assert(video::DirectPicture::kParts == kPlaces);

    struct Recorded final : PictureObserver {
        video::MovingPicture picture{};
        recomp::SpriteLog log{};
        const recomp::SpriteLog* source = nullptr;      // the log of the session that is recorded, if the picture is wide
        std::span<const std::uint8_t> p1{}, p2{};       // the maps of the scroll planes, and the tile numbers of its strips
        const video::MovingPicture* before = nullptr;   // the picture before this one, if it belongs to the same scene
        bool direct = false;                            // the session drew without the video chip: then the places are the parts of that picture
        [[nodiscard]] const recomp::SpriteLog::Sprite& sprite(std::size_t place) const {
            return direct ? parts_[place] : place < kChipPlaces ? log.places[place] : log.shown.strips[place - kChipPlaces].sprite;
        }
        [[nodiscard]] std::size_t used() const { return direct ? kPlaces : kChipPlaces + log.shown.count; }     // places
        void begin_picture() override { picture.clear(); }
        void line(int line, const DisplayState& display, hal::TileSource& tiles, video::ReferenceRenderer& renderer) override;
        void line(int line, const DisplayState& display, hal::TileSource& tiles, const recomp::GamePicture& game) override;
        void end_picture() override {}
    private:
        video::DirectPicture described_{};
        std::array<recomp::SpriteLog::Sprite, kPlaces> parts_{};
        void place_strips(const video::LspcState& chip);
        video::ReferenceRenderer margin_{}, beside_{};
        std::unique_ptr<video::LspcState> strips_{};    // the strips, as if they were in a chip of their own
    };
    struct Actors final : recomp::NativeActorObserver {     // tells the log whose frame runs
        void before_actor_frame(const recomp::CartridgeRam& ram, std::uint32_t actor) override {
            if (ram.sprites != nullptr) ram.sprites->actor = actor;
            if (ram.picture != nullptr) ram.picture->actor = actor;
        }
    };
    // How a sprite came to its place in a picture.
    struct Step {
        video::Move move{};             // from its last place to this one
        std::int16_t from = -1;         // its place in the picture before; -1: it is new
        bool recycled = false;          // a strip of a scroll plane that came or went at the edge; `from` is a neighbour
    };
    using Steps = std::array<Step, kPlaces>;
    // The game leaves out the strips of a sprite that lie outside of the picture. One that the picture before or after this
    // one has comes from there.
    struct LeftOut { std::uint16_t place = 0U, behind = 0U; };      // its place there, and one of the same sprite's here
    struct Motion {
        video::Move last{}, next{};     // the step that led here, and the one to come
        float half = 1.0F;              // periods from the beginning of the last step to its middle
        std::uint16_t age = kLongAgo;   // periods since that middle
        bool came_round = false, goes_round = false;
    };
    static constexpr std::uint16_t kLongAgo = 1000U;
    void compare(const Recorded& before, const Recorded& after, Steps& steps, Steps& onward,     // `onward`: by the places in `before`
                 std::vector<LeftOut>& only_before, std::vector<LeftOut>& only_after) const;
    static float half_step(std::uint16_t age);

    Options options_;
    GameSession& session_;
    GameSession ahead_;
    std::unique_ptr<ModRules> ahead_rules_;
    std::unique_ptr<SecondPair> ahead_pair_;        // if the session has one
    std::unique_ptr<SessionSnapshot> snapshot_;
    std::unique_ptr<hal::FrameBuffer> unused_;
    Actors actors_{};
    std::array<Recorded, 3> recorded_{};
    std::size_t last_ = 0U, now_ = 1U, next_ = 2U;      // in recorded_
    std::unique_ptr<recomp::SpriteLog> log_;            // of the session; the recorded ones are copies
    Steps steps_{}, onward_{};
    std::vector<LeftOut> gone_{}, coming_{}, unused_strips_{};
    std::array<Motion, kPlaces> motions_{}, old_motions_{};
    bool fresh_ = true, available_ = false;
    struct Menu {
        std::unique_ptr<hal::FrameBuffer> layer = std::make_unique<hal::FrameBuffer>();
        bool open = false;
        void take(const GameSession& session);
    };
    std::array<Menu, 2> menus_{};                       // the session's in this picture and in the next one
    const hal::FrameBuffer* shown_menu_ = nullptr;
    void draw_menu(bool next, View view, int scale, int first, int last, std::span<std::uint32_t> out) const;
    [[nodiscard]] const hal::FrameBuffer* menu_layer(bool next) const;
    void add_menu(video::Scene& out) const;
    static void mark_actors(Recorded& recorded, const recomp::SpriteLog& log);
    Statistics statistics_{};

    double shape_ = kWideShape;
    int scale_ = 1;
    View view_{};
    video::MovingPicture::Moves moves_{};
    std::vector<video::MovingPicture::Extra> extra_{};
};

}  // namespace mslug2::runtime
