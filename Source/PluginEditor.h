#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"
#include "ScalingEditor.h"

namespace ctheme
{
struct SkinPalette
{
    int id; // 1:Lab Dark, 2:4K Solid-State, 3:73 Class-A, 4:US Discrete
    juce::Colour deskBg, stripBg, stripBorder, wellBg, scaleCol;
    juce::Colour knobBody, knobCap, faderCap, faderLine, tapeBg, tapeInk;
    bool hasWoodCheeks;
    bool wingedKnob;
    bool hasScrews;
};

inline SkinPalette paletteFor (int resolvedSkin)
{
    switch (resolvedSkin)
    {
        case 2: // 4K Solid-State (80s UK Solid-State Console)
            return { 2,
                     juce::Colour (0xff2b2f35), juce::Colour (0xff353a42), juce::Colour (0xff4a525d),
                     juce::Colour (0xff191c20), juce::Colour (0xffe8eaed),
                     juce::Colour (0xff8e939c), juce::Colour (0xffd64236),
                     juce::Colour (0xffdce0e6), juce::Colour (0xff181a1d),
                     juce::Colour (0xfff2efe6), juce::Colour (0xff1d1f22),
                     false, false, true };
        case 3: // 73 Class-A (70s UK Transformer Class-A Console)
            return { 3,
                     juce::Colour (0xff24303b), juce::Colour (0xff2d3c49), juce::Colour (0xff425566),
                     juce::Colour (0xff151e26), juce::Colour (0xffefe3c6),
                     juce::Colour (0xffb8302a), juce::Colour (0xffd4d8dc),
                     juce::Colour (0xff262a2f), juce::Colour (0xffefe3c6),
                     juce::Colour (0xffe9dec4), juce::Colour (0xff23201b),
                     false, true, true };
        case 4: // US Discrete (70s US Op-Amp Desk with Walnut Wood Cheeks)
            return { 4,
                     juce::Colour (0xff1b1e25), juce::Colour (0xff232730), juce::Colour (0xff383e4c),
                     juce::Colour (0xff111319), juce::Colour (0xffe6e2d6),
                     juce::Colour (0xff2874b2), juce::Colour (0xffdce2e8),
                     juce::Colour (0xffebe4d4), juce::Colour (0xff22201c),
                     juce::Colour (0xfff3ead3), juce::Colour (0xff242019),
                     true, true, true };
        default: // 1: Lab Reference Dark
            return { 1,
                     juce::Colour (0xff1a1b1f), juce::Colour (0xff212328), juce::Colour (0xff32353d),
                     juce::Colour (0xff121316), juce::Colour (0xffe6e2d8),
                     juce::Colour (0xff3b3f47), juce::Colour (0xffe8a33a),
                     juce::Colour (0xffcfd3da), juce::Colour (0xff181a1d),
                     juce::Colour (0xffe8e2d5), juce::Colour (0xff1e1c18),
                     false, false, false };
    }
}

inline juce::Font uiFont (float s, bool bold = false)
{
   #if JUCE_MAC
    return juce::Font (juce::FontOptions ("Hiragino Sans", s, bold ? juce::Font::bold : juce::Font::plain));
   #else
    return juce::Font (juce::FontOptions (s, bold ? juce::Font::bold : juce::Font::plain));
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

class ConsoleLookAndFeel : public juce::LookAndFeel_V4
{
public:
    ConsoleLookAndFeel()
    {
        setColour (juce::TextButton::buttonColourId, juce::Colour (0xff202227));
        setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xffe8a33a));
        setColour (juce::TextButton::textColourOffId, juce::Colour (0xffe6e2d8));
        setColour (juce::TextButton::textColourOnId, juce::Colour (0xff181308));
    }

