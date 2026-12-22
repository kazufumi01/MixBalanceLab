// Copyright (c) Johan Plus Kei, Kazufumi Nishida
#include "PluginEditor.h"

using namespace jpk::flat;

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
}

//==============================================================================
juce::Label* FaderLookAndFeel::createSliderTextBox (juce::Slider& s)
{
    auto* l = LookAndFeel_V4::createSliderTextBox (s);
    l->setFont (mono (12.0f));
    l->setJustificationType (juce::Justification::centred);
    return l;
}

// Console fader: groove in the ring colour, dB ticks, a white cap
void FaderLookAndFeel::drawLinearSlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float, float, juce::Slider::SliderStyle, juce::Slider& s)
{
    const float cx = x + w * 0.5f - 10.0f;
    g.setColour (col::ring); g.fillRect (cx - 2.0f, (float) y, 4.0f, (float) h);
    g.setFont (mono (11.0f));
    for (int db : { 12, 6, 0, -6, -12, -18, -24 })
    {
        const float yy = (float) s.getPositionOfValue (db);
        g.setColour (db == 0 ? col::text : col::sub.withAlpha (0.78f));
        g.fillRect (cx + 5.0f, yy - 0.5f, db == 0 ? 8.0f : 5.0f, 1.0f);
        g.drawText ((db > 0 ? "+" : (db < 0 ? minus() : juce::String())) + juce::String (std::abs (db)), juce::Rectangle<int> ((int) cx + 15, (int) yy - 6, 26, 12), juce::Justification::centredLeft, false);
    }
    const float zy = (float) s.getPositionOfValue (0.0);
    g.setColour (col::sub.withAlpha (0.7f));
    g.fillRect (juce::Rectangle<float>::leftTopRightBottom (cx - 2.0f, std::min (pos, zy), cx + 2.0f, std::max (pos, zy)));
    const auto cap = juce::Rectangle<float> (cx - 15.0f, pos - 7.0f, 30.0f, 14.0f);
    g.setColour (s.isEnabled() ? col::text : col::sub.withAlpha (0.4f)); g.fillRect (cap);
    g.setColour (col::hotFg); g.fillRect (cap.getX() + 4.0f, cap.getCentreY() - 0.5f, cap.getWidth() - 8.0f, 1.0f);
}

//==============================================================================
BalanceView::BalanceView (BalanceProcessor& p) : proc (p)
{
    setLookAndFeel (&lnf);
    auto& st = proc.apvts;
    proc.copyDisplayState (hs);

    for (auto* c : std::initializer_list<juce::Component*> { &picker, &modeMyBtn, &modeLessonBtn, &prevBtn, &nextBtn, &retryBtn, &newBtn, &langBtn, &helpBtn,
                                                              &levelBtn[0], &levelBtn[1], &levelBtn[2], &stopBtn, &demoBtn, &trackBtn, &songBtn, &matchBtn, &blindBtn, &hintBtn,
                                                              &judgeBtn, &revealBtn, &liveBtn, &refBtn, &yourBtn, &loopBtn, &layoutBtn, &zeroBtn, &zoom, &credit })
        addAndMakeVisible (c);
    for (auto& b : saveBtns) addAndMakeVisible (b);
    for (auto& b : recallBtns) addAndMakeVisible (b);
    for (auto& b : genreBtns) addChildComponent (b);

    helpBtn.setClickingTogglesState (true); helpBtn.setToggleState (true, juce::dontSendNotification);
    helpBtn.onClick = [this] { helpOn = helpBtn.getToggleState(); help.hide(); repaint(); };
    prevBtn.setIcon (FB::Icon::Prev); nextBtn.setIcon (FB::Icon::Next); retryBtn.setIcon (FB::Icon::Retry);
    picker.onSelect = [this] (int i) { if (i != proc.getMission()) { proc.setMission (i); refreshTexts(); } };
    for (int i = 0; i < 3; ++i) levelBtn[i].onClick = [this, i] { proc.setLevel (i); refreshTexts(); };
    retryBtn.onClick = [this] { proc.retry(); refreshTexts(); };
    newBtn.onClick   = [this] { proc.newChallenge(); refreshTexts(); };
    prevBtn.onClick  = [this] { if (proc.getMission() > 0) { proc.setMission (proc.getMission() - 1); refreshTexts(); } };
    nextBtn.onClick  = [this] { proc.setMission ((proc.getMission() + 1) % ms60::numLessons()); refreshTexts(); };
    revealBtn.setClickingTogglesState (true);
    revealBtn.onClick = [this] { proc.revealed = revealBtn.getToggleState(); refreshTexts(); };
    langBtn.onClick  = [this] { proc.setJapanese (! proc.isJapanese()); refreshTexts(); };
    hintBtn.onClick  = [this] { if (proc.hints.opened < 2) proc.getProgress().noteHints (mission().code, proc.hints.openNext()); refreshTexts(); };
    judgeBtn.setToggleState (true, juce::dontSendNotification); judgeBtn.onClick = [this] { judge(); };
    liveBtn.setClickingTogglesState (true);
    liveBtn.onClick  = [this] { proc.setLiveScore (liveBtn.getToggleState()); refreshTexts(); };
    blindBtn.setClickingTogglesState (true);
    blindBtn.onClick = [this] { proc.setBlind (blindBtn.getToggleState()); repaint(); };
    stopBtn.onClick  = [this] { if (proc.isDemo()) proc.setPlaying (! proc.isPlaying()); };
    demoBtn.onClick  = [this] { setSource (1); };
    trackBtn.onClick = [this] { setSource (0); };
    zeroBtn.onClick  = [this] { proc.setAllFaders ({}); };
    refBtn.onClick   = [this] { proc.setReference (true); };
    yourBtn.onClick  = [this] { proc.setReference (false); };
    loopBtn.onClick  = [this] { proc.setDrumLoop (! proc.isDrumLoop()); };
    layoutBtn.onClick = [this] { proc.resetLayout(); };
    modeMyBtn.onClick = [this] { proc.setMode (jpk::lab::Mode::MyMix); refreshTexts(); };
    modeLessonBtn.onClick = [this] { proc.setMode (jpk::lab::Mode::Lessons); refreshTexts(); };
    songBtn.onClick = [this]
    {
        juce::PopupMenu m;
        if (proc.isDemo())
        {
            for (int v = 0; v < StemSynth::kNumVariations; ++v) m.addItem (v + 1, StemSynth::variationName (v, false), true, v == proc.getVariation());
            m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&songBtn), [this] (int r) { if (r > 0) { proc.setVariation (r - 1); } });
        }
        else
        {
            for (int t = 0; t < NT; ++t)
                m.addItem (t + 1, "Track " + juce::String (t + 1) + u8 (" \xe2\x80\x94 ") + proc.trackLabel (t)
                                  + (proc.isTrackUsedByOther (t) ? tr ("（使用中）", " (in use)") : juce::String()),
                           true, t == proc.ownSlot());
            bool hasLoop = false;
            for (int t = 0; t < NT; ++t) hasLoop = hasLoop || proc.trackLabel (t) == ms60::roleName (ms60::RLoop, false);
            if (! hasLoop)   // Drum Loop is not on any track yet: same as DRUMS AS ONE LOOP, and this instance takes Track 1
            {
                const bool taken = proc.isTrackUsedByOther (0);
                m.addSeparator();
                m.addItem (NT + 1, "Drum Loop" + (taken ? tr ("（Track 1 が使用中）", " (Track 1 in use)")
                                                        : tr ("（Track 1・Snare と Hi-Hat は Off）", " (Track 1, Snare and Hi-Hat go Off)")), ! taken);
            }
            m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&songBtn), [this] (int r)
            {
                if (r == NT + 1) { proc.setDrumLoop (true); slotBox.setSelectedId (1); }
                else if (r > 0) slotBox.setSelectedId (r);
            });
        }
    };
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
        f.setLookAndFeel (&faderLnf);
        f.setSliderStyle (juce::Slider::LinearVertical);
        f.setRange (kFaderMin, kFaderMax, 0.1);
        f.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 64, 20);
        f.setDoubleClickReturnValue (true, 0.0);
        f.setWantsKeyboardFocus (false);
        f.onDragStart = [this, v] { proc.beginChannelGesture (trackAt (v)); };
        f.onDragEnd = [this, v] { proc.endChannelGesture (trackAt (v)); };
        f.onValueChange = [this, v] { proc.setChannelFaderDb (trackAt (v), (float) faders[(size_t) v].getValue()); };
        addAndMakeVisible (f);

        roleBtns[(size_t) v].setSmallCaption ({}); roleBtns[(size_t) v].setTracking (0.02f);
        roleBtns[(size_t) v].onClick = [this, v]
        {
            juce::PopupMenu m;
            const int cur = hs.roles[(size_t) trackAt (v)];
            for (int r = 0; r < ms60::kNumRoles; ++r) m.addItem (r + 1, u8 (ms60::roleName (r, false)), true, r == cur);
            m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&roleBtns[(size_t) v]), [this, v] (int r) { if (r > 0) proc.setRole (trackAt (v), r - 1); });
        };
        leftBtns[(size_t) v].setIcon (FB::Icon::Prev); rightBtns[(size_t) v].setIcon (FB::Icon::Next);
        leftBtns[(size_t) v].onClick  = [this, v] { proc.moveStrip (v, -1); };
        rightBtns[(size_t) v].onClick = [this, v] { proc.moveStrip (v, +1); };
        soloBtns[(size_t) v].setButtonText ("S");
        soloBtns[(size_t) v].onClick = [this, v] { proc.hub->toggleSolo (trackAt (v)); };
        cutBtns[(size_t) v].setButtonText ("CUT"); cutBtns[(size_t) v].setTracking (0.04f);
        cutBtns[(size_t) v].onClick = [this, v] { proc.hub->toggleCut (trackAt (v)); };
        for (auto* b : { &roleBtns[(size_t) v], &leftBtns[(size_t) v], &rightBtns[(size_t) v], &soloBtns[(size_t) v], &cutBtns[(size_t) v] }) addAndMakeVisible (b);
    }
    addChildComponent (slotBox);
    slotBox.addItemList ({ "Track 1", "Track 2", "Track 3", "Track 4", "Track 5", "Track 6", "Track 7", "Track 8" }, 1);
    aSlot = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (st, pid::slot, slotBox);
    matchBtn.setClickingTogglesState (true); matchBtn.setTracking (0.04f);
    aMatch = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (st, pid::loudMatch, matchBtn);
    blindBtn.setTracking (0.04f); loopBtn.setTracking (0.04f); layoutBtn.setTracking (0.04f); zeroBtn.setTracking (0.04f);
    refBtn.setTracking (0.04f); yourBtn.setTracking (0.04f); songBtn.setTracking (0.02f);

    addAndMakeVisible (help);
    setupHelp();
    help.toFront (false);
    for (int c = 0; c < NT; ++c) lastFader[(size_t) c] = hs.faderDb[(size_t) c];
    refreshTexts();
    startTimerHz (30);
}

