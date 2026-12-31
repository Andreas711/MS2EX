#pragma once

// What a phone needs beside a window: a folder of its own for the game, the scores and the mods, and a way to choose the ROM set,
// because nobody can put it there by hand. Only for Android.

#ifdef __ANDROID__

#include <filesystem>
#include <string>

namespace mslug2::platform {

// What the program writes to its console goes to the phone's log, where `adb logcat -s MS2EX` shows it.
void write_to_log();
// The app's own folder. A computer that is connected by USB sees it as Android/data/io.github.andreas711.ms2ex/files. Empty: there is none.
std::filesystem::path phone_folder();
// Puts the mods that come with the app into the folder `mods`, unless they are there.
void unpack_mods(const std::filesystem::path& mods);
// Lets the player choose mslug2.zip, and neogeo.zip as well, and copies them into the folder `roms`. Returns when the game is there, or
// false when the player gives up.
bool choose_game(const std::filesystem::path& roms);
// Asks for the screen's highest rate, or leaves it to the phone.
void want_fast_screen(bool fast);

}  // namespace mslug2::platform

#endif
