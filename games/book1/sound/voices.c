// Book 1's music voices, drum kit and wave patterns: The Broken Seal's, written by
// tools/gs-book1/gen_music.py: do not edit.
#include "macros.h"
#include "types.h"
// The voice groups (the sound library's ToneData): one row a voice, its kind, key, length and pan,
// then its sample, wave pattern, duty or sub-group, and its attack, decay, sustain and release.

#include "sdk/sound_driver_types.h"

#define VOICE_DIRECT(key, length, pan, sample, attack, decay, sustain, release)                    \
    {0, (key), (length), (pan), (sample), (attack), (decay), (sustain), (release)}
#define VOICE_DIRECT_FIXED(key, length, pan, sample, attack, decay, sustain, release)              \
    {TONEDATA_TYPE_FIX, (key), (length), (pan), (sample), (attack), (decay), (sustain), (release)}
#define VOICE_SQUARE1(key, length, pan, duty, attack, decay, sustain, release)                     \
    {CGB_CHANNEL_SWEEP_SQUARE,                                                                     \
     (key),                                                                                        \
     (length),                                                                                     \
     (pan),                                                                                        \
     (const void *)(u32)(duty),                                                                    \
     (attack),                                                                                     \
     (decay),                                                                                      \
     (sustain),                                                                                    \
     (release)}
#define VOICE_SQUARE1_ALT(key, length, pan, duty, attack, decay, sustain, release)                 \
    {CGB_CHANNEL_SWEEP_SQUARE | TONEDATA_TYPE_FIX,                                                 \
     (key),                                                                                        \
     (length),                                                                                     \
     (pan),                                                                                        \
     (const void *)(u32)(duty),                                                                    \
     (attack),                                                                                     \
     (decay),                                                                                      \
     (sustain),                                                                                    \
     (release)}
#define VOICE_SQUARE2_ALT(key, length, pan, duty, attack, decay, sustain, release)                 \
    {CGB_CHANNEL_SQUARE | TONEDATA_TYPE_FIX,                                                       \
     (key),                                                                                        \
     (length),                                                                                     \
     (pan),                                                                                        \
     (const void *)(u32)(duty),                                                                    \
     (attack),                                                                                     \
     (decay),                                                                                      \
     (sustain),                                                                                    \
     (release)}
#define VOICE_WAVE_ALT(key, length, pan, wave, attack, decay, sustain, release)                    \
    {CGB_CHANNEL_WAVE | TONEDATA_TYPE_FIX,                                                         \
     (key),                                                                                        \
     (length),                                                                                     \
     (pan),                                                                                        \
     (wave),                                                                                       \
     (attack),                                                                                     \
     (decay),                                                                                      \
     (sustain),                                                                                    \
     (release)}
#define VOICE_NOISE_ALT(key, length, pan, width, attack, decay, sustain, release)                  \
    {CGB_CHANNEL_NOISE | TONEDATA_TYPE_FIX,                                                        \
     (key),                                                                                        \
     (length),                                                                                     \
     (pan),                                                                                        \
     (const void *)(u32)(width),                                                                   \
     (attack),                                                                                     \
     (decay),                                                                                      \
     (sustain),                                                                                    \
     (release)}