BalanceView::~BalanceView()
{
    stopTimer();
    for (auto& f : faders) f.setLookAndFeel (nullptr);
    setLookAndFeel (nullptr);
}

void BalanceView::setSource (int s)
{
    if (auto* pr = proc.apvts.getParameter (pid::source)) { pr->beginChangeGesture(); pr->setValueNotifyingHost (pr->convertTo0to1 ((float) s)); pr->endChangeGesture(); }
    refreshTexts();
}

bool BalanceView::targetShownFor (int track) const
{
    const auto& m = mission();
    if (proc.isMyMix()) return ms60::roleGroup (hs.roles[(size_t) track]) >= 0 && (int) param (pid::genre) != 0;   // the genre chosen below is the guide
    if (m.kind != ms60::Kind::Fader || ! targetVisible()) return false;
    const int g = ms60::roleGroup (hs.roles[(size_t) track]);
    return g >= 0 && (m.scoreMask & (1 << g)) != 0;
}

void BalanceView::refreshPicker()
{
    std::vector<LessonPicker::Item> items;
    for (int i = 0; i < ms60::numLessons(); ++i)
    {
        const auto& m = ms60::missionAt (i);
        items.push_back ({ m.code, m.title.get (ja()), proc.getProgress().isPassed (m.code) });
    }
    picker.set (std::move (items), proc.getMission());
}

