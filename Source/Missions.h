#pragma once
// Mix Study Note 060 Balance — genre table and mission table (8 tracks, A/B/C groups).
//   Ch 1: Flat (put a broken part back to the same loudness as the Kick)
//   Ch 2: build a genre balance in steps: group A first, then B and C
//   Ch 3: rebuild a hidden genre balance by ear (the numbers stay hidden until Reveal)
//   Ch 4: small steps (Indie Pop → Indie Rock)
//   Ch 9: free practice (4–8 tracks on DAW tracks or the Demo stems; assign, move, Solo / Cut)
// Scoring is on the result: each track's loudness relative to the reference (the Kick, or the Drum Loop when there is no Kick).
#include <juce_core/juce_core.h>
#include "LabMission.h"
#include "Roles.h"
#include <vector>
#include <array>

namespace ms60
{
using T = jpk::lab::Text;

struct Genre
{
    const char* name;
    std::array<float, kNumRoles> delta;   // dB vs the reference, indexed by Role
    T why;
};

// {Kick, Snare, Hat, Loop, Bass, Vocal, Inst1, Inst2, Inst3, Off}
inline Genre makeGenre (const char* n, float bass, float snare, float vocal, float hat, float i1, float i2, float i3, T why)
{
    return { n, { 0.0f, snare, hat, 0.0f, bass, vocal, i1, i2, i3, 0.0f }, why };
}

inline const std::vector<Genre>& genres()
{
    static const std::vector<Genre> g {
        makeGenre ("Flat", 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                   T { "全トラックを同じラウドネスに。ここが基準の耳になります。Snare は Peak が高く、Bass は低いので、同じ LUFS でも聴こえ方は違います。",
                       "All tracks at the same loudness: the reference for your ears. Snare peaks higher and Bass sits lower, so equal LUFS still sounds different." }),
        makeGenre ("J-Pop", -1.5f, 0.5f, 3.0f, -3.0f, -2.5f, -5.0f, -5.0f,
                   T { "歌詞が最優先で届くよう Vocal を +3 dB 前に出し、Bass を −1.5 dB 下げて歌のスペースを空けます。B・C は A の後ろに控えます。",
                       "Vocal +3 dB so the lyrics come first; Bass −1.5 dB to leave room for the voice. B and C stay behind A." }),
        makeGenre ("K-Pop", -0.5f, 0.5f, 1.5f, -2.5f, -2.0f, -4.5f, -4.0f,
                   T { "J-Pop よりリズム隊の比重が高く、タイトな低域と Vocal（+1.5 dB）が同じ熱量で前に出ます。",
                       "More weight on the rhythm section than J-Pop: tight low end and the Vocal (+1.5 dB) hit with the same energy." }),
        makeGenre ("R&B", 0.5f, -1.5f, 2.0f, -3.5f, -3.0f, -4.0f, -5.5f,
                   T { "Snare を −1.5 dB 奥に置き、Bass +0.5 dB と Vocal +2.0 dB で包み込むポケットを作ります。",
                       "Snare tucked back (−1.5 dB); Bass +0.5 and Vocal +2.0 dB make a warm pocket." }),
        makeGenre ("EDM", -0.5f, -1.0f, -1.0f, -2.0f, -3.0f, -5.0f, -3.5f,
                   T { "Kick と Bass が天井。リードを上げすぎると、音量をそろえたときにドロップが小さく聴こえます。",
                       "Kick and Bass own the ceiling. Push the lead too far and the drop sounds smaller once loudness is matched." }),
        makeGenre ("Hip-Hop", -0.5f, -1.0f, 1.0f, -3.0f, -3.5f, -5.5f, -5.0f,
                   T { "Kick と Bass の太い土台に Vocal を +1.0 dB。Snare はアタックで抜けるので −1.0 dB でも聴こえます。",
                       "A heavy Kick/Bass floor with the Vocal at +1.0 dB. The Snare cuts with its attack, so −1.0 dB is enough." }),
        makeGenre ("Rock", -1.0f, 1.5f, 1.0f, -3.5f, -1.5f, -5.5f, -4.5f,
                   T { "ロックの推進力はバックビートの Snare。+1.5 dB で Vocal（+1.0 dB）と拮抗させ、ギター（Inst 1）は B の中でも前に出します。",
                       "Rock drive lives in the backbeat Snare: +1.5 dB, level with the Vocal (+1.0 dB); the guitar (Inst 1) sits forward inside B." }),
        makeGenre ("Indie Pop", -0.5f, 0.0f, 1.5f, -3.0f, -2.0f, -4.5f, -4.5f,
                   T { "J-Pop ほど歌を離さず、楽器のすぐ近くに Vocal（+1.5 dB）を置く親密なバランス。",
                       "Vocal (+1.5 dB) sits close to the band instead of floating in front: an intimate blend." }),
        makeGenre ("Indie Rock", 0.0f, 1.0f, -0.5f, -3.0f, -1.0f, -5.0f, -5.5f,
                   T { "歌が一番大きいとは限りません。Vocal を −0.5 dB 沈め、ギターを前に出すと、バンドの塊に馴染みます。",
                       "The vocal isn't always the loudest: at −0.5 dB with the guitar forward it melts into the band." }),
    };
    return g;
}

enum class Kind { Fader, Free };
enum GroupMask { GroupA = 1, GroupB = 2, GroupC = 4, GroupAll = 7 };

struct Mission
{
    const char* code;
    T title, goal, how;          // how = "first move", always shown
    std::array<T, 2> hints;      // hint 2: {v} = the moves still needed
    T explain;
    Kind kind = Kind::Fader;
    int genre = 0;               // target genre (−1: hidden, picked from the pool)
    std::vector<int> pool {};
    int start = 0;               // fader start: genre index (0 = all at 0 dB) ...
    int startMask = GroupAll;    // ... for the tracks of these groups (the others start at 0 dB)
    int scoreMask = GroupAll;    // groups that are scored
    bool broken = false;         // one track comes in at a hidden wrong level
    bool demoOnly = false;       // needs the Demo stems (hidden levels / hidden genre)
    float tolerance = 0.4f;      // advanced tolerance, dB (groups B and C get ×1.5: they are quieter and harder to judge)
};

inline const std::vector<Mission>& missions()
{
    static const std::vector<Mission> m {
        { "1-1", T { "崩れたトラックを Flat に戻す", "Put the broken track back to Flat" },
          T { "1 トラックだけ録音レベルがずれています。耳とメーターで見つけ、フェーダーで 8 トラックを同じラウドネス（Kick 比 0 dB）に戻す",
              "One track came in at the wrong level. Find it by ear and on the meters, and bring all eight tracks to the same loudness (0 dB vs the Kick)" },
          T { "▶ で再生。右の表の「Kick 比」を見て、0 から一番離れたトラックのフェーダーを動かします。",
              "Press ▶. In the table on the right, find the track furthest from 0 in \"vs Kick\" and move its fader." },
          { T { "Kick 比が +4 dB なら、そのトラックのフェーダーを −4 dB 下げます。", "If a track reads +4 dB vs Kick, pull its fader down 4 dB." },
            T { "残りの動き：{v}", "Still to move: {v}" } },
          T { "Flat は「全トラック同じラウドネス」。ここが各ジャンルの段差を測るゼロ点です。録音レベルのずれはフェーダーでも直せますが、本来は MSN010 の Input Gain で先にそろえます。",
              "Flat = every track at the same loudness: the zero point for every genre step. A bad recording level can be fixed on the fader, but normally Input Gain (MSN010) does it first." },
          Kind::Fader, 0, {}, 0, GroupAll, GroupAll, true, true, 0.4f },

        { "2-1", T { "グループ A を作る：J-Pop", "Build group A: J-Pop" },
          T { "Kick・Snare・Bass・Vocal（グループ A）を Kick 比で Bass −1.5／Snare +0.5／Vocal +3.0 dB にする。B・C は触らなくてよい",
              "Group A relative to the Kick: Bass −1.5, Snare +0.5, Vocal +3.0 dB. Leave B and C alone" },
          T { "ミックスは A（土台と主役）から作ります。A の 4 本を、各ストリップの金色の目標線に合わせます。",
              "Build the mix from A (foundation and lead). Move the four A tracks to their gold target lines." },
          { T { "段差は「Kick とのラウドネスの差」です。フェーダーの数字ではなく、Kick 比の数字を見ます。", "The step is the loudness difference to the Kick: read \"vs Kick\", not the fader number." },
            T { "残りの動き：{v}", "Still to move: {v}" } },
          genres()[1].why, Kind::Fader, 1, {}, 0, 0, GroupA, false, false, 0.4f },

        { "2-2", T { "B・C を足す：J-Pop", "Add B and C: J-Pop" },
          T { "A は作ってあります。Hi-Hat と Inst 1（B）を −3 dB 前後、Inst 2・3（C）を −5 dB 前後に置く。A の後ろに控えさせる",
              "A is done. Place Hi-Hat and Inst 1 (B) around −3 dB and Inst 2 and 3 (C) around −5 dB: behind A" },
          T { "B・C の色は薄く表示されます。フェーダーを動かすと A とのバランスが変わるので、Solo を外した全体で聴きます。",
              "B and C are drawn in paler colours. Moving them changes the balance with A, so listen with Solo off." },
          { T { "B は A のすぐ後ろ、C はさらに奥。C は B より小さく置きます。", "B sits just behind A, C further back. C is quieter than B." },
            T { "残りの動き：{v}", "Still to move: {v}" } },
          genres()[1].why, Kind::Fader, 1, {}, 1, GroupA, GroupAll, false, false, 0.5f },

        { "2-3", T { "K-Pop のバランスを作る", "Build a K-Pop balance" },
          T { "Bass −0.5／Snare +0.5／Vocal +1.5 dB。J-Pop より歌が 1.5 dB 低く、リズム隊が太い。B・C も合わせる",
              "Bass −0.5, Snare +0.5, Vocal +1.5 dB: the vocal 1.5 dB lower than J-Pop, a heavier rhythm section. Set B and C too" },
          T { "A → B → C の順に作ります。目標線に合わせたら、お手本の A/B で J-Pop との違いも聴いてみましょう。",
              "Work A → B → C. Meet the target lines, then use the A/B to hear how it differs from J-Pop." },
          { T { "Vocal を上げすぎると、J-Pop の重心になります。", "Push the Vocal too far and you are back at J-Pop." },
            T { "残りの動き：{v}", "Still to move: {v}" } },
          genres()[2].why, Kind::Fader, 2, {}, 0, 0, GroupAll, false, false, 0.5f },

        { "2-4", T { "Hip-Hop のバランスを作る", "Build a Hip-Hop balance" },
          T { "Bass −0.5／Snare −1.0／Vocal +1.0 dB。Snare を奥へ、歌はやや前へ。B・C も合わせる",
              "Bass −0.5, Snare −1.0, Vocal +1.0 dB: Snare back, vocal a little forward. Set B and C too" },
          T { "Snare を下げても抜けて聴こえるか、Solo を外した全体で確かめます。", "Check in the full mix (no Solo) that the Snare still cuts when it is lower." },
          { T { "Snare は Peak が高いので、ラウドネスが低くても聴こえます。", "The Snare peaks high, so it is heard even at a lower loudness." },
            T { "残りの動き：{v}", "Still to move: {v}" } },
          genres()[5].why, Kind::Fader, 5, {}, 0, 0, GroupAll, false, false, 0.5f },

        { "2-5", T { "Rock のバランスを作る", "Build a Rock balance" },
          T { "Bass −1.0／Snare +1.5／Vocal +1.0 dB。Snare が歌と並び、ギター（Inst 1）は B の中でも前に出る",
              "Bass −1.0, Snare +1.5, Vocal +1.0 dB: the Snare level with the vocal, the guitar (Inst 1) forward inside B" },
          T { "Snare を Kick より上げるのは Rock だけです。2・4 拍が前に出る感じを聴きます。", "Only Rock puts the Snare above the Kick. Listen for beats 2 and 4 pushing forward." },
          { T { "Snare と Vocal の差は 0.5 dB だけです。", "Snare and Vocal are only 0.5 dB apart." },
            T { "残りの動き：{v}", "Still to move: {v}" } },
          genres()[6].why, Kind::Fader, 6, {}, 0, 0, GroupAll, false, false, 0.5f },

        { "3-1", T { "耳で再現：大きな違い", "By ear: big differences" },
          T { "お手本（A）はどれかのジャンルのバランスです。数値は隠れています。A/B を聴き比べて、自分（B）を同じバランスにする",
              "The reference (A) is a genre balance with its numbers hidden. Compare A and B and make yours (B) match" },
          T { "下の［A お手本］と［B 自分］を切り替えて聴きます。音量はそろえてあるので、違いはバランスだけです。A グループから合わせます。",
              "Switch between [A reference] and [B yours] below. Loudness is matched, so only the balance differs. Start with group A." },
          { T { "まず Vocal、次に Snare、最後に Bass の順で比べると見つけやすいです。", "Compare Vocal first, then Snare, then Bass." },
            T { "候補は J-Pop／R&B／Rock のどれかです。", "It is one of J-Pop, R&B or Rock." } },
          T { "ジャンルの差は 1〜3 dB の段差の組み合わせです。Vocal と Snare の位置だけで、ジャンルの印象は大きく変わります。",
              "Genres differ by combinations of 1–3 dB steps. The Vocal and Snare positions alone change the impression a lot." },
          Kind::Fader, -1, { 1, 3, 6 }, 0, GroupAll, GroupAll, false, true, 0.7f },

        { "3-2", T { "耳で再現：近いジャンル", "By ear: close genres" },
          T { "お手本（A）は K-Pop／R&B／Hip-Hop のどれか。0.5〜1.5 dB の違いを聴き分けて再現する",
              "The reference (A) is K-Pop, R&B or Hip-Hop. Hear 0.5–1.5 dB differences and rebuild it" },
          T { "Solo で 1 トラックずつ A/B すると、小さな差が分かりやすくなります。", "Solo one track at a time while switching A/B: small steps become easier to hear." },
          { T { "R&B だけ Snare が奥（−1.5 dB）で、Bass が Kick より上（+0.5 dB）です。", "Only R&B has the Snare far back (−1.5 dB) and the Bass above the Kick (+0.5 dB)." },
            T { "K-Pop と Hip-Hop の違いは Snare（+0.5 と −1.0）です。", "K-Pop and Hip-Hop differ in the Snare (+0.5 vs −1.0)." } },
          T { "近いジャンルの違いは 1 トラック 1〜2 dB。ミックスの最後の 1 dB が、ジャンルの手触りを決めます。",
              "Close genres differ by 1–2 dB in one track. The last dB of a mix decides the genre's feel." },
          Kind::Fader, -1, { 2, 3, 5 }, 0, GroupAll, GroupAll, false, true, 0.7f },

        { "3-3", T { "耳で再現：全ジャンル", "By ear: any genre" },
          T { "お手本（A）は 8 ジャンルのどれか。耳だけでバランスを再現する", "The reference (A) is any of the 8 genres. Rebuild the balance by ear alone" },
          T { "［数値を隠す］をオンにすると、メーターも見ずに耳だけで練習できます。", "Switch on [Hide numbers] to practise without the meters too." },
          { T { "Vocal が Kick より下なら EDM か Indie Rock です。", "If the Vocal is below the Kick, it is EDM or Indie Rock." },
            T { "Snare が Kick より上なら J-Pop／K-Pop／Rock／Indie Rock のどれかです。", "If the Snare is above the Kick, it is J-Pop, K-Pop, Rock or Indie Rock." } },
          T { "ジャンルのバランスを耳で再現できれば、リファレンス曲を聴いたときに「どのトラックが何 dB 前か」を判断できます。",
              "If you can rebuild a genre balance by ear, you can hear on any reference track which track sits how many dB forward." },
          Kind::Fader, -1, { 1, 2, 3, 4, 5, 6, 7, 8 }, 0, GroupAll, GroupAll, false, true, 0.7f },

        { "4-1", T { "小さな段差：Indie Pop → Indie Rock", "Small steps: Indie Pop → Indie Rock" },
          T { "Indie Pop のバランスから始めて、Indie Rock（Snare +1.0／Vocal −0.5／Inst 1 −1.0 dB ほか）へ。許容は ±0.35 dB（上級）",
              "Start from Indie Pop and move to Indie Rock (Snare +1.0, Vocal −0.5, Inst 1 −1.0 dB and more). Tolerance ±0.35 dB (Advanced)" },
          T { "フェーダーは Indie Pop の位置に置いてあります。Vocal を 2 dB 下げ、Snare を 1 dB 上げ、Inst 1 を 1 dB 上げます。",
              "The faders start at Indie Pop. Bring the Vocal down 2 dB, the Snare up 1 dB and Inst 1 up 1 dB." },
          { T { "フェーダー下の数値をクリックすると、0.1 dB 単位で直接入力できます。", "Click the number under a fader to type a value in 0.1 dB steps." },
            T { "残りの動き：{v}", "Still to move: {v}" } },
          genres()[8].why, Kind::Fader, 8, {}, 7, GroupAll, GroupAll, false, false, 0.35f },

        { "9-1", T { "自由練習：8 トラック・ハブ", "Free practice: 8-track hub" },
          T { "DAW の最大 8 トラック（または Demo）で、ジャンルのバランスを試し、スナップショットで聴き比べる。役割の変更・並べ替え・ドラムループにも対応",
              "Try genre balances on up to eight DAW tracks (or the Demo) and compare them with snapshots. Roles, order and a drum loop are free to change" },
          T { "DAW 4-Track：トラックごとに 1 つずつ挿し、「このトラック」で番号を選びます。どの画面からでも全フェーダーを動かせます。",
              "DAW tracks: insert one instance per track and choose its number in \"This track\". Any window moves all the faders." },
          { T { "下のジャンルボタンで、そのジャンルの段差にフェーダーを置けます。", "The genre buttons below put the faders at that genre's steps." },
            T { "ストリップ上の ◀▶ で並べ替え、役割メニューで Drum Loop や Off に変えられます。", "◀▶ on a strip reorders it; the role menu switches it to Drum Loop or Off." } },
          T { "判定はありません。", "No judging." },
          Kind::Free, 0, {}, 0, GroupAll, 0, false, false, 0.4f },
    };
    return m;
}

inline int numMissions() { return (int) missions().size(); }
inline const Mission& missionAt (int i) { return missions()[(size_t) juce::jlimit (0, numMissions() - 1, i)]; }
/** The last mission (9-1, no judging) is the engine of My Mix; the Lessons list stops before it. */
inline int freeMission() { return numMissions() - 1; }
inline int numLessons() { return numMissions() - 1; }

struct Challenge
{
    int mission = 0;
    uint32_t seed = 1;
    int genre = 0;                                  // target genre (resolved for hidden missions)
    std::array<float, kTracks> hidden {};           // recording-level error per track (dB), Demo only
    int variation = 0;                              // Demo pattern
};

inline uint64_t splitmix (uint64_t x)
{
    x += 0x9e3779b97f4a7c15ull;
    x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ull;
    x = (x ^ (x >> 27)) * 0x94d049bb133111ebull;
    return x ^ (x >> 31);
}

inline Challenge makeChallenge (int mission, uint32_t seed)
{
    const auto& m = missionAt (mission);
    Challenge c; c.mission = juce::jlimit (0, numMissions() - 1, mission); c.seed = seed;
    juce::Random r ((juce::int64) splitmix (seed));
    c.variation = (int) (seed % 5u);
    c.genre = m.genre;
    if (m.genre < 0 && ! m.pool.empty()) c.genre = m.pool[(size_t) r.nextInt ((int) m.pool.size())];
    if (m.broken)
    {
        const int track = 1 + r.nextInt (kTracks - 1);             // any track but the Kick (track 0)
        const float mag = 3.0f + 0.5f * (float) r.nextInt (11);    // 3 … 8 dB
        c.hidden[(size_t) track] = r.nextBool() ? mag : -mag;
    }
    return c;
}
} // namespace ms60
