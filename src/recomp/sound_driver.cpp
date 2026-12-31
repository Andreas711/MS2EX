#include "mslug2/recomp/sound_driver.h"

namespace mslug2::recomp {
namespace {

using u8 = std::uint8_t;
using u16 = std::uint16_t;

constexpr u8 lo(unsigned v) { return static_cast<u8>(v); }
constexpr u16 word(unsigned v) { return static_cast<u16>(v); }

// Lookup tables of the ROM.
enum Table : unsigned {
    kPitchLow = 0x0100U, kPitchHigh = 0x0180U,        // note -> pitch, 256 per octave
    kPeriodLow = 0x0200U, kPeriodHigh = 0x0300U,      // pitch -> square wave period of octave 0
    kFrequencyHigh = 0x0400U, kFrequencyLow = 0x0500U,  // pitch -> FM frequency number
    kLog = 0x0600U, kExp = 0x0700U, kExpFraction = 0x0800U,
    kStreamRate = 0x0900U,                            // pitch -> ADPCM-B rate increase
    kSquareLevel = 0x0A00U, kFmAttenuation = 0x0A80U, kSampleLevel = 0x0B00U,
    kGlideSpeed = 0x0C00U, kRateLow = 0x0E00U, kRateHigh = 0x0F00U,
    kTempo = 0x4B99U,
    kSystemSong = 0x247CU, kCoinEffect = 0x2495U, kSystemInstruments = 0x24A7U,
    kInstrumentRoot = 0x0080U, kSongRoot = 0x0084U, kEffectRoot = 0x0088U,
};

// Work RAM.
enum Ram : unsigned {
    kTickCount = 0xF800U, kPendingTicks = 0xF801U, kInterrupts = 0xF802U, kElapsed = 0xF803U,
    kMasterVolume = 0xF804U,  // 8.8
    kFadeSpeed = 0xF806U, kFadeOut = 0xF808U, kSongStep = 0xF809U, kSampleEnds = 0xF80AU, kLastPort = 0xF80BU,
    kQueueRead = 0xF80FU, kQueueWrite = 0xF810U, kPitchScratch = 0xF811U, kLevelScratch = 0xF813U,
    kNumber = 0xF814U, kStopNext = 0xF815U, kTempoSpeed = 0xF816U, kNextFadeSpeed = 0xF817U,
    kSerial = 0xF818U, kRequest = 0xF81AU, kRequestBank = 0xF81BU, kRandom = 0xF81CU,
    kSquareVoices = 0xF81EU, kNoisePeriod = 0xF905U, kMixer = 0xF907U,
    kFmVoices = 0xF909U, kFmLfo = 0xFAA9U, kSampleVoices = 0xFAABU, kStream = 0xFBA1U,
    kNote = 0xFBFBU, kLength = 0xFBFCU, kGate = 0xFBFDU, kVelocity = 0xFBFEU, kInstrument = 0xFBFFU, kInstrumentBank = 0xFC01U,
    kSongTracks = 0xFC02U, kTempoValue = 0xFDECU, kTempoOffset = 0xFDF0U, kTempoFactor = 0xFDF4U, kTempoBase = 0xFDF5U,
    kTempoPhase = 0xFDF6U, kEffectTracks = 0xFDF8U,
    kFoundTrack = 0xFF10U, kReplyToggle = 0xFF12U, kCursor = 0xFF13U, kBank = 0xFF15U, kQueue = 0xFFF0U,
};
constexpr unsigned kSquareSize = 0x4DU, kFmSize = 0x68U, kSampleSize = 0x29U, kTrackSize = 0x23U;
constexpr unsigned kSongTrackCount = 14U, kEffectTrackCount = 8U;
constexpr unsigned kNoTrack = 0x0040U;  // an owner that never plays: 32 zero bytes in the ROM

// A voice. The first 17 bytes are the same for all four kinds.
enum Voice : unsigned {
    kOwner = 0x00U, kKind = 0x02U, kVoiceFlags = 0x03U, kVoicePriority = 0x04U, kGateLeft = 0x05U, kAge = 0x06U,
    kVoiceLength = 0x07U, kVoiceNote = 0x08U, kPitch = 0x09U, kVoiceVelocity = 0x0BU, kLoaded = 0x0CU,
    kLastPitch = 0x0EU, kLastVolume = 0x10U,
    // Square wave.
    kDetune = 0x11U, kNoise = 0x13U, kMixerBits = 0x14U, kLastCoarse = 0x15U, kSquareEnvelope = 0x16U,
    kSquareVolumeLfo = 0x24U, kSquarePitchLfo = 0x32U, kSquareSlide = 0x40U,
    // FM.
    kTranspose = 0x11U, kChannel = 0x12U, kKeyMask = 0x13U, kOperators = 0x14U, kPanning = 0x38U, kAlgorithm = 0x39U,
    kLastAlgorithm = 0x3AU, kOutput = 0x3BU, kLastOutput = 0x3CU, kKey = 0x3DU, kLastKey = 0x3EU,
    kFmVolumeLfo = 0x3FU, kFmPitchLfo = 0x4DU, kFmSlide = 0x5BU,
    // Samples (ADPCM-A) and the stream (ADPCM-B).
    kDataBank = 0x11U, kDataTable = 0x12U,
    kSamplePan = 0x15U, kSampleFirst = 0x16U, kSampleLast = 0x18U, kSampleState = 0x1AU, kSampleEnvelope = 0x1BU,
    kStreamStep = 0x14U, kStreamNote = 0x16U, kStreamBegin = 0x17U, kStreamIntro = 0x19U, kStreamLoop = 0x1BU,
    kStreamTail = 0x1DU, kStreamState = 0x1FU, kStreamRepeats = 0x20U, kStreamPan = 0x21U, kLastStreamPan = 0x22U,
    kStreamEnvelope = 0x23U, kStreamVolumeLfo = 0x31U, kStreamPitchLfo = 0x3FU, kStreamSlide = 0x4DU,
};
constexpr unsigned kOperatorSize = 9U, kOperatorDirty = 7U, kOperatorLevel = 8U;  // after the seven registers 0x30..0x90
enum Kind : u8 { kSquare = 0U, kFm = 1U, kSample = 2U, kStreamKind = 3U };

// A track.
enum Track : unsigned {
    kPlaying = 0x00U, kPriority = 0x02U, kGroup = 0x03U, kTrackBank = 0x04U, kTrackRequest = 0x05U, kTrackSerial = 0x07U,
    kFlags = 0x09U, kTrackInstrument = 0x0AU, kPitchDepth = 0x0CU, kVolumeDepth = 0x0DU, kSlideDepth = 0x0EU, kPan = 0x0FU,
    kBend = 0x10U, kVolume = 0x12U, kGlide = 0x13U, kPosition = 0x14U, kWait = 0x16U, kLastNote = 0x17U, kLastLength = 0x18U,
    kLastGate = 0x19U, kLastVelocity = 0x1AU, kGlideFrom = 0x1BU, kStack = 0x1CU, kStackTop = 0x22U,
};
enum Flags : u8 {
    kKeepVoice = 0x01U, kSong = 0x02U, kActive = 0x04U, kEnded = 0x08U, kTie = 0x10U, kHasPlayed = 0x20U, kGliding = 0x40U,
};

// YM2610 register pairs, by the Z80 port of their address latch.
constexpr u8 kPortA = 4U, kPortB = 6U;

constexpr unsigned track_at(unsigned base, unsigned index) { return base + index * kTrackSize; }

// 0x226A: a 7-bit value doubled, or a value of 0x80 and up rounded to the end of the scale.
constexpr u8 widen(u8 value) {
    const u8 twice = lo(value * 2U);
    return lo(twice + (twice >= 0x80U ? 1U : 0U));
}

}  // namespace

// ---- Memory, chip and arithmetic ------------------------------------------------------------------------------------

u8 SoundDriver::r8(unsigned address) const noexcept {
    address &= 0xFFFFU;
    if (address >= kSoundRamBase) return ram_.bytes[address - kSoundRamBase];
    if (address >= 0x8000U) address += (ram_.bytes[kBank - kSoundRamBase] - 2U) * 0x4000U;
    return rom_[address & (kSoundRomSize - 1U)];
}

void SoundDriver::w8(unsigned address, unsigned value) noexcept {
    address &= 0xFFFFU;  // a voice without a track writes to kNoTrack, which is ROM
    if (address >= kSoundRamBase) ram_.bytes[address - kSoundRamBase] = lo(value);
}

u16 SoundDriver::r16(unsigned address) const noexcept { return word(r8(address) | r8(address + 1U) << 8U); }

void SoundDriver::w16(unsigned address, unsigned value) noexcept {
    w8(address, value);
    w8(address + 1U, value >> 8U);
}

// The bank switch that is copied all over the driver (0x5786..0x57AB). Reading the ports 0x0B..0x08 makes the four
// windows show 0x4000, 0x2000, 0x1000 and 0x800 bytes of one straight piece of the ROM.
void SoundDriver::select_bank(u8 bank) noexcept { w8(kBank, bank); }

// 0x57AC..0x57E3: open the 24-bit ROM address stored at address: select its bank and return where the Z80 sees it.
u16 SoundDriver::open_pointer(unsigned address) noexcept {
    const unsigned target = r16(address) | r8(address + 2U) << 16U;
    select_bank(lo(target >> 14U));
    return word(0x8000U + (target & 0x3FFFU));
}

// RST 0x08.
void SoundDriver::chip(u8 port, u8 reg, unsigned value) {
    w8(kLastPort, port);
    w8(kLastPort + 1U, reg);
    ports_.write_chip(port == kPortA ? 0U : 1U, reg, lo(value));
}

// The multiply that is copied all over the driver (0x26D3..0x26EA and others): a * b / 255, through logarithms.
u8 SoundDriver::scale(u8 a, u8 b) const noexcept {
    if (a == 0U || b == 0xFFU) return a;
    if (b == 0U) return 0U;
    const unsigned sum = rom_[kLog + a] + rom_[kLog + b];
    return sum > 0xFFU ? rom_[kExp + lo(sum)] : u8{0U};
}

u16 SoundDriver::note_pitch(u8 note) const noexcept {
    return word(rom_[kPitchLow + note] | rom_[kPitchLow + (note | 0x80U)] << 8U);
}

// 0x4F7E..0x4F9C: a signed tempo times factor / 0x40.
u8 SoundDriver::tempo_scale(u8 a, u8 factor) const noexcept {
    const int sum = rom_[kLog + lo(a + 0x80U)] + rom_[kLog + factor] - 0xC0;
    return lo(rom_[kExp + static_cast<unsigned>(sum < 0 ? 0 : sum > 0xFF ? 0xFF : sum)] - 0x80U);
}

// 0x1F5A..0x1F82: value * fraction / 256.
u16 SoundDriver::interpolate(u16 value, u8 fraction) const noexcept {
    if (fraction == 0U) return 0U;
    const unsigned low = rom_[kLog + fraction] + rom_[kLog + lo(value)];
    const unsigned high = rom_[kLog + fraction] + rom_[kLog + (value >> 8U)];
    const unsigned from_low = low > 0xFFU ? rom_[kExp + lo(low)] : 0U;
    const unsigned from_high = high > 0xFFU ? rom_[kExp + lo(high)] << 8U | rom_[kExpFraction + lo(high)] : rom_[kExp + high];
    return word(from_high + from_low);
}

// 0x22A5..0x22B2 and 0x233A..0x2347.
u8 SoundDriver::random() {
    const u8 first = r8(kRandom), second = r8(kRandom + 1U);
    const u8 next = lo((ports_.read_refresh() + first) ^ second);
    w8(kRandom, second);
    w8(kRandom + 1U, next);
    return next;
}

// ---- Parts of a voice -----------------------------------------------------------------------------------------------

// 0x1F83..0x1FB8.
void SoundDriver::clear_voice(unsigned voice) noexcept {
    release_voice(voice);
    for (const unsigned field : {kLastVolume + 0U, kVoiceNote + 0U, kPitch + 0U, kPitch + 1U}) w8(voice + field, 0U);
    w16(voice + kLoaded, 0xFFFFU);
}

// 0x1FB9..0x1FDC.
void SoundDriver::release_voice(unsigned voice) noexcept {
    for (const unsigned field : {kVoiceVelocity + 0U, kGateLeft + 0U, kVoiceLength + 0U}) w8(voice + field, 0U);
    for (const unsigned field : {kVoiceFlags + 0U, kVoicePriority + 0U, kAge + 0U}) w8(voice + field, 0xFFU);
    w16(voice + kLastPitch, 0xFFFFU);
    w16(voice + kOwner, kNoTrack);
}

// An envelope: 0 stage (0 silent, 1 attack, 2 decay, 3 sustain, 4 release), 1 sustain level, 2 / 4 / 6 / 8 the rates of
// the four stages, 0x0A the rate in use, 0x0C the level (8.8).
// 0x2139..0x21A5.
void SoundDriver::envelope_load(unsigned envelope, unsigned data) noexcept {
    w8(envelope, 0U);
    w16(envelope + 0x0CU, 0U);
    const auto rate = [&](unsigned field, unsigned at) {
        const u8 code = r8(at);
        w16(envelope + field, code == 0U ? 0U : rom_[kRateLow + code] | rom_[kRateHigh + code] << 8U);
    };
    rate(2U, data);
    rate(4U, data + 1U);
    w8(envelope + 1U, ~r8(data + 2U));
    rate(6U, data + 3U);
    rate(8U, data + 4U);
}

// 0x21A6..0x21B6.
void SoundDriver::envelope_start(unsigned envelope) noexcept {
    w8(envelope, 1U);
    w16(envelope + 0x0AU, r16(envelope + 2U));
}

// 0x21B7..0x21CA.
void SoundDriver::envelope_release(unsigned envelope) noexcept {
    if (r8(envelope) == 0U) return;
    w8(envelope, 4U);
    w16(envelope + 0x0AU, r16(envelope + 8U));
}

// 0x21CB..0x223A. Returns the level.
u8 SoundDriver::envelope_tick(unsigned envelope) noexcept {
    const u8 stage = r8(envelope);
    if (stage == 0U) return 0U;
    const unsigned level = envelope + 0x0CU;
    const u16 rate = r16(envelope + 0x0AU), before = r16(level);
    if (stage == 1U) {
        const unsigned sum = before + rate;
        w16(level, sum);
        if (sum <= 0xFFFFU) return r8(level + 1U);
        w8(level + 1U, 0xFFU);
        w8(envelope, 2U);
        w16(envelope + 0x0AU, r16(envelope + 4U));
        return 0xFFU;
    }
    if (rate == 0U) return r8(level + 1U);
    const u16 after = word(before - rate);
    const bool below_zero = rate > before;
    if (stage != 2U) {
        w16(level, after);
        if (!below_zero) return r8(level + 1U);
        w8(level + 1U, 0U);
        w8(envelope, 0U);
        return 0U;
    }
    const u8 sustain = r8(envelope + 1U);
    w8(level, after);
    if (!below_zero && (after >> 8U) >= sustain) {
        w8(level + 1U, after >> 8U);
        return lo(after >> 8U);
    }
    w8(level + 1U, sustain);
    if (sustain == 0U) {
        w8(envelope, 0U);
        return 0U;
    }
    w8(envelope, 3U);
    w16(envelope + 0x0AU, r16(envelope + 6U));
    return sustain;
}

// An LFO: 0 depth mode, 1 rate, 2 depth, 3 depth per modulation, 4 delay left, 5 / 6 phase, 7 waveform, 8 random value,
// 9 / 0x0B fade-in speed, 0x0A / 0x0C fade-in level, 0x0D delay.
// 0x2246..0x2291.
void SoundDriver::lfo_load(unsigned lfo, unsigned data) noexcept {
    const u8 shape = r8(data);
    w8(lfo + 7U, shape & 0x7FU);
    w8(lfo, shape >> 7U);
    w8(lfo + 0x0DU, r8(data + 1U));
    w8(lfo + 1U, r8(data + 2U));
    w8(lfo + 2U, widen(r8(data + 3U)));
    w8(lfo + 3U, widen(r8(data + 5U)));
    const u8 speed = lo(~rom_[kLog + r8(data + 4U)]);
    w8(lfo + 9U, rom_[kExpFraction + speed]);
    w8(lfo + 0x0BU, rom_[kExp + speed]);
    w8(lfo + 0x0AU, 0U);
    w8(lfo + 0x0CU, 0U);
}

// 0x2292..0x22BB.
void SoundDriver::lfo_start(unsigned lfo) {
    w8(lfo + 4U, r8(lfo + 0x0DU));
    w16(lfo + 5U, 0U);
    w8(lfo + 8U, random());
    w8(lfo + 0x0AU, 0U);
    w8(lfo + 0x0CU, 0U);
}

// 0x22BC..0x238B.
SoundDriver::Modulation SoundDriver::lfo_tick(unsigned lfo, u8 amount) {
    u8 rate = r8(lfo + 1U), depth = r8(lfo + 2U);
    if (r8(lfo) == 0U) {  // the track's amount changes the rate
        if (depth == 0U) return {0U, 0U};
        rate = lo(rate + amount);
        if (rate == 0U) return {0U, 0U};
    } else {              // the track's amount changes the depth
        if (rate == 0U) return {0U, 0U};
        const unsigned sum = scale(lo(amount * 2U), r8(lfo + 3U)) + depth;
        if (lo(sum) == 0U) return {0U, 0U};
        depth = lo(sum > 0xFFU ? 0xFFU : sum);
    }
    if (const u8 delay = r8(lfo + 4U); delay != 0U) {
        w8(lfo + 4U, delay - 1U);
        return {0U, 0U};
    }
    const unsigned phase = r8(lfo + 5U) + rate + 1U;
    const bool wrapped = phase > 0xFFU;
    const u8 half = lo(r8(lfo + 6U) + (wrapped ? 1U : 0U));
    w8(lfo + 5U, phase);
    w8(lfo + 6U, half);
    const bool odd = (half & 1U) != 0U;
    u8 value = lo(phase);
    switch (r8(lfo + 7U)) {
    case 1U: break;                                       // falling saw tooth
    case 2U: value = lo(~value); break;                   // rising saw tooth
    case 3U: value = odd ? 0x00U : 0xFFU; break;          // square
    case 4U:                                              // a new random level per period
        if (wrapped) w8(lfo + 8U, random());
        value = r8(lfo + 8U);
        break;
    default: value = lo(value ^ (odd ? 0xFFU : 0U)); break;  // triangle
    }
    const unsigned fade = (r8(lfo + 0x0AU) | r8(lfo + 0x0CU) << 8U) + (r8(lfo + 9U) | r8(lfo + 0x0BU) << 8U);
    w8(lfo + 0x0AU, fade);
    const u8 level = lo(fade > 0xFFFFU ? 0xFFU : fade >> 8U);
    w8(lfo + 0x0CU, level);
    const u8 deep = scale(level, depth);
    return {scale(deep, value), deep};
}

// A pitch slide: 0 step (12.4), 2 delay left, 3 fraction, 4 distance left, 6 mode bits, 7 distance, 9 delay, 0x0A time,
// 0x0B interval, 0x0C whether the track sets the interval or the time.
// 0x2394..0x23BD.
void SoundDriver::slide_set_interval(unsigned slide, u8 semitones) noexcept {
    const bool down = (semitones & 0x80U) != 0U;
    w8(slide + 6U, (r8(slide + 6U) & 0xBFU) | (down ? 0x40U : 0U));
    u8 size = down ? lo(0U - semitones) : semitones;
    if (size == 0x80U) size = 0x7FU;
    w16(slide + 7U, note_pitch(size) >> 2U);
}

// 0x23BE..0x23CB.
void SoundDriver::slide_set_time(unsigned slide, u8 time) noexcept { w16(slide, time << 4U); }

// 0x23CC..0x23FE.
void SoundDriver::slide_load(unsigned slide, unsigned data) noexcept {
    w8(slide + 6U, (r8(data) & 1U) << 7U);
    w8(slide + 0x0CU, r8(data) & 0xF0U);
    w8(slide + 9U, r8(data + 1U));
    w8(slide + 0x0BU, r8(data + 3U));
    slide_set_interval(slide, r8(data + 3U));
    w8(slide + 0x0AU, r8(data + 2U));
    slide_set_time(slide, r8(data + 2U));
    w8(slide + 3U, 0U);
    w16(slide + 4U, 0U);
}

// 0x23FF..0x242B.
void SoundDriver::slide_start(unsigned slide, u8 depth) noexcept {
    if (r8(slide + 0x0CU) == 0U) {
        slide_set_time(slide, lo(r8(slide + 0x0AU) + depth));
        slide_set_interval(slide, r8(slide + 0x0BU));
    } else {
        slide_set_interval(slide, lo(depth - 0x40U + r8(slide + 0x0BU)));
    }
    w16(slide + 4U, r16(slide + 7U));
    w8(slide + 3U, 0U);
    w8(slide + 2U, r8(slide + 9U));
}

// 0x242C..0x247B. Returns the distance from the note's own pitch.
u16 SoundDriver::slide_tick(unsigned slide) noexcept {
    const u16 step = r16(slide);
    if (step == 0U) return 0U;
    u16 left = r16(slide + 4U);
    if (const u8 delay = r8(slide + 2U); delay != 0U) {
        w8(slide + 2U, delay - 1U);
    } else {
        const int fraction = r8(slide + 3U) - lo(step);
        w8(slide + 3U, static_cast<unsigned>(fraction));
        const int rest = left - (step >> 8U) - (fraction < 0 ? 1 : 0);
        left = word(rest < 0 ? 0U : static_cast<unsigned>(rest));
        w16(slide + 4U, left);
    }
    const u8 mode = r8(slide + 6U);
    const bool down = (mode & 0x40U) != 0U;
    if ((mode & 0x80U) != 0U) return word(down ? 0U - left : left);
    const u16 distance = r16(slide + 7U);
    return word(down ? left - distance : distance - left);
}

// The pitch of a voice with everything that moves it (0x25C0..0x25F6, 0x2DD2..0x2E07, 0x41A9..0x41DC).
u16 SoundDriver::voice_pitch(unsigned voice, unsigned track, u16 offset, unsigned lfo, unsigned slide) {
    const unsigned base = r16(voice + kPitch) + offset + r16(track + kBend);
    const Modulation vibrato = lfo_tick(lfo, r8(track + kPitchDepth));
    const u16 pitch = word(base + vibrato.level * 2U - vibrato.depth);
    w16(kPitchScratch, pitch);
    return word(pitch + slide_tick(slide));
}

// 0x26D0..0x270F and its copies: the track's volume and, for the song, the master volume.
u8 SoundDriver::output_volume(unsigned track, u8 volume) const noexcept {
    if (silent_[track_index(track)]) return 0U;     // a mod's sound is heard instead
    const u8 master = (r8(track + kFlags) & kSong) != 0U ? r8(kMasterVolume + 1U) : u8{0xFFU};
    return scale(master, scale(volume, r8(track + kVolume)));
}

u8 SoundDriver::song_volume() const noexcept { return r8(kMasterVolume + 1U); }

u16 SoundDriver::voices_of_songs() const noexcept {
    unsigned songs = 0U, bit = 1U;
    const auto look = [&](unsigned voices, unsigned size, unsigned count) {
        for (unsigned i = 0U; i < count; ++i, bit <<= 1U)
            if ((r8(voices + i * size + kVoiceFlags) & kSong) != 0U) songs |= bit;
    };
    look(kFmVoices, kFmSize, 4U);
    look(kSampleVoices, kSampleSize, 6U);
    look(kStream, 0U, 1U);
    look(kSquareVoices, kSquareSize, 3U);
    return static_cast<u16>(songs);
}

// 0x2721..0x275B and its copies: count the voice's time. Returns true when its key is released.
bool SoundDriver::voice_timer(unsigned voice, unsigned track) noexcept {
    const u8 flags = r8(track + kFlags);
    const unsigned passed = (flags & kSong) != 0U ? r8(kSongStep) : 1U;
    const unsigned age = r8(voice + kAge) + passed;
    w8(voice + kAge, age > 0xFFU ? age - 1U : age);
    const u8 held = r8(voice + kVoiceFlags);
    if (const u8 left = r8(voice + kGateLeft); left != 0U) {
        w8(voice + kGateLeft, left - passed);
        if (lo(left - passed) != 0U) return false;
        if ((flags & kTie) == 0U) return true;
        w8(voice + kVoiceFlags, held | kTie);
        return false;
    }
    if ((flags & kTie) != 0U || (held & kTie) == 0U) return false;
    w8(voice + kVoiceFlags, held & ~unsigned{kTie});
    return true;
}

// ---- Square waves ---------------------------------------------------------------------------------------------------

// 0x24B3..0x2534.
void SoundDriver::square_init() {
    for (const u8 reg : {0x08U, 0x09U, 0x0AU}) chip(kPortA, reg, 0U);
    w8(kMixer, 0x38U);
    w8(kMixer + 1U, 0x38U);
    chip(kPortA, 0x07U, 0x38U);
    for (unsigned index = 0; index < 3U; ++index) {
        const unsigned voice = kSquareVoices + index * kSquareSize;
        w8(voice + kMixerBits, 9U << index);
        clear_voice(voice);
        w8(voice + kKind, kSquare);
        w8(voice + kLastCoarse, 0U);
        w8(voice + kSquareEnvelope, 0U);
        w8(voice + kSquareEnvelope + 0x0DU, 0U);
        for (unsigned i = 0; i < 3U; ++i) {
            w8(voice + kSquarePitchLfo + i, 0U);
            w8(voice + kSquareVolumeLfo + i, 0U);
        }
        w16(voice + kSquareSlide, 0U);
    }
    w16(kNoisePeriod, 0U);
}

// 0x2535..0x2BE4.
void SoundDriver::square_tick() {
    for (unsigned index = 0; index < 3U; ++index) square_voice(index);
    const u8 period = r8(kNoisePeriod), last_period = r8(kNoisePeriod + 1U);
    w8(kNoisePeriod + 1U, period);
    if (period != last_period) chip(kPortA, 0x06U, period);
    const u8 mixer = r8(kMixer), last_mixer = r8(kMixer + 1U);
    w8(kMixer + 1U, mixer);
    if (mixer != last_mixer) chip(kPortA, 0x07U, (~unsigned{mixer} & 7U) << 3U | mixer);
}

// 0x2535..0x2762, 0x2763..0x2990 and 0x2991..0x2BBE.
void SoundDriver::square_voice(unsigned index) {
    const unsigned voice = kSquareVoices + index * kSquareSize;
    const unsigned track = r16(voice + kOwner);
    if ((r8(track + kFlags) & kEnded) != 0U) release_voice(voice);

    u8 level = envelope_tick(voice + kSquareEnvelope);
    w8(kLevelScratch, level);
    if (level != 0U) {
        const Modulation tremolo = lfo_tick(voice + kSquareVolumeLfo, r8(track + kVolumeDepth));
        level = scale(level, lo(tremolo.level - tremolo.depth - 1U));
        w8(kLevelScratch, level);
    }
    if (level != 0U && r8(voice + kVoiceVelocity) != 0U) {
        if (r8(voice + kNoise) != 0U) {
            const Modulation vibrato = lfo_tick(voice + kSquarePitchLfo, r8(track + kPitchDepth));
            const int bend = (vibrato.level * 2 - vibrato.depth) >> 3;
            const u8 period = lo((r8(voice + kVoiceNote) & 0x1FU) + static_cast<unsigned>(bend));
            w8(kNoisePeriod, period >= 0x80U ? 0U : period >= 0x20U ? 0x1FU : period);
        } else {
            const u16 pitch = voice_pitch(voice, track, r16(voice + kDetune), voice + kSquarePitchLfo, voice + kSquareSlide);
            if (pitch != r16(voice + kLastPitch)) {
                w16(voice + kLastPitch, pitch);
                const unsigned octave = pitch >= 0x1000U ? 15U : pitch >> 8U;
                const unsigned period = (rom_[kPeriodLow + lo(pitch)] | rom_[kPeriodHigh + lo(pitch)] << 8U) >> octave;
                const u8 fine = lo(2U * index), coarse = lo(fine + 1U), last = r8(voice + kLastCoarse);
                w8(voice + kLastCoarse, period >> 8U);
                // The larger period first, so that the note never jumps up between the two writes.
                if (last < (period >> 8U)) {
                    chip(kPortA, fine, period);
                    chip(kPortA, coarse, period >> 8U);
                } else {
                    chip(kPortA, coarse, period >> 8U);
                    chip(kPortA, fine, period);
                }
            }
        }
    }
    const u8 volume = output_volume(track, scale(r8(voice + kVoiceVelocity), r8(kLevelScratch)));
    if (volume != r8(voice + kLastVolume)) {
        w8(voice + kLastVolume, volume);
        chip(kPortA, lo(0x08U + index), rom_[kSquareLevel + volume]);
    }
    if (voice_timer(voice, track)) envelope_release(voice + kSquareEnvelope);
}

// 0x2BE5..0x2C3E.
void SoundDriver::square_instrument(unsigned voice, unsigned data) noexcept {
    const u8 detune = r8(data + 1U), noise = r8(data + 2U);
    w16(voice + kDetune, detune | ((detune & 0x80U) != 0U ? 0xFF00U : 0U));
    w8(voice + kNoise, noise);
    const u8 bits = noise == 0U ? 0xC7U : 0x38U;
    w8(kMixer, ((bits ^ r8(kMixer)) | r8(voice + kMixerBits)) ^ bits);
    envelope_load(voice + kSquareEnvelope, data + 3U);
    lfo_load(voice + kSquareVolumeLfo, data + 8U);
    lfo_load(voice + kSquarePitchLfo, data + 0x0EU);
    slide_load(voice + kSquareSlide, data + 0x14U);
}

// 0x2C4F..0x2C7F.
void SoundDriver::square_start(unsigned voice, unsigned track) {
    envelope_start(voice + kSquareEnvelope);
    lfo_start(voice + kSquareVolumeLfo);
    lfo_start(voice + kSquarePitchLfo);
    slide_start(voice + kSquareSlide, r8(track + kSlideDepth));
}

// ---- FM -------------------------------------------------------------------------------------------------------------

// 0x2C80..0x2D3F.
void SoundDriver::fm_init() {
    constexpr std::array<u8, 4> channels{1U, 2U, 5U, 6U};
    chip(kPortA, 0x21U, 0U);
    for (const u8 channel : channels) chip(kPortA, 0x28U, channel);
    for (const u8 port : {kPortA, kPortB}) {
        for (const u8 reg : {0x41U, 0x42U, 0x45U, 0x46U, 0x49U, 0x4AU, 0x4DU, 0x4EU}) chip(port, reg, 0x7FU);
    }
    for (unsigned index = 0; index < 4U; ++index) {
        const unsigned voice = kFmVoices + index * kFmSize;
        w8(voice + kChannel, channels[index]);
        clear_voice(voice);
        w8(voice + kKind, kFm);
        for (unsigned op = 0; op < 4U; ++op) w8(voice + kOperators + op * kOperatorSize + kOperatorDirty, 0U);
        for (const unsigned field : {kPanning + 0U, kLastOutput + 0U, kKey + 0U, kLastKey + 0U}) w8(voice + field, 0U);
        w8(voice + kAlgorithm, 0xFFU);
        w8(voice + kLastAlgorithm, 0xFFU);
        for (unsigned i = 0; i < 3U; ++i) {
            w8(voice + kFmPitchLfo + i, 0U);
            w8(voice + kFmVolumeLfo + i, 0U);
        }
        w16(voice + kFmSlide, 0U);
    }
    w16(kFmLfo, 0U);
}

// 0x2D9C..0x3668.
void SoundDriver::fm_tick() {
    const u8 lfo = r8(kFmLfo), last = r8(kFmLfo + 1U);
    w8(kFmLfo + 1U, lfo);
    if (lfo != last) chip(kPortA, 0x22U, lfo);
    for (unsigned index = 0; index < 4U; ++index) fm_voice(index);
}

// 0x2D40..0x2D9B: write the changed ones of an operator's seven registers.
void SoundDriver::fm_operator(u8 port, u8 reg, unsigned block, unsigned flags) {
    for (unsigned i = 0; i < 7U; ++i) {
        if ((flags & (1U << i)) != 0U) chip(port, lo(reg + 0x10U * i), r8(block + i));
    }
}

// 0x2DAC..0x2FDA, 0x2FDB..0x3209, 0x320A..0x3438 and 0x3439..0x3668.
void SoundDriver::fm_voice(unsigned index) {
    const unsigned voice = kFmVoices + index * kFmSize;
    const u8 port = index < 2U ? kPortA : kPortB, channel = lo(1U + (index & 1U));
    const unsigned track = r16(voice + kOwner);
    if ((r8(track + kFlags) & kEnded) != 0U) release_voice(voice);

    const bool fresh = (r8(voice + kAlgorithm) & 0x80U) != 0U;  // an instrument was loaded: stay silent for this tick
    if (fresh) {
        w8(voice + kLastOutput, 0U);
        chip(port, lo(0xB4U + channel), 0U);
        w8(voice + kLastVolume, 0xFFU);
    }
    const u16 pitch = voice_pitch(voice, track, word(r8(voice + kTranspose) << 8U), voice + kFmPitchLfo, voice + kFmSlide);
    if (pitch != r16(voice + kLastPitch)) {
        w16(voice + kLastPitch, pitch);
        const u16 clipped = pitch >= 0x8000U ? u16{0U} : pitch;
        unsigned block = clipped >> 8U;
        unsigned number = rom_[kFrequencyHigh + lo(clipped)] << 8U | rom_[kFrequencyLow + lo(clipped)];
        if (block == 8U) {
            block = 7U;
            number *= 2U;
        } else if (block > 8U) {
            number = 0xFFFFU;
        }
        chip(port, lo(0xA4U + channel), block * 8U | number >> 8U);
        chip(port, lo(0xA0U + channel), number);
    }

    const Modulation tremolo = lfo_tick(voice + kFmVolumeLfo, r8(track + kVolumeDepth));
    const u8 level = fresh ? u8{0U} : lo(tremolo.level - tremolo.depth - 1U);
    const u8 volume = output_volume(track, scale(r8(voice + kVoiceVelocity), level));
    const u8 last_volume = r8(voice + kLastVolume);
    w8(voice + kLastVolume, volume);
    if (volume != last_volume) {
        // The volume goes to the operators that are heard: more of them with the higher algorithms.
        const u8 attenuation = rom_[kFmAttenuation + (volume & 0x7FU)];
        const u8 algorithm = r8(voice + kAlgorithm) & 7U;
        const auto attenuate = [&](unsigned op) {
            const unsigned block = voice + kOperators + op * kOperatorSize;
            const u8 sum = lo(r8(block + kOperatorLevel) + attenuation);
            const u8 total = (sum & 0x80U) != 0U ? u8{0xFFU} : sum;
            if (total == r8(block + 1U)) return;
            w8(block + 1U, total);
            w8(block + kOperatorDirty, r8(block + kOperatorDirty) | 2U);
        };
        if (algorithm == 7U) attenuate(0U);
        if (algorithm >= 5U) attenuate(2U);
        if (algorithm >= 4U) attenuate(1U);
        attenuate(3U);
    }
    constexpr std::array<u8, 4> operator_registers{0x30U, 0x38U, 0x34U, 0x3CU};
    for (unsigned op = 0; op < 4U; ++op) {
        const unsigned block = voice + kOperators + op * kOperatorSize;
        if (const u8 dirty = r8(block + kOperatorDirty); dirty != 0U) {
            fm_operator(port, lo(operator_registers[op] + channel), block, dirty);
            w8(block + kOperatorDirty, 0U);
        }
    }
    const u8 algorithm = r8(voice + kAlgorithm) & 0x7FU;
    w8(voice + kAlgorithm, algorithm);
    if (algorithm != r8(voice + kLastAlgorithm)) {
        w8(voice + kLastAlgorithm, algorithm);
        chip(port, lo(0xB0U + channel), algorithm);
    }
    if (const u8 output = r8(voice + kOutput); output != r8(voice + kLastOutput)) {
        w8(voice + kLastOutput, output);
        chip(port, lo(0xB4U + channel), output);
    }
    if (const u8 key = r8(voice + kKey); key != r8(voice + kLastKey)) {
        w8(voice + kLastKey, key);
        // A silent track keeps its keys up: even volume 0 leaves the operators a little to be heard.
        chip(kPortA, 0x28U, silent_[track_index(track)] ? key & 7U : unsigned{key});
    }
    if (voice_timer(voice, track)) w8(voice + kKey, r8(voice + kChannel));
}

// 0x3669..0x3705.
void SoundDriver::fm_instrument(unsigned voice, unsigned data) noexcept {
    for (unsigned op = 0; op < 4U; ++op) {
        const unsigned block = voice + kOperators + op * kOperatorSize;
        for (unsigned i = 0; i < 7U; ++i) w8(block + i, r8(data + 6U + op * 7U + i));
        w8(block + kOperatorDirty, 0x7FU);
        w8(block + kOperatorLevel, r8(block + 1U));
    }
    w8(voice + kKeyMask, r8(data + 1U) & 0xF0U);
    w8(voice + kAlgorithm, r8(data + 2U) | 0x80U);
    const u8 lfo = r8(data + 3U);
    if ((lfo & 8U) != 0U) w8(kFmLfo, lfo);
    w8(voice + kPanning, r8(data + 4U) & ((lfo & 8U) != 0U ? 0xFFU : 0xC0U));
    w8(voice + kLastOutput, 0U);
    w8(voice + kTranspose, r8(data + 5U));
    lfo_load(voice + kFmVolumeLfo, data + 0x22U);
    lfo_load(voice + kFmPitchLfo, data + 0x28U);
    slide_load(voice + kFmSlide, data + 0x2EU);
}

// 0x3706..0x372D.
void SoundDriver::fm_set_note(unsigned voice, unsigned track) noexcept {
    w16(voice + kPitch, note_pitch(r8(voice + kVoiceNote)));
    const u8 panning = r8(voice + kPanning);
    // As in the original, the instrument's vibrato bits are lost when the track sets the panning.
    w8(voice + kOutput, (panning & 0xC0U) != 0U ? panning : (r8(track + kPan) & 3U) << 6U);
}

// 0x372E..0x378A.
void SoundDriver::fm_start(unsigned voice, unsigned track) {
    const u8 channel = r8(voice + kChannel);
    if (channel != r8(voice + kLastKey)) {
        w8(voice + kLastKey, channel);
        chip(kPortA, 0x28U, channel);
    }
    w8(voice + kKey, (r8(voice + kKeyMask) & 0xF0U) | channel);
    if ((r8(voice + kAlgorithm) & 0x40U) != 0U) {  // restart the chip's LFO with the note
        const u8 lfo = (r8(kFmLfo) | 8U) & 0x0FU;
        w8(kFmLfo, lfo);
        chip(kPortA, 0x22U, lfo & 7U);
        w8(kFmLfo + 1U, 0xFFU);
    }
    lfo_start(voice + kFmVolumeLfo);
    lfo_start(voice + kFmPitchLfo);
    slide_start(voice + kFmSlide, r8(track + kSlideDepth));
}

// 0x378B..0x3858: step the level or the detune / multiple register of some operators.
void SoundDriver::fm_adjust(unsigned voice, u8 operators, bool level, int step) noexcept {
    w16(voice + kLoaded, 0xFFFFU);
    for (unsigned op = 0; op < 4U; ++op) {
        if ((operators & (1U << op)) == 0U) continue;
        const unsigned block = voice + kOperators + op * kOperatorSize;
        const u8 value = r8(block + (level ? kOperatorLevel : 0U));
        if (step > 0 ? value >= (level ? 0x7FU : 0x0FU) : value == 0U) continue;
        const unsigned next = static_cast<unsigned>(value + step);
        if (level) w8(block + kOperatorLevel, next);
        w8(block + (level ? 1U : 0U), next);
        w8(block + kOperatorDirty, r8(block + kOperatorDirty) | (level ? 2U : 1U));
    }
    // The original always marks the fourth voice here, whichever one it changed.
    if (level) w8(kFmVoices + 3U * kFmSize + kLastVolume, 0xFFU);
}

// ---- Samples (ADPCM-A) ----------------------------------------------------------------------------------------------

// 0x3859..0x38B4.
void SoundDriver::sample_init() {
    chip(kPortB, 0x02U, 0x00U);
    chip(kPortB, 0x00U, 0xFFU);
    chip(kPortA, 0x1CU, 0xFFU);
    chip(kPortB, 0x01U, 0x3EU);
    for (unsigned index = 0; index < 6U; ++index) {
        const unsigned voice = kSampleVoices + index * kSampleSize;
        clear_voice(voice);
        w8(voice + kKind, kSample);
        w8(voice + kSampleState, 0U);
        w8(voice + 0x14U, 0U);
        w8(voice + kSampleEnvelope, 0U);
        w8(voice + kSampleEnvelope + 0x0DU, 0U);
    }
}

// 0x38B5..0x3FB1.
void SoundDriver::sample_tick() {
    for (unsigned index = 0; index < 6U; ++index) sample_voice(index);
}

// 0x38B5..0x39DE and five more copies.
void SoundDriver::sample_voice(unsigned index) {
    const unsigned voice = kSampleVoices + index * kSampleSize;
    const u8 bit = lo(1U << index);
    const auto reg = [&](unsigned base) { return lo(base + index); };
    const unsigned track = r16(voice + kOwner);
    if ((r8(track + kFlags) & kEnded) != 0U) release_voice(voice);

    u8 state = r8(voice + kSampleState);  // 0 silent, 1 playing, 2 to be started
    if (state == 2U) {
        w8(voice + kSampleState, 1U);
        chip(kPortB, reg(0x08U), silent_[track_index(track)] ? 0U : 0xC0U);
        w8(voice + kLastVolume, 0U);
        chip(kPortB, 0x00U, 0x80U | bit);
        chip(kPortA, 0x1CU, bit);
        chip(kPortA, 0x1CU, 0U);
        const u16 first = r16(voice + kSampleFirst), last = r16(voice + kSampleLast);
        chip(kPortB, reg(0x10U), first);
        chip(kPortB, reg(0x18U), first >> 8U);
        chip(kPortB, reg(0x20U), last);
        chip(kPortB, reg(0x28U), last >> 8U);
        chip(kPortB, 0x00U, bit);
    } else if (state != 0U && (r8(kSampleEnds) & bit) != 0U) {
        state = 0U;
        w8(voice + kSampleState, 0U);
        w8(voice + kVoiceVelocity, 0U);
    }
    if (state != 0U) {
        const u8 level = envelope_tick(voice + kSampleEnvelope);
        const u8 volume = output_volume(track, scale(r8(voice + kVoiceVelocity), level));
        w8(voice + kLastVolume, volume);
        u8 value = rom_[kSampleLevel + volume];
        if (value != 0U) value = lo((value - 1U) | (r8(voice + kSamplePan) & 3U) << 6U);
        chip(kPortB, reg(0x08U), value);
    }
    if (voice_timer(voice, track)) envelope_release(voice + kSampleEnvelope);
}

// 0x3FB2..0x3FD0.
void SoundDriver::sample_instrument(unsigned voice, unsigned data, u8 bank) noexcept {
    w8(voice + kDataBank, bank);
    envelope_load(voice + kSampleEnvelope, data + 1U);
    w16(voice + kDataTable, data + 0x0CU);
}

// 0x3FD1..0x4037.
void SoundDriver::sample_set_note(unsigned voice, unsigned track) noexcept {
    select_bank(r8(voice + kDataBank));
    const u16 table = r16(voice + kDataTable);
    const u8 key = lo(r8(voice + kVoiceNote) - r8(table + 4U));
    const unsigned sample = r8(table + 5U + key) * 5U;
    const unsigned data = open_pointer(table) + sample;
    for (unsigned i = 0; i < 5U; ++i) w8(voice + kSamplePan + i, r8(data + i));
    if ((r8(voice + kSamplePan) & 3U) == 0U) w8(voice + kSamplePan, r8(track + kPan));
}

// ---- The stream (ADPCM-B) -------------------------------------------------------------------------------------------

// 0x4048..0x40A1.
void SoundDriver::stream_init() {
    clear_voice(kStream);
    w8(kStream + kKind, kStreamKind);
    for (const unsigned field : {kStreamPan + 0U, kLastStreamPan + 0U, kStreamState + 0U, kStreamEnvelope + 0U,
                                 kStreamEnvelope + 0x0DU}) w8(kStream + field, 0U);
    for (unsigned i = 0; i < 3U; ++i) {
        w8(kStream + kStreamPitchLfo + i, 0U);
        w8(kStream + kStreamVolumeLfo + i, 0U);
    }
    w16(kStream + kStreamSlide, 0U);
    chip(kPortA, 0x1BU, 0U);
    chip(kPortA, 0x10U, 1U);
    chip(kPortA, 0x11U, 0U);
}

// 0x40B1..0x4190: a stream has up to three parts, the middle one repeats. Returns false when it is silent.
bool SoundDriver::stream_segment() {
    const u8 state = r8(kStream + kStreamState);  // 4 to be started, 3 first part, 2 repeating, 1 last part
    if (state == 0U) return false;
    u16 at = r16(kStream + kStreamBegin);
    const u16 intro = r16(kStream + kStreamIntro), loop = r16(kStream + kStreamLoop), tail = r16(kStream + kStreamTail);
    bool after_loop = false;
    if (state == 4U) {
        if (intro != 0U) {
            stream_play(at, word(intro - 1U), 3U);
            return true;
        }
    } else {
        if ((r8(kSampleEnds) & 0x80U) == 0U) return true;
        if (state == 1U) {
            stream_stop();
            return false;
        }
        at = word(at + intro);
        if (state == 2U) {
            const u8 repeats = r8(kStream + kStreamRepeats);
            if (repeats == 0xFFU) return true;
            if (repeats != 0U) {
                w8(kStream + kStreamRepeats, repeats - 1U);
                chip(kPortA, 0x1CU, 0x80U);
                chip(kPortA, 0x1CU, 0U);
                return true;
            }
            at = word(at + loop);
            after_loop = true;
        }
    }
    if (!after_loop && loop != 0U) {
        stream_play(at, word(loop - 1U), 2U);
        return true;
    }
    if (tail == 0U) {
        stream_stop();
        return false;
    }
    stream_play(at, tail, 1U);
    return true;
}

// 0x4137..0x417E.
void SoundDriver::stream_play(u16 first, u16 length, u8 state) {
    w8(kStream + kStreamState, state);
    chip(kPortA, 0x10U, 1U);
    chip(kPortA, 0x11U, 0U);
    chip(kPortA, 0x1BU, 0U);
    w8(kStream + kLastVolume, 0U);
    w8(kStream + kLastStreamPan, 0U);
    const u16 last = word(first + length);
    chip(kPortA, 0x12U, first);
    chip(kPortA, 0x13U, first >> 8U);
    chip(kPortA, 0x14U, last);
    chip(kPortA, 0x15U, last >> 8U);
    chip(kPortA, 0x1CU, 0x80U);
    w8(kSampleEnds, r8(kSampleEnds) & 0x7FU);
    chip(kPortA, 0x1CU, 0U);
    chip(kPortA, 0x10U, 0U);
    chip(kPortA, 0x10U, state == 2U ? 0x90U : 0x80U);
}

// 0x4181..0x418D.
void SoundDriver::stream_stop() {
    chip(kPortA, 0x1BU, 0U);
    w8(kStream + kStreamState, 0U);
    w8(kStream + kGateLeft, 0U);
}

// 0x40A2..0x4305.
void SoundDriver::stream_tick() {
    const unsigned track = r16(kStream + kOwner);
    if ((r8(track + kFlags) & kEnded) != 0U) release_voice(kStream);
    if (stream_segment()) {
        const u8 own_pan = r8(kStream + kStreamPan);
        const u8 pan = own_pan != 0U ? own_pan : r8(track + kPan);
        const u8 output = lo(pan >> 2U | pan << 6U);
        if (output != r8(kStream + kLastStreamPan)) {
            w8(kStream + kLastStreamPan, output);
            chip(kPortA, 0x11U, output);
        }
        const u16 pitch = voice_pitch(kStream, track, 0U, kStream + kStreamPitchLfo, kStream + kStreamSlide);
        if (pitch != r16(kStream + kLastPitch)) {
            w16(kStream + kLastPitch, pitch);
            const u16 step = r16(kStream + kStreamStep);
            unsigned rate = interpolate(step, rom_[kStreamRate + lo(pitch)]) + step;
            auto octave = static_cast<std::int8_t>(pitch >> 8U);
            if (rate > 0xFFFFU) {
                rate >>= 1U;
                ++octave;
            }
            for (; octave < 0; ++octave) rate >>= 1U;
            for (; octave > 0; --octave) rate = rate * 2U > 0xFFFFU ? 0xFFFFU : rate * 2U;
            chip(kPortA, 0x19U, rate);
            chip(kPortA, 0x1AU, rate >> 8U);
        }
        const u8 level = envelope_tick(kStream + kStreamEnvelope);
        w8(kLevelScratch, level);
        const Modulation tremolo = lfo_tick(kStream + kStreamVolumeLfo, r8(track + kVolumeDepth));
        const u8 shaped = scale(level, lo(tremolo.level - tremolo.depth - 1U));
        const u8 volume = output_volume(track, scale(r8(kStream + kVoiceVelocity), shaped));
        if (volume != r8(kStream + kLastVolume)) {
            w8(kStream + kLastVolume, volume);
            chip(kPortA, 0x1BU, widen(volume));
        }
    }
    if (voice_timer(kStream, track)) envelope_release(kStream + kStreamEnvelope);
}

// 0x4306..0x4350.
void SoundDriver::stream_instrument(unsigned data, u8 bank) noexcept {
    w8(kStream + kDataBank, bank);
    envelope_load(kStream + kStreamEnvelope, data + 1U);
    lfo_load(kStream + kStreamVolumeLfo, data + 6U);
    lfo_load(kStream + kStreamPitchLfo, data + 0x0CU);
    slide_load(kStream + kStreamSlide, data + 0x12U);
    w16(kStream + kDataTable, data + 0x16U);
}

// 0x4351..0x4375.
void SoundDriver::stream_set_note() noexcept {
    w16(kStream + kPitch, note_pitch(r8(kStream + kVoiceNote)) - note_pitch(r8(kStream + kStreamNote)));
    w16(kStream + kLastPitch, 0xFFFFU);
}

// 0x4376..0x440F.
void SoundDriver::stream_start(unsigned track) {
    w8(kStream + kStreamState, 4U);
    select_bank(r8(kStream + kDataBank));
    unsigned entry = r16(kStream + kDataTable);
    while (r8(kStream + kVoiceNote) > r8(entry)) entry += 6U;  // the first key range that holds the note
    w8(kStream + kStreamNote, r8(entry + 1U));
    const unsigned data = open_pointer(entry + 2U);
    w16(kStream + kStreamStep, r16(data));
    w8(kStream + kStreamPan, r8(data + 2U));
    w8(kStream + kStreamRepeats, r8(data + 3U));
    for (unsigned i = 0; i < 4U; ++i) w16(kStream + kStreamBegin + 2U * i, r16(data + 4U + 2U * i));
    envelope_start(kStream + kStreamEnvelope);
    lfo_start(kStream + kStreamVolumeLfo);
    lfo_start(kStream + kStreamPitchLfo);
    slide_start(kStream + kStreamSlide, r8(track + kSlideDepth));
}

// ---- Voice allocation -----------------------------------------------------------------------------------------------

// 0x4AF7..0x4B17.
bool SoundDriver::track_owns_voice(unsigned track, unsigned& voice) const noexcept {
    const u16 playing = r16(track + kPlaying);
    if (playing == 0U) return false;
    voice = playing;
    return r16(playing + kOwner) == track;
}

// 0x4410..0x4A17: the best voice for the instrument at kInstrument. A song only takes voices from the song.
bool SoundDriver::find_voice(unsigned track, unsigned& voice) noexcept {
    unsigned base = 0U, size = 0U, count = 0U;
    switch (r8(r16(kInstrument))) {
    case kSquare: base = kSquareVoices; size = kSquareSize; count = 3U; break;
    case kFm: base = kFmVoices; size = kFmSize; count = 4U; break;
    case kSample: base = kSampleVoices; size = kSampleSize; count = 6U; break;
    case kStreamKind: break;
    default: return false;
    }
    // How free a voice is: 3 released for longer than its note, 2 released, 1 still sounding.
    unsigned best = base == 0U ? unsigned{kStream} : 0U;
    u8 best_class = base == 0U ? u8{3U} : u8{0U}, best_priority = base == 0U ? u8{0xFFU} : u8{0U}, best_age = 0U;
    for (unsigned candidate = base, i = 0; i < count; ++i, candidate += size) {
        if (r16(candidate + kOwner) == track && r8(candidate + kVoiceNote) == r8(kNote) && r8(candidate + kGateLeft) != 0U) {
            best = candidate;  // the track's own voice, still playing the same note
            best_class = 3U;
            break;
        }
        if ((r8(track + kFlags) & kSong) != 0U && (r8(candidate + kVoiceFlags) & kSong) == 0U) continue;
        u8 klass = 1U;
        if (r8(candidate + kGateLeft) == 0U) klass = r8(candidate + kVoiceLength) < r8(candidate + kAge) ? 3U : 2U;
        const u8 priority = r8(candidate + kVoicePriority), age = r8(candidate + kAge);
        if (klass < best_class) continue;
        if (klass == best_class && (priority < best_priority || (priority == best_priority && age < best_age))) continue;
        best = candidate;
        best_class = klass;
        best_priority = priority;
        best_age = age;
    }
    if (best_class == 0U) return false;
    if (best_class < 2U) {
        if (best_priority < r8(track + kPriority)) return false;  // smaller numbers are more important
        w8(best + kGateLeft, 0U);
    }
    const u16 before = r16(track + kPlaying);
    w16(track + kPlaying, best);
    w16(best + kOwner, track);
    if (before != 0U) w8(before + kVoicePriority, 0xFFU);
    voice = best;
    return true;
}

// 0x4A18..0x4AF6: play the note at kNote. Returns false when no voice is free for it.
bool SoundDriver::start_note(unsigned track) {
    // 0x4B72..0x4B98.
    const u8 number = r8(track + kTrackInstrument), set = r8(track + kTrackInstrument + 1U);
    unsigned entry = kSystemInstruments;
    if (set != 0xFFU) entry = open_pointer(kInstrumentRoot) + set * 0x200U;
    const u16 data = open_pointer(entry + number * 4U);
    const u8 bank = r8(kBank);
    w16(kInstrument, data);
    w8(kInstrumentBank, bank);

    const u8 flags = r8(track + kFlags);
    unsigned voice = 0U;
    bool reuse = false;
    if ((flags & kKeepVoice) != 0U) {
        if (track_owns_voice(track, voice)) reuse = r8(data) == r8(voice + kKind);
        else if ((flags & kSong) == 0U && (flags & kHasPlayed) != 0U) return false;
    }
    if (!reuse && !find_voice(track, voice)) return false;

    w8(track + kFlags, flags | kHasPlayed);
    w8(voice + kVoicePriority, r8(track + kPriority));
    w8(voice + kVoiceNote, r8(kNote));
    w8(voice + kVoiceVelocity, r8(kVelocity));
    w8(voice + kVoiceLength, r8(kLength));
    w8(voice + kAge, 0U);
    const bool sounding = r8(voice + kGateLeft) != 0U;
    const u8 gate = r8(kGate);
    w8(voice + kGateLeft, gate == 0U ? 1U : gate);
    w8(voice + kVoiceFlags, flags | kHasPlayed);
    const u8 kind = r8(voice + kKind);
    if (!sounding) {
        const u16 instrument = r16(track + kTrackInstrument);
        if (instrument != r16(voice + kLoaded)) {
            w16(voice + kLoaded, instrument);
            switch (kind) {
            case kSquare: square_instrument(voice, data); break;
            case kFm: fm_instrument(voice, data); break;
            case kSample: sample_instrument(voice, data, bank); break;
            default: stream_instrument(data, bank); break;
            }
        }
        switch (kind) {
        case kSquare: square_start(voice, track); break;
        case kFm: fm_start(voice, track); break;
        case kSample:  // 0x4038..0x4047
            w8(voice + kSampleState, 2U);
            envelope_start(voice + kSampleEnvelope);
            break;
        default: stream_start(track); break;
        }
    }
    switch (kind) {
    case kSquare: w16(voice + kPitch, note_pitch(r8(voice + kVoiceNote))); break;  // 0x2C3F..0x2C4E
    case kFm: fm_set_note(voice, track); break;
    case kSample: sample_set_note(voice, track); break;
    default: stream_set_note(); break;
    }
    return true;
}

// 0x4B20..0x4B71: opcodes 0xD3..0xD6. Returns false when the track has lost its voice.
bool SoundDriver::track_adjust(unsigned track, u8 operators, bool level, int step) noexcept {
    unsigned voice = 0U;
    if (!track_owns_voice(track, voice)) return false;
    if (r8(voice + kKind) == kFm) {
        fm_adjust(voice, operators, level, step);
    } else if (level) {  // more attenuation is less volume
        const int volume = r8(track + kVolume) - 2 * step;
        w8(track + kVolume, static_cast<unsigned>(volume < 0 ? 0 : volume > 0xFF ? 0xFF : volume));
    }
    return true;
}

// ---- Tracks ---------------------------------------------------------------------------------------------------------

// 0x5233..0x52CB: start a track whose 24-bit data address is at header.
void SoundDriver::track_init(unsigned track, unsigned header) noexcept {
    const u8 bank = r8(kBank);
    w16(track + kPosition, open_pointer(header));
    w8(track + kTrackBank, r8(kBank));
    select_bank(bank);
    w8(track + kGroup, 0U);
    w8(track + kFlags, kActive | kEnded);
    w16(track + kPlaying, 0U);
    w16(track + kTrackInstrument, 0xFFFFU);
    for (const unsigned field : {kWait + 0U, kPitchDepth + 0U, kVolumeDepth + 0U, kSlideDepth + 0U, kBend + 0U, kBend + 1U,
                                 kGlide + 0U}) w8(track + field, 0U);
    w8(track + kVolume, 0xFFU);
    w8(track + kPan, 3U);
    w8(track + kStackTop, 6U);
    w16(track + kTrackSerial, r16(kSerial));
    w16(track + kTrackRequest, r16(kRequest));
    track_phrase_defaults(track);
    silent_[track_index(track)] = starts_silent_;
    track_started_ = true;
}

std::size_t SoundDriver::track_index(unsigned track) noexcept {
    static_assert(kTracks == kSongTrackCount + kEffectTrackCount);
    if (track >= kEffectTracks && track < track_at(kEffectTracks, kEffectTrackCount))
        return kSongTrackCount + (track - kEffectTracks) / kTrackSize;
    if (track >= kSongTracks && track < track_at(kSongTracks, kSongTrackCount)) return (track - kSongTracks) / kTrackSize;
    return kTracks;
}

// The note values that a phrase starts with (0x52BB..0x52CA and five more copies).
void SoundDriver::track_phrase_defaults(unsigned track) noexcept {
    w8(track + kLastNote, 0x40U);
    w8(track + kLastLength, 0xC0U);
    w8(track + kLastGate, 0xC0U);
    w8(track + kLastVelocity, 0x7FU);
}

// 0x5773..0x5782.
void SoundDriver::track_end(unsigned track) noexcept {
    w8(track + kFlags, kEnded);
    w16(track + kPlaying, 0U);
    w8(track + kPriority, 0xFFU);
}

// 0x52CC..0x530C: let the pitch glide back to the note.
void SoundDriver::track_glide(unsigned track) noexcept {
    const u16 bend = r16(track + kBend);
    if ((r8(track + kFlags) & kGliding) == 0U || bend == 0U) return;
    const u16 speed = r16(kGlideSpeed + (r8(track + kGlide) & 0x7FU) * 2U);
    if ((bend & 0x8000U) != 0U) w16(track + kBend, bend + speed > 0xFFFFU ? 0U : bend + speed);
    else w16(track + kBend, bend < speed ? 0U : bend - speed);
}

// 0x532F..0x5341.
void SoundDriver::track_wait(unsigned track) noexcept {
    w8(track + kWait, r8(track + kWait) - 1U);
    const u8 flags = r8(track + kFlags);
    unsigned voice = 0U;
    // An effect that has lost its voice to another one ends.
    if ((flags & kSong) == 0U && (flags & kHasPlayed) != 0U && !track_owns_voice(track, voice)) {
        w8(track + kVolume, 0U);
        track_end(track);
    }
}

// 0x530D..0x5367.
void SoundDriver::track_step(unsigned track) {
    if (r8(track + kWait) != 0U) {
        track_wait(track);
        return;
    }
    w16(kCursor, r16(track + kPosition));
    while (track_event(track)) {
        if (r8(track + kWait) == 0U) continue;
        w16(track + kPosition, r16(kCursor));
        track_wait(track);
        return;
    }
}

// 0x5344..0x5384. Returns false when the track has ended.
bool SoundDriver::track_event(unsigned track) {
    select_bank(r8(track + kTrackBank));
    unsigned cursor = r16(kCursor);
    const u8 event = r8(cursor++);
    bool goes_on = false;
    if (event < 0xC0U) goes_on = track_note(track, cursor, event) || (r8(track + kFlags) & kSong) != 0U;
    else if (event < 0xDAU) return track_opcode(track, cursor, event);
    if (goes_on) return true;
    w8(track + kVolume, 0U);  // 0x576F
    track_end(track);
    return false;
}

// 0x56CC..0x5767: a note. Its first byte says which of note, length, gate time and velocity repeat the last ones.
bool SoundDriver::track_note(unsigned track, unsigned cursor, u8 first) {
    const u8 step = first >> 3U;
    const u8 note = step == 0x17U ? r8(cursor++) : lo(step - 0x0BU + r8(track + kLastNote));
    w8(track + kLastNote, note);
    w8(kNote, note);
    const auto next = [&](unsigned bit, unsigned field) {
        if ((first & bit) == 0U) w8(track + field, r8(cursor++));
        return r8(track + field);
    };
    const u8 length = next(1U, kLastLength);
    w8(track + kWait, length);
    w8(kLength, length);
    const u8 gate = next(2U, kLastGate);
    w8(kGate, gate);
    w8(kVelocity, next(4U, kLastVelocity));
    w16(kCursor, cursor);
    if ((r8(track + kFlags) & kGliding) != 0U && r8(track + kGlideFrom) != 0xFFU) {
        w16(track + kBend, note_pitch(r8(track + kGlideFrom)) - note_pitch(note) + r16(track + kBend));
    }
    w8(track + kGlideFrom, note);
    return gate == 0U || start_note(track);
}

// 0x5385..0x56C9, by the jump table at 0x5385. Returns false when the track has ended.
bool SoundDriver::track_opcode(unsigned track, unsigned at, u8 opcode) {
    const auto go_to = [&](unsigned position) { w16(kCursor, position); };
    const auto set_flag = [&](u8 flag, bool on) {
        w8(track + kFlags, on ? r8(track + kFlags) | flag : r8(track + kFlags) & ~unsigned{flag});
    };
    const auto fail = [&] {  // 0x576F
        w8(track + kVolume, 0U);
        track_end(track);
        return false;
    };
    switch (opcode) {
    case 0xC0U:  // 0x5693: instrument
        w8(track + kTrackInstrument, r8(at));
        go_to(at + 1U);
        return true;
    case 0xC1U:  // 0x569F: instrument and set
        w16(track + kTrackInstrument, r16(at));
        go_to(at + 2U);
        return true;
    case 0xC2U:  // 0x56B0: jump
        go_to(at + 2U + r16(at));
        track_phrase_defaults(track);
        return true;
    case 0xC3U:  // 0x567C: keep the voice between notes
        set_flag(kKeepVoice, r8(at) != 0U);
        go_to(at + 1U);
        return true;
    case 0xC4U: {  // 0x563F: call
        go_to(at + 2U + r16(at));
        const u8 top = r8(track + kStackTop);
        if (top == 0U) return true;
        if (lo(top - 2U) >= 6U) return fail();
        w8(track + kStackTop, top - 2U);
        w16(track + kStack + top - 2U, at + 2U);
        track_phrase_defaults(track);
        return true;
    }
    case 0xC5U: {  // 0x5580: return, or the end of the track
        const u8 top = r8(track + kStackTop);
        if (top >= 6U) {
            track_end(track);
            return false;
        }
        w8(track + kStackTop, top + 2U);
        go_to(r16(track + kStack + top));
        track_phrase_defaults(track);
        return true;
    }
    case 0xC6U:  // 0x5556, 0x5564, 0x5572: how much the track moves the pitch LFO, the volume LFO and the slide
    case 0xC7U:
    case 0xC8U:
        w8(track + kPitchDepth + (opcode - 0xC6U), r8(at) & 0x7FU);
        go_to(at + 1U);
        return true;
    case 0xC9U:  // 0x553E: tie
        set_flag(kTie, r8(at) != 0U);
        go_to(at + 1U);
        return true;
    case 0xCAU: {  // 0x5523: pitch bend and wait
        const u16 bend = r16(at);
        w8(track + kWait, r8(at + 2U));
        go_to(at + 3U);
        w8(track + kBend, bend >> 5U);
        w8(track + kBend + 1U, (bend & 0x2000U) != 0U ? 0xFFU : 0U);
        return true;
    }
    case 0xCBU:  // 0x5517: wait
        w8(track + kWait, r8(at));
        go_to(at + 1U);
        return true;
    case 0xCCU: {  // 0x54FF: pan
        const u8 pan = r8(at);
        w8(track + kPan, pan == 0x40U ? 3U : pan < 0x40U ? 2U : 1U);
        go_to(at + 1U);
        return true;
    }
    case 0xCDU:  // 0x54F1, 0x4F4E: change the tempo
        w8(kTempoOffset + 3U, r8(at + 1U));
        w8(kTempoFactor, r8(at));
        go_to(at + 2U);
        tempo_retarget();
        return true;
    case 0xCEU:  // 0x54DE: volume
        w8(track + kVolume, widen(r8(at) & 0x7FU));
        go_to(at + 1U);
        return true;
    case 0xCFU: {  // 0x55B6: start of a loop
        go_to(at);
        const u8 top = lo(r8(track + kStackTop) - 1U);
        if (top >= 6U) return fail();
        w8(track + kStackTop, top);
        w8(track + kStack + top, 0U);
        track_phrase_defaults(track);
        return true;
    }
    case 0xD0U: {  // 0x55E7: end of a loop: count (0 = for ever) and distance
        const u8 top = r8(track + kStackTop);
        if (top >= 6U) return fail();
        const unsigned counter = track + kStack + top;
        const u8 left = r8(counter) != 0U ? r8(counter) : r8(at);
        if (left == 1U) {
            w8(track + kStackTop, top + 1U);
            go_to(at + 3U);
            return true;
        }
        if (left != 0U) w8(counter, left - 1U);
        go_to(at + 3U + r16(at + 1U));
        track_phrase_defaults(track);
        return true;
    }
    case 0xD1U:  // 0x54A7: glide from note to note
        go_to(at + 1U);
        if (r8(at) < 0x40U) {
            set_flag(kGliding, false);
            w16(track + kBend, 0U);
        } else if ((r8(track + kFlags) & kGliding) == 0U) {
            set_flag(kGliding, true);
            w8(track + kGlideFrom, 0xFFU);
        }
        return true;
    case 0xD2U:  // 0x54D2: glide time
        w8(track + kGlide, r8(at));
        go_to(at + 1U);
        return true;
    case 0xD3U:  // 0x5402, 0x5416, 0x542A, 0x543E: step the level or multiple of FM operators and wait
    case 0xD4U:
    case 0xD5U:
    case 0xD6U: {
        const u8 operators = r8(at);
        w8(track + kWait, r8(at + 1U));
        go_to(at + 2U);
        if (track_adjust(track, operators, opcode < 0xD5U, (opcode & 1U) != 0U ? 1 : -1)) return true;
        return (r8(track + kFlags) & kSong) != 0U || fail();
    }
    case 0xD7U:  // 0x5452, 0x547B: step the pitch bend and wait
    case 0xD8U: {
        const u8 step = r8(at);
        w8(track + kWait, r8(at + 1U));
        go_to(at + 2U);
        int bend = static_cast<std::int16_t>(r16(track + kBend));
        // The original adds in 16 bits around -0x1000, so only bends of -0x1000..0x0FFF go in both directions.
        if (opcode == 0xD7U) {
            const unsigned sum = word(static_cast<unsigned>(bend) - 0x1000U) + step;
            bend = static_cast<int>(sum > 0xFFFFU ? 0xFFFFU : sum) + 0x1000;
        } else {
            const int sum = word(static_cast<unsigned>(bend) + 0x1000U) - step;
            bend = (sum < 0 ? 0 : sum) - 0x1000;
        }
        w16(track + kBend, static_cast<unsigned>(bend));
        return true;
    }
    default: {  // 0xD9, 0x53D6: a mark for the 68000. 0x53F1 (fade out) is in the table but can not be reached.
        const u8 toggle = lo(r8(kReplyToggle) + 1U);
        go_to(at + 1U);
        w8(kReplyToggle, toggle);
        ports_.write_reply(lo(((r8(at) & 0x3FU) * 2U + 0x80U) | (toggle & 1U)));
        return true;
    }
    }
}

// ---- Songs ----------------------------------------------------------------------------------------------------------

// 0x4C99..0x4CBA.
void SoundDriver::song_clear() noexcept {
    w16(kTempoPhase, 0U);
    for (unsigned i = 0; i < kSongTrackCount; ++i) {
        const unsigned track = track_at(kSongTracks, i);
        w16(track + kPlaying, 0U);
        w8(track + kFlags, kEnded);
    }
    ports_.all_stopped(true);
}

// 0x4F9D..0x4FB7. The original also takes the inverse logarithm of the speed, but then does not use it.
void SoundDriver::set_fade_speed(u8 speed) noexcept {
    w16(kFadeSpeed, speed == 0U ? 0xFFFFU : rom_[kExp + speed] << 4U);
}

// 0x4FB8..0x5039.
void SoundDriver::song_start(unsigned header) {
    ports_.write_reply(0U);
    const u8 tempo = r8(kTempo + r8(header));
    w8(kTempoBase, tempo);
    w16(kTempoValue, tempo << 8U);
    w16(kTempoValue + 2U, tempo);
    w8(kTempoFactor, 0x40U);
    w8(kTempoPhase, 0U);
    w16(kTempoOffset, 0U);
    w16(kTempoOffset + 2U, 0U);
    w8(kMasterVolume + 1U, 0U);
    w8(kFadeOut, 0U);
    unsigned index = 0U;
    for (unsigned entry = header + 1U; index < kSongTrackCount; ++index, entry += 5U) {
        if ((r16(entry) | r8(entry + 2U)) == 0U) break;
        const unsigned track = track_at(kSongTracks, index);
        track_init(track, entry);
        w8(track + kFlags, r8(track + kFlags) | kSong);
        w8(track + kPriority, r8(entry + 4U));
    }
    for (; index < kSongTrackCount; ++index) {
        const unsigned track = track_at(kSongTracks, index);
        w8(track + kFlags, kEnded);
        w16(track + kPlaying, 0U);
    }
}

// 0x4D90..0x4DDD and 0x4DE6..0x4E33: move a tempo value (fraction, value, target, speed) towards its target.
void SoundDriver::tempo_glide(unsigned value) noexcept {
    const u8 now = r8(value + 1U), target = r8(value + 2U), speed = r8(value + 3U);
    if (now == target) return;
    if (speed == 0U) {
        w8(value + 1U, target);
        return;
    }
    const u8 distance = lo(static_cast<unsigned>((static_cast<std::int8_t>(target) >> 1) - (static_cast<std::int8_t>(now) >> 1)));
    if (distance == 0U) {
        w8(value + 3U, 0U);
        return;
    }
    const u8 sign = (distance & 0x80U) != 0U ? 0xFFU : 0U;
    const unsigned sum = rom_[kLog + (distance ^ sign)] + rom_[kLog + speed];
    const u8 size = rom_[kExp + (sum > 0xFFU ? lo(sum) : 0U)];
    w16(value, r16(value) + ((sign << 8U | (size ^ sign)) << 4U));
}

// 0x4F55..0x4F6F.
void SoundDriver::tempo_retarget() noexcept {
    const u8 factor = r8(kTempoFactor), tempo = r8(kTempoValue + 1U);
    w8(kTempoOffset + 2U, factor == 0x40U ? 0U : tempo_scale(tempo, factor) - unsigned{tempo});
}

// 0x4CBB..0x4F4D.
void SoundDriver::song_tick() {
    for (unsigned i = 0; i < kSongTrackCount; ++i) {
        const unsigned track = track_at(kSongTracks, i);
        if ((r8(track + kFlags) & kGliding) != 0U) track_glide(track);
    }
    const u16 volume = r16(kMasterVolume), fade = r16(kFadeSpeed);
    if (r8(kFadeOut) != 0U) {
        w16(kMasterVolume, volume < fade ? 0U : volume - fade);
    } else if (volume < 0xFF00U) {
        // The original means to fade in at the same speed, but its test jumps straight to the full volume.
        const unsigned sum = volume + unsigned{fade};
        w16(kMasterVolume, sum < 0xFF00U || sum > 0xFFFFU ? 0xFFFFU : sum);
    }
    w8(kSongStep, 0U);
    const u8 tempo_before = r8(kTempoValue + 1U);
    tempo_glide(kTempoValue);
    if (r8(kTempoValue + 1U) != tempo_before) tempo_retarget();
    tempo_glide(kTempoOffset);
    int tempo = static_cast<std::int8_t>(r8(kTempoValue + 1U)) + static_cast<std::int8_t>(r8(kTempoOffset + 1U));
    tempo = tempo < -128 ? -128 : tempo > 127 ? 127 : tempo;
    const u8 elapsed = r8(kElapsed);
    if (elapsed == 0U) return;
    const unsigned phase = word(r16(kTempoPhase) + (static_cast<unsigned>(tempo + 128) + 1U) * (elapsed < 3U ? elapsed : 3U));
    w16(kTempoPhase, phase);
    if (phase < 0x100U) return;
    w8(kTempoPhase + 1U, ((phase >> 8U) - 1U) & 3U);
    w8(kSongStep, 1U);
    for (unsigned i = 0; i < kSongTrackCount; ++i) {
        const unsigned track = track_at(kSongTracks, i);
        w8(track + kFlags, r8(track + kFlags) & ~unsigned{kEnded});
        if ((r8(track + kFlags) & kActive) != 0U) track_step(track);
    }
}

// ---- Sound effects --------------------------------------------------------------------------------------------------

// 0x503A..0x505C.
void SoundDriver::effects_clear() noexcept {
    for (unsigned i = 0; i < kEffectTrackCount; ++i) {
        const unsigned track = track_at(kEffectTracks, i);
        w8(track + kGroup, 0U);
        track_end(track);
    }
    ports_.all_stopped(false);
}

// 0x51F2..0x5232: stop the earlier effects with this request (number and bank).
void SoundDriver::effect_stop(u16 request) noexcept {
    if (request == 0U) return;
    for (unsigned i = 0; i < kEffectTrackCount; ++i) {
        const unsigned track = track_at(kEffectTracks, i);
        if (r16(track + kTrackRequest) == request && r16(track + kTrackSerial) != r16(kSerial)) track_end(track);
    }
    ports_.sound_stopped(request);
}

// 0x50BD..0x5130: a track for a new effect. Returns 0 when there is none, 1 for the least important one, 2 for a free one.
u8 SoundDriver::effect_track(u8 priority, u8 group, unsigned& found) noexcept {
    u8 result = 0U, weakest = priority;
    for (unsigned i = 0; i < kEffectTrackCount; ++i) {
        const unsigned track = track_at(kEffectTracks, i);
        if ((r8(track + kFlags) & kActive) != 0U) {
            // Only one effect of a group plays at a time: the more important one, or the new one.
            const bool rival = group != 0U && group == r8(track + kGroup) && r16(track + kTrackSerial) != r16(kSerial);
            if (!rival) {
                if (result == 2U || r8(track + kPriority) < weakest) continue;
                weakest = r8(track + kPriority);
                result = 1U;
                w16(kFoundTrack, track);
                continue;
            }
            if (r8(track + kPriority) < priority) {
                result = 0U;
                break;
            }
            w8(track + kVolume, 0U);  // 0x576F
            track_end(track);
            ports_.sound_stopped(r16(track + kTrackRequest));
        }
        result = 2U;
        w16(kFoundTrack, track);
        if (group == 0U) break;
    }
    found = r16(kFoundTrack);
    return result;
}

// 0x505D..0x50BC. header: four requests to stop, the group, then the tracks.
void SoundDriver::effect_start(unsigned header) {
    for (unsigned i = 0; i < 4U; ++i) effect_stop(r16(header + 2U * i));
    const u8 group = r8(header + 8U);
    for (unsigned entry = header + 9U; (r16(entry) | r8(entry + 2U)) != 0U; entry += 5U) {
        const u8 priority = r8(entry + 4U);
        unsigned track = 0U;
        if (effect_track(priority, group, track) == 0U) continue;
        track_init(track, entry);
        w8(track + kPriority, priority);
        w8(track + kGroup, group);
        w8(track + kFlags, r8(track + kFlags) | kKeepVoice);
    }
}

// 0x5131..0x51F1.
void SoundDriver::effects_tick() {
    for (unsigned i = 0; i < kEffectTrackCount; ++i) {
        const unsigned track = track_at(kEffectTracks, i);
        const u8 flags = r8(track + kFlags) & lo(~unsigned{kEnded});
        w8(track + kFlags, flags);
        if ((flags & kActive) == 0U) continue;
        if ((flags & kGliding) != 0U) track_glide(track);
        track_step(track);
    }
}

// ---- Commands and the main loop -------------------------------------------------------------------------------------

// 0x1FEE..0x2138, with the queue read 0x1EC1..0x1EDB. Codes below 0x20 choose what the next number means.
void SoundDriver::next_command() {
    const u8 read = r8(kQueueRead);
    if (read == r8(kQueueWrite)) return;
    w8(kQueueRead, (read + 1U) & 0x0FU);
    const u8 code = r8(kQueue + (read & 0x0FU));
    w16(kSerial, r16(kSerial) + 1U);
    if (code < 0x20U) {
        if (code != 0x0FU) w8(kRequestBank, code);
        switch (code) {
        case 0x02U:  // 0x209F: the system's logo tune
            w8(kNextFadeSpeed, 0U);
            set_fade_speed(0U);
            song_start(kSystemSong);
            break;
        case 0x04U: song_clear(); effects_clear(); break;  // 0x20FB
        case 0x05U: song_clear(); break;                   // 0x2101
        case 0x06U: effects_clear(); break;                // 0x2104
        case 0x0CU: w8(kStopNext, 0xFFU); break;           // 0x20AD: the next number stops an effect
        case 0x0FU: effect_start(kCoinEffect); break;      // 0x20F4
        default: break;                                    // 0x2071
        }
        return;
    }
    w8(kRequest, code);
    const u8 number = lo(code - 0x20U), bank = r8(kRequestBank);
    w8(kNumber, number);
    // Songs and effects: 24-bit addresses, four bytes each, zero when there is none.
    const auto open_entry = [&](unsigned root, unsigned& header) {
        const unsigned entry = open_pointer(root) + number * 4U;
        if ((r16(entry) | r8(entry + 2U)) == 0U) return false;
        header = open_pointer(entry);
        return true;
    };
    unsigned header = 0U;
    if (bank >= 0x10U) {
        if (r8(kStopNext) != 0U) {
            w8(kStopNext, 0U);
            effect_stop(r16(kRequest));
        } else if (open_entry(kEffectRoot + (bank & 0x0FU) * 4U, header)) {
            starts_silent_ = ports_.replaces(r16(kRequest));
            track_started_ = false;
            effect_start(header);
            starts_silent_ = false;
            if (track_started_) ports_.sound_began(r16(kRequest));
        }
        return;
    }
    switch (bank) {
    case 0x00U:  // 0x2072
        set_fade_speed(r8(kNextFadeSpeed));
        w8(kNextFadeSpeed, 0U);
        if (open_entry(kSongRoot, header)) {
            starts_silent_ = ports_.replaces(r16(kRequest));
            song_start(header);
            starts_silent_ = false;
            ports_.sound_began(r16(kRequest));
        }
        break;
    case 0x07U: w8(kTempoSpeed, number); break;  // 0x2107
    case 0x08U:                                  // 0x210E, 0x4F70
        w8(kTempoValue + 3U, r8(kTempoSpeed));
        w8(kTempoValue + 2U, tempo_scale(r8(kTempoBase), lo(number + 0x20U) >> 1U));
        break;
    case 0x09U: w8(kNextFadeSpeed, number); break;  // 0x211C
    case 0x0AU:                                     // 0x2123
    case 0x0BU:                                     // 0x212E
        w8(kFadeOut, bank == 0x0AU ? 1U : 0U);
        set_fade_speed(number);
        break;
    default: break;
    }
}

// 0x1E3F..0x1E56.
void SoundDriver::main_loop_pass() {
    w8(kTickCount, r8(kTickCount) + 1U);
    next_command();
    square_tick();
    fm_tick();
    sample_tick();
    stream_tick();
    effects_tick();
    song_tick();
}

void SoundDriver::reset() {
    stopped_ = false;
    ports_.write_reply(0U);
    w16(kLastPort, kPortA);
    w8(kBank, 0xFFU);
    select_bank(2U);  // 0x5783
    w16(kQueueRead, 0U);
    for (const unsigned address : {kStopNext + 0U, kRequest + 0U, kRequestBank + 0U, kTempoSpeed + 0U, kNextFadeSpeed + 0U}) {
        w8(address, 0U);  // 0x1FDD
    }
    square_init();
    fm_init();
    sample_init();
    stream_init();
    song_clear();
    effects_clear();
    for (const unsigned address : {kPendingTicks + 0U, kSampleEnds + 0U, kInterrupts + 0U}) w8(address, 0U);
    w8(kElapsed, 1U);
    // 0x1E71: timer A overflows every 1024 - 691 = 333 samples of the chip (5.994 ms).
    chip(kPortA, 0x24U, 0xACU);
    chip(kPortA, 0x25U, 0x03U);
    chip(kPortA, 0x27U, 0x35U);
    main_loop_pass();
}

void SoundDriver::command(u8 value) {
    if (value == 3U) {
        reset();
    } else if (value == 1U) {  // 0x1F10: another program takes over the sound CPU
        chip(kPortA, 0x07U, 0xFFU);
        chip(kPortA, 0x11U, 0x00U);
        chip(kPortA, 0x10U, 0x01U);
        chip(kPortA, 0xB5U, 0U);
        chip(kPortA, 0xB6U, 0U);
        chip(kPortB, 0xB6U, 0U);
        chip(kPortB, 0xB5U, 0U);
        chip(kPortB, 0x00U, 0xFFU);
        for (unsigned index = 0; index < 6U; ++index) chip(kPortB, lo(0x08U + index), 0U);
        w16(kTickCount, 0xFE18U);  // JR $: the Z80 waits there
        stopped_ = true;
        ports_.write_reply(1U);
        ports_.all_stopped(false);
        ports_.all_stopped(true);
    } else {
        const u8 write = r8(kQueueWrite) & 0x0FU;
        w8(kQueue + write, value);
        w8(kQueueWrite, (write + 1U) & 0x0FU);
    }
}

void SoundDriver::timer_interrupt(u8 sample_end_flags) {
    if (stopped_) return;
    chip(kPortA, 0x27U, 0x35U);
    if (const u8 pending = r8(kPendingTicks); pending < 2U) w8(kPendingTicks, pending + 1U);
    w8(kInterrupts, r8(kInterrupts) + 1U);
    w8(kSampleEnds, sample_end_flags);
}

bool SoundDriver::tick() {
    const u8 pending = r8(kPendingTicks);
    if (stopped_ || pending == 0U) return false;
    w8(kPendingTicks, pending - 1U);
    w8(kElapsed, r8(kInterrupts));
    w8(kInterrupts, 0U);
    main_loop_pass();
    return true;
}

}  // namespace mslug2::recomp