void BalanceView::refreshTexts()
{
    const bool mm = proc.isMyMix();
    if (! mm)
    {   // MISSION: goal + first move + JUDGE as up to 4 numbered steps, control names in bold
        const bool j = ja(); const auto& m = mission();
        const juce::StringArray terms { "JUDGE", "Solo", "SOLO", juce::String::fromUTF8 ("フェーダー"), "fader", juce::String::fromUTF8 ("Kick 比"), "vs Kick" };
        std::vector<juce::String> v { m.goal.get (j) };
        for (auto& s : jpk::flat::splitSteps (m.how.get (j), 2)) v.push_back (s);
        if (m.kind == ms60::Kind::Fader) v.push_back (j ? juce::String::fromUTF8 ("**JUDGE** を押す") : juce::String ("Press **JUDGE**"));
        while (v.size() > 4) { v[v.size() - 2] += " " + v.back(); v.pop_back(); }
        for (auto& s : v) s = jpk::flat::boldTerms (s, terms);
        stepList.setSteps (v);
    }
    modeMyBtn.setToggleState (mm, juce::dontSendNotification);
    modeLessonBtn.setToggleState (! mm, juce::dontSendNotification);
    guide = proc.guideItems();
    const auto& m = mission();
    refreshPicker();
    for (int i = 0; i < 3; ++i) levelBtn[i].setToggleState (i == proc.getLevel(), juce::dontSendNotification);
    prevBtn.setEnabled (proc.getMission() > 0);
    revealBtn.setToggleState (proc.revealed, juce::dontSendNotification);
    langBtn.setButtonText (ja() ? "JA" : "EN");
    hintBtn.setButtonText ("HINT " + juce::String (std::min (2, proc.hints.opened)) + " / 2");
    hintBtn.setEnabled (proc.hints.opened < 2);
    liveBtn.setToggleState (proc.isLiveScore(), juce::dontSendNotification);
    blindBtn.setToggleState (proc.isBlind(), juce::dontSendNotification);
    for (int i = 0; i < 9; ++i) genreBtns[(size_t) i].setButtonText (ms60::genres()[(size_t) i].name);
    for (int v = 0; v < NT; ++v) shownRoles[(size_t) v] = -1;   // forces the role buttons to be re-labelled in the next timer tick
    const bool fader = m.kind == ms60::Kind::Fader;
    liveBtn.setVisible (! mm && fader);
    judgeBtn.setVisible (! mm && fader && ! proc.isLiveScore());
    revealBtn.setVisible (! mm && fader);
    newBtn.setEnabled (fader);
    trackBtn.setEnabled (! m.demoOnly);
    for (auto& b : genreBtns) b.setVisible (! fader || mm);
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
            roleBtns[(size_t) v].setButtonText (u8 (ms60::roleName (role, false)));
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
        faders[(size_t) v].setEnabled (role != ms60::ROff);
        leftBtns[(size_t) v].setEnabled (v > 0); rightBtns[(size_t) v].setEnabled (v < NT - 1);
    }
    if (layoutChanged && proc.hasJudged) proc.judgedStale = true;
    loopBtn.setToggleState (proc.isDrumLoop(), juce::dontSendNotification);
    loopBtn.setButtonText (proc.isDrumLoop() ? "BACK TO 3 DRUMS" : "DRUMS AS ONE LOOP");

    if (proc.judgePendingAt > 0.0 && now >= proc.judgePendingAt) judge();
    const bool passedNow = m.kind == ms60::Kind::Fader
                        && (proc.isLiveScore() ? (score.valid && score.passed) : (proc.hasJudged && ! proc.judgedStale && proc.judged.passed));
    if (passedNow && ! proc.getProgress().isPassed (m.code)) { proc.getProgress().markPassed (m.code); refreshPicker(); }
    judgeBtn.setEnabled (proc.judgePendingAt <= 0.0);
    if (proc.getMission() != lastMission || proc.getChallenge().seed != lastSeed) { lastMission = proc.getMission(); refreshTexts(); }

    const bool demo = proc.isDemo();
    demoBtn.setSkin (demo ? FB::Skin::Hot : FB::Skin::Panel); trackBtn.setSkin (demo ? FB::Skin::Panel : FB::Skin::Hot);
    demoBtn.setToggleState (demo, juce::dontSendNotification); trackBtn.setToggleState (! demo, juce::dontSendNotification);
    const bool pl = proc.isPlaying() && demo;
    stopBtn.setIcon (pl ? FB::Icon::Stop : FB::Icon::Play); stopBtn.setSmallCaption (pl ? "STOP" : "PLAY"); stopBtn.setEnabled (demo);
    {
        auto nm = juce::String (StemSynth::variationName (proc.getVariation(), false)).fromFirstOccurrenceOf (". ", false, false).replace (" (", u8 (" \xc2\xb7 ")).replace (")", "");
        songBtn.setButtonText (demo ? (pl ? u8 ("\xe2\x96\xb6 ") : juce::String()) + nm : "TRACK " + juce::String (proc.ownSlot() + 1) + u8 (" \xc2\xb7 ") + proc.trackLabel (proc.ownSlot()));
        songBtn.setEnabled (! m.demoOnly || demo);
    }
    refBtn.setEnabled (demo); yourBtn.setEnabled (demo);
    refBtn.setToggleState (proc.isReference(), juce::dontSendNotification);
    yourBtn.setToggleState (! proc.isReference(), juce::dontSendNotification);
    const int gi = (int) param (pid::genre);
    for (int i = 0; i < 9; ++i) genreBtns[(size_t) i].setToggleState (i == gi, juce::dontSendNotification);
    for (int i = 0; i < 3; ++i)
    {
        recallBtns[(size_t) i].setEnabled (hs.snaps[(size_t) i].occupied);
        recallBtns[(size_t) i].setToggleState (hs.activeSnap == i, juce::dontSendNotification);
        recallBtns[(size_t) i].setTooltip (hs.snaps[(size_t) i].label);
    }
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
    g.fillAll (col::bg);
    drawTopBar (g, barArea);
    {   // brand
        auto b = barArea.reduced (12, 0).withWidth (224);
        g.setColour (col::text); g.setFont (caps (14.0f, 0.08f));
        g.drawText ("MSN060 BALANCE", b.removeFromTop (barArea.getHeight() / 2 + 4).withTrimmedTop (4), juce::Justification::bottomLeft, false);
        g.setColour (col::sub); g.setFont (sans (11.0f));
        g.drawText (u8 ("Mix Study Note \xc2\xb7 Level balance \xc2\xb7 v" JucePlugin_VersionString), b, juce::Justification::topLeft, false);
    }
    for (int i = 0; i < 4; ++i) if (sepX[i] > 0) drawBarSeparator (g, sepX[i], barArea);
    drawPanel (g, cardArea);
    if (proc.isMyMix()) paintLeftMyMix (g); else paintLeftLesson (g);
    for (int v = 0; v < NT; ++v) paintStrip (g, v, stripAreas[(size_t) v]);
    paintTools (g);
    paintReadout (g);
    if (proc.isMyMix()) paintGuide (g); else paintJudge (g);
}

juce::String BalanceView::criteriaText() const
{
    const auto& m = mission();
    if (m.kind == ms60::Kind::Free) return tr ("判定はありません。ジャンルのバランスを自由に試します", "No judging: try genre balances freely");
    const float a = proc.tolerance (0), b = proc.tolerance (1);
    const juce::String groups = m.scoreMask == ms60::GroupA ? tr ("グループ A の", "group A") : tr ("全トラックの", "every track's");
    return groups + tr ("基準（Kick）比が目標 ±", " level vs the reference within ±") + juce::String (a, 2)
         + (m.scoreMask != ms60::GroupA ? tr (" dB（B・C は ±", " dB (B and C ±") + juce::String (b, 2) + tr (" dB）", " dB)") : tr (" dB 以内", " dB of the target"));
}

