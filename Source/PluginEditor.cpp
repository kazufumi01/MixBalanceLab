#include "PluginEditor.h"

using namespace ui;

namespace
{
juce::String u8 (const char* s) { return juce::String::fromUTF8 (s); }
juce::String minus() { return juce::String::fromUTF8 ("\xe2\x88\x92"); }
juce::String dash() { return juce::String::fromUTF8 ("\xe2\x80\x94"); }
juce::String num (double v, int d = 1, bool plus = false)
{
    if (v <= -150 || ! std::isfinite (v)) return dash();
    const double r = std::round (v * std::pow (10, d)) / std::pow (10, d);
    return (r < 0 ? minus() : (plus && r > 0 ? "+" : "")) + juce::String (std::abs (r), d);
}

void drawPanelSurface (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour fill = ui::kPanel, juce::Colour accent = ui::kAccent)
{
    if (r.isEmpty()) return;
    g.setColour (fill); g.fillRoundedRectangle (r, 9.0f);
    g.setColour (ui::kLine.brighter (0.12f)); g.drawRoundedRectangle (r.reduced (0.5f), 9.0f, 1.0f);
    g.setColour (accent.withAlpha (0.85f));
    g.fillRoundedRectangle (juce::Rectangle<float> (r.getX() + 1.0f, r.getY() + 10.0f, 3.0f, r.getHeight() - 20.0f), 1.5f);
}

void drawPill (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& text, juce::Colour colour, const juce::Font& font)
{
    if (r.isEmpty()) return;
    g.setColour (colour.withAlpha (0.14f)); g.fillRoundedRectangle (r, r.getHeight() * 0.5f);
    g.setColour (colour.withAlpha (0.75f)); g.drawRoundedRectangle (r.reduced (0.5f), r.getHeight() * 0.5f, 1.0f);
    g.setColour (colour); g.setFont (font);
    g.drawFittedText (text, r.toNearestInt().reduced (8, 1), juce::Justification::centred, 1);
}

void drawEyebrow (juce::Graphics& g, juce::Rectangle<int> r, const juce::String& text)
{
    g.setColour (ui::kMuted); g.setFont (ui::uiFont (10.5f, true));
    g.drawText (text.toUpperCase(), r, juce::Justification::centredLeft);
}
}

//==============================================================================
LabLookAndFeel::LabLookAndFeel()
{
    setColour (juce::Slider::textBoxTextColourId, ui::kText);
    setColour (juce::Slider::textBoxOutlineColourId, ui::kLine.brighter (0.3f));
    setColour (juce::Slider::textBoxBackgroundColourId, ui::kBg);
    setColour (juce::TextButton::textColourOffId, ui::kText);
    setColour (juce::TextButton::textColourOnId, ui::kAccent);
    setColour (juce::ComboBox::textColourId, ui::kText);
    setColour (juce::PopupMenu::backgroundColourId, ui::kPanel);
    setColour (juce::PopupMenu::textColourId, ui::kText);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, ui::kAccent.withAlpha (0.25f));
    setColour (juce::Label::textColourId, ui::kText);
}

juce::Label* LabLookAndFeel::createSliderTextBox (juce::Slider& s)
{
    auto* l = LookAndFeel_V4::createSliderTextBox (s);
    l->setFont (ui::uiFont (10.0f, true));
    l->setJustificationType (juce::Justification::centred);
    return l;
}

// Console-style fader: groove, dB scale, cap in the track's colour (depth = volume group)
void LabLookAndFeel::drawLinearSlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float, float, juce::Slider::SliderStyle, juce::Slider& s)
{
    const float cx = x + w * 0.5f - 6.0f;
    const auto col = s.findColour (juce::Slider::thumbColourId);
    g.setColour (ui::kWell); g.fillRoundedRectangle (cx - 3.0f, (float) y, 6.0f, (float) h, 3.0f);
    g.setFont (ui::monoFont (8.0f));
    for (int db : { 12, 6, 0, -6, -12, -18, -24 })
    {
        const float yy = (float) s.getPositionOfValue (db);
        g.setColour (db == 0 ? ui::kText.withAlpha (0.8f) : ui::kMuted.withAlpha (0.55f));
        g.drawHorizontalLine ((int) yy, cx + 5.0f, cx + 9.0f);
        g.drawText (db > 0 ? "+" + juce::String (db) : juce::String (db), (int) cx + 10, (int) yy - 6, 24, 12, juce::Justification::centredLeft);
    }
    const float zy = (float) s.getPositionOfValue (0.0);
    g.setColour (col.withAlpha (0.55f));
    g.fillRect (juce::Rectangle<float>::leftTopRightBottom (cx - 2.0f, std::min (pos, zy), cx + 2.0f, std::max (pos, zy)));
    auto cap = juce::Rectangle<float> (cx - 14.0f, pos - 9.0f, 28.0f, 18.0f);
    g.setColour (ui::kLine.brighter (0.6f)); g.fillRoundedRectangle (cap, 3.0f);
    g.setColour (col); g.fillRect (cap.withSizeKeepingCentre (22.0f, 3.0f));
    g.setColour (ui::kBg); g.drawRoundedRectangle (cap, 3.0f, 1.0f);
}

void LabLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (1.0f);
    const bool active = b.getToggleState();
    const auto v = b.getProperties()["onColour"];   // Solo = gold, Cut = red, everything else = accent
    const auto ac = v.isVoid() ? ui::kAccent : juce::Colour ((juce::uint32) (juce::int64) v);
    const auto fill = active ? ac.withAlpha (0.19f) : (down ? ui::kLine.brighter (0.35f) : ui::kPanel.brighter (over ? 0.16f : 0.04f));
    g.setColour (fill); g.fillRoundedRectangle (r, 6.0f);
    g.setColour (active ? ac.withAlpha (0.85f) : ui::kLine.brighter (0.3f));
    g.drawRoundedRectangle (r, 6.0f, active ? 1.3f : 0.9f);
}