#define VOICE_DRUMS(table) {0x80, 0, 0, 0, (table), 0, 0, 0, 0}
extern const struct WaveData Book1SoundWaveCelesta[];
extern const struct WaveData Book1SoundWaveNylonGuitar[];
extern const struct WaveData Book1SoundWaveFingerBass[];
extern const struct WaveData Book1SoundWavePizzicatoStrings[];
extern const struct WaveData Book1SoundWaveHarp[];
extern const struct WaveData Book1SoundWaveTimpani[];
extern const struct WaveData Book1SoundWaveStrings[];
extern const struct WaveData Book1SoundWaveChoir[];
extern const struct WaveData Book1SoundWaveTrumpet[];
extern const struct WaveData Book1SoundWaveBrass[];
extern const struct WaveData Book1SoundWaveOboe[];
extern const struct WaveData Book1SoundWavePiccolo[];
extern const struct WaveData Book1SoundWaveFlute[];
extern const struct WaveData Book1SoundWavePanFlute[];
extern const struct WaveData Book1SoundWaveBassDrum[];
extern const struct WaveData Book1SoundWaveSnare[];
extern const struct WaveData Book1SoundWaveTom[];
extern const struct WaveData Book1SoundWaveClosedHiHat[];
extern const struct WaveData Book1SoundWaveCrashCymbal[];
extern const struct WaveData Book1SoundWaveRideCymbal[];
extern const struct WaveData SoundWaveSwitch[];
extern const struct WaveData SoundWaveRumble[];
extern const struct WaveData SoundWaveCrash[];
extern const struct WaveData SoundWavePsynergySparkle[];
extern const struct WaveData SoundWaveRoar[];
extern const struct WaveData SoundWaveThunder[];
extern const struct WaveData SoundWaveCurse[];
extern const struct WaveData SoundWaveBoom[];
extern const struct WaveData SoundWaveBell[];
extern const struct WaveData SoundWaveDrip[];
extern const struct WaveData SoundWaveChime[];
extern const struct WaveData SoundWaveColossoLettering[];
extern const u8              Book1SoundSynthPulse0[];
extern const u8              Book1SoundSynthPulse1[];
extern const u8              Book1SoundSynthPulse2[];
extern const u8              Book1SoundSynthSaw[];
extern const u8              Book1SoundSynthTriangle[];
extern const u8              Book1SoundCgbWavePickBass[16];
extern const u8              Book1SoundCgbWaveSquare[16];
extern const struct ToneData Book1SoundDrumVoices[16];
// clang-format off
const u8 ALIGNED(4) Book1SoundCgbWavePickBass[16] = {
    0x84, 0x10, 0x01, 0x22, 0x34, 0x57, 0x89, 0xab, 0xcb, 0xcb, 0xac, 0xaa, 0x9b, 0x8a, 0xbe, 0xea,
};
const u8 ALIGNED(4) Book1SoundCgbWaveSquare[16] = {
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
};
// clang-format on
// The music's voices, in General MIDI's program order.
const struct ToneData        Book1SoundBgmVoices[128] = {
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_DIRECT(60, 0, 0, Book1SoundWaveCelesta, 255, 0, 255, 165),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_DIRECT(60, 0, 0, Book1SoundWaveNylonGuitar, 255, 0, 255, 165),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_DIRECT(60, 0, 0, Book1SoundWaveFingerBass, 255, 0, 255, 165),
    VOICE_WAVE_ALT(60, 0, 0, Book1SoundCgbWavePickBass, 0, 2, 3, 3),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_DIRECT(60, 0, 0, Book1SoundWavePizzicatoStrings, 255, 0, 255, 165),
    VOICE_DIRECT(60, 0, 0, Book1SoundWaveHarp, 255, 0, 255, 165),
    VOICE_DIRECT(60, 0, 0, Book1SoundWaveTimpani, 255, 0, 255, 165),
    VOICE_DIRECT(60, 0, 0, Book1SoundWaveStrings, 255, 0, 255, 216),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_DIRECT(60, 0, 0, Book1SoundWaveChoir, 255, 0, 255, 165),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_DIRECT(60, 0, 0, Book1SoundWaveTrumpet, 255, 0, 255, 165),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_DIRECT(60, 0, 0, Book1SoundWaveBrass, 255, 0, 255, 165),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_DIRECT(60, 0, 0, Book1SoundWaveOboe, 255, 0, 255, 165),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_DIRECT(60, 0, 0, Book1SoundWavePiccolo, 255, 0, 255, 165),
    VOICE_DIRECT(60, 0, 0, Book1SoundWaveFlute, 255, 0, 255, 165),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_DIRECT(60, 0, 0, Book1SoundWavePanFlute, 255, 0, 255, 165),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_DIRECT(60, 0, 0, Book1SoundSynthPulse0, 85, 165, 193, 178),
    VOICE_DIRECT(60, 0, 0, Book1SoundSynthPulse1, 85, 165, 193, 178),
    VOICE_DIRECT(60, 0, 0, Book1SoundSynthPulse2, 85, 165, 193, 178),
    VOICE_DIRECT(60, 0, 0, Book1SoundSynthSaw, 85, 165, 167, 178),
    VOICE_DIRECT(60, 0, 0, Book1SoundSynthTriangle, 85, 127, 218, 165),
    VOICE_DIRECT(60, 0, 0, Book1SoundSynthPulse0, 22, 165, 193, 195),
    VOICE_DIRECT(60, 0, 0, Book1SoundSynthPulse1, 22, 165, 193, 195),
    VOICE_DIRECT(60, 0, 0, Book1SoundSynthPulse2, 22, 165, 193, 195),
    VOICE_DIRECT(60, 0, 0, Book1SoundSynthSaw, 22, 165, 167, 195),
    VOICE_DIRECT(60, 0, 0, Book1SoundSynthTriangle, 22, 127, 218, 195),
    VOICE_DIRECT(60, 0, 0, Book1SoundSynthPulse0, 255, 235, 90, 178),
    VOICE_DIRECT(60, 0, 0, Book1SoundSynthPulse1, 255, 235, 90, 178),
    VOICE_DIRECT(60, 0, 0, Book1SoundSynthPulse2, 255, 235, 90, 178),
    VOICE_DIRECT(60, 0, 0, Book1SoundSynthSaw, 255, 235, 103, 178),
    VOICE_DIRECT(60, 0, 0, Book1SoundSynthTriangle, 255, 235, 103, 165),
    VOICE_DIRECT(60, 0, 0, Book1SoundSynthPulse0, 255, 127, 90, 165),
    VOICE_DIRECT(60, 0, 0, Book1SoundSynthPulse0, 255, 127, 90, 165),
    VOICE_DIRECT(60, 0, 0, Book1SoundSynthPulse2, 255, 127, 90, 165),
    VOICE_DIRECT(60, 0, 0, Book1SoundSynthSaw, 255, 127, 90, 165),
    VOICE_DIRECT(60, 0, 0, Book1SoundSynthTriangle, 255, 127, 103, 165),
    VOICE_SQUARE1_ALT(60, 0, 0, 3, 0, 1, 7, 0),
    VOICE_SQUARE2_ALT(60, 0, 0, 3, 0, 1, 7, 0),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_DRUMS(Book1SoundDrumVoices - 36),
};