    void drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down) override
    {
        auto r = b.getLocalBounds().toFloat().reduced (0.5f);
        const bool on = b.getToggleState();
        auto col = b.findColour (on ? juce::TextButton::buttonOnColourId : juce::TextButton::buttonColourId);
        if (! on && (over || down)) col = col.brighter (0.14f);
        g.setColour (col);
        g.fillRoundedRectangle (r, 3.5f);
        g.setColour (on ? juce::Colours::white.withAlpha (0.35f) : juce::Colour (0xff30333b));
        g.drawRoundedRectangle (r, 3.5f, 1.0f);
    }

    juce::Font getTextButtonFont (juce::TextButton&, int h) override
    {
        return uiFont (juce::jmin (11.0f, h * 0.46f), true);
    }
};
} // namespace ctheme

class MixBalanceView : public juce::Component, private juce::Timer
{
public:
    static constexpr int kDeskW   = 720;
    static constexpr int kDrawerW = 340;
    static constexpr int kOpenW   = kDeskW + kDrawerW; // 1060
    static constexpr int kBaseH   = 740;

    ZoomButton zoom;
    std::function<void (int, int)> onBaseSizeChanged;

    explicit MixBalanceView (MixBalanceProcessor&);
    ~MixBalanceView() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    bool keyPressed (const juce::KeyPress&) override;

    void triggerJudgeInstantForTest(); // Used by test harness for deterministic snapshot rendering

private:
    void timerCallback() override;
    void rebuildBackgroundCache();
    void refreshButtons();

    bool ja() const { return proc.uiState.getProperty ("lang", "ja").toString() == "ja"; }
    juce::String tr (const char* j, const char* e) const { return juce::String::fromUTF8 (ja() ? j : e); }
    int viewMode() const { return juce::jlimit (0, 2, (int) proc.uiState.getProperty ("viewMode", 0)); }
    bool drawerOpen() const { return (bool) proc.uiState.getProperty ("drawerOpen", true); }
    bool blindMode() const { return (bool) proc.uiState.getProperty ("blind", false); }
    int lessonIdx() const { return juce::jlimit (0, (int) mbl::lessons().size() - 1, (int) proc.uiState.getProperty ("lesson", 0)); }

    float param (const char* id) const { return proc.apvts.getRawParameterValue (id)->load(); }
    void setParam (const char* id, float v);
    int resolvedSkin() const;

    // Metric & Target helpers
    double activeMetricValue (const ChannelMeterReading& m, int metricKind) const;
    // Judge/display value: Peak / VU / RMS use the max of the last 3 s (silence between kick/snare hits must not count),
    // LUFS-M keeps its own 2.5 s window value.
    double heldMetric (const std::array<ChannelMeterReading, 4>& src, int ch, int metricKind) const;
    void clearHold();
    double targetForChannel (int ch, int stage, int metricKind, int genreIdx, double anchorRefVal) const;
    double computeChannelError (int ch, double& outMeasured, double& outTarget) const;

    // Drawing helpers
    static double faderDbToNorm (double db);
    static double normToFaderDb (double norm);

    void drawMeterBridge (juce::Graphics&, const ctheme::SkinPalette&) const;
    void drawTargetGateBridge (juce::Graphics&, const ctheme::SkinPalette&) const;
    void drawAnchorDeltaBridge (juce::Graphics&, const ctheme::SkinPalette&) const;
    void drawCrestMatrixBridge (juce::Graphics&, const ctheme::SkinPalette&) const;
    void drawMasterBridgePod (juce::Graphics&, juce::Rectangle<int>, const ctheme::SkinPalette&) const;
    void drawVUFace (juce::Graphics&, juce::Rectangle<float>, double vuDb, const juce::String& label, bool hidden) const;

    void drawConsoleDynamic (juce::Graphics&, const ctheme::SkinPalette&) const;
    void drawConsoleKnob (juce::Graphics&, juce::Point<float> c, float rad, float norm01, bool selected, const ctheme::SkinPalette&) const;
    void drawConsoleFaderCap (juce::Graphics&, float cx, float topY, float travel, double faderDb,
                              double targetDb, bool showTarget, double liveLufs, bool selected, const ctheme::SkinPalette&) const;
    void drawRightDrawer (juce::Graphics&) const;

