// Copyright (c) Johan Plus Kei, Kazufumi Nishida
#pragma once
// Mix Study Note 060 Balance — UI in the JPK "Flat Instrument" design (jpk-lab-core JpkFlat.h / JpkTokens.h, spec ~/Developer/_design/jpk-component-spec-v1.md).
//   top bar | left: mission / source / listen | centre: eight channel strips + A/B, snapshots, genres | right: READOUT (per-track table), JUDGE.
#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"
#include "JpkFlat.h"
#include "ScalingEditor.h"

namespace ui
{
// hue = kind of instrument, shown only as a thin rule on top of a strip (colour depth = volume group A/B/C)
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
inline float groupDepth (int group) { return group == 0 ? 1.0f : (group == 1 ? 0.70f : (group == 2 ? 0.45f : 0.35f)); }
}

// flat console fader (only used on the eight faders)
class FaderLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    FaderLookAndFeel()
    {
        setColour (juce::Slider::textBoxTextColourId, jpk::flat::col::text);
        setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        setColour (juce::Slider::textBoxBackgroundColourId, jpk::flat::col::ring);
    }
    void drawLinearSlider (juce::Graphics&, int, int, int, int, float, float, float, juce::Slider::SliderStyle, juce::Slider&) override;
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
    void previewHelp (int i) { juce::Component* t[] { &stopBtn, &judgeBtn, &refBtn, &demoBtn }; help.previewFor (*t[juce::jlimit (0, 3, i)]); }

    ZoomButton zoom;
    std::function<void (int, int)> onBaseSizeChanged;
    static constexpr int kW = 1640, kH = 920;

private:
    static constexpr int NT = ms60::kTracks;
    using FB = jpk::flat::FlatButton;
    void timerCallback() override;
    void refreshTexts();
    void refreshPicker();
    bool ja() const { return proc.isJapanese(); }
    juce::String tr (const char* j, const char* e) const { return juce::String::fromUTF8 (ja() ? j : e); }
    const ms60::Mission& mission() const { return ms60::missionAt (proc.getMission()); }
    float param (const char* id) const { return proc.apvts.getRawParameterValue (id)->load(); }
    int trackAt (int visualPos) const { return hs.order[(size_t) juce::jlimit (0, NT - 1, visualPos)]; }
    bool targetVisible() const { return mission().kind == ms60::Kind::Free || mission().genre >= 0 || proc.revealed; }
    bool targetShownFor (int track) const;
    bool numbersVisible() const { return ! proc.isBlind() || proc.revealed || (proc.hasJudged && ! proc.judgedStale); }
    void setSource (int s);
    void judge();
    void setupHelp();
    void paintLeftLesson (juce::Graphics&);
    void paintLeftMyMix (juce::Graphics&);
    void paintGuide (juce::Graphics&);
    void paintStrip (juce::Graphics&, int visualPos, juce::Rectangle<int>);
    void paintTools (juce::Graphics&);
    void paintReadout (juce::Graphics&);
    void paintJudge (juce::Graphics&);
    juce::String criteriaText() const;
    juce::String movesText() const;
    juce::String coachText (const jpk::lab::ScoreResult&) const;
    const jpk::lab::ScoreResult& shownScore() const { return proc.isLiveScore() ? score : proc.judged; }
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void mouseDown (const juce::MouseEvent&) override;

    BalanceProcessor& proc;
    jpk::flat::FlatLookAndFeel lnf;   // before the child components so it outlives them
    FaderLookAndFeel faderLnf;
    HubSnapshot hs;
    std::array<float, NT> delta {};
    bool deltaValid = false;

    juce::ComboBox slotBox;   // hidden: carries the "slot" parameter attachment
    jpk::flat::LessonPicker picker;
    FB modeMyBtn { "MY MIX", FB::Skin::Bar }, modeLessonBtn { "LESSON", FB::Skin::Bar };
    FB prevBtn { "", FB::Skin::Bar }, nextBtn { "", FB::Skin::Bar }, retryBtn { "RETRY", FB::Skin::Bar }, newBtn { "NEW PROBLEM", FB::Skin::Bar }, langBtn { "EN", FB::Skin::Bar }, helpBtn { "HELP", FB::Skin::Bar };
    FB levelBtn[3] { { "BEG", FB::Skin::Bar }, { "INT", FB::Skin::Bar }, { "ADV", FB::Skin::Bar } };
    FB stopBtn { "", FB::Skin::Hot }, demoBtn { "DEMO", FB::Skin::Hot }, trackBtn { "TRACK" }, songBtn { "" };
    FB matchBtn { "LEVEL MATCH" }, blindBtn { "HIDE NUMBERS" }, hintBtn { "HINT" };
    FB judgeBtn { "JUDGE" }, revealBtn { "ANSWER", FB::Skin::Outline }, liveBtn { "LIVE SCORE" };
    FB refBtn { "A  REFERENCE" }, yourBtn { "B  YOURS" }, loopBtn { "DRUMS AS ONE LOOP" }, layoutBtn { "RESET ROLES" }, zeroBtn { "ALL FADERS 0 dB" };
    std::array<FB, 3> saveBtns { FB ("A"), FB ("B"), FB ("C") }, recallBtns { FB ("A"), FB ("B"), FB ("C") };
    std::array<FB, 9> genreBtns;
    std::array<juce::Slider, NT> faders;
    std::array<FB, NT> roleBtns, leftBtns, rightBtns, soloBtns, cutBtns;
    jpk::flat::CreditLabel credit;
    jpk::flat::HelpBubble help;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> aSlot;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> aMatch;

    bool helpOn = true;
    std::vector<std::pair<juce::Rectangle<int>, juce::String>> helpCells;
    std::vector<jpk::lab::GuideItem> guide;
    int lastMode = -1, guideTick = 0;
    int sepX[4] {};
    juce::Rectangle<int> barArea, cardArea, stripsArea, toolsArea, readoutArea, judgeArea;
    juce::Rectangle<int> codeR, titleR, missionLabelR, goalR, critR, howLabelR, howR, sourceLabelR, autoR, listenLabelR, hintTextR, progLabelR, progBarR, slotLabelR, noteR;
    jpk::flat::StepList stepList;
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
    void tickForSnapshot() { getView().tickForSnapshot(); }
    void previewHelp (int i) { getView().previewHelp (i); }
};