// The drum kit, one voice a key from key 35, in General MIDI's percussion order: bass drums, side
// stick, snares and clap, then the toms (one sample pitched and panned apart) among the hi-hats,
// the crash and the ride.
const struct ToneData Book1SoundDrumVoices[16] = {
    VOICE_DIRECT_FIXED(60, 0, 192, Book1SoundWaveBassDrum, 255, 0, 255, 216),
    VOICE_DIRECT_FIXED(60, 0, 192, Book1SoundWaveBassDrum, 255, 0, 255, 216),
    VOICE_DIRECT_FIXED(60, 0, 192, Book1SoundWaveSnare, 255, 0, 255, 216),
    VOICE_DIRECT_FIXED(60, 0, 192, Book1SoundWaveSnare, 255, 0, 255, 216),
    VOICE_DIRECT_FIXED(60, 0, 192, Book1SoundWaveSnare, 255, 0, 255, 216),
    VOICE_DIRECT(55, 0, 160, Book1SoundWaveTom, 255, 0, 255, 216),
    VOICE_DIRECT_FIXED(60, 0, 192, Book1SoundWaveClosedHiHat, 255, 0, 255, 216),
    VOICE_DIRECT_FIXED(60, 0, 192, Book1SoundWaveTom, 255, 0, 255, 216),
    VOICE_DIRECT_FIXED(60, 0, 192, Book1SoundWaveTom, 255, 0, 255, 216),
    VOICE_DIRECT_FIXED(60, 0, 192, Book1SoundWaveTom, 255, 0, 255, 216),
    VOICE_DIRECT_FIXED(60, 0, 192, Book1SoundWaveTom, 255, 0, 255, 216),
    VOICE_DIRECT_FIXED(60, 0, 192, Book1SoundWaveTom, 255, 0, 255, 216),
    VOICE_DIRECT(65, 0, 224, Book1SoundWaveTom, 255, 0, 255, 216),
    VOICE_DIRECT_FIXED(60, 0, 192, Book1SoundWaveCrashCymbal, 255, 0, 255, 216),
    VOICE_DIRECT_FIXED(60, 0, 192, Book1SoundWaveCrashCymbal, 255, 0, 255, 216),
    VOICE_DIRECT_FIXED(60, 0, 192, Book1SoundWaveRideCymbal, 255, 0, 255, 216),
};