    void showConsoleMenu();
    void showSlotMenu();
    void showSnapSaveMenu();
    void showTrackMenu (int visualCol, int slot);
    void beginInlineRename (int visualCol, int slot);
    void showLessonMenu();
    void showPresetMenu();
    void showStemVarMenu();
    void autoTrimToActiveMetric();
    void startJudgeHold();

    int anchorChannelIndex() const;
    juce::String stripDisplayName (int slot) const;

    MixBalanceProcessor& proc;
    ctheme::ConsoleLookAndFeel lnf;
    juce::TooltipWindow tooltipWindow { this, 500 };

    HubSnapshot hubSnap;
    std::array<double, 4> dispPeak { -200, -200, -200, -200 };
    std::array<double, 4> dispLufs { -200, -200, -200, -200 };

    // Cached static background
    juce::Image bgCache;
    int cachedSkin = -1, cachedSlot = -1;
    bool cachedDrawer = true, cachedJa = true;

    // Channel geometry hitboxes (indexed by visual column 0..3)
    std::array<juce::Rectangle<float>, 4> stripBounds, meterPodBounds, knobBounds, faderBounds;
    std::array<juce::Rectangle<float>, 4> soloBounds, cutBounds, zeroBounds;
    std::array<juce::Rectangle<float>, 4> tapeBounds, moveLeftBounds, moveRightBounds;
    juce::Rectangle<int> masterBridgeBounds, masterStripBounds;

    std::unique_ptr<juce::TextEditor> renameEditor;
    int renameSlot = -1;

    // Drag & Keyboard selection state
    enum DragKind { DragNone = 0, DragTrim, DragFader };
    DragKind dragKind = DragNone;
    int dragCh = -1;
    float dragStartVal = 0.0f;
    int dragStartY = 0;
    int selCh = 0;
    bool selIsFader = false;
    juce::uint32 lastRightClickMs = 0;

    // Judge 5-second hold state (captures full phrase peaks for Kick/Snare/Vocal)
    bool judging = false;
    int judgeFrames = 0;
    static constexpr int kJudgeTotalFrames = 150; // 5.0 s @ 30 Hz
    std::array<double, 4> judgeAccum { 0, 0, 0, 0 };
    std::array<double, 4> judgeMax { -200, -200, -200, -200 };

    static constexpr int kHoldFrames = 150; // 5.0 s @ 30 Hz
    std::array<std::array<float, kHoldFrames>, 4> holdPk {}, holdVu {}, holdRm {};
    int holdPos = 0;
    int lastStageSeen = -1;
    bool hasJudgeResult = false;
    bool judgePassed = false;
    int judgeScore = 0;
    double judgeMaxErr = 0.0;
    std::array<double, 4> judgeErrors { 0, 0, 0, 0 };
    bool blindRevealed = false;

    // Header & Sub-bar Buttons
    juce::TextButton viewBtn[3], consoleBtn, colorBtn, drawerBtn;
    juce::TextButton metricBtn[4], genreBtn[9], resetBtn, langBtn;
    // Master Pod & Master Strip Buttons
    juce::TextButton slotBtn, stemBtn, varBtn, preTapBtn, postTapBtn, blindBtn;
    juce::TextButton step1Btn, step2Btn, tolBtn[3], randBtn, autoTrimBtn, allZeroBtn, applyGenreBtn;
    juce::TextButton snapBtn[3], saveSnapBtn, loudMatchBtn, judgeBtn;
    // Right Drawer Lesson & Preset Buttons
    juce::TextButton lessonMenuBtn, presetMenuBtn, prevLessonBtn, nextLessonBtn, applyLessonBtn;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MixBalanceView)
};

class MixBalanceEditor : public ScalingEditor<MixBalanceView, MixBalanceProcessor>
{
public:
    explicit MixBalanceEditor (MixBalanceProcessor& p)
        : ScalingEditor (p,
                         (bool) p.uiState.getProperty ("drawerOpen", true) ? MixBalanceView::kOpenW : MixBalanceView::kDeskW,
                         MixBalanceView::kBaseH,
                         "mixbalancelab.zoom")
    {
    }
};