juce::String BalanceView::movesText() const
{
    if (! deltaValid) return tr ("（PLAY で再生して計測窓がたまると表示します）", "(shown once the material plays for one window)");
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
    return parts.isEmpty() ? tr ("なし。［JUDGE］を押しましょう", "nothing. Press JUDGE") : parts.joinIntoString (tr ("、", ", "));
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

void BalanceView::paintLeftLesson (juce::Graphics& g)
{
    const auto& m = mission();
    const bool j = ja();
    g.setColour (col::target); g.setFont (mono (13.0f, true));
    static const char* const kLv[] = { "BEG", "INT", "ADV" };
    g.drawText (juce::String (m.code) + u8 (" \xc2\xb7 ") + kLv[proc.getLevel()], codeR, juce::Justification::centredLeft, false);
    drawLines (g, m.title.get (j), titleR, sans (18.0f, true), col::text, 2, 1.4f);
    drawCaps (g, "MISSION", missionLabelR);
    stepList.paint (g, goalR);
    {   // PASS CRITERIA: amber rule at the left
        g.setColour (col::target); g.fillRect (critR.getX(), critR.getY(), 3, critR.getHeight());
        auto c = critR.withTrimmedLeft (13);
        drawCaps (g, "PASS CRITERIA", c.removeFromTop (18), col::target);
        drawLines (g, criteriaText(), c, sans (12.0f), col::target, 4, 1.3f);
    }
    drawCaps (g, "SOURCE", sourceLabelR);
    if (m.demoOnly) { g.setColour (col::target); g.setFont (sans (11.0f)); g.drawText (tr ("この課題は DEMO で練習", "This mission uses DEMO"), sourceLabelR.withTrimmedLeft (60), juce::Justification::centredRight, false); }
    {   // AUTO checkbox
        auto a = autoR; auto box = a.removeFromLeft (14).withSizeKeepingCentre (11, 11).toFloat();
        if (proc.isAutoSource()) { g.setColour (col::text); g.fillRect (box); } else { g.setColour (col::sub); g.drawRect (box, 1.0f); }
        g.setColour (col::sub); g.setFont (sans (11.0f));
        g.drawText (u8 ("AUTO \xc2\xb7 DAW PLAY \xe2\x86\x92 TRACK"), a.withTrimmedLeft (6), juce::Justification::centredLeft, false);
    }
    drawCaps (g, "LISTEN", listenLabelR);
    if (proc.hints.opened > 0)
    {
        juce::String h;
        for (int i = 0; i < std::min (proc.hints.opened, (int) m.hints.size()); ++i)
            h << m.hints[(size_t) i].get (j).replace ("{v}", movesText()) << "\n";
        auto r = hintTextR;
        drawCaps (g, "HINT " + juce::String (std::min (2, proc.hints.opened)), r.removeFromTop (14), col::target);
        drawLines (g, h.trimEnd(), r, sans (12.0f), col::text, 6, 1.3f);
    }
    {
        const int total = ms60::numMissions() - 1;   // free practice is not counted
        int passed = 0;
        for (int i = 0; i < ms60::numMissions(); ++i) if (ms60::missionAt (i).kind != ms60::Kind::Free && proc.getProgress().isPassed (ms60::missionAt (i).code)) ++passed;
        g.setColour (col::ring); g.fillRect (progBarR);
        g.setColour (col::sub); g.fillRect (progBarR.withWidth (progBarR.getWidth() * passed / juce::jmax (1, total)));
        g.setFont (sans (11.0f)); g.drawText ("COURSE " + juce::String (passed) + " / " + juce::String (total), progLabelR, juce::Justification::centredLeft, false);
    }
}

void BalanceView::paintLeftMyMix (juce::Graphics& g)
{
    g.setColour (col::target); g.setFont (mono (13.0f, true)); g.drawText ("MY MIX", codeR, juce::Justification::centredLeft, false);
    drawLines (g, tr ("自分の曲のバランス", "Balance of your song"), titleR, sans (18.0f, true), col::text, 2, 1.4f);
    drawLines (g, tr ("曲のトラックごとに1つ挿します（8トラックまで）。どの画面からも8本のフェーダーを動かせます。点数や判定はありません。",
                      "Insert one per track of your song (up to eight). Any window moves all eight faders. No score, no judging."),
               goalR, sans (13.0f), col::text, 6, 1.3f);
    drawCaps (g, "THIS TRACK", slotLabelR);
    drawLines (g, tr ("このインスタンスが担当するトラックです。DAW の音声にフェーダーだけがかかり、0 dB ならそのまま素通しです。\n\n下のジャンルボタンを選ぶと、各トラックの目安（アンバーの線）と差が出ます。Flat 以外が目安です。\n\n練習は LESSON で行います。自分の曲のフェーダー・役割・並びは退避され、戻ると復元されます。",
                      "The track this instance handles. Only the fader acts on the DAW audio; at 0 dB it passes bit for bit.\n\nPick a genre below to see each track against its guide (amber line); Flat is no guide.\n\nLessons use the DEMO. Your faders, roles and order are kept and restored when you return."),
               noteR, sans (12.0f), col::sub, 16, 1.3f);
}

void BalanceView::paintGuide (juce::Graphics& g)
{
    drawPanel (g, judgeArea);
    drawCaps (g, "GUIDE", { judgeArea.getX() + 16, judgeArea.getY() + 16, 100, 14 });
    auto r = judgeArea.reduced (16, 0).withTrimmedTop (48).withTrimmedBottom (16);
    g.setColour (col::sub); g.setFont (sans (12.0f));
    g.drawFittedText (tr ("目安です。点数ではありません。", "A rule of thumb, not a score."), r.removeFromTop (18), juce::Justification::topLeft, 1);
    r.removeFromTop (8);
    bool any = false;
    for (const auto& it : guide)
    {
        const bool flag = it.lamp == jpk::lab::Lamp::Yellow || it.lamp == jpk::lab::Lamp::Red;
        if (! flag && it.lamp != jpk::lab::Lamp::Off) continue;
        if (it.lamp == jpk::lab::Lamp::Off && it.reason.get (true)[0] == 0) continue;
        any = true;
        auto row = r.removeFromTop (66);
        const auto dot = row.removeFromLeft (22).removeFromTop (22).toFloat();
        drawDot (g, dot.getCentreX(), dot.getCentreY(), 10.0f, jpk::lab::lampColour (it.lamp));
        g.setColour (col::text); g.setFont (sans (13.0f, true));
        g.drawText (it.name.get (ja()) + "  " + it.value, row.removeFromTop (20), juce::Justification::centredLeft, false);
        drawLines (g, it.reason.get (ja()), row, sans (12.0f), col::sub, 2, 1.3f);
    }
    if (! any && ! guide.empty() && guide.front().lamp != jpk::lab::Lamp::Off)
    {
        g.setColour (col::text); g.setFont (sans (14.0f));
        g.drawFittedText (tr ("気になる点はありません。", "Nothing stands out."), r.removeFromTop (44), juce::Justification::topLeft, 2);
    }
}

// One track: role, order, group badge, live level bar, vs-reference scale (yours = cyan, target = amber), fader, numbers.
void BalanceView::paintStrip (juce::Graphics& g, int v, juce::Rectangle<int> area)
{
    const int t = trackAt (v), role = hs.roles[(size_t) t], grp = ms60::roleGroup (role);
    const bool off = role == ms60::ROff;
    drawPanel (g, area);
    if (! off) { g.setColour (ui::roleHue (role).withAlpha (0.35f + 0.65f * ui::groupDepth (grp))); g.fillRect (area.getX(), area.getY(), area.getWidth(), 3); }   // instrument hue, depth = group
    {   // group badge between the arrows
        const auto b = juce::Rectangle<float> ((float) area.getCentreX() - 10.0f, (float) area.getY() + 42.0f, 20.0f, 20.0f);
        g.setColour (off ? col::ring : col::text); g.fillRect (b);
        g.setColour (off ? col::sub : col::hotFg); g.setFont (mono (11.0f, true));
        g.drawText (ms60::groupLetter (grp), b.toNearestInt(), juce::Justification::centred, false);
    }
    const auto sb = faders[(size_t) v].getBounds();
    const int top = sb.getY() + 2, bot = sb.getBottom() - 24;
    if (! proc.isDemo())
    {
        const bool own = t == proc.ownSlot(), online = hs.slotOnline[(size_t) t];
        g.setColour (own ? col::text : (online ? col::sub : col::sub.withAlpha (0.78f))); g.setFont (sans (11.0f, own));
        g.drawText ("TRACK " + juce::String (t + 1) + (own ? juce::String (u8 (" \xe2\x97\x8f")) : juce::String()), juce::Rectangle<int> (area.getX() + 4, area.getY() + 100, area.getWidth() - 8, 14), juce::Justification::centred, false);
    }
    if (off)
    {
        g.setColour (col::sub); g.setFont (caps (11.0f, 0.1f));
        g.drawText ("OFF", area.withTrimmedTop (area.getHeight() / 2 - 12).withHeight (24), juce::Justification::centred, false);
        return;
    }
    const bool numbers = numbersVisible();
    const auto& pr = hs.post[(size_t) t];

    {   // live level (momentary loudness) with a peak tick
        const auto bar = juce::Rectangle<float> ((float) area.getX() + 8.0f, (float) top, 6.0f, (float) (bot - top));
        g.setColour (col::ring); g.fillRect (bar);
        if (numbers)
        {
            auto frac = [] (double db, double lo, double hi) { return (float) juce::jlimit (0.0, 1.0, (db - lo) / (hi - lo)); };
            const float fm = pr.lufsM > -150 ? frac (pr.lufsM, -40.0, -4.0) : 0.0f, fp = pr.peakDb > -150 ? frac (pr.peakDb, -40.0, 0.0) : 0.0f;
            g.setColour (col::text.withAlpha (0.85f)); g.fillRect (bar.withTop (bar.getBottom() - bar.getHeight() * fm));
            if (fp > 0.0f) { g.setColour (col::text); g.fillRect (bar.getX() - 1.0f, bar.getBottom() - bar.getHeight() * fp, bar.getWidth() + 2.0f, 1.5f); }
        }
    }
    // vs-reference scale
    const auto scale = juce::Rectangle<int> (area.getX() + 20, top + 14, 10, bot - top - 28);
    g.setColour (col::ring); g.fillRect (scale);
    auto yOf = [&] (float d) { return juce::jmap (juce::jlimit (-9.0f, 9.0f, d), -9.0f, 9.0f, (float) scale.getBottom() - 2.0f, (float) scale.getY() + 2.0f); };
    for (int d : { -6, -3, 0, 3, 6 }) { g.setColour (d == 0 ? col::text.withAlpha (0.8f) : col::selected); g.fillRect ((float) scale.getX() + 1.0f, yOf ((float) d) - 0.5f, (float) scale.getWidth() - 2.0f, 1.0f); }
    g.setColour (col::sub); g.setFont (mono (11.0f));
    g.drawText ("+9", scale.getX() - 4, scale.getY() - 12, scale.getWidth() + 8, 11, juce::Justification::centred, false);
    g.drawText (minus() + "9", scale.getX() - 4, scale.getBottom() + 1, scale.getWidth() + 8, 11, juce::Justification::centred, false);
    const auto tgt = proc.targetDelta();
    const bool isRef = t == BalanceProcessor::refTrack (hs.roles);
    if (! isRef)
    {
        if (targetShownFor (t)) { g.setColour (col::target); g.fillRect ((float) scale.getX() - 2.0f, yOf (tgt[(size_t) t]) - 1.5f, (float) scale.getWidth() + 4.0f, 3.0f); }
        if (numbers && std::isfinite (delta[(size_t) t]))
        {
            const float y0 = yOf (0.0f), yy = yOf (delta[(size_t) t]);
            g.setColour (col::data.withAlpha (0.45f));
            g.fillRect (juce::Rectangle<float>::leftTopRightBottom ((float) scale.getCentreX() - 2.0f, std::min (y0, yy), (float) scale.getCentreX() + 2.0f, std::max (y0, yy) + 1.0f));
            g.setColour (col::data); g.fillRect ((float) scale.getX() + 1.0f, yy - 1.5f, (float) scale.getWidth() - 2.0f, 3.0f);
        }
    }
    // numbers under the fader
    auto numArea = juce::Rectangle<int> (area.getX() + 10, area.getBottom() - 100, area.getWidth() - 16, 96);
    auto line = [&] (const juce::String& name, const juce::String& val, juce::Colour vc, float size)
    {
        auto a = numArea.removeFromTop (32);
        g.setColour (col::sub); g.setFont (sans (11.0f)); g.drawText (name, a.removeFromTop (13), juce::Justification::centredLeft, false);
        g.setColour (vc); g.setFont (mono (size, true)); g.drawText (val, a, juce::Justification::centredLeft, false);
    };
    line (isRef ? "Reference" : "vs ref", isRef ? juce::String ("0.0") : (numbers ? num (delta[(size_t) t], 1, true) : u8 ("\xe2\x80\xa2\xe2\x80\xa2")), col::data, 17.0f);
    line ("Target", (mission().kind == ms60::Kind::Free && ! proc.isMyMix()) ? dash() : (isRef ? juce::String ("0.0") : (targetShownFor (t) ? num (tgt[(size_t) t], 1, true) : (mission().kind == ms60::Kind::Fader && ! targetVisible() ? juce::String ("?") : dash()))), col::target, 15.0f);
    line ("LUFS", numbers ? num (pr.lufsW) : u8 ("\xe2\x80\xa2\xe2\x80\xa2"), col::text, 13.0f);
}

void BalanceView::paintTools (juce::Graphics& g)
{
    drawPanel (g, toolsArea);
    const auto& m = mission();
    const bool j = ja();
    const int x0 = toolsArea.getX() + 16, y0 = toolsArea.getY() + 16;
    drawCaps (g, "A / B COMPARE", { x0, y0, 330, 14 });
    drawCaps (g, "SNAPSHOTS", { toolsArea.getRight() - 16 - 290, y0, 290, 14 });
    drawCaps (g, "VOLUME GROUPS", { x0 + 370, y0, 300, 14 });
    {   // A/B caption
        juce::String c;
        if (! proc.isDemo()) c = tr ("A/B は DEMO のときに使えます（DAW のインスタンスは自分のトラックだけを扱うため）。", "A/B works with DEMO (a DAW instance handles only its own track).");
        else if (m.kind == ms60::Kind::Free) c = tr ("A = 下で選んだジャンルのバランス、B = いまのフェーダー。", "A = the genre chosen below, B = your faders.");
        else if (targetVisible()) c = tr ("A = 目標のバランス（", "A = the target balance (") + ms60::genres()[(size_t) juce::jlimit (0, 8, proc.getChallenge().genre)].name + tr ("）。B = あなたのフェーダー。", "). B = your faders.");
        else c = tr ("A = 隠れたジャンルのバランス（ANSWER で表示）。B = あなたのフェーダー。", "A = a hidden genre balance (shown on ANSWER). B = your faders.");
        drawLines (g, c, { x0, y0 + 64, 330, 34 }, sans (12.0f), col::sub, 2, 1.3f);
    }
    {   // snapshot labels
        const auto b0 = saveBtns[0].getBounds(), r0 = recallBtns[0].getBounds();
        g.setColour (col::sub); g.setFont (sans (11.0f));
        g.drawText ("STORE", b0.getX() - 82, b0.getY(), 76, b0.getHeight(), juce::Justification::centredRight, false);
        g.drawText ("RECALL", r0.getX() - 82, r0.getY(), 76, r0.getHeight(), juce::Justification::centredRight, false);
    }
    {   // volume groups: A / B / C
        for (int gi = 0; gi < 3; ++gi)
        {
            auto row = juce::Rectangle<int> (x0 + 370, y0 + 26 + gi * 30, 330, 26);
            const auto b = row.removeFromLeft (22).withSizeKeepingCentre (20, 20).toFloat();
            g.setColour (col::text); g.fillRect (b);
            g.setColour (col::hotFg); g.setFont (mono (11.0f, true)); g.drawText (ms60::groupLetter (gi), b.toNearestInt(), juce::Justification::centred, false);
            g.setColour (col::text); g.setFont (sans (12.0f)); g.drawText (u8 (ms60::groupName (gi, j)), row.withTrimmedLeft (8), juce::Justification::centredLeft, false);
        }
        g.setColour (col::sub); g.setFont (sans (11.0f));
        g.drawText (tr ("色の濃さ＝音量グループ（ストリップ上端の線）", "Rule colour depth on a strip = volume group"), juce::Rectangle<int> (x0 + 370, y0 + 118, 320, 14), juce::Justification::centredLeft, false);
    }
    // bottom: genre buttons (free practice / My Mix) or the target balance
    const auto bottom = juce::Rectangle<int> (x0, toolsArea.getBottom() - 16 - 32 - 22, toolsArea.getWidth() - 32, 22);
    if (m.kind == ms60::Kind::Free || proc.isMyMix())
    {
        drawCaps (g, "GENRE", bottom.withHeight (14));
        g.setColour (col::sub); g.setFont (sans (11.0f));
        g.drawText (proc.isMyMix() ? tr ("ジャンルを選ぶとガイドの目安（アンバーの線）になります（フェーダーは動きません）", "Pick a genre as the guide (amber line); your faders do not move")
                                   : tr ("ジャンルの段差にフェーダーを置く（基準比）", "Put the faders at a genre's steps (vs reference)"),
                    bottom.withTrimmedLeft (60), juce::Justification::centredLeft, false);
        return;
    }
    {
        auto r = juce::Rectangle<int> (x0, toolsArea.getBottom() - 16 - 56, toolsArea.getWidth() - 32, 56);
        drawCaps (g, "TARGET BALANCE (VS REFERENCE)", r.removeFromTop (16), col::target);
        if (targetVisible())
        {
            const auto t = proc.targetDelta();
            const int ref = BalanceProcessor::refTrack (hs.roles);
            juce::String s = juce::String (ms60::genres()[(size_t) juce::jlimit (0, 8, proc.getChallenge().genre)].name) + juce::String ("   ");
            for (int v = 0; v < NT; ++v)
            {
                const int c = trackAt (v), role = hs.roles[(size_t) c];
                if (c == ref || role == ms60::ROff || ! targetShownFor (c)) continue;
                s << u8 (ms60::roleName (role, false)) << " " << num (t[(size_t) c], 1, true) << "   ";
            }
            drawLines (g, s, r, mono (12.5f), col::text, 2, 1.4f);
        }
        else { g.setColour (col::text); g.setFont (sans (13.0f)); g.drawText (tr ("？  耳で探します（ANSWER で表示）", "?  Find it by ear (shown on ANSWER)"), r, juce::Justification::centredLeft, false); }
    }
}

void BalanceView::paintReadout (juce::Graphics& g)
{
    drawPanel (g, readoutArea);
    drawCaps (g, "READOUT", { readoutArea.getX() + 16, readoutArea.getY() + 16, 100, 14 });
    helpCells.clear();
    const bool numbers = numbersVisible();
    const auto t = proc.targetDelta();
    const int ref = BalanceProcessor::refTrack (hs.roles);
    auto r = readoutArea.reduced (16, 0).withTrimmedTop (44);
    const int c0 = 88, cw = (r.getWidth() - c0) / 3;
    auto head = r.removeFromTop (18); head.removeFromLeft (c0);
    const char* hn[3] { "LUFS", "vs ref", "Target" };
    const juce::Colour hc[3] { col::sub, col::data, col::target };
    for (int k = 0; k < 3; ++k)
    {
        auto cell = head.removeFromLeft (cw);
        helpCells.push_back ({ cell, hn[k] });
        g.setColour (hc[k]); g.setFont (sans (11.0f)); g.drawText (hn[k], cell, juce::Justification::centred, false);
    }
    for (int v = 0; v < NT; ++v)
    {
        const int c = trackAt (v), role = hs.roles[(size_t) c];
        auto line = r.removeFromTop (28).reduced (0, 2);
        const bool off = role == ms60::ROff;
        g.setColour (off ? col::sub : ui::roleHue (role).withAlpha (0.35f + 0.65f * ui::groupDepth (ms60::roleGroup (role)))); g.fillRect (line.getX(), line.getY() + 3, 3, line.getHeight() - 6);
        auto nm = line.removeFromLeft (c0).withTrimmedLeft (9);
        g.setColour (off ? col::sub : col::text); g.setFont (sans (12.0f));
        g.drawFittedText (juce::String (ms60::groupLetter (ms60::roleGroup (role))) + " " + u8 (ms60::roleName (role, false)), nm, juce::Justification::centredLeft, 1, 0.85f);
        const juce::String vals[3] { off ? dash() : (numbers ? num (hs.post[(size_t) c].lufsW) : u8 ("\xe2\x80\xa2\xe2\x80\xa2")),
                                     off ? dash() : (c == ref ? juce::String ("0.0") : (numbers ? num (delta[(size_t) c], 1, true) : u8 ("\xe2\x80\xa2\xe2\x80\xa2"))),
                                     off ? dash() : (c == ref ? juce::String ("0.0") : (targetShownFor (c) ? num (t[(size_t) c], 1, true) : (mission().kind == ms60::Kind::Fader && ! targetVisible() ? juce::String ("?") : dash()))) };
        const juce::Colour cols[3] { col::text, col::data, col::target };
        for (int k = 0; k < 3; ++k)
        {
            auto cell = line.removeFromLeft (cw).reduced (2, 0);
            g.setColour (k == 1 ? col::selected : col::ring); g.fillRect (cell);
            g.setColour (off ? col::sub : cols[k]); g.setFont (mono (12.5f, k == 1)); g.drawText (vals[k], cell, juce::Justification::centred, false);
        }
    }
    r.removeFromTop (6);
    g.setColour (col::sub); g.setFont (sans (11.0f));
    g.drawText ("LUFS " + tr ("はフェーダー後・", "after the fader, ") + juce::String (proc.scoreWindowSec(), 1) + " s " + tr ("窓の平均", "window"), r.removeFromTop (14), juce::Justification::centredLeft, false);
}


void BalanceView::paintJudge (juce::Graphics& g)
{
    drawPanel (g, judgeArea);
    drawCaps (g, "JUDGE", { judgeArea.getX() + 16, judgeArea.getY() + 16, 100, 14 });
    const auto& m = mission();
    const bool j = ja();
    auto r = judgeArea.reduced (16, 0).withTrimmedTop (48).withTrimmedBottom (16 + (m.kind == ms60::Kind::Fader ? dim::btnH + 12 : 0));
    if (m.kind == ms60::Kind::Free)
    {
        drawLines (g, m.hints[0].get (j) + "\n\n" + m.hints[1].get (j) + "\n\n"
                      + tr ("スナップショットの A/B/C は、どの画面からでも呼び出せます。", "Snapshots A/B/C can be recalled from any window.")
                      + "\n\n" + tr ("計測しているのは、フェーダー後のラウドネスです。DEMO を停止していても、このトラックの入力は計測します。", "The meters read loudness after the fader. With DEMO stopped, this track's input is still metered."),
                   r, sans (12.5f), col::sub, 20, 1.35f);
        return;
    }
    const bool live = proc.isLiveScore();
    auto note = [&] (const juce::String& t, juce::Colour c = col::text, int n = 6) { drawLines (g, t, r, sans (14.0f), c, n, 1.4f); };
    if (! live && proc.judgePendingAt > 0.0) { note (tr ("判定中…（計測窓が落ち着くまでお待ちください）", "Judging... (waiting for the window to settle)"), col::target); return; }
    if (m.demoOnly && ! proc.isDemo()) { note (tr ("この課題は DEMO で練習します。左の SOURCE を DEMO にしてください。", "This mission uses DEMO. Set SOURCE on the left to DEMO."), col::target); return; }
    if (! score.valid)
    {
        const bool sounding = proc.isDemo() ? proc.isPlaying() : hs.post[(size_t) proc.ownSlot()].lufsM > -150.0;
        note (sounding ? tr ("計測中…（", "Measuring... (") + juce::String (proc.scoreWindowSec(), 1) + tr (" 秒の窓がたまると判定できます）", " s window filling up)")
                       : (proc.isDemo() ? tr ("PLAY で DEMO を再生すると判定できます。", "Press PLAY: judging needs the DEMO playing.")
                                        : tr ("DAW を再生すると判定できます（全トラックに挿してください）。", "Play the DAW (insert on every track).")), col::sub);
        return;
    }
    if (! live && ! proc.hasJudged) { note (tr ("フェーダーでバランスを作ったら［JUDGE］を押してください。\n\n（いつも点数を見ながら練習したいときは LIVE SCORE をオンに）", "When the balance is ready, press JUDGE.\n\n(To practise with the score always visible, switch on LIVE SCORE.)")); return; }
    const auto& sc = shownScore();
    if (! live && proc.judgedStale)
    {
        g.setColour (col::target); g.setFont (sans (12.0f));
        g.drawFittedText (tr ("変更しました。もう一度［JUDGE］を押してください（下は前回）。", "Changed. Press JUDGE again (below: the last one)."), r.removeFromTop (34), juce::Justification::topLeft, 2);
    }
    g.setColour (sc.passed ? col::text : col::target); g.setFont (mono (26.0f, true));
    g.drawText ((sc.passed ? u8 ("\xe2\x9c\x93 PASS ") : juce::String ("RETRY ")) + juce::String (juce::roundToInt (sc.score)) + " / 100", r.removeFromTop (34), juce::Justification::centredLeft, false);
    const int n = std::max (1, (int) sc.items.size());
    const int reserve = 86 + (proc.revealed ? 90 : 0);
    const int rowH = juce::jlimit (28, 46, (r.getHeight() - reserve) / n);
    for (const auto& it : sc.items)
    {
        auto row = r.removeFromTop (rowH);
        g.setColour (col::text); g.setFont (sans (12.0f)); g.drawText (it.name.get (j), row.removeFromTop (16), juce::Justification::centredLeft, false);
        auto bar = row.removeFromTop (8).toFloat();
        g.setColour (col::ring); g.fillRect (bar);
        const float cx = bar.getCentreX(), half = bar.getWidth() * 0.5f;
        const float e = juce::jlimit (-2.5f, 2.5f, it.error() / it.tolerance);
        g.setColour (it.ok() ? col::data : col::target);
        g.fillRect (juce::Rectangle<float>::leftTopRightBottom (std::min (cx, cx + e / 2.5f * half), bar.getY(), std::max (cx, cx + e / 2.5f * half) + 1.0f, bar.getBottom()));
        g.setColour (col::target); g.fillRect (cx - half / 2.5f, bar.getY() - 2.0f, 1.0f, bar.getHeight() + 4.0f); g.fillRect (cx + half / 2.5f, bar.getY() - 2.0f, 1.0f, bar.getHeight() + 4.0f);
        g.setColour (col::text); g.fillRect (cx - 0.5f, bar.getY() - 3.0f, 1.0f, bar.getHeight() + 6.0f);
        if (row.getHeight() >= 12)
        {
            g.setColour (col::sub); g.setFont (mono (11.0f));
            g.drawText (juce::String ("TARGET ") + (targetVisible() ? num (it.reference, 1, true) : juce::String ("?")) + "  YOURS " + num (it.yours, 1, true) + u8 ("  TOL \xc2\xb1") + juce::String (it.tolerance, 2), row, juce::Justification::centredLeft, false);
        }
    }
    r.removeFromTop (6);
    drawLines (g, coachText (sc), r.removeFromTop (proc.revealed ? 52 : 90), sans (12.0f), sc.passed ? col::text : col::sub, proc.revealed ? 3 : 5, 1.3f);
    if (proc.revealed)
    {
        const auto& c = proc.getChallenge();
        juce::String s = tr ("答え合わせ：", "ANSWER: ");
        if (m.broken)
            for (int p = 0; p < NT; ++p)
                if (std::abs (c.hidden[(size_t) p]) > 0.01f) s << u8 (ms60::roleName (hs.roles[(size_t) p], j)) << tr (" の録音レベルが ", " came in ") << num (c.hidden[(size_t) p], 1, true) << tr (" dB ずれていました。", " dB off.");
        if (m.genre < 0) s << tr ("お手本は ", "The reference was ") << ms60::genres()[(size_t) juce::jlimit (0, 8, c.genre)].name << tr (" です。", ".");
        s << "\n" << tr ("残りの動き：", "Still to move: ") << movesText();
        drawLines (g, s, r, sans (11.5f), col::sub, 6, 1.3f);
    }
}

//==============================================================================
void BalanceView::mouseMove (const juce::MouseEvent& e)
{
    const auto p = e.getEventRelativeTo (this).getPosition();
    if (! proc.isMyMix() && autoR.contains (p))
    {
        help.showAt (autoR, "AUTO", tr ("オンにすると、DAW が再生を始めたとき DEMO を自動で止めて TRACK に切り替えます。", "On: when the DAW starts playing, DEMO stops and the source switches to TRACK."));
        return;
    }
    for (const auto& hc : helpCells)
        if (hc.first.contains (p))
        {
            const bool lufs = hc.second == "LUFS", vs = hc.second == "vs ref";
            help.showAt (hc.first, hc.second, lufs ? tr ("フェーダー後のラウドネス（LUFS）。計測窓の平均です。", "Loudness after the fader (LUFS), averaged over the window.")
                                            : vs ? tr ("基準トラック（Kick／Drum Loop）との差（dB）。0 が同じラウドネス。", "Difference to the reference track (Kick / Drum Loop) in dB. 0 = same loudness.")
                                                 : tr ("目標のバランス（基準比）。アンバーの線が目標です。", "The target balance vs the reference. The amber line is the target."));
            return;
        }
    help.hide();
}
void BalanceView::mouseExit (const juce::MouseEvent&) { help.hide(); }
void BalanceView::mouseDown (const juce::MouseEvent& e)
{
    if (! proc.isMyMix() && autoR.contains (e.getPosition())) { proc.setAutoSource (! proc.isAutoSource()); repaint (autoR); }
}

void BalanceView::setupHelp()
{
    help.isOn = [this] { return helpOn; };
    help.isJa = [this] { return ja(); };
    CommonControls c;
    c.help = &helpBtn; c.live = &liveBtn; c.stop = &stopBtn; c.demo = &demoBtn; c.track = &trackBtn; c.match = &matchBtn;
    c.judge = &judgeBtn; c.answer = &revealBtn; c.retry = &retryBtn; c.lang = &langBtn; c.lesson = &modeLessonBtn; c.myMix = &modeMyBtn; c.prev = &prevBtn; c.next = &nextBtn;
    c.hint = &hintBtn; c.song = &songBtn; c.picker = &picker; c.zoom = &zoom;
    for (int i = 0; i < 3; ++i) c.level[i] = &levelBtn[i];
    c.stopTitle = [this] { return proc.isPlaying() && proc.isDemo() ? juce::String ("STOP") : juce::String ("PLAY"); };
    c.hintTitle = [this] { return "HINT " + juce::String (std::min (2, proc.hints.opened)) + " / 2"; };
    c.langTitle = [this] { return ja() ? juce::String ("JA") : juce::String ("EN"); };
    attachCommonHelp (help, c);
    auto U = [] (const char* s) { return juce::String::fromUTF8 (s); };
    help.attach (newBtn, "NEW PROBLEM", U ("別のずれ・別のお手本・別の DEMO パターンにします。"), U ("Another error, reference or DEMO pattern."));
    help.attach (blindBtn, "HIDE NUMBERS", U ("数値を隠して耳だけでバランスを取ります。JUDGE 後や ANSWER の後は表示されます。"), U ("Hide the numbers and balance by ear only. They show after JUDGE or ANSWER."));
    help.attach (refBtn, "A  REFERENCE", U ("目標（お手本）のバランスで聴きます。音量は自分のフェーダーとそろえます。"), U ("Hear the reference balance. Loudness is matched to your faders."));
    help.attach (yourBtn, "B  YOURS", U ("いまのフェーダーのバランスで聴きます。"), U ("Hear your current fader balance."));
    help.attach (loopBtn, "DRUM LOOP", U ("Kick・Snare・Hi-Hat の 3 本を、混合のドラムループ 1 本に切り替えます。もう一度押すと戻ります。"), U ("Replaces Kick, Snare and Hi-Hat with one mixed Drum Loop. Press again to go back."));
    help.attach (layoutBtn, "RESET ROLES", U ("役割と並びを標準（ドラム、ベース、伴奏、歌）に戻します。"), U ("Back to the standard roles and order (drums, bass, backing, vocal)."));
    help.attach (zeroBtn, "ALL FADERS 0 dB", U ("8 本のフェーダーをすべて 0 dB に戻します。"), U ("Put all eight faders back at 0 dB."));
    help.attach (saveBtns[0], "STORE", U ("いまのフェーダー・役割・並びを A / B / C に保存します。"), U ("Store the current faders, roles and order in A / B / C."));
    help.attach (recallBtns[0], "RECALL", U ("保存したバランスを呼び出します。どの画面からでも呼び出せます。"), U ("Recall a stored balance. Works from any window."));
    for (int v = 0; v < NT; ++v)
    {
        help.attach (roleBtns[(size_t) v], "ROLE", U ("このトラックの役割（楽器）を選びます。基準（Kick）や色分けはここで決まります。"), U ("Choose this track's role. The reference (Kick) and the colours follow from it."));
        help.attach (leftBtns[(size_t) v], "MOVE LEFT", U ("このトラックを左へ動かします。"), U ("Move this strip to the left."));
        help.attach (rightBtns[(size_t) v], "MOVE RIGHT", U ("このトラックを右へ動かします。"), U ("Move this strip to the right."));
        help.attach (soloBtns[(size_t) v], "SOLO", U ("このトラックだけを聴きます。メーターと判定は変わりません。"), U ("Hear only this track. Meters and judging do not change."));
        help.attach (cutBtns[(size_t) v], "CUT", U ("このトラックを聴こえなくします。メーターと判定は変わりません。"), U ("Mute this track. Meters and judging do not change."));
    }
}

//==============================================================================
void BalanceView::resized()
{
    const int W = getWidth(), H = getHeight();
    const bool mm = proc.isMyMix();
    barArea = { dim::outerX, dim::outerTop, W - 2 * dim::outerX, dim::barH };
    const int top = barArea.getBottom() + dim::panelGap, bottom = H - 24;
    cardArea = { dim::outerX, top, dim::leftW, bottom - top };
    const int rx = W - dim::outerX - dim::rightW;
    readoutArea = { rx, top, dim::rightW, 316 };
    judgeArea = { rx, readoutArea.getBottom() + dim::panelGap, dim::rightW, bottom - (readoutArea.getBottom() + dim::panelGap) };
    const int cx = cardArea.getRight() + dim::panelGap, cw = rx - dim::panelGap - cx;
    toolsArea = { cx, bottom - 232, cw, 232 };
    stripsArea = { cx, top, cw, toolsArea.getY() - dim::panelGap - top };
    credit.setBounds (W - dim::outerX - 240, H - 22, 240, 16);
    help.setBounds (getLocalBounds()); help.toFront (false);

    for (auto& s : sepX) s = 0;
    for (auto* c : std::initializer_list<juce::Component*> { &prevBtn, &picker, &nextBtn, &levelBtn[0], &levelBtn[1], &levelBtn[2], &newBtn, &retryBtn, &stopBtn, &demoBtn, &trackBtn, &songBtn, &matchBtn, &blindBtn, &hintBtn, &refBtn, &yourBtn })
        c->setVisible (! mm);
    {
        auto h = barArea.reduced (12, 6);
        h.removeFromLeft (224); sepX[0] = h.getX(); h.removeFromLeft (13);
        modeLessonBtn.setBounds (h.removeFromLeft (84)); h.removeFromLeft (dim::btnGap); modeMyBtn.setBounds (h.removeFromLeft (84));
        langBtn.setBounds (h.removeFromRight (44)); h.removeFromRight (dim::btnGap);
        zoom.setBounds (h.removeFromRight (62)); h.removeFromRight (dim::btnGap);
        helpBtn.setBounds (h.removeFromRight (62)); h.removeFromRight (dim::groupGap);
        if (! mm)
        {
            retryBtn.setBounds (h.removeFromRight (96)); h.removeFromRight (dim::btnGap);
            newBtn.setBounds (h.removeFromRight (130)); h.removeFromRight (dim::groupGap);
            sepX[3] = h.getRight() + 6;
            h.removeFromLeft (dim::groupGap); sepX[1] = h.getX(); h.removeFromLeft (13);
            prevBtn.setBounds (h.removeFromLeft (32)); h.removeFromLeft (dim::btnGap);
            picker.setBounds (h.removeFromLeft (440)); h.removeFromLeft (dim::btnGap);
            nextBtn.setBounds (h.removeFromLeft (32));
            h.removeFromLeft (dim::groupGap); sepX[2] = h.getX(); h.removeFromLeft (13);
            for (int i = 0; i < 3; ++i) { levelBtn[i].setBounds (h.removeFromLeft (52)); h.removeFromLeft (dim::btnGap); }
        }
    }
    liveBtn.setBounds (judgeArea.getRight() - 16 - 120, judgeArea.getY() + 11, 120, 24);
    {
        auto row = juce::Rectangle<int> (judgeArea.getX() + 16, judgeArea.getBottom() - 16 - dim::btnH, judgeArea.getWidth() - 32, dim::btnH);
        const int hw = (row.getWidth() - dim::btnGap) / 2;
        judgeBtn.setBounds (row.removeFromLeft (hw)); row.removeFromLeft (dim::btnGap); revealBtn.setBounds (row);
    }

    // ---- strips
    {
        const int gap = 8, w = (stripsArea.getWidth() - (NT - 1) * gap) / NT;
        int x = stripsArea.getX();
        for (int v = 0; v < NT; ++v)
        {
            const auto a = juce::Rectangle<int> (x, stripsArea.getY(), w, stripsArea.getHeight());
            x += w + gap;
            stripAreas[(size_t) v] = a;
            roleBtns[(size_t) v].setBounds (a.getX() + 8, a.getY() + 10, a.getWidth() - 16, 26);
            leftBtns[(size_t) v].setBounds (a.getX() + 8, a.getY() + 40, 30, 24);
            rightBtns[(size_t) v].setBounds (a.getRight() - 38, a.getY() + 40, 30, 24);
            const int bw = (a.getWidth() - 16 - dim::btnGap) / 2;
            soloBtns[(size_t) v].setBounds (a.getX() + 8, a.getY() + 68, bw, 26);
            cutBtns[(size_t) v].setBounds (a.getX() + 8 + bw + dim::btnGap, a.getY() + 68, bw, 26);
            faders[(size_t) v].setBounds (a.getX() + 34, a.getY() + 118, a.getWidth() - 38, a.getHeight() - 118 - 104);
        }
    }
    // ---- tools
    {
        const int x0 = toolsArea.getX() + 16, y0 = toolsArea.getY() + 16;
        refBtn.setBounds (x0, y0 + 24, 164, dim::btnH); yourBtn.setBounds (x0 + 164 + dim::btnGap, y0 + 24, 164, dim::btnH);
        loopBtn.setBounds (x0, y0 + 106, 164, dim::btnH); layoutBtn.setBounds (x0 + 164 + dim::btnGap, y0 + 106, 164, dim::btnH);
        const int sx = toolsArea.getRight() - 16 - 3 * 58 + dim::btnGap;
        for (int i = 0; i < 3; ++i) { saveBtns[(size_t) i].setBounds (sx + i * 58, y0 + 24, 56, dim::btnH); recallBtns[(size_t) i].setBounds (sx + i * 58, y0 + 24 + dim::btnH + 6, 56, dim::btnH); }
        zeroBtn.setBounds (sx - 116, y0 + 24 + 2 * (dim::btnH + 6), 172 + 116, dim::btnH);
        auto gb = juce::Rectangle<int> (x0, toolsArea.getBottom() - 16 - 32, toolsArea.getWidth() - 32, 32);
        const int gw = (gb.getWidth() - 8 * dim::btnGap) / 9;
        for (int i = 0; i < 9; ++i) genreBtns[(size_t) i].setBounds (gb.getX() + i * (gw + dim::btnGap), gb.getY(), gw, 32);
    }
    // ---- left card
    auto r = cardArea.reduced (dim::panelPad);
    for (auto* rr : { &codeR, &titleR, &missionLabelR, &goalR, &critR, &howLabelR, &howR, &sourceLabelR, &autoR, &listenLabelR, &hintTextR, &progLabelR, &progBarR, &slotLabelR, &noteR }) *rr = {};
    if (mm)
    {
        codeR = r.removeFromTop (16); r.removeFromTop (4); titleR = r.removeFromTop (52); r.removeFromTop (4);
        goalR = r.removeFromTop (120); r.removeFromTop (12);
        slotLabelR = r.removeFromTop (14); r.removeFromTop (8);
        songBtn.setBounds (r.removeFromTop (dim::btnH)); songBtn.setVisible (true); r.removeFromTop (14);
        noteR = r;
    }
    else
    {
        codeR = r.removeFromTop (16); r.removeFromTop (4);
        titleR = r.removeFromTop (52); r.removeFromTop (10);
        missionLabelR = r.removeFromTop (14); r.removeFromTop (6);
        goalR = r.removeFromTop (stepList.height (r.getWidth())); r.removeFromTop (12);
        critR = r.removeFromTop (18 + 4 * 16 + 8); r.removeFromTop (12);
        sourceLabelR = r.removeFromTop (14); r.removeFromTop (8);
        {
            auto src = r.removeFromTop (dim::hotBox);
            stopBtn.setBounds (src.removeFromLeft (dim::hotBox)); src.removeFromLeft (8);
            auto seg = src.removeFromTop (28);
            const int hw = (seg.getWidth() - dim::btnGap) / 2;
            demoBtn.setBounds (seg.removeFromLeft (hw)); seg.removeFromLeft (dim::btnGap); trackBtn.setBounds (seg);
            src.removeFromTop (dim::btnGap); songBtn.setBounds (src.removeFromTop (22));
        }
        r.removeFromTop (6); autoR = r.removeFromTop (16); r.removeFromTop (12);
        listenLabelR = r.removeFromTop (14); r.removeFromTop (8);
        matchBtn.setBounds (r.removeFromTop (dim::btnH)); r.removeFromTop (dim::btnGap);
        blindBtn.setBounds (r.removeFromTop (dim::btnH));
        progLabelR = r.removeFromBottom (14); r.removeFromBottom (6);
        progBarR = r.removeFromBottom (3); r.removeFromBottom (10);
        hintBtn.setBounds (r.removeFromBottom (dim::btnH)); r.removeFromBottom (6);
        r.removeFromTop (10);
        hintTextR = r;
    }
}