// The sound effects' voices.
const struct ToneData Book1SoundSeVoices[81] = {
    VOICE_SQUARE1_ALT(60, 0, 0, 2, 0, 4, 0, 4),
    VOICE_SQUARE1_ALT(60, 0, 0, 2, 0, 4, 0, 2),
    VOICE_SQUARE1_ALT(60, 0, 0, 2, 0, 4, 0, 0),
    VOICE_SQUARE1_ALT(60, 0, 0, 2, 0, 7, 15, 7),
    VOICE_SQUARE2_ALT(60, 0, 0, 2, 0, 4, 0, 4),
    VOICE_SQUARE2_ALT(60, 0, 0, 2, 0, 4, 0, 2),
    VOICE_SQUARE2_ALT(60, 0, 0, 2, 0, 4, 0, 0),
    VOICE_SQUARE2_ALT(60, 0, 0, 2, 0, 7, 15, 7),
    VOICE_SQUARE1_ALT(60, 0, 0, 3, 0, 1, 9, 4),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_SQUARE1_ALT(60, 0, 0, 3, 0, 4, 0, 4),
    VOICE_SQUARE1_ALT(60, 0, 0, 3, 0, 4, 0, 2),
    VOICE_SQUARE1_ALT(60, 0, 0, 3, 0, 4, 0, 0),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_NOISE_ALT(60, 0, 0, 0, 0, 4, 0, 4),
    VOICE_NOISE_ALT(60, 0, 0, 0, 0, 4, 0, 2),
    VOICE_NOISE_ALT(60, 0, 0, 0, 0, 4, 0, 0),
    VOICE_NOISE_ALT(60, 0, 0, 0, 0, 7, 15, 7),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_NOISE_ALT(60, 0, 0, 1, 0, 4, 0, 4),
    VOICE_NOISE_ALT(60, 0, 0, 1, 0, 4, 0, 2),
    VOICE_NOISE_ALT(60, 0, 0, 1, 0, 4, 0, 0),
    VOICE_NOISE_ALT(60, 0, 0, 1, 0, 7, 15, 7),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_NOISE_ALT(60, 0, 0, 1, 0, 4, 0, 4),
    VOICE_NOISE_ALT(60, 0, 0, 1, 0, 4, 0, 2),
    VOICE_NOISE_ALT(60, 0, 0, 1, 0, 4, 0, 0),
    VOICE_NOISE_ALT(60, 0, 0, 0, 2, 0, 15, 2),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_SQUARE1_ALT(60, 0, 0, 2, 1, 6, 0, 6),
    VOICE_WAVE_ALT(60, 0, 0, Book1SoundCgbWaveSquare, 0, 4, 0, 2),
    VOICE_NOISE_ALT(60, 0, 0, 0, 2, 7, 10, 7),
    VOICE_NOISE_ALT(60, 0, 0, 0, 0, 7, 4, 3),
    VOICE_NOISE_ALT(60, 0, 0, 0, 5, 2, 6, 6),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_DIRECT(60, 0, 0, SoundWaveSwitch, 255, 0, 255, 0),
    VOICE_DIRECT(60, 0, 0, SoundWaveRumble, 255, 0, 255, 204),
    VOICE_DIRECT(60, 0, 0, SoundWaveCrash, 255, 0, 255, 216),
    VOICE_DIRECT(60, 0, 0, SoundWavePsynergySparkle, 255, 0, 255, 216),
    VOICE_DIRECT(60, 0, 0, SoundWaveRoar, 255, 0, 255, 216),
    VOICE_DIRECT(60, 0, 0, SoundWaveThunder, 255, 0, 255, 188),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_DIRECT(60, 0, 0, SoundWaveCurse, 255, 0, 255, 204),
    VOICE_DIRECT(60, 0, 0, SoundWaveBoom, 255, 0, 255, 204),
    VOICE_DIRECT(60, 0, 0, SoundWaveBell, 255, 188, 154, 226),
    VOICE_DIRECT(60, 0, 0, Book1SoundSynthPulse2, 64, 232, 0, 232),
    VOICE_DIRECT(60, 0, 0, Book1SoundSynthPulse2, 64, 232, 0, 195),
    VOICE_DIRECT(60, 0, 0, Book1SoundSynthPulse2, 64, 232, 0, 0),
    VOICE_DIRECT(60, 0, 0, Book1SoundSynthPulse2, 64, 0, 255, 0),
    VOICE_DIRECT(60, 0, 0, Book1SoundSynthPulse1, 64, 0, 255, 0),
    VOICE_DIRECT(60, 0, 0, Book1SoundSynthPulse1, 64, 232, 0, 232),
    VOICE_DIRECT(60, 0, 0, Book1SoundSynthPulse1, 64, 232, 0, 195),
    VOICE_DIRECT(60, 0, 0, Book1SoundSynthPulse0, 64, 232, 0, 0),
    VOICE_DIRECT(60, 0, 0, Book1SoundSynthPulse1, 64, 0, 255, 0),
    VOICE_DIRECT(60, 0, 0, Book1SoundSynthPulse0, 64, 0, 255, 0),
    VOICE_DIRECT(60, 0, 0, SoundWaveDrip, 255, 0, 255, 204),
    VOICE_DIRECT(60, 0, 0, SoundWaveChime, 255, 242, 28, 165),
    VOICE_DIRECT(60, 0, 0, SoundWaveColossoLettering, 255, 0, 255, 226),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_SQUARE1(60, 0, 0, 2, 0, 0, 15, 0),
    VOICE_SQUARE1_ALT(60, 0, 0, 0, 0, 6, 0, 3),
};
