#pragma once
#include <array>
#include <vector>

namespace mbl
{
enum MetricKind { MetricLUFSM = 0, MetricVU = 1, MetricRMS = 2, MetricPeak = 3 };
enum ConsoleKind { ConsoleAuto = 0, ConsoleLab = 1, Console4K = 2, Console73 = 3, ConsoleUS = 4 };
enum ViewKind { ViewTargetGate = 0, ViewAnchorDelta = 1, ViewCrestMatrix = 2 };

struct GenreSpec
{
    const char* shortName;
    const char* titleJa;
    const char* titleEn;
    std::array<double, 4> deltaDb; // Target offsets [Kick, Bass, Snare, Vocal] relative to Kick = 0.0 dB
    int defaultConsole;            // 1: Lab Dark, 2: 4K Solid-State, 3: 73 Class-A, 4: US Discrete
    const char* consoleLabel;
    const char* guideJa;
    const char* guideEn;
    const char* whyJa;
    const char* whyEn;
};

inline const std::vector<GenreSpec>& genres()
{
    static const std::vector<GenreSpec> G =
    {
        { "Flat", "Flat（基礎：4トラック同音量）", "Flat (Foundation: Equal Level)",
          { 0.0, 0.0, 0.0, 0.0 }, 1, "Lab Reference",
          "まず全フェーダーを 0 dB に置き、上部の INPUT GAIN ノブだけで 4 トラックすべてを基準値（−16 LUFS-M / 0 VU）に揃えます。",
          "Keep all Main Faders at 0 dB and use only the INPUT GAIN knobs to match all 4 tracks to the reference (−16 LUFS-M / 0 VU).",
          "同じ LUFS-M に揃えても、Snare は Peak が高く、Bass は RMS が高く、耳での前後感も音色ごとに違うことを基準耳として覚えます。",
          "Even at identical LUFS-M, Snare peaks much higher and Bass reads higher in RMS. Learn how equal loudness feels before styling." },

        { "J-Pop", "J-Pop（歌最優先バランス）", "J-Pop (Vocal-Forward Pop)",
          { 0.0, -1.5, +0.5, +3.0 }, 2, "4K Solid-State",
          "INPUT GAIN で揃えた状態から、Main Fader で Bass −1.5 / Snare +0.5 / Vocal +3.0 dB の段差を作ります。",
          "From matched Input Trim, set Main Faders to Kick 0.0, Bass −1.5, Snare +0.5, and Vocal +3.0 dB.",
          "歌詞とメロディが最優先で届くよう Vocal を +3 dB 前に出し、低域（Bass −1.5 dB）を整理して歌のスペースを空けます。ソリッドステート卓外装。",
          "Pushes Vocal +3 dB forward so lyrics cut clearly, while trimming Bass (−1.5 dB) to leave headroom. Paired with the 4K Solid-State desk." },

        { "K-Pop", "K-Pop（高密度・低域＆歌の両立）", "K-Pop (High-Impact Modern Pop)",
          { 0.0, -0.5, +0.5, +1.5 }, 2, "4K Solid-State",
          "Kick 0.0 / Bass −0.5 / Snare +0.5 / Vocal +1.5 dB にフェーダーを設定し、J-Pop との重心の違いを聴き比べます。",
          "Set Main Faders to Kick 0.0, Bass −0.5, Snare +0.5, and Vocal +1.5 dB, then A/B against J-Pop.",
          "J-Pop(+3 dB) よりリズム隊(Kick/Bass)の比重が高く、タイトな低域と Vocal(+1.5 dB) が同じ熱量で前に出るダンスポップのバランスです。",
          "Heavier Kick & Bass weight than J-Pop so the low-end groove and Vocal (+1.5 dB) hit with equal energy on a punchy 4K Solid-State console." },

        { "R&B", "R&B（深いベースと艶のある歌）", "R&B (Deep Pocket & Warm Vocal)",
          { 0.0, +0.5, -1.5, +2.0 }, 3, "73 Class-A",
          "Snare を −1.5 dB 奥に引き、Bass +0.5 dB と Vocal +2.0 dB で包容力のあるポケットを作ります。",
          "Tuck Snare back to −1.5 dB while lifting Bass (+0.5 dB) and Vocal (+2.0 dB) for a warm pocket.",
          "70年代英国クラスAトランス卓（ブルーグレー外装）のイメージ。スネアの鋭さを抑え、豊かな Bass がキックを包み込む重心を作ります。",
          "Evokes a classic UK Class-A console: Snare steps back (−1.5 dB) to open space while warm Bass (+0.5 dB) and Vocal (+2.0 dB) carry the groove." },

        { "EDM", "EDM（Kick & Sub Bass 主役）", "EDM (Club Kick & Bass Driven)",
          { 0.0, -0.5, -1.0, -1.0 }, 2, "4K Solid-State",
          "Kick(0.0 dB) と Bass(−0.5 dB) を最大にし、Snare(−1.0) と Lead/Vocal(−1.0) をリズムの壁の中に収めます。",
          "Keep Kick (0.0) and Bass (−0.5) dominant, tucking Snare (−1.0) and Lead/Vocal (−1.0) inside the rhythm wall.",
          "クラブフロアで体感する Kick と Sub Bass が絶対的な基準。リードや歌を上げすぎると逆にドロップの迫力が小さく聴こえます。",
          "In club music, Kick and Bass own the ceiling; raising Lead too high actually makes the drop feel smaller after loudness matching." },

        { "Hip-Hop", "Hip-Hop（808低域とラップの2軸）", "Hip-Hop (808 Low-End & Vocal)",
          { 0.0, -0.5, -1.0, +1.0 }, 2, "4K Solid-State",
          "Kick 0.0 / Bass −0.5 dB の太い土台の上に、Vocal を +1.0 dB 乗せ、Snare は −1.0 dB でコンパクトに置きます。",
          "Anchor Kick (0.0) and Bass (−0.5), place Vocal at +1.0 dB, and keep Snare compact at −1.0 dB.",
          "R&B より Kick がタイトに前に出て、Snare は鋭いアタックだけで抜けるため面積（LUFS）は −1.0 dB と小さめでも十分聴こえます。",
          "Tighter Kick presence than R&B; crisp Snare transients cut through even at −1.0 dB LUFS, leaving room for 808s and Vocal (+1.0 dB)." },

        { "Rock", "Rock（スネアの推進力と歌の拮抗）", "Rock (Backbeat Snare & Vocal)",
          { 0.0, -1.0, +1.5, +1.0 }, 3, "73 Class-A",
          "2拍・4拍の Snare を +1.5 dB まで押し出し、Vocal(+1.0 dB) と拮抗するバンドの推進力を作ります。",
          "Drive the backbeat Snare up to +1.5 dB so it matches and propels the Vocal (+1.0 dB) over Bass (−1.0 dB).",
          "ロックの躍動感はスネアの大きさと音抜けで決まります。73 Class-A 外装＋Console Color ON で中低域の厚みも試せます。",
          "Rock energy lives in the backbeat Snare (+1.5 dB) locking with Vocal (+1.0 dB). Try Console Color ON with the 73 Class-A desk." },

        { "IndiePop", "Indie Pop（親密で自然な溶け合い）", "Indie Pop (Intimate & Blended)",
          { 0.0, -0.5, 0.0, +1.5 }, 4, "US Discrete",
          "Kick 0.0 / Bass −0.5 / Snare 0.0 / Vocal +1.5 dB。J-Pop ほど歌を離さず、楽器の近くに歌を置きます。",
          "Set Kick 0.0, Bass −0.5, Snare 0.0, and Vocal +1.5 dB for an intimate, close-knit band blend.",
          "ウッドチーク付き米国ディスクリート卓イメージ。歌(+1.5 dB)が伴奏から浮きすぎず、部屋の空気感を共有する距離感になります。",
          "Paired with the wood-trimmed US Discrete desk: Vocal (+1.5 dB) sits close to the instruments rather than floating far in front." },

        { "IndieRock", "Indie Rock（歌をバンドの塊に馴染ませる）", "Indie Rock (Tucked Vocal & Raw Band)",
          { 0.0, 0.0, +1.0, -0.5 }, 4, "US Discrete",
          "Snare を +1.0 dB 立たせ、あえて Vocal を −0.5 dB に置いてリズムとバンドの塊の中に馴染ませます。",
          "Push Snare to +1.0 dB and deliberately tuck Vocal slightly to −0.5 dB inside the band wall.",
          "歌モノ＝常にボーカルが一番大きいとは限りません。Vocal を −0.5 dB 沈めることでガレージ／インディー特有の一体感が生まれます。",
          "Vocals don't always sit on top! Tucking Vocal to −0.5 dB beneath Snare (+1.0 dB) creates authentic indie/alternative band cohesion." }
    };
    return G;
}

// Default reference target in Step 1 (Pre-Fader Gain Staging) for each metric
inline double step1ReferenceTarget (int metric)
{
    switch (metric)
    {
        case MetricLUFSM: return -16.0; // -16.0 LUFS-M
        case MetricVU:    return 0.0;   // 0.0 VU (-18 dBFS sine reference)
        case MetricRMS:   return -16.0; // -16.0 dBFS RMS
        case MetricPeak:  return -8.0;  // -8.0 dBFS Sample Peak
        default:          return -16.0;
    }
}

inline double toleranceDb (int idx)
{
    static const double t[3] = { 1.5, 0.8, 0.3 };
    return t[std::max (0, std::min (2, idx))];
}

// Effective console model (1..4: Lab=1, 4K=2, 73=3, US=4) -> ConsoleDSP index (0..3)
inline int resolveConsoleSkin (int consoleChoice, int genreIdx)
{
    if (consoleChoice >= 1 && consoleChoice <= 4)
        return consoleChoice; // 1:Lab, 2:4K, 3:73, 4:US
    const auto& g = genres();
    const int gi = std::max (0, std::min ((int) g.size() - 1, genreIdx));
    return g[(size_t) gi].defaultConsole;
}

struct LessonStep
{
    const char* badgeJa; const char* badgeEn;
    const char* titleJa; const char* titleEn;
    const char* bodyJa;  const char* bodyEn;
    int recStage;   // 0: Step1 (Trim), 1: Step2 (Fader)
    int recMetric;  // MetricKind
    int recView;    // ViewKind
    int recGenre;   // 0..8
};

inline const std::vector<LessonStep>& lessons()
{
    static const std::vector<LessonStep> L =
    {
        { "LESSON 01 / 06", "LESSON 01 / 06",
          "Peak で4トラックを −8 dBFS に揃えてみよう",
          "Match all 4 tracks to −8 dBFS Peak",
          "1. [STEP 1: Input 同音量揃え] と基準メーター [Peak] を選びます。\n"
          "2. 4本の INPUT GAIN ノブを回して Peak を −8.0 dBFS に揃え、JUDGE を押します。\n"
          "→ 揃えて聴くと、アタックの鋭い Snare だけが小さく、持続音の Bass/Vocal が大きく聴こえることを確認！",
          "1. Select [STEP 1: Input Trim] and [Peak] meter.\n"
          "2. Turn the 4 INPUT GAIN knobs to match Peak at −8.0 dBFS and press JUDGE.\n"
          "-> Notice Snare sounds quiet while sustained Bass & Vocal sound loud!",
          0, MetricPeak, ViewTargetGate, 0 },

        { "LESSON 02 / 06", "LESSON 02 / 06",
          "VU と RMS で揃え、Crest（ピークの飛び出し）を見る",
          "Match by VU / RMS and observe Crest differences",
          "1. 基準メーターを [VU] に切り替え、4つの針が 0.0 VU 付近になるよう INPUT GAIN を調整します。\n"
          "2. 上部タブを [③ Crest Matrix] に切り替えてみましょう。\n"
          "→ 平均値（VU/RMS）で揃えると聴感は近づきますが、Snare の Peak（赤線）が大きく飛び出すことが分かります。",
          "1. Switch metric to [VU] and match all 4 needles near 0.0 VU using INPUT GAIN.\n"
          "2. Switch view to [③ Crest Matrix].\n"
          "-> Loudness feels closer, while Snare's Peak (red line) jumps high above RMS!",
          0, MetricVU, ViewCrestMatrix, 0 },

        { "LESSON 03 / 06", "LESSON 03 / 06",
          "LUFS-M で −16 LUFS にゲインステージング完了！",
          "Gain-stage all 4 tracks to −16.0 LUFS-M",
          "1. 基準メーターを [LUFS-M] にし、INPUT GAIN で全4トラックを −16.0 LUFS に揃えます（●揃いランプ点灯）。\n"
          "2. [Blind] を ON にして耳だけで揃え、JUDGE で答え合わせする耳トレも試せます。\n"
          "→ これで Fader 0 dB ＝ 全パート同ラウドネスの完璧な土台ができました！",
          "1. Select [LUFS-M] and adjust INPUT GAIN until all 4 tracks sit at −16.0 LUFS (TRIM LED green).\n"
          "2. Try [Blind] mode + [Randomize Input] to train your ears without looking!\n"
          "-> Now Fader 0 dB = matched loudness across every channel.",
          0, MetricLUFSM, ViewTargetGate, 0 },

        { "LESSON 04 / 06", "LESSON 04 / 06",
          "J-Pop と K-Pop をフェーダーで作って A/B 比較",
          "Build J-Pop vs K-Pop on Main Faders & A/B compare",
          "1. [STEP 2: Fader ジャンル差] に切り替え、INPUT GAIN は触らず縦フェーダーを動かします。\n"
          "2. [J-Pop]（Vocal +3.0 / Bass −1.5）を作って JUDGE → Snapshot [A] に保存。\n"
          "3. [K-Pop]（Vocal +1.5 / Bass −0.5）を作って Snapshot [B] に保存し、音量補正 ON で A/B 比較！",
          "1. Switch to [STEP 2: Genre Faders] and leave INPUT GAIN untouched.\n"
          "2. Dial in [J-Pop] (Vocal +3.0, Bass −1.5), press JUDGE, and store to Snapshot [A].\n"
          "3. Dial in [K-Pop] (Vocal +1.5, Bass −0.5), store to [B], and A/B with Loudness Match ON!",
          1, MetricLUFSM, ViewAnchorDelta, 2 },

        { "LESSON 05 / 06", "LESSON 05 / 06",
          "Hip-Hop と R&B：低域の重心とスネアの距離感",
          "Hip-Hop vs R&B: Low-end pocket & Snare depth",
          "1. [Hip-Hop]（Snare −1.0 / Vocal +1.0）と [R&B]（Bass +0.5 / Snare −1.5 / Vocal +2.0）を切り替えます。\n"
          "2. R&B ではコンソールが 73 Class-A 外装に変わります。[COLOR] ボタンを ON にして倍音の温かみも聴いてみましょう。",
          "1. Compare [Hip-Hop] (Snare −1.0, Vocal +1.0) against [R&B] (Bass +0.5, Snare −1.5, Vocal +2.0).\n"
          "2. Notice the desk switches to 73 Class-A; toggle [COLOR] ON to audition subtle transformer warmth.",
          1, MetricLUFSM, ViewAnchorDelta, 3 },

        { "LESSON 06 / 06", "LESSON 06 / 06",
          "Rock / Indie Pop / Indie Rock：ボーカルの前後感",
          "Rock, Indie Pop & Indie Rock: Vocal placement",
          "1. [Rock]（Snare +1.5 / Vocal +1.0）、[Indie Pop]（Vocal +1.5）、[Indie Rock]（Snare +1.0 / Vocal −0.5）を比較します。\n"
          "→ あえてボーカルを −0.5 dB 沈める Indie Rock で、バンドの塊感がどう変わるか聴き比べましょう！",
          "1. Compare [Rock] (Snare +1.5), [Indie Pop] (Vocal +1.5), and [Indie Rock] (Snare +1.0, Vocal −0.5).\n"
          "-> Hear how tucking Vocal to −0.5 dB glues it inside the raw band mix!",
          1, MetricLUFSM, ViewCrestMatrix, 8 }
    };
    return L;
}
} // namespace mbl