void LabLookAndFeel::drawComboBox (juce::Graphics& g, int width, int height, bool down, int, int, int, int, juce::ComboBox& box)
{
    auto r = juce::Rectangle<float> (0.5f, 0.5f, (float) width - 1.0f, (float) height - 1.0f);
    const auto tint = box.getProperties()["tint"];
    g.setColour (ui::kPanel.brighter (0.05f)); g.fillRoundedRectangle (r, 6.0f);
    g.setColour (down ? ui::kAccent : (tint.isVoid() ? ui::kLine.brighter (0.35f) : juce::Colour ((juce::uint32) (juce::int64) tint))); g.drawRoundedRectangle (r, 6.0f, 1.0f);
    juce::Path arrow; const float cx = width - 12.0f, cy = height * 0.5f;
    arrow.startNewSubPath (cx - 3.5f, cy - 2.0f); arrow.lineTo (cx, cy + 2.0f); arrow.lineTo (cx + 3.5f, cy - 2.0f);
    g.setColour (ui::kMuted);
    g.strokePath (arrow, juce::PathStrokeType (1.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

void LabLookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool over, bool down)
{
    auto box = juce::Rectangle<float> (2.0f, (float) b.getHeight() * 0.5f - 7.0f, 14.0f, 14.0f);
    const bool on = b.getToggleState();
    g.setColour (on ? ui::kAccent : ui::kLine.brighter (0.35f)); g.fillRoundedRectangle (box, 3.0f);
    g.setColour (on ? ui::kAccent : ui::kMuted.withAlpha (0.65f)); g.drawRoundedRectangle (box, 3.0f, 1.0f);
    if (on)
    {
        juce::Path tick;
        tick.startNewSubPath (box.getX() + 3.0f, box.getCentreY()); tick.lineTo (box.getX() + 6.0f, box.getBottom() - 3.0f); tick.lineTo (box.getRight() - 2.5f, box.getY() + 3.0f);
        g.setColour (ui::kBg); g.strokePath (tick, juce::PathStrokeType (1.7f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    g.setColour (on ? ui::kAccent : ui::kText.withAlpha (over || down ? 1.0f : 0.82f));
    g.setFont (ui::uiFont (11.0f, on));
    g.drawText (b.getButtonText(), 22, 0, b.getWidth() - 24, b.getHeight(), juce::Justification::centredLeft);
}

//==============================================================================
BalanceView::BalanceView (BalanceProcessor& p) : proc (p)
{
    setLookAndFeel (&lnf);
    auto& st = proc.apvts;
    proc.copyDisplayState (hs);

    addAndMakeVisible (missionBox);
    missionBox.onChange = [this] { const int i = missionBox.getSelectedId() - 1; if (i >= 0 && i != proc.getMission()) { proc.setMission (i); refreshTexts(); } };
    addAndMakeVisible (levelBox);
    levelBox.onChange = [this] { proc.setLevel (levelBox.getSelectedId() - 1); refreshTexts(); };
    retryBtn.onClick = [this] { proc.retry(); refreshTexts(); };
    newBtn.onClick   = [this] { proc.newChallenge(); refreshTexts(); };
    prevBtn.onClick  = [this] { if (proc.getMission() > 0) { proc.setMission (proc.getMission() - 1); refreshTexts(); } };
    nextBtn.onClick  = [this] { proc.setMission ((proc.getMission() + 1) % ms60::numLessons()); refreshTexts(); };
    revealBtn.setClickingTogglesState (true);
    revealBtn.onClick = [this] { proc.revealed = revealBtn.getToggleState(); refreshTexts(); };
    langBtn.onClick  = [this] { proc.setJapanese (! proc.isJapanese()); refreshTexts(); };
    hintBtn.onClick  = [this] { if (proc.hints.opened < 2) proc.getProgress().noteHints (mission().code, proc.hints.openNext()); refreshTexts(); };
    judgeBtn.onClick = [this] { judge(); };
    liveBtn.onClick  = [this] { proc.setLiveScore (liveBtn.getToggleState()); refreshTexts(); };
    blindBtn.onClick = [this] { proc.setBlind (blindBtn.getToggleState()); repaint(); };
    playBtn.onClick  = [this] { proc.setPlaying (! proc.isPlaying()); };
    zeroBtn.onClick  = [this] { proc.setAllFaders ({}); };
    refBtn.onClick   = [this] { proc.setReference (true); };
    yourBtn.onClick  = [this] { proc.setReference (false); };
    loopBtn.onClick  = [this] { proc.setDrumLoop (! proc.isDrumLoop()); };
    layoutBtn.onClick = [this] { proc.resetLayout(); };
    for (int i = 0; i < 3; ++i)
    {
        saveBtns[(size_t) i].onClick = [this, i] { proc.saveSnapshot (i); };
        recallBtns[(size_t) i].onClick = [this, i] { proc.recallSnapshot (i); };
    }
    for (int i = 0; i < 9; ++i)
        genreBtns[(size_t) i].onClick = [this, i]
        {
            if (proc.isMyMix()) { if (auto* pr = proc.apvts.getParameter (pid::genre)) pr->setValueNotifyingHost (pr->convertTo0to1 ((float) i)); }   // My Mix: the genre is only a guide, your faders stay
            else proc.applyGenreFaders (i);
        };
    for (int v = 0; v < NT; ++v)
    {
        auto& f = faders[(size_t) v];
        f.setSliderStyle (juce::Slider::LinearVertical);
        f.setRange (kFaderMin, kFaderMax, 0.1);
        f.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 60, 20);
        f.setTextValueSuffix ("");
        f.setDoubleClickReturnValue (true, 0.0);
        f.setWantsKeyboardFocus (false);
        f.onDragStart = [this, v] { proc.beginChannelGesture (trackAt (v)); };
        f.onDragEnd = [this, v] { proc.endChannelGesture (trackAt (v)); };
        f.onValueChange = [this, v] { proc.setChannelFaderDb (trackAt (v), (float) faders[(size_t) v].getValue()); };
        addAndMakeVisible (f);

        auto& rb = roleBoxes[(size_t) v];
        rb.getProperties().set ("small", true);
        rb.onChange = [this, v] { const int r = roleBoxes[(size_t) v].getSelectedId() - 1; if (r >= 0) proc.setRole (trackAt (v), r); };
        addAndMakeVisible (rb);

        leftBtns[(size_t) v].setButtonText (u8 ("◀"));
        rightBtns[(size_t) v].setButtonText (u8 ("▶"));
        leftBtns[(size_t) v].onClick  = [this, v] { proc.moveStrip (v, -1); };
        rightBtns[(size_t) v].onClick = [this, v] { proc.moveStrip (v, +1); };
        soloBtns[(size_t) v].setButtonText ("S");
        soloBtns[(size_t) v].getProperties().set ("onColour", (juce::int64) kGold.getARGB());
        soloBtns[(size_t) v].onClick = [this, v] { proc.hub->toggleSolo (trackAt (v)); };
        cutBtns[(size_t) v].setButtonText ("CUT");
        cutBtns[(size_t) v].getProperties().set ("onColour", (juce::int64) kRed.getARGB());
        cutBtns[(size_t) v].onClick = [this, v] { proc.hub->toggleCut (trackAt (v)); };
        for (auto* b : { &leftBtns[(size_t) v], &rightBtns[(size_t) v], &soloBtns[(size_t) v], &cutBtns[(size_t) v] })
        { b->getProperties().set ("small", true); b->setWantsKeyboardFocus (false); addAndMakeVisible (b); }
    }
    for (auto* b : { &prevBtn, &retryBtn, &newBtn, &nextBtn, &revealBtn, &langBtn, &hintBtn, &judgeBtn, &playBtn, &zeroBtn, &refBtn, &yourBtn, &loopBtn, &layoutBtn })
    { b->setWantsKeyboardFocus (false); addAndMakeVisible (b); }
    loopBtn.getProperties().set ("small", true); layoutBtn.getProperties().set ("small", true);
    for (auto& arr : { &saveBtns, &recallBtns })
        for (auto& b : *arr) { b.setWantsKeyboardFocus (false); addAndMakeVisible (b); }
    for (auto& b : genreBtns) { b.setWantsKeyboardFocus (false); b.getProperties().set ("small", true); addChildComponent (b); }
    for (auto* b : { &liveBtn, &matchBtn, &blindBtn }) { b->setWantsKeyboardFocus (false); addAndMakeVisible (b); }
    addAndMakeVisible (zoom);

    sourceBox.addItemList ({ "DAW tracks", "Demo" }, 1);
    addAndMakeVisible (sourceBox);
    aSource = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (st, pid::source, sourceBox);
    for (auto* b : { &modeMyBtn, &modeLessonBtn }) { b->setWantsKeyboardFocus (false); b->setClickingTogglesState (false); addAndMakeVisible (b); }
    modeMyBtn.onClick = [this] { proc.setMode (jpk::lab::Mode::MyMix); refreshTexts(); };
    modeLessonBtn.onClick = [this] { proc.setMode (jpk::lab::Mode::Lessons); refreshTexts(); };
    addChildComponent (slotBox);
    slotBox.addItemList ({ "Track 1", "Track 2", "Track 3", "Track 4", "Track 5", "Track 6", "Track 7", "Track 8" }, 1);
    aSlot = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (st, pid::slot, slotBox);
    addChildComponent (varBox);
    varBox.onChange = [this] { const int v = varBox.getSelectedId() - 1; if (v >= 0) proc.setVariation (v); };
    aMatch = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (st, pid::loudMatch, matchBtn);

    for (int c = 0; c < NT; ++c) lastFader[(size_t) c] = hs.faderDb[(size_t) c];
    refreshTexts();
    startTimerHz (30);
}

BalanceView::~BalanceView() { stopTimer(); setLookAndFeel (nullptr); }

bool BalanceView::targetShownFor (int track) const
{
    const auto& m = mission();
    if (proc.isMyMix()) return ms60::roleGroup (hs.roles[(size_t) track]) >= 0 && (int) param (pid::genre) != 0;   // the genre chosen below is the guide
    if (m.kind != ms60::Kind::Fader || ! targetVisible()) return false;
    const int g = ms60::roleGroup (hs.roles[(size_t) track]);
    return g >= 0 && (m.scoreMask & (1 << g)) != 0;
}

void BalanceView::refreshMissionBox()
{
    missionBox.clear (juce::dontSendNotification);
    for (int i = 0; i < ms60::numLessons(); ++i)
    {
        const auto& m = ms60::missionAt (i);
        missionBox.addItem ((proc.getProgress().isPassed (m.code) ? u8 ("✓ ") : juce::String ("    ")) + m.code + "  " + m.title.get (ja()), i + 1);
    }
    missionBox.setSelectedId (proc.getMission() + 1, juce::dontSendNotification);
}

void BalanceView::refreshTexts()
{
    const bool j = ja();
    modeMyBtn.setButtonText (u8 (jpk::lab::modeName (jpk::lab::Mode::MyMix, j)));
    modeLessonBtn.setButtonText (u8 (jpk::lab::modeName (jpk::lab::Mode::Lessons, j)));
    modeMyBtn.setToggleState (proc.isMyMix(), juce::dontSendNotification);
    modeLessonBtn.setToggleState (! proc.isMyMix(), juce::dontSendNotification);
    modeMyBtn.setTooltip (tr ("自分の曲：このトラックの DAW 音声にフェーダーがかかります。判定・点数・Demo はありません", "My Mix: the fader acts on this track's DAW audio. No judging, no score, no Demo"));
    modeLessonBtn.setTooltip (tr ("練習：ミッションと判定（Demo）。自分の曲のフェーダー・役割・並びは退避され、戻ると復元されます", "Lessons: missions and judging (Demo). Your faders, roles and order are kept and restored when you return"));
    guide = proc.guideItems();
    const auto& m = mission();
    refreshMissionBox();
    levelBox.clear (juce::dontSendNotification);
    for (int i = 0; i < 3; ++i) levelBox.addItem (u8 (jpk::lab::levelName (i, j)), i + 1);
    levelBox.setSelectedId (proc.getLevel() + 1, juce::dontSendNotification);
    retryBtn.setButtonText (tr ("やり直し", "Retry"));
    retryBtn.setTooltip (tr ("同じ課題のまま、フェーダー・役割・並びを最初に戻す", "Same problem; faders, roles and order back to the start"));
    newBtn.setButtonText (tr ("別の課題", "New problem"));
    newBtn.setTooltip (tr ("別のずれ・別のお手本・別の Demo パターン", "Another error, reference or Demo pattern"));
    nextBtn.setButtonText (tr ("次へ ▶", "Next ▶"));
    prevBtn.setButtonText (tr ("◀ 戻る", "◀ Prev"));
    prevBtn.setEnabled (proc.getMission() > 0);
    revealBtn.setButtonText (tr ("答え合わせ", "Reveal"));
    revealBtn.setToggleState (proc.revealed, juce::dontSendNotification);
    langBtn.setButtonText (j ? "EN" : u8 ("日本語"));
    hintBtn.setButtonText (tr ("ヒントを見る", "Show hint") + " (" + juce::String (std::min (2, proc.hints.opened)) + "/2)");
    hintBtn.setEnabled (proc.hints.opened < 2);
    liveBtn.setButtonText (tr ("点数を常に表示", "Always show score"));
    liveBtn.setToggleState (proc.isLiveScore(), juce::dontSendNotification);
    matchBtn.setButtonText (tr ("音量をそろえて聴く（Loudness Match）", "Loudness Match (compare balance only)"));
    matchBtn.setTooltip (tr ("出力だけを Flat と同じラウドネスに補正します。メーターと判定は補正前の値です。",
                             "Matches the output to the loudness of Flat. Meters and scoring read before it."));
    blindBtn.setButtonText (tr ("数値を隠す（耳だけで）", "Hide numbers (ears only)"));
    blindBtn.setToggleState (proc.isBlind(), juce::dontSendNotification);
    judgeBtn.setButtonText (tr ("判定する", "Judge"));
    zeroBtn.setButtonText (tr ("全フェーダー 0 dB", "All faders 0 dB"));
    refBtn.setButtonText (tr ("A  お手本", "A  Reference"));
    yourBtn.setButtonText (tr ("B  自分", "B  Yours"));
    loopBtn.setTooltip (tr ("Kick・Snare・Hi-Hat の 3 本を、混合のドラムループ 1 本に切り替えます（もう一度押すと戻ります）。基準は Drum Loop になります。",
                            "Replaces Kick, Snare and Hi-Hat with one mixed Drum Loop (press again to go back). The Drum Loop becomes the reference."));
    layoutBtn.setButtonText (tr ("役割・並びを初期化", "Reset roles & order"));
    layoutBtn.setTooltip (tr ("役割と並びを標準（ドラム、ベース、伴奏、歌）に戻します", "Back to the standard roles and order (drums, bass, backing, vocal)"));
    static const char* L[] { "A", "B", "C" };
    for (int i = 0; i < 3; ++i) { saveBtns[(size_t) i].setButtonText (L[i]); recallBtns[(size_t) i].setButtonText (L[i]); }
    for (int i = 0; i < 9; ++i) genreBtns[(size_t) i].setButtonText (ms60::genres()[(size_t) i].name);

    for (int v = 0; v < NT; ++v)
    {
        auto& rb = roleBoxes[(size_t) v];
        rb.clear (juce::dontSendNotification);
        for (int r = 0; r < ms60::kNumRoles; ++r) rb.addItem (u8 (ms60::roleName (r, j)), r + 1);
        shownRoles[(size_t) v] = -1;   // forces the combos to be re-selected in the next timer tick
        leftBtns[(size_t) v].setTooltip (tr ("左へ動かす", "Move left"));
        rightBtns[(size_t) v].setTooltip (tr ("右へ動かす", "Move right"));
    }
    const bool fader = m.kind == ms60::Kind::Fader;
    liveBtn.setVisible (fader);
    judgeBtn.setVisible (fader && ! proc.isLiveScore());
    revealBtn.setVisible (fader);
    newBtn.setEnabled (fader);
    sourceBox.setEnabled (! m.demoOnly);
    for (auto& b : genreBtns) b.setVisible (! fader);

    varBox.clear (juce::dontSendNotification);
    for (int v = 0; v < StemSynth::kNumVariations; ++v) varBox.addItem (u8 (StemSynth::variationName (v, j)), v + 1);
    varBox.setSelectedId (proc.getVariation() + 1, juce::dontSendNotification);
    lastSeed = proc.getChallenge().seed;
    resized();
    repaint();
}

void BalanceView::timerCallback()
{
    {
        const int md = proc.isMyMix() ? 0 : 1;
        if (md != lastMode) { lastMode = md; refreshTexts(); }
        if (md == 0 && (++guideTick % 5) == 0) guide = proc.guideItems();
    }
    proc.copyDisplayState (hs);
    delta = proc.measuredDelta (&deltaValid);
    score = proc.currentScore();
    const auto& m = mission();
    const double now = juce::Time::getMillisecondCounterHiRes();

    bool layoutChanged = false;
    for (int v = 0; v < NT; ++v)
    {
        const int t = trackAt (v);
        const int role = hs.roles[(size_t) t];
        if (shownRoles[(size_t) v] != role || shownOrder[(size_t) v] != t)
        {
            layoutChanged = layoutChanged || (shownOrder[(size_t) v] != -1 && shownOrder[(size_t) v] != t) || (shownRoles[(size_t) v] != -1 && shownRoles[(size_t) v] != role);
            shownRoles[(size_t) v] = role; shownOrder[(size_t) v] = t;
            roleBoxes[(size_t) v].setSelectedId (role + 1, juce::dontSendNotification);
            roleBoxes[(size_t) v].getProperties().set ("tint", (juce::int64) roleColour (role).brighter (0.1f).getARGB());
            faders[(size_t) v].setColour (juce::Slider::thumbColourId, roleColour (role).interpolatedWith (roleHue (role), 0.0f));
            lastFader[(size_t) t] = hs.faderDb[(size_t) t];
        }
        const float f = hs.faderDb[(size_t) t];
        auto& sl = faders[(size_t) v];
        if (! sl.isMouseButtonDown() && std::abs ((float) sl.getValue() - f) > 0.04f) sl.setValue (f, juce::dontSendNotification);
        if (std::abs (f - lastFader[(size_t) t]) > 0.04f)
        {
            lastFader[(size_t) t] = f; proc.lastToolChange = now;
            if (proc.hasJudged) proc.judgedStale = true;
        }
        soloBtns[(size_t) v].setToggleState (hs.solo[(size_t) t], juce::dontSendNotification);
        cutBtns[(size_t) v].setToggleState (hs.cut[(size_t) t], juce::dontSendNotification);
        const bool off = role == ms60::ROff;
        faders[(size_t) v].setEnabled (! off);
        leftBtns[(size_t) v].setEnabled (v > 0); rightBtns[(size_t) v].setEnabled (v < NT - 1);
    }
    if (layoutChanged && proc.hasJudged) proc.judgedStale = true;
    loopBtn.setToggleState (proc.isDrumLoop(), juce::dontSendNotification);
    loopBtn.setButtonText (proc.isDrumLoop() ? tr ("ドラムを 3 本に戻す", "Back to 3 drum tracks") : tr ("ドラムを 1 本のループに", "Drums as one loop"));

    if (proc.judgePendingAt > 0.0 && now >= proc.judgePendingAt) judge();
    const bool passedNow = m.kind == ms60::Kind::Fader
                        && (proc.isLiveScore() ? (score.valid && score.passed) : (proc.hasJudged && ! proc.judgedStale && proc.judged.passed));
    if (passedNow && ! proc.getProgress().isPassed (m.code)) { proc.getProgress().markPassed (m.code); refreshMissionBox(); }
    judgeBtn.setEnabled (proc.judgePendingAt <= 0.0);
    if (proc.getMission() != lastMission || proc.getChallenge().seed != lastSeed) { lastMission = proc.getMission(); refreshTexts(); }

    const bool demo = proc.isDemo();
    playBtn.setEnabled (demo);
    playBtn.setButtonText (proc.isPlaying() && demo ? u8 ("■") : u8 ("▶"));
    playBtn.setToggleState (proc.isPlaying() && demo, juce::dontSendNotification);
    playBtn.setTooltip (tr ("Demo の再生／停止（停止中は DAW の音がそのまま通り、このトラックだけ計測します）", "Play / stop the Demo (while stopped the DAW audio passes and this track is still metered)"));
    slotBox.setVisible (! demo);
    varBox.setVisible (demo);
    if (varBox.getSelectedId() != proc.getVariation() + 1) varBox.setSelectedId (proc.getVariation() + 1, juce::dontSendNotification);
    refBtn.setEnabled (demo); yourBtn.setEnabled (demo);
    refBtn.setToggleState (proc.isReference(), juce::dontSendNotification);
    yourBtn.setToggleState (! proc.isReference(), juce::dontSendNotification);
    const int gi = (int) param (pid::genre);
    for (int i = 0; i < 9; ++i) genreBtns[(size_t) i].setToggleState (i == gi, juce::dontSendNotification);
    repaint();
}

// Judge: taken once the scoring window has settled after your last fader move.
void BalanceView::judge()
{
    const double now = juce::Time::getMillisecondCounterHiRes(), ready = proc.lastToolChange + proc.scoreWindowSec() * 1000.0 + 200.0;
    if (now < ready) { proc.judgePendingAt = ready; repaint(); return; }
    proc.judgePendingAt = 0.0;
    const auto sc = proc.currentScore();
    if (! sc.valid) { proc.hasJudged = false; repaint(); return; }
    proc.judged = sc; proc.hasJudged = true; proc.judgedStale = false;
    repaint();
}

//==============================================================================
void BalanceView::paint (juce::Graphics& g)
{
    juce::ColourGradient bg (juce::Colour (0xff1a1e24), 0.0f, 0.0f, kBg, 0.0f, (float) getHeight(), false);
    g.setGradientFill (bg); g.fillAll();
    paintHeader (g);
    if (proc.isMyMix()) paintMyMixCard (g, cardArea); else paintCard (g, cardArea);
    for (int v = 0; v < NT; ++v) paintStrip (g, v, stripAreas[(size_t) v]);
    paintTools (g, toolsArea);
    paintMeters (g, meterArea);
    if (proc.isMyMix()) paintGuide (g, resultArea); else paintResult (g, resultArea);
}

void BalanceView::paintHeader (juce::Graphics& g)
{
    drawPanelSurface (g, headerArea.toFloat(), kPanel, kAccent);
    auto h = headerArea.reduced (10, 3);
    auto mark = h.removeFromLeft (28).reduced (3, 7).toFloat();
    g.setColour (kAccent.withAlpha (0.15f)); g.fillRoundedRectangle (mark, 5.0f);
    g.setColour (kAccent);   // three faders at different heights
    for (int i = 0; i < 3; ++i)
    {
        const float x = mark.getX() + 6.0f + i * 5.5f;
        g.fillRect (x, mark.getY() + 4.0f, 1.0f, mark.getHeight() - 8.0f);
        const float capY = mark.getY() + 4.0f + (float) (i == 1 ? 3 : (i == 0 ? 9 : 6));
        g.fillRect (x - 1.5f, capY, 4.0f, 3.0f);
    }
    auto brand = h.removeFromLeft (kBrandW);
    g.setColour (kText); g.setFont (uiFont (14.0f, true));
    g.drawFittedText ("Mix Study Note 060 Balance", brand.removeFromTop (21), juce::Justification::centredLeft, 1, 0.85f);
    g.setColour (kMuted); g.setFont (uiFont (9.5f));
    g.drawText ("by Johan Plus Kei   /   v" JucePlugin_VersionString, brand, juce::Justification::centredLeft);
}

juce::String BalanceView::criteriaText() const
{
    const auto& m = mission();
    if (m.kind == ms60::Kind::Free) return tr ("判定はありません。ジャンルのバランスを自由に試します", "No judging: try genre balances freely");
    const float a = proc.tolerance (0), b = proc.tolerance (1);
    const juce::String groups = m.scoreMask == ms60::GroupA ? tr ("グループ A の", "group A") : tr ("全トラックの", "every track's");
    return tr ("合格の基準（", "Pass (") + u8 (jpk::lab::levelName (proc.getLevel(), ja())) + tr ("）：", "): ") + groups
         + tr ("基準（Kick）比が目標 ±", " level vs the reference within ±") + juce::String (a, 2)
         + (m.scoreMask != ms60::GroupA ? tr (" dB（B・C は ±", " dB (B and C ±") + juce::String (b, 2) + tr (" dB）", " dB)") : tr (" dB 以内", " dB of the target"));
}

juce::String BalanceView::movesText() const
{
    if (! deltaValid) return tr ("（▶ で再生して計測窓がたまると表示します）", "(shown once the material plays for one window)");
    const auto t = proc.targetDelta();
    const int ref = BalanceProcessor::refTrack (hs.roles);
    juce::StringArray parts;
    for (int v = 0; v < NT; ++v)
    {
        const int c = trackAt (v), role = hs.roles[(size_t) c], g = ms60::roleGroup (role);
        if (c == ref || role == ms60::ROff || g < 0 || ! (mission().scoreMask & (1 << g)) || ! std::isfinite (delta[(size_t) c])) continue;
        const float need = t[(size_t) c] - delta[(size_t) c];
        if (std::abs (need) >= 0.25f) parts.add (u8 (ms60::roleName (role, ja())) + " " + num (std::round (need * 2.0f) * 0.5f, 1, true) + " dB");
    }
    return parts.isEmpty() ? tr ("なし。［判定する］を押しましょう", "nothing. Press Judge") : parts.joinIntoString (tr ("、", ", "));
}

juce::String BalanceView::coachText (const jpk::lab::ScoreResult& sc) const
{
    if (! sc.valid) return {};
    if (sc.passed) return tr ("合格！ 解説：", "Passed! Why: ") + mission().explain.get (ja());
    const jpk::lab::Criterion* worst = nullptr;
    for (const auto& it : sc.items) if (worst == nullptr || std::abs (it.error()) / it.tolerance > std::abs (worst->error()) / worst->tolerance) worst = &it;
    if (worst == nullptr) return {};
    const auto name = worst->name.get (ja());
    return worst->error() > 0.0f ? name + tr (" が目標より大きいです。そのフェーダーを下げます。", " is above the target. Bring its fader down.")
                                 : name + tr (" が目標より小さいです。そのフェーダーを上げます。", " is below the target. Push its fader up.");
}

void BalanceView::paintMyMixCard (juce::Graphics& g, juce::Rectangle<int> area)
{
    drawPanelSurface (g, area.toFloat(), kPanel, kGold);
    const bool j = ja();
    auto r = area.reduced (14, 12);
    drawEyebrow (g, r.removeFromTop (16), "MY MIX");
    auto titleRow = r.removeFromTop (26);
    drawPill (g, titleRow.removeFromLeft (56).reduced (0, 2).toFloat(), "MSN060", kGold, uiFont (10.5f, true));
    g.setColour (kText); g.setFont (uiFont (14.0f, true));
    g.drawText (tr ("自分の曲のバランス", "Balance of your song"), titleRow.withTrimmedLeft (6), juce::Justification::centredLeft);
    g.setColour (kText.withAlpha (0.88f)); g.setFont (uiFont (10.5f));
    g.drawFittedText (tr ("曲のトラックごとに1つ挿します（8トラックまで）。どの画面からも8本のフェーダーを動かせます。点数や判定はありません。",
                          "Insert one per track of your song (up to eight). Any window moves all eight faders. No score, no judging."),
                      r.removeFromTop (84), juce::Justification::topLeft, 6);
    drawEyebrow (g, r.removeFromTop (16), "THIS TRACK");
    r.removeFromTop (28 + 10);   // slotBox
    g.setColour (kMuted); g.setFont (uiFont (9.5f));
    g.drawFittedText (tr ("このインスタンスが担当するトラックです。DAW の音声にフェーダーだけがかかり、0 dB ならそのまま素通しです。\n\n下のジャンルボタンを選ぶと、各トラックの目安（金線）と差が出ます。Flat 以外が目安です。\n\n練習は Demo で行います。自分の曲のフェーダー・役割・並びは退避され、戻ると復元されます。",
                          "The track this instance handles. Only the fader acts on the DAW audio; at 0 dB it passes bit for bit.\n\nPick a genre below to see each track against its guide (gold line); Flat is no guide.\n\nLessons use the Demo. Your faders, roles and order are kept and restored when you return."),
                      r.removeFromTop (230), juce::Justification::topLeft, 14);
    juce::ignoreUnused (j);
}

void BalanceView::paintGuide (juce::Graphics& g, juce::Rectangle<int> area)
{
    drawPanelSurface (g, area.toFloat(), kPanel, kGold);
    auto r = area.reduced (14, 10);
    g.setColour (kGold); g.setFont (uiFont (12.0f, true));
    g.drawText (tr ("ガイド", "GUIDE"), r.removeFromTop (24), juce::Justification::centredLeft);
    g.setColour (kMuted); g.setFont (uiFont (9.5f));
    g.drawFittedText (tr ("目安です。点数ではありません。", "A rule of thumb, not a score."), r.removeFromTop (18), juce::Justification::topLeft, 1);
    r.removeFromTop (6);
    bool any = false;
    for (const auto& it : guide)
    {
        const bool flag = it.lamp == jpk::lab::Lamp::Yellow || it.lamp == jpk::lab::Lamp::Red;
        if (! flag && it.lamp != jpk::lab::Lamp::Off) continue;
        if (it.lamp == jpk::lab::Lamp::Off && it.reason.get (true)[0] == 0) continue;
        any = true;
        auto row = r.removeFromTop (58);
        auto dot = row.removeFromLeft (22).removeFromTop (22).withSizeKeepingCentre (12, 12).toFloat();
        g.setColour (jpk::lab::lampColour (it.lamp)); g.fillEllipse (dot);
        g.setColour (kText); g.setFont (uiFont (10.5f, true));
        g.drawText (it.name.get (ja()) + "  " + it.value, row.removeFromTop (20), juce::Justification::centredLeft);
        g.setColour (kText.withAlpha (0.88f)); g.setFont (uiFont (10.0f));
        g.drawFittedText (it.reason.get (ja()), row, juce::Justification::topLeft, 2);
    }
    if (! any && r.getHeight() > 40 && ! guide.empty() && guide.front().lamp != jpk::lab::Lamp::Off)
    {
        g.setColour (kPass); g.setFont (uiFont (11.0f));
        g.drawFittedText (tr ("気になる点はありません。", "Nothing stands out."), r, juce::Justification::topLeft, 2);
    }
}

void BalanceView::paintCard (juce::Graphics& g, juce::Rectangle<int> area)
{
    drawPanelSurface (g, area.toFloat(), kPanel, kGold);
    const auto& m = mission();
    const bool j = ja();
    auto r = area.reduced (14, 12);
    drawEyebrow (g, r.removeFromTop (16), "LEARNING PATH");
    auto titleRow = r.removeFromTop (26);
    drawPill (g, titleRow.removeFromLeft (48).reduced (0, 2).toFloat(), m.code, kGold, uiFont (10.5f, true));
    auto status = titleRow.removeFromRight (76);
    const bool showStatus = m.kind == ms60::Kind::Fader && (proc.isLiveScore() ? score.valid : proc.hasJudged);
    const auto& sc = shownScore();
    if (showStatus && sc.valid) drawPill (g, status.reduced (1, 4).toFloat(), sc.passed ? tr ("合格", "PASS") : tr ("もう一度", "RETRY"), sc.passed ? kPass : kAccent, uiFont (9.5f, true));
    g.setColour (kText); g.setFont (uiFont (14.0f, true));
    g.drawFittedText (m.title.get (j), r.removeFromTop (42), juce::Justification::topLeft, 2);

    drawEyebrow (g, r.removeFromTop (16), "MISSION OBJECTIVE");
    auto goal = r.removeFromTop (86).reduced (0, 2);
    g.setColour (kAccent.withAlpha (0.10f)); g.fillRoundedRectangle (goal.toFloat(), 6.0f);
    g.setColour (kAccent); g.fillRoundedRectangle (juce::Rectangle<float> ((float) goal.getX(), (float) goal.getY() + 5.0f, 3.0f, (float) goal.getHeight() - 10.0f), 1.5f);
    g.setColour (kText); g.setFont (uiFont (10.5f, true));
    g.drawFittedText (m.goal.get (j), goal.reduced (10, 5), juce::Justification::topLeft, 6);

    drawEyebrow (g, r.removeFromTop (16), "PASS CRITERIA");
    auto crit = r.removeFromTop (58).reduced (0, 2);
    g.setColour (kGold.withAlpha (0.10f)); g.fillRoundedRectangle (crit.toFloat(), 6.0f);
    g.setColour (kGold); g.setFont (uiFont (10.0f));
    g.drawFittedText (criteriaText(), crit.reduced (9, 5), juce::Justification::topLeft, 4);

    drawEyebrow (g, r.removeFromTop (16), "FIRST MOVE");
    g.setColour (kText.withAlpha (0.88f)); g.setFont (uiFont (10.0f));
    g.drawFittedText (m.how.get (j), r.removeFromTop (62), juce::Justification::topLeft, 4);

    const float controlsY = (float) area.getBottom() - 292.0f;
    if (proc.hints.opened > 0)
    {
        juce::String h;
        for (int i = 0; i < std::min (proc.hints.opened, (int) m.hints.size()); ++i)
            h << tr ("ヒント", "HINT ") << juce::String (i + 1) << "  " << m.hints[(size_t) i].get (j).replace ("{v}", movesText()) << "\n";
        auto hint = juce::Rectangle<int> (r.getX(), r.getY(), r.getWidth(), (int) controlsY - 6 - r.getY()).reduced (0, 2);
        if (hint.getHeight() > 12)
        {
            g.setColour (kHint.withAlpha (0.10f)); g.fillRoundedRectangle (hint.toFloat(), 5.0f);
            juce::Graphics::ScopedSaveState ss (g);
            g.reduceClipRegion (hint);
            juce::AttributedString as; as.append (h.trimEnd(), uiFont (9.5f), kHint); as.setWordWrap (juce::AttributedString::byWord);
            as.draw (g, hint.reduced (8, 4).toFloat());
        }
    }

    g.setColour (kLine.brighter (0.25f)); g.drawHorizontalLine ((int) controlsY, (float) area.getX() + 12.0f, (float) area.getRight() - 12.0f);
    drawEyebrow (g, juce::Rectangle<int> (area.getX() + 14, (int) controlsY + 8, 240, 16), "AUDIO SOURCE");
    drawEyebrow (g, juce::Rectangle<int> (area.getX() + 14, (int) controlsY + 92, 240, 16), "BALANCE SETUP");
    if (m.demoOnly)
    {
        g.setColour (kGold); g.setFont (uiFont (9.0f));
        g.drawText (tr ("（この課題は Demo で練習）", "(this mission uses the Demo)"), juce::Rectangle<int> (area.getX() + 110, (int) controlsY + 8, 150, 16), juce::Justification::centredRight);
    }

    const int total = ms60::numMissions() - 1;   // free practice is not counted
    int passed = 0;
    for (int i = 0; i < ms60::numMissions(); ++i) if (ms60::missionAt (i).kind != ms60::Kind::Free && proc.getProgress().isPassed (ms60::missionAt (i).code)) ++passed;
    auto label = juce::Rectangle<int> (area.getX() + 14, area.getBottom() - 34, area.getWidth() - 28, 12);
    g.setColour (kMuted); g.setFont (uiFont (9.5f, true));
    g.drawText ("COURSE PROGRESS", label.removeFromLeft (label.getWidth() - 42), juce::Justification::centredLeft);
    g.drawText (juce::String (passed) + " / " + juce::String (total), label, juce::Justification::centredRight);
    auto bar = juce::Rectangle<float> ((float) area.getX() + 14.0f, (float) area.getBottom() - 18.0f, (float) area.getWidth() - 28.0f, 6.0f);
    g.setColour (kLine); g.fillRoundedRectangle (bar, 2.0f);
    g.setColour (kPass); g.fillRoundedRectangle (bar.withWidth (bar.getWidth() * (float) passed / (float) total), 2.0f);
}

// One track: role, order, group badge, live level meter, vs-reference scale (yours = track colour, target = gold), fader, numbers.
void BalanceView::paintStrip (juce::Graphics& g, int v, juce::Rectangle<int> area)
{
    const int t = trackAt (v), role = hs.roles[(size_t) t], grp = ms60::roleGroup (role);
    const bool off = role == ms60::ROff;
    const auto col = roleColour (role), hue = roleHue (role);
    drawPanelSurface (g, area.toFloat(), kPanel, off ? kLine.brighter (0.3f) : col);

    // group badge between the ◀ ▶ buttons
    {
        auto b = juce::Rectangle<float> ((float) area.getCentreX() - 9.0f, (float) area.getY() + 33.0f, 18.0f, 18.0f);
        g.setColour (off ? kLine : col); g.fillEllipse (b);
        g.setColour (off ? kMuted : kBg); g.setFont (monoFont (10.5f, true));
        g.drawText (ms60::groupLetter (grp), b.toNearestInt(), juce::Justification::centred);
    }
    const auto sb = faders[(size_t) v].getBounds();
    const int top = sb.getY() + 2, bot = sb.getBottom() - 24;

    if (! proc.isDemo())
    {
        const bool own = t == proc.ownSlot(), online = hs.slotOnline[(size_t) t];
        g.setColour (own ? kAccent : (online ? kPass : kMuted)); g.setFont (uiFont (8.0f, own));
        g.drawText (tr ("トラック", "Track ") + juce::String (t + 1) + (own ? juce::String (" ●") : juce::String()), juce::Rectangle<int> (area.getX() + 4, area.getY() + 80, area.getWidth() - 8, 12), juce::Justification::centred);
    }
    if (off)
    {
        g.setColour (kMuted); g.setFont (uiFont (10.0f, true));
        g.drawText ("OFF", area.withTrimmedTop (area.getHeight() / 2 - 12).withHeight (24), juce::Justification::centred);
        return;
    }
    const bool numbers = numbersVisible();
    const auto& pr = hs.post[(size_t) t];

    // live level meter (momentary loudness, peak tick)
    {
        auto bar = juce::Rectangle<float> ((float) area.getX() + 5.0f, (float) top, 5.0f, (float) (bot - top));
        g.setColour (kWell); g.fillRoundedRectangle (bar, 2.0f);
        if (numbers)
        {
            auto frac = [] (double db, double lo, double hi) { return (float) juce::jlimit (0.0, 1.0, (db - lo) / (hi - lo)); };
            const float fm = pr.lufsM > -150 ? frac (pr.lufsM, -40.0, -4.0) : 0.0f, fp = pr.peakDb > -150 ? frac (pr.peakDb, -40.0, 0.0) : 0.0f;
            g.setColour (hue.withAlpha (0.35f + 0.55f * groupDepth (grp)));
            g.fillRoundedRectangle (bar.withTop (bar.getBottom() - bar.getHeight() * fm), 2.0f);
            if (fp > 0.0f) { g.setColour (kText.withAlpha (0.85f)); g.fillRect (bar.getX() - 1.0f, bar.getBottom() - bar.getHeight() * fp, bar.getWidth() + 2.0f, 1.5f); }
        }
    }

    // vs-reference scale
    auto scale = juce::Rectangle<int> (area.getX() + 13, top + 12, 10, bot - top - 24);
    g.setColour (kWell); g.fillRoundedRectangle (scale.toFloat(), 3.0f);
    auto yOf = [&] (float d) { return juce::jmap (juce::jlimit (-9.0f, 9.0f, d), -9.0f, 9.0f, (float) scale.getBottom() - 2.0f, (float) scale.getY() + 2.0f); };
    for (int d : { -6, -3, 0, 3, 6 })
    {
        g.setColour (d == 0 ? kText.withAlpha (0.7f) : kLine.brighter (0.4f));
        g.drawHorizontalLine ((int) yOf ((float) d), (float) scale.getX() + 1.0f, (float) scale.getRight() - 1.0f);
    }
    g.setColour (kMuted); g.setFont (monoFont (7.5f));
    g.drawText ("+9", scale.getX() - 3, scale.getY() - 11, scale.getWidth() + 6, 10, juce::Justification::centred);
    g.drawText (minus() + "9", scale.getX() - 3, scale.getBottom() + 1, scale.getWidth() + 6, 10, juce::Justification::centred);
    const auto tgt = proc.targetDelta();
    const bool isRef = t == BalanceProcessor::refTrack (hs.roles);
    if (! isRef)
    {
        if (targetShownFor (t))
        {
            g.setColour (kGold); g.fillRect ((float) scale.getX() - 2.0f, yOf (tgt[(size_t) t]) - 1.5f, (float) scale.getWidth() + 4.0f, 3.0f);
        }
        if (numbers && std::isfinite (delta[(size_t) t]))
        {
            const float y0 = yOf (0.0f), yy = yOf (delta[(size_t) t]);
            g.setColour (hue.withAlpha (0.45f * groupDepth (grp) + 0.15f));
            g.fillRect (juce::Rectangle<float>::leftTopRightBottom ((float) scale.getCentreX() - 2.0f, std::min (y0, yy), (float) scale.getCentreX() + 2.0f, std::max (y0, yy) + 1.0f));
            g.setColour (col.brighter (0.3f)); g.fillRect ((float) scale.getX() + 1.0f, yy - 1.5f, (float) scale.getWidth() - 2.0f, 3.0f);
        }
    }

    // numbers under the fader
    auto numArea = juce::Rectangle<int> (area.getX() + 6, area.getBottom() - 88, area.getWidth() - 12, 84);
    auto line = [&] (const juce::String& name, const juce::String& val, juce::Colour vc, float size)
    {
        auto a = numArea.removeFromTop (28);
        g.setColour (kMuted); g.setFont (uiFont (8.0f, true));
        g.drawText (name, a.removeFromTop (11), juce::Justification::centredLeft);
        g.setColour (vc); g.setFont (monoFont (size, true));
        g.drawText (val, a, juce::Justification::centredLeft);
    };
    line (isRef ? tr ("基準", "reference") : tr ("基準比", "vs ref"), isRef ? juce::String ("0.0") : (numbers ? num (delta[(size_t) t], 1, true) : u8 ("••")), hue, 13.0f);
    line (tr ("目標", "target"), (mission().kind == ms60::Kind::Free && ! proc.isMyMix()) ? dash() : (isRef ? juce::String ("0.0") : (targetShownFor (t) ? num (tgt[(size_t) t], 1, true) : (mission().kind == ms60::Kind::Fader && ! targetVisible() ? juce::String ("?") : dash()))), kGold, 12.0f);
    line ("LUFS", numbers ? num (pr.lufsW) : u8 ("••"), kText, 11.0f);
}

void BalanceView::paintTools (juce::Graphics& g, juce::Rectangle<int> area)
{
    drawPanelSurface (g, area.toFloat(), kPanel, kAccent);
    const auto& m = mission();
    const bool j = ja();
    auto r = area.reduced (16, 10);
    auto head = r.removeFromTop (22);
    g.setColour (kText); g.setFont (uiFont (11.5f, true));
    g.drawText (tr ("A/B 比較（音量をそろえて、バランスだけを聴く）", "A/B (loudness matched: hear only the balance)"), head, juce::Justification::centredLeft);
    g.drawText (tr ("スナップショット", "Snapshots"), head.withTrimmedLeft (head.getWidth() - 250), juce::Justification::centredLeft);

    auto cap = juce::Rectangle<int> (refBtn.getX(), refBtn.getBottom() + 4, yourBtn.getRight() - refBtn.getX(), 38);
    g.setColour (kMuted); g.setFont (uiFont (9.5f));
    juce::String c;
    if (! proc.isDemo()) c = tr ("A/B は Demo のときに使えます（DAW のインスタンスは自分のトラックだけを扱うため）。", "A/B works with the Demo (a DAW instance handles only its own track).");
    else if (m.kind == ms60::Kind::Free) c = tr ("A = 下で選んだジャンルのバランス、B = いまのフェーダー。", "A = the genre chosen below, B = your faders.");
    else if (targetVisible()) c = tr ("A = 目標のバランス（", "A = the target balance (") + ms60::genres()[(size_t) juce::jlimit (0, 8, proc.getChallenge().genre)].name + tr ("）。B = あなたのフェーダー。", "). B = your faders.");
    else c = tr ("A = 隠れたジャンルのバランス（答え合わせで表示）。B = あなたのフェーダー。", "A = a hidden genre balance (shown on Reveal). B = your faders.");
    g.drawFittedText (c, cap, juce::Justification::topLeft, 2);

    auto snapLabel = [&] (juce::TextButton& b, const juce::String& t)
    {
        g.setColour (kMuted); g.setFont (uiFont (9.5f, true));
        g.drawText (t, b.getX() - 76, b.getY(), 72, b.getHeight(), juce::Justification::centredRight);
    };
    snapLabel (saveBtns[0], tr ("保存", "Store"));
    snapLabel (recallBtns[0], tr ("呼び出し", "Recall"));
    for (int i = 0; i < 3; ++i)
    {
        const auto& sl = hs.snaps[(size_t) i];
        recallBtns[(size_t) i].setEnabled (sl.occupied);
        recallBtns[(size_t) i].setToggleState (hs.activeSnap == i, juce::dontSendNotification);
        recallBtns[(size_t) i].setTooltip (sl.label);
    }

    // legend: hue = instrument, depth = group
    {
        auto lg = juce::Rectangle<int> (area.getX() + 16, area.getBottom() - 74 - 34, 360, 30);
        g.setColour (kMuted); g.setFont (uiFont (9.0f, true));
        g.drawText (tr ("色の濃さ＝音量グループ", "Colour depth = volume group"), lg.removeFromTop (12), juce::Justification::centredLeft);
        int x = lg.getX();
        for (int gi = 0; gi < 3; ++gi)
        {
            auto sw = juce::Rectangle<int> (x, lg.getY() + 3, 14, 14);
            g.setColour (kPanel.interpolatedWith (juce::Colour (0xffe6e8ec), groupDepth (gi))); g.fillRoundedRectangle (sw.toFloat(), 3.0f);
            g.setColour (kText); g.setFont (uiFont (9.0f));
            g.drawText (u8 (ms60::groupName (gi, j)), juce::Rectangle<int> (x + 18, sw.getY() - 1, 108, 16), juce::Justification::centredLeft);
            x += 124;
        }
    }

    auto bottom = juce::Rectangle<int> (area.getX() + 16, area.getBottom() - 74, area.getWidth() - 32, 64);
    g.setColour (kLine.brighter (0.2f)); g.drawHorizontalLine (bottom.getY() - 6, (float) bottom.getX(), (float) bottom.getRight());
    if (m.kind == ms60::Kind::Free)
    {
        g.setColour (kMuted); g.setFont (uiFont (9.5f, true));
        g.drawText (proc.isMyMix() ? tr ("ジャンルを選ぶと、ガイドの目安（金線）になります（フェーダーは動きません）", "Pick a genre as the guide (gold line); your faders do not move") : tr ("ジャンルの段差にフェーダーを置く（基準比）", "Put the faders at a genre's steps (vs reference)"), bottom.removeFromTop (18), juce::Justification::centredLeft);
        return;
    }
    g.setColour (kMuted); g.setFont (uiFont (9.5f, true));
    g.drawText (tr ("目標のバランス（基準比）", "Target balance (vs reference)"), bottom.removeFromTop (16), juce::Justification::centredLeft);
    g.setColour (kGold); g.setFont (uiFont (11.5f, true));
    if (targetVisible())
    {
        const auto t = proc.targetDelta();
        const int ref = BalanceProcessor::refTrack (hs.roles);
        juce::String s = juce::String (ms60::genres()[(size_t) juce::jlimit (0, 8, proc.getChallenge().genre)].name) + juce::String ("   ");
        for (int v = 0; v < NT; ++v)
        {
            const int c = trackAt (v), role = hs.roles[(size_t) c];
            if (c == ref || role == ms60::ROff || ! targetShownFor (c)) continue;
            s << u8 (ms60::roleName (role, j)) << " " << num (t[(size_t) c], 1, true) << "  ";
        }
        g.drawFittedText (s, bottom.removeFromTop (44), juce::Justification::topLeft, 2);
    }
    else
        g.drawText (tr ("？  耳で探します（答え合わせで表示）", "?  Find it by ear (shown on Reveal)"), bottom.removeFromTop (30), juce::Justification::centredLeft);
}

void BalanceView::paintMeters (juce::Graphics& g, juce::Rectangle<int> area)
{
    drawPanelSurface (g, area.toFloat(), kPanel, kAccent);
    auto r = area.reduced (14, 8);
    g.setColour (kGold); g.setFont (uiFont (12.0f, true));
    g.drawText (tr ("メーター", "METERS"), r.removeFromTop (20), juce::Justification::centredLeft);
    const bool numbers = numbersVisible();
    const auto t = proc.targetDelta();
    const int ref = BalanceProcessor::refTrack (hs.roles);
    const int c0 = 96, cw = (r.getWidth() - c0) / 3;
    auto head = r.removeFromTop (18);
    head.removeFromLeft (c0);
    g.setFont (uiFont (9.0f, true));
    g.setColour (kText); g.drawText ("LUFS", head.removeFromLeft (cw), juce::Justification::centred);
    g.setColour (kAccent); g.drawText (tr ("基準比", "vs ref"), head.removeFromLeft (cw), juce::Justification::centred);
    g.setColour (kClean); g.drawText (tr ("目標", "target"), head.removeFromLeft (cw), juce::Justification::centred);
    for (int v = 0; v < NT; ++v)
    {
        const int c = trackAt (v), role = hs.roles[(size_t) c];
        auto line = r.removeFromTop (27).reduced (0, 2);
        const bool off = role == ms60::ROff;
        g.setColour (off ? kMuted : roleHue (role).interpolatedWith (kText, 0.0f).withAlpha (0.45f + 0.55f * groupDepth (ms60::roleGroup (role))));
        g.setFont (uiFont (9.5f, true));
        g.drawText (juce::String (ms60::groupLetter (ms60::roleGroup (role))) + " " + u8 (ms60::roleName (role, ja())), line.removeFromLeft (c0), juce::Justification::centredLeft);
        const juce::String vals[3] { off ? dash() : (numbers ? num (hs.post[(size_t) c].lufsW) : u8 ("••")),
                                     off ? dash() : (c == ref ? juce::String ("0.0") : (numbers ? num (delta[(size_t) c], 1, true) : u8 ("••"))),
                                     off ? dash() : (c == ref ? juce::String ("0.0") : (targetShownFor (c) ? num (t[(size_t) c], 1, true) : (mission().kind == ms60::Kind::Fader && ! targetVisible() ? juce::String ("?") : dash()))) };
        const juce::Colour cols[3] { kText, kAccent, kClean };
        for (int k = 0; k < 3; ++k)
        {
            auto cell = line.removeFromLeft (cw).reduced (2, 0);
            g.setColour (cols[k].withAlpha (k == 1 ? 0.30f : 0.14f)); g.fillRoundedRectangle (cell.toFloat(), 3.0f);
            g.setColour (kText.withAlpha (off ? 0.4f : 1.0f)); g.setFont (monoFont (11.5f, k == 1));
            g.drawText (vals[k], cell, juce::Justification::centred);
        }
    }
    r.removeFromTop (4);
    g.setColour (kMuted); g.setFont (uiFont (8.5f));
    g.drawFittedText (tr ("LUFS はフェーダー後、計測窓 ", "LUFS after the fader, over a ") + juce::String (proc.scoreWindowSec(), 1)
                      + tr (" 秒の平均。Solo／Cut と音量そろえの影響は受けません。フェーダーを動かしたら窓の長さだけ待って読みます。",
                            " s window. Solo / Cut and Loudness Match don't change it. After a move, wait one window."),
                      r, juce::Justification::topLeft, 3);
}

void BalanceView::paintResult (juce::Graphics& g, juce::Rectangle<int> area)
{
    drawPanelSurface (g, area.toFloat(), kPanel, kGold);
    const auto& m = mission();
    const bool j = ja();
    auto r = area.reduced (14, 10);
    auto head = r.removeFromTop (24);
    g.setColour (kGold); g.setFont (uiFont (12.0f, true));
    g.drawText (tr ("判定", "RESULT"), head, juce::Justification::centredLeft);
    r.removeFromTop (44);   // Judge / Reveal
    if (m.kind == ms60::Kind::Free)
    {
        g.setColour (kText.withAlpha (0.9f)); g.setFont (uiFont (10.5f));
        g.drawFittedText (m.hints[0].get (j) + "\n\n" + m.hints[1].get (j) + "\n\n"
                          + tr ("スナップショットの A/B/C は、どの画面からでも呼び出せます。", "Snapshots A/B/C can be recalled from any window.")
                          + "\n\n" + tr ("計測しているのは、フェーダー後のラウドネスです。Demo を停止していても、このトラックの入力は計測します。", "The meters read loudness after the fader. With the Demo stopped, this track's input is still metered."),
                          r, juce::Justification::topLeft, 16);
        return;
    }
    const bool live = proc.isLiveScore();
    if (! live && proc.judgePendingAt > 0.0)
    {
        g.setColour (kGold); g.setFont (uiFont (11.0f, true));
        g.drawFittedText (tr ("判定中…（計測窓が落ち着くまでお待ちください）", "Judging… (waiting for the window to settle)"), r.removeFromTop (40), juce::Justification::topLeft, 2);
        return;
    }
    if (m.demoOnly && ! proc.isDemo())
    {
        g.setColour (kGold); g.setFont (uiFont (11.0f));
        g.drawFittedText (tr ("この課題は Demo で練習します。左の AUDIO SOURCE を Demo にしてください。", "This mission uses the Demo. Set AUDIO SOURCE on the left to Demo."), r.removeFromTop (50), juce::Justification::topLeft, 3);
    }
    else if (! score.valid)
    {
        const bool sounding = proc.isDemo() ? proc.isPlaying() : hs.post[(size_t) proc.ownSlot()].lufsM > -150.0;
        g.setColour (kMuted); g.setFont (uiFont (11.0f));
        g.drawFittedText (sounding ? tr ("計測中…（", "Measuring… (") + juce::String (proc.scoreWindowSec(), 1) + tr (" 秒の窓がたまると判定できます）", " s window filling up)")
                                   : (proc.isDemo() ? tr ("▶ で Demo を再生すると判定できます。", "Press ▶: judging needs the Demo playing.")
                                                    : tr ("DAW を再生すると判定できます（全トラックに挿してください）。", "Play the DAW (insert on every track).")),
                          r.removeFromTop (50), juce::Justification::topLeft, 3);
    }
    else if (! live && ! proc.hasJudged)
    {
        g.setColour (kText.withAlpha (0.9f)); g.setFont (uiFont (11.0f));
        g.drawFittedText (tr ("フェーダーでバランスを作ったら［判定する］を押してください。\n\n（いつも点数を見ながら練習したいときは「点数を常に表示」をオンに）",
                              "When the balance is ready, press Judge.\n\n(To practise with the score always visible, switch on \"Always show score\".)"),
                          r.removeFromTop (100), juce::Justification::topLeft, 6);
    }
    else
    {
        const auto& sc = shownScore();
        if (! live && proc.judgedStale)
        {
            g.setColour (kGold); g.setFont (uiFont (10.0f, true));
            g.drawFittedText (tr ("変更しました。もう一度［判定する］を押してください（下は前回の判定）。", "Changed. Press Judge again (below: the last judgement)."), r.removeFromTop (30), juce::Justification::topLeft, 2);
        }
        g.setColour (sc.passed ? kPass : kAccent); g.setFont (uiFont (13.0f, true));
        g.drawText ((sc.passed ? tr ("合格 ✓  ", "PASS ✓  ") : (live ? tr ("まだ  ", "Not yet  ") : tr ("不合格  ", "Fail  "))) + juce::String (juce::roundToInt (sc.score)) + tr (" 点", " pts"),
                    head.withTrimmedRight (158), juce::Justification::centredRight);
        const int n = std::max (1, (int) sc.items.size());
        const int reserve = 62 + (proc.revealed ? 84 : 0);
        const int rowH = juce::jlimit (24, 36, (r.getHeight() - reserve) / n);
        for (const auto& it : sc.items)
        {
            auto row = r.removeFromTop (rowH);
            auto top = row.removeFromTop (rowH - 14);
            g.setColour (kText); g.setFont (uiFont (9.5f, true));
            g.drawText (it.name.get (j), top.removeFromLeft (70), juce::Justification::centredLeft);
            g.setColour (kMuted); g.setFont (uiFont (8.5f));
            g.drawText (tr ("目標 ", "T ") + (targetVisible() ? num (it.reference, 1, true) : juce::String ("?")) + tr ("  あなた ", "  you ") + num (it.yours, 1, true)
                        + u8 ("  ±") + juce::String (it.tolerance, 2), top, juce::Justification::centredRight);
            auto bar = row.removeFromTop (14).reduced (0, 4).toFloat();
            g.setColour (kLine); g.fillRoundedRectangle (bar, 2.0f);
            const float cx = bar.getCentreX(), half = bar.getWidth() * 0.5f;
            const float e = juce::jlimit (-2.5f, 2.5f, it.error() / it.tolerance);
            g.setColour (it.ok() ? kPass : kWarn);
            g.fillRect (juce::Rectangle<float>::leftTopRightBottom (std::min (cx, cx + e / 2.5f * half), bar.getY(), std::max (cx, cx + e / 2.5f * half) + 1.0f, bar.getBottom()));
            g.setColour (kGold);
            g.drawVerticalLine ((int) (cx - half / 2.5f), bar.getY() - 2.0f, bar.getBottom() + 2.0f);
            g.drawVerticalLine ((int) (cx + half / 2.5f), bar.getY() - 2.0f, bar.getBottom() + 2.0f);
            g.setColour (kText); g.drawVerticalLine ((int) cx, bar.getY() - 3.0f, bar.getBottom() + 3.0f);
        }
        r.removeFromTop (4);
        g.setColour (sc.passed ? kPass : kText.withAlpha (0.9f)); g.setFont (uiFont (10.0f));
        g.drawFittedText (coachText (sc), r.removeFromTop (proc.revealed ? 44 : 70), juce::Justification::topLeft, proc.revealed ? 3 : 5);
    }
    if (proc.revealed)
    {
        const auto& c = proc.getChallenge();
        auto box = r.removeFromBottom (std::min (r.getHeight(), 88)).reduced (0, 2);
        g.setColour (kHint.withAlpha (0.10f)); g.fillRoundedRectangle (box.toFloat(), 5.0f);
        g.setColour (kHint); g.setFont (uiFont (10.0f));
        juce::String s = tr ("答え合わせ：", "Reveal: ");
        if (m.broken)
            for (int p = 0; p < NT; ++p)
                if (std::abs (c.hidden[(size_t) p]) > 0.01f) s << u8 (ms60::roleName (hs.roles[(size_t) p], j)) << tr (" の録音レベルが ", " came in ") << num (c.hidden[(size_t) p], 1, true) << tr (" dB ずれていました。", " dB off.");
        if (m.genre < 0) s << tr ("お手本は ", "The reference was ") << ms60::genres()[(size_t) juce::jlimit (0, 8, c.genre)].name << tr (" です。", ".");
        s << "\n" << tr ("残りの動き：", "Still to move: ") << movesText();
        g.drawFittedText (s, box.reduced (8, 4), juce::Justification::topLeft, 5);
    }
}

//==============================================================================
void BalanceView::resized()
{
    const bool mm = proc.isMyMix();
    for (auto* c : std::initializer_list<juce::Component*> { &prevBtn, &nextBtn, &newBtn, &retryBtn, &levelBox, &missionBox, &sourceBox, &playBtn, &hintBtn, &matchBtn, &blindBtn, &refBtn, &yourBtn })
        c->setVisible (! mm);
    auto all = getLocalBounds().reduced (12, 10);
    headerArea = all.removeFromTop (50);
    {
        auto h = headerArea.reduced (10, 9);
        h.removeFromLeft (28 + kBrandW + 10);
        modeMyBtn.setBounds (h.removeFromLeft (70)); modeLessonBtn.setBounds (h.removeFromLeft (70)); h.removeFromLeft (10);   // My Mix | Lessons
        langBtn.setBounds (h.removeFromRight (44));
        h.removeFromRight (6);
        zoom.setBounds (h.removeFromRight (62));
        h.removeFromRight (12);
        nextBtn.setBounds (h.removeFromRight (82)); h.removeFromRight (6);
        newBtn.setBounds (h.removeFromRight (96)); h.removeFromRight (6);
        retryBtn.setBounds (h.removeFromRight (90)); h.removeFromRight (6);
        levelBox.setBounds (h.removeFromRight (96)); h.removeFromRight (6);
        prevBtn.setBounds (h.removeFromLeft (78)); h.removeFromLeft (6);
        missionBox.setBounds (h.removeFromLeft (std::min (h.getWidth(), 420)));
    }
    all.removeFromTop (10);
    cardArea = all.removeFromLeft (270);
    all.removeFromLeft (12);
    auto right = all.removeFromRight (330);
    all.removeFromRight (12);
    meterArea = right.removeFromTop (300);
    right.removeFromTop (10);
    resultArea = right;
    {
        auto rr = resultArea.reduced (14, 10);
        auto head = rr.removeFromTop (24);
        liveBtn.setBounds (head.removeFromRight (150));
        auto row = rr.removeFromTop (40).reduced (0, 4);   // [判定する] [答え合わせ] side by side
        judgeBtn.setBounds (row.removeFromLeft ((row.getWidth() - 8) / 2));
        row.removeFromLeft (8);
        revealBtn.setBounds (row);
    }
    toolsArea = all.removeFromBottom (256);
    all.removeFromBottom (12);
    stripsArea = all;
    {
        const int gap = 5, w = (stripsArea.getWidth() - (NT - 1) * gap) / NT;
        int x = stripsArea.getX();
        for (int v = 0; v < NT; ++v)
        {
            auto a = juce::Rectangle<int> (x, stripsArea.getY(), w, stripsArea.getHeight());
            x += w + gap;
            stripAreas[(size_t) v] = a;
            roleBoxes[(size_t) v].setBounds (a.getX() + 4, a.getY() + 6, a.getWidth() - 8, 22);
            leftBtns[(size_t) v].setBounds (a.getX() + 4, a.getY() + 31, 24, 20);
            rightBtns[(size_t) v].setBounds (a.getRight() - 28, a.getY() + 31, 24, 20);
            const int bw = (a.getWidth() - 12) / 2;
            soloBtns[(size_t) v].setBounds (a.getX() + 4, a.getY() + 54, bw, 22);
            cutBtns[(size_t) v].setBounds (a.getX() + 8 + bw, a.getY() + 54, bw, 22);
            faders[(size_t) v].setBounds (a.getX() + 26, a.getY() + 96, a.getWidth() - 28, a.getHeight() - 96 - 90);
        }
    }
    {
        auto t = toolsArea.reduced (16, 10);
        t.removeFromTop (30);
        auto ab = t.removeFromLeft (330).removeFromTop (44);
        refBtn.setBounds (ab.removeFromLeft (160).reduced (0, 2));
        ab.removeFromLeft (10);
        yourBtn.setBounds (ab.removeFromLeft (160).reduced (0, 2));
        const int by = refBtn.getBottom() + 4 + 24;
        loopBtn.setBounds (refBtn.getX(), by, 160, 26);
        layoutBtn.setBounds (yourBtn.getX(), by, 160, 26);
        auto sn = juce::Rectangle<int> (toolsArea.getRight() - 16 - 250 + 76, toolsArea.getY() + 40, 174, 30);
        for (int i = 0; i < 3; ++i) saveBtns[(size_t) i].setBounds (sn.getX() + i * 58, sn.getY(), 54, 28);
        for (int i = 0; i < 3; ++i) recallBtns[(size_t) i].setBounds (sn.getX() + i * 58, sn.getY() + 34, 54, 28);
        zeroBtn.setBounds (sn.getX(), sn.getY() + 70, 170, 28);
        auto gb = juce::Rectangle<int> (toolsArea.getX() + 16, toolsArea.getBottom() - 74 + 20, toolsArea.getWidth() - 32, 36);
        const int gw = (gb.getWidth() - 8 * 4) / 9;
        for (int i = 0; i < 9; ++i) genreBtns[(size_t) i].setBounds (gb.getX() + i * (gw + 4), gb.getY(), gw, 32);
    }
    // left card controls (same places as the other Mix Study Notes)
    {
        const int y0 = cardArea.getBottom() - 292;
        auto c = juce::Rectangle<int> (cardArea.getX() + 14, y0 + 26, cardArea.getWidth() - 28, 260);
        auto srcRow = c.removeFromTop (28);
        playBtn.setBounds (srcRow.removeFromRight (60).reduced (1));
        srcRow.removeFromRight (4);
        sourceBox.setBounds (srcRow);
        c.removeFromTop (4);
        auto row2 = c.removeFromTop (28);
        slotBox.setBounds (row2); varBox.setBounds (row2);
        c.removeFromTop (30);   // BALANCE SETUP eyebrow
        matchBtn.setBounds (c.removeFromTop (28));
        c.removeFromTop (4);
        blindBtn.setBounds (c.removeFromTop (28));
        c.removeFromTop (4);
        hintBtn.setBounds (c.removeFromTop (28).reduced (1));
    }
    if (mm) slotBox.setBounds (cardArea.getX() + 14, cardArea.getY() + 12 + 16 + 26 + 84 + 16, cardArea.getWidth() - 28, 28);
}
