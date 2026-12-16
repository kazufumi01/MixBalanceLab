#pragma once
// Mix Study Note 060 Balance — track roles and A/B/C volume groups.
//   Group A = foundation and lead (Kick, Snare, Bass, Vocal, Drum Loop)
//   Group B = main backing (Hi-Hat, Inst 1: guitar / keys / chords)
//   Group C = colour (Inst 2: pad, Inst 3: obligato / FX)
#include <array>

namespace ms60
{
constexpr int kTracks = 8;

enum Role { RKick = 0, RSnare, RHat, RLoop, RBass, RVocal, RInst1, RInst2, RInst3, ROff, kNumRoles };

inline int roleGroup (int r)
{
    switch (r)
    {
        case RKick: case RSnare: case RBass: case RVocal: case RLoop: return 0;
        case RHat: case RInst1: return 1;
        case RInst2: case RInst3: return 2;
        default: return -1;
    }
}

inline const char* roleName (int r, bool ja)
{
    static const char* j[] { "Kick", "Snare", "Hi-Hat", "Drum Loop", "Bass", "Vocal/Lead", "Inst 1", "Inst 2", "Inst 3", "Off" };
    static const char* e[] { "Kick", "Snare", "Hi-Hat", "Drum Loop", "Bass", "Vocal/Lead", "Inst 1", "Inst 2", "Inst 3", "Off" };
    r = r < 0 ? 0 : (r >= kNumRoles ? kNumRoles - 1 : r);
    return ja ? j[r] : e[r];
}

inline const char* roleHint (int r, bool ja)
{
    static const char* j[] { "キック", "スネア", "ハイハット", "キック・スネア・ハット混合", "ベース", "歌・メインのリード", "メインバッキング（ギター・鍵盤・コード）", "パッド・ストリングス", "オブリ・FX・飾り", "使わない" };
    static const char* e[] { "kick", "snare", "hi-hat", "mixed kick / snare / hat", "bass", "vocal / main lead", "main backing (guitar, keys, chords)", "pad, strings", "obligato, FX, colour", "not used" };
    r = r < 0 ? 0 : (r >= kNumRoles ? kNumRoles - 1 : r);
    return ja ? j[r] : e[r];
}

inline const char* groupLetter (int g) { static const char* l[] { "A", "B", "C" }; return (g >= 0 && g < 3) ? l[g] : "-"; }

inline const char* groupName (int g, bool ja)
{
    static const char* j[] { "A 土台と主役", "B 伴奏の中心", "C 彩り" };
    static const char* e[] { "A foundation & lead", "B main backing", "C colour" };
    if (g < 0 || g > 2) return ja ? "グループ外" : "no group";
    return ja ? j[g] : e[g];
}

// Track ids are fixed (one DAW instance per track id). Defaults: the order the tracks are listed in the Demo.
inline std::array<int, kTracks> defaultRoles() { return { RKick, RBass, RSnare, RHat, RVocal, RInst1, RInst2, RInst3 }; }
// Display order (left to right) = the order most mixes are laid out: drums, bass, backing, vocal. Values are track ids.
inline std::array<int, kTracks> defaultOrder() { return { 0, 2, 3, 1, 5, 6, 7, 4 }; }
} // namespace ms60
