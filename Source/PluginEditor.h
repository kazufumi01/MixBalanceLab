#pragma once
// Mix Study Note 060 Balance — UI in the Mix Study Note layout (same colours, panels and placement as 010 / 020 / 025 / 065):
//   header / left: mission card + source + balance setup / centre: eight channel strips (role, order, fader, live meter,
//   vs-reference scale) and A/B + snapshots / right: meters + result (330 px).
//   Colour hue = kind of instrument; colour depth = volume group (A deep, B medium, C pale).
#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"
#include "ScalingEditor.h"

namespace ui
{
const juce::Colour kBg      (0xff15171b);
const juce::Colour kPanel   (0xff1d2026);
const juce::Colour kLine    (0xff2c3038);
const juce::Colour kText    (0xffe6e8ec);
const juce::Colour kMuted   (0xff8b919c);
const juce::Colour kAccent  (0xff5fd1c4);   // yours
const juce::Colour kDirty   (0xffe5785a);   // problem
const juce::Colour kClean   (0xff9aa3b5);   // reference / target
const juce::Colour kWarn    (0xff6fa0ff);
const juce::Colour kPass    (0xff7bd88f);
const juce::Colour kGold    (0xffe8c15a);
const juce::Colour kHint    (0xff9fd8ff);
const juce::Colour kWell    (0xff121418);
const juce::Colour kRed     (0xffef7a6e);

constexpr float kTextScale = 1.20f;
constexpr int kBrandW = 330;
inline juce::Font uiFont (float s, bool bold = false)
{
   #if JUCE_MAC
    return juce::Font (juce::FontOptions ("Hiragino Sans", s * kTextScale, bold ? juce::Font::bold : juce::Font::plain));
   #else
    return juce::Font (juce::FontOptions (s * kTextScale, bold ? juce::Font::bold : juce::Font::plain));
   #endif
}
inline juce::Font monoFont (float s, bool bold = false)
{
   #if JUCE_MAC
    return juce::Font (juce::FontOptions ("Menlo", s, bold ? juce::Font::bold : juce::Font::plain));
   #else
    return juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), s, bold ? juce::Font::bold : juce::Font::plain));
   #endif
}

// hue = kind of instrument (drums orange, bass violet, vocal teal, Inst 1 blue, Inst 2 green, Inst 3 pink)
inline juce::Colour roleHue (int role)
{
    switch (role)
    {
        case ms60::RKick: case ms60::RSnare: case ms60::RHat: case ms60::RLoop: return juce::Colour (0xffe09a5f);
        case ms60::RBass:  return juce::Colour (0xffa08cf0);
        case ms60::RVocal: return juce::Colour (0xff5fd1c4);
        case ms60::RInst1: return juce::Colour (0xff6fa0ff);
        case ms60::RInst2: return juce::Colour (0xff7bd88f);
        case ms60::RInst3: return juce::Colour (0xffe58fb4);
        default:           return juce::Colour (0xff6b717c);
    }
}
// depth = volume group: A full colour, B 70 %, C 45 % (mixed towards the panel)
inline float groupDepth (int group) { return group == 0 ? 1.0f : (group == 1 ? 0.70f : (group == 2 ? 0.45f : 0.35f)); }
inline juce::Colour roleColour (int role) { return kPanel.interpolatedWith (roleHue (role), groupDepth (ms60::roleGroup (role))); }
}

class LabLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    LabLookAndFeel();
    void drawLinearSlider (juce::Graphics&, int, int, int, int, float, float, float, juce::Slider::SliderStyle, juce::Slider&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override;
    void drawComboBox (juce::Graphics&, int, int, bool, int, int, int, int, juce::ComboBox&) override;
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool, bool) override;
    juce::Font getTextButtonFont (juce::TextButton& b, int) override { return ui::uiFont (b.getProperties().getWithDefault ("small", false) ? 9.5f : 11.0f, true); }
    juce::Font getComboBoxFont (juce::ComboBox& c) override { return ui::uiFont (c.getProperties().getWithDefault ("small", false) ? 9.5f : 11.0f); }
    juce::Font getPopupMenuFont() override { return ui::uiFont (11.5f); }
    juce::Label* createSliderTextBox (juce::Slider&) override;
};

