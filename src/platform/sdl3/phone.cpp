#ifdef __ANDROID__

#include "phone.h"

#include "mslug2/runtime/file_storage.h"
#include "mslug2/runtime/zip_file.h"

#include <SDL3/SDL.h>
#include <android/log.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <fstream>
#include <iostream>
#include <memory>
#include <sstream>
#include <streambuf>
#include <vector>

namespace mslug2::platform {

namespace {

class LogBuffer final : public std::streambuf {
public:
    explicit LogBuffer(int priority) : priority_(priority) {}

private:
    int overflow(int letter) override {
        if (letter == '\n' || line_.size() > 900U) {
            __android_log_write(priority_, "MS2EX", line_.c_str());
            line_.clear();
        }
        if (letter != '\n' && letter != traits_type::eof()) line_.push_back(static_cast<char>(letter));
        return traits_type::not_eof(letter);
    }
    int priority_;
    std::string line_{};
};

// What the player chose in the phone's own file picker. It answers on another thread.
struct Chosen {
    std::vector<std::string> files{};
    std::atomic<bool> done{false};
};
void SDLCALL chosen(void* data, const char* const* files, int) {
    auto& result = *static_cast<Chosen*>(data);
    for (; files != nullptr && *files != nullptr; ++files) result.files.emplace_back(*files);
    result.done = true;
}

// False when the app is being closed.
bool wait_for(const std::atomic<bool>& done) {
    while (!done) {
        SDL_Event event;
        while (SDL_PollEvent(&event))
            if (event.type == SDL_EVENT_QUIT || event.type == SDL_EVENT_TERMINATING) return false;
        SDL_Delay(20);
    }
    return true;
}

// True: a button that goes on was pressed.
bool ask(const std::string& text) {
    constexpr std::array<SDL_MessageBoxButtonData, 2> buttons{{
        {SDL_MESSAGEBOX_BUTTON_ESCAPEKEY_DEFAULT, 0, "Quit"},
        {SDL_MESSAGEBOX_BUTTON_RETURNKEY_DEFAULT, 1, "Choose the file"},
    }};
    const SDL_MessageBoxData box{SDL_MESSAGEBOX_INFORMATION, nullptr, "MS2EX", text.c_str(), static_cast<int>(buttons.size()), buttons.data(), nullptr};
    int button = 0;
    return SDL_ShowMessageBox(&box, &button) && button == 1;
}

enum class File { game, system, other };

// Copies the file into the folder if it is one of the two, whatever it is called. `said`: why it is not the game.
File take(const std::string& chosen_file, const std::filesystem::path& roms, std::string& said) {
    std::size_t size = 0U;
    const std::unique_ptr<void, decltype(&SDL_free)> data(SDL_LoadFile(chosen_file.c_str(), &size), &SDL_free);
    if (data == nullptr) {
        said = std::string("The file could not be read: ") + SDL_GetError();
        return File::other;
    }
    std::error_code error;
    const auto copy = roms / "new.zip";
    if (!(std::ofstream(copy, std::ios::binary | std::ios::trunc).write(static_cast<const char*>(data.get()), static_cast<std::streamsize>(size)).flush())) {
        said = "There is not enough room on this phone.";
        std::filesystem::remove(copy, error);
        return File::other;
    }
    auto kind = File::other;
    if (runtime::FileStorage game; game.load(copy, said)) {
        kind = File::game;
    } else if (runtime::ZipFile archive; archive.open(runtime::read_file(copy))) {
        // As in FileStorage: the system ROM's letters.
        if (std::ranges::any_of(archive.entries(), [](const runtime::ZipFile::Entry& one) { return one.crc == 0xC2EA0CFDU && one.size == 0x20000U; })) kind = File::system;
        said = "This is not Metal Slug 2 (NGM-2410), or it is the set of another version.";
    } else {
        said = "This is not a ZIP archive, or it is damaged.";
    }
    if (kind == File::other) std::filesystem::remove(copy, error);
    else std::filesystem::rename(copy, roms / (kind == File::game ? "mslug2.zip" : "neogeo.zip"), error);
    if (error) {
        said = "The file could not be copied: " + error.message();
        return File::other;
    }
    return kind;
}

}  // namespace

void write_to_log() {
    static LogBuffer out(ANDROID_LOG_INFO), problems(ANDROID_LOG_ERROR);
    std::cout.rdbuf(&out);
    std::cerr.rdbuf(&problems);
}

std::filesystem::path phone_folder() {
    const char* const outside = SDL_GetAndroidExternalStoragePath();
    if (outside != nullptr) return outside;
    const char* const inside = SDL_GetAndroidInternalStoragePath();
    return inside != nullptr ? inside : "";
}

void unpack_mods(const std::filesystem::path& mods) {
    // tools/make_apk.py writes the list; a file inside an app has no folder that could be looked through.
    std::size_t size = 0U;
    const std::unique_ptr<void, decltype(&SDL_free)> list(SDL_LoadFile("mods.txt", &size), &SDL_free);
    if (list == nullptr) return;
    std::istringstream lines(std::string(static_cast<const char*>(list.get()), size));
    for (std::string name; std::getline(lines, name);) {
        std::error_code error;
        const auto file = mods / name;
        if (name.empty() || std::filesystem::exists(file, error)) continue;
        const std::unique_ptr<void, decltype(&SDL_free)> data(SDL_LoadFile(("mods/" + name).c_str(), &size), &SDL_free);
        if (data == nullptr) continue;
        std::filesystem::create_directories(file.parent_path(), error);
        std::ofstream(file, std::ios::binary).write(static_cast<const char*>(data.get()), static_cast<std::streamsize>(size));
    }
}

bool choose_game(const std::filesystem::path& roms) {
    std::error_code error;
    std::filesystem::create_directories(roms, error);
    if (!SDL_Init(SDL_INIT_VIDEO)) return false;
    std::string text = "MS2EX needs your own copy of Metal Slug 2.\n\nChoose your mslug2.zip (NGM-2410). It is copied into the app and stays on this phone.";
    while (ask(text)) {
        // The answer may still come when the app is being closed, so it has to outlive this function then.
        auto* const answer = new Chosen;
        static constexpr SDL_DialogFileFilter filter{"ZIP archive", "zip"};
        SDL_ShowOpenFileDialog(chosen, answer, nullptr, &filter, 1, nullptr, true);
        if (!wait_for(answer->done)) return false;
        const std::unique_ptr<Chosen> files(answer);
        bool game = false, system = false;
        std::string said;
        for (const auto& file : files->files) {
            std::string problem;
            const auto kind = take(file, roms, problem);
            game = game || kind == File::game;
            system = system || kind == File::system;
            if (kind == File::other) said = problem;
        }
        if (game) return true;
        text = !said.empty() ? said + "\n\nPlease choose your mslug2.zip." : system ? "That is the system ROM, which is kept as well. The game itself is still missing.\n\nPlease choose your mslug2.zip."
                                                                                     : "No file was chosen.\n\nPlease choose your mslug2.zip.";
    }
    return false;
}

void want_fast_screen(bool fast) { (void)SDL_SendAndroidMessage(0x8000U, fast ? 1 : 0); }

}  // namespace mslug2::platform

#endif