class BalanceView : public juce::Component, private juce::Timer
{
public:
    explicit BalanceView (BalanceProcessor&);
    ~BalanceView() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void tickForSnapshot() { proc.pumpForSnapshot(); timerCallback(); }

    ZoomButton zoom;
    std::function<void (int, int)> onBaseSizeChanged;
    static constexpr int kW = 1400, kH = 800;

private:
    static constexpr int NT = ms60::kTracks;
    void timerCallback() override;
    void refreshTexts();
    void refreshMissionBox();
    bool ja() const { return proc.isJapanese(); }
    juce::String tr (const char* j, const char* e) const { return juce::String::fromUTF8 (ja() ? j : e); }
    const ms60::Mission& mission() const { return ms60::missionAt (proc.getMission()); }
    float param (const char* id) const { return proc.apvts.getRawParameterValue (id)->load(); }
    int trackAt (int visualPos) const { return hs.order[(size_t) juce::jlimit (0, NT - 1, visualPos)]; }
    bool targetVisible() const { return mission().kind == ms60::Kind::Free || mission().genre >= 0 || proc.revealed; }
    bool targetShownFor (int track) const;
    bool numbersVisible() const { return ! proc.isBlind() || proc.revealed || (proc.hasJudged && ! proc.judgedStale); }
    void judge();
    void paintMyMixCard (juce::Graphics&, juce::Rectangle<int>);
    void paintGuide (juce::Graphics&, juce::Rectangle<int>);

    void paintHeader (juce::Graphics&);
    void paintCard (juce::Graphics&, juce::Rectangle<int>);
    void paintStrip (juce::Graphics&, int visualPos, juce::Rectangle<int>);
    void paintTools (juce::Graphics&, juce::Rectangle<int>);
    void paintMeters (juce::Graphics&, juce::Rectangle<int>);
    void paintResult (juce::Graphics&, juce::Rectangle<int>);
    juce::String criteriaText() const;
    juce::String movesText() const;
    juce::String coachText (const jpk::lab::ScoreResult&) const;
    const jpk::lab::ScoreResult& shownScore() const { return proc.isLiveScore() ? score : proc.judged; }

    BalanceProcessor& proc;
    LabLookAndFeel lnf;
    HubSnapshot hs;
    std::array<float, NT> delta {};
    bool deltaValid = false;

    juce::ComboBox missionBox, levelBox, sourceBox, slotBox, varBox;
    juce::TextButton modeMyBtn, modeLessonBtn;   // header: My Mix | Lessons
    std::vector<jpk::lab::GuideItem> guide;
    int lastMode = -1, guideTick = 0;
    juce::TextButton prevBtn, retryBtn, newBtn, nextBtn, revealBtn, langBtn, hintBtn, playBtn, judgeBtn, zeroBtn, refBtn, yourBtn, loopBtn, layoutBtn;
    juce::ToggleButton liveBtn, matchBtn, blindBtn;
    std::array<juce::Slider, NT> faders;
    std::array<juce::ComboBox, NT> roleBoxes;
    std::array<juce::TextButton, NT> leftBtns, rightBtns, soloBtns, cutBtns;
    std::array<juce::TextButton, 3> saveBtns, recallBtns;
    std::array<juce::TextButton, 9> genreBtns;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> aSource, aSlot;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> aMatch;

    juce::Rectangle<int> headerArea, cardArea, stripsArea, toolsArea, meterArea, resultArea;
    std::array<juce::Rectangle<int>, NT> stripAreas;
    jpk::lab::ScoreResult score;
    int lastMission = -1;
    uint32_t lastSeed = 0;
    std::array<float, NT> lastFader {};
    std::array<int, NT> shownRoles { -1, -1, -1, -1, -1, -1, -1, -1 };
    std::array<int, NT> shownOrder { -1, -1, -1, -1, -1, -1, -1, -1 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BalanceView)
};

class BalanceEditor : public ScalingEditor<BalanceView, BalanceProcessor>
{
public:
    explicit BalanceEditor (BalanceProcessor& p) : ScalingEditor (p, BalanceView::kW, BalanceView::kH, "MSN060") {}
};
