#include "PluginEditor.h"

using namespace ctheme;

namespace
{
const juce::Colour kAppBg   (0xff141518);
const juce::Colour kHdrBg   (0xff1c1d21);
const juce::Colour kLineCol (0xff2e3035);
const juce::Colour kTextCol (0xffe6e2d8);
const juce::Colour kMuted   (0xff8e9097);
const juce::Colour kFaint   (0xff686c75);
const juce::Colour kAccent  (0xffe8a33a);
const juce::Colour kGreen   (0xff8fc779);
const juce::Colour kRed     (0xffef7a6e);
const juce::Colour kBlue    (0xff6fb3e0);
const juce::Colour kCream   (0xffefe4c8);

juce::String uMinus() { return juce::String::fromUTF8 ("\xe2\x88\x92"); }

juce::String fmtDb (double v, int dec = 1, bool forcePlus = false)
{
    if (v <= -150.0) return juce::String::fromUTF8 ("\xe2\x80\x94");
    const double p = std::pow (10.0, dec);
    const double r = std::round (v * p) / p;
    if (std::abs (r) < 0.0001)
        return (forcePlus ? "+" : "") + juce::String (0.0, dec);
    return (r < 0 ? uMinus() : (forcePlus ? "+" : "")) + juce::String (std::abs (r), dec);
}
} // namespace

MixBalanceView::MixBalanceView (MixBalanceProcessor& p) : proc (p)
{
    setLookAndFeel (&lnf);
    setWantsKeyboardFocus (true);

    const bool open = drawerOpen();
    setSize (open ? kOpenW : kDeskW, kBaseH);

    // Compute static channel strip & meter pod geometry (matches approved wireframe 1:1!)
    const float chW = 124.0f, gap = 6.0f, x0 = 14.0f;
    for (int i = 0; i < 4; ++i)
    {
        const float sx = x0 + i * (chW + gap);
        meterPodBounds[(size_t) i] = { sx, 88.0f, chW, 168.0f };
        stripBounds[(size_t) i]    = { sx, 274.0f, chW, 452.0f };
        moveLeftBounds[(size_t) i] = { sx + 4.0f, 274.0f + 2.0f, 18.0f, 14.0f };
        moveRightBounds[(size_t) i]= { sx + chW - 22.0f, 274.0f + 2.0f, 18.0f, 14.0f };
        knobBounds[(size_t) i]     = { sx + chW * 0.5f - 28.0f, 274.0f + 24.0f, 56.0f, 56.0f };
        const float bw = (chW - 20.0f) / 3.0f;
        soloBounds[(size_t) i]     = { sx + 6.0f,              274.0f + 106.0f, bw, 20.0f };
        cutBounds[(size_t) i]      = { sx + 10.0f + bw,        274.0f + 106.0f, bw, 20.0f };
        zeroBounds[(size_t) i]     = { sx + 14.0f + 2.0f * bw, 274.0f + 106.0f, bw, 20.0f };
        faderBounds[(size_t) i]    = { sx + 12.0f, 274.0f + 138.0f, chW - 24.0f, 246.0f };
        tapeBounds[(size_t) i]     = { sx + 8.0f, 274.0f + 452.0f - 36.0f, chW - 16.0f, 28.0f };
    }
    const int mx = (int) (x0 + 4.0f * (chW + gap) + 4.0f);
    const int mw = (kDeskW - 14) - mx;
    masterBridgeBounds = { mx, 88,  mw, 168 };
    masterStripBounds  = { mx, 274, mw, 452 };

    auto reg = [this] (juce::TextButton& b)
    {
        b.setWantsKeyboardFocus (false);
        addAndMakeVisible (b);
    };

    for (int i = 0; i < 3; ++i)
    {
        reg (viewBtn[i]);
        viewBtn[i].onClick = [this, i] { proc.uiState.setProperty ("viewMode", i, nullptr); repaint(); };
    }
    reg (consoleBtn); consoleBtn.onClick = [this] { showConsoleMenu(); };
    reg (colorBtn);   colorBtn.onClick   = [this] { setParam (pid::consoleCol, param (pid::consoleCol) > 0.5f ? 0.0f : 1.0f); };
    reg (drawerBtn);
    drawerBtn.onClick = [this]
    {
        const bool next = ! drawerOpen();
        proc.uiState.setProperty ("drawerOpen", next, nullptr);
        if (onBaseSizeChanged) onBaseSizeChanged (next ? kOpenW : kDeskW, kBaseH);
        else setSize (next ? kOpenW : kDeskW, kBaseH);
        rebuildBackgroundCache();
        resized();
        repaint();
    };

    for (int i = 0; i < 4; ++i)
    {
        reg (metricBtn[i]);
        metricBtn[i].onClick = [this, i] { setParam (pid::metric, (float) i); };
    }
    for (int g = 0; g < 9; ++g)
    {
        reg (genreBtn[g]);
        genreBtn[g].onClick = [this, g]
        {
            setParam (pid::genre, (float) g);
            if (g > 0 && (int) param (pid::stage) == 0)
                setParam (pid::stage, 1.0f); // Selecting a musical genre switches to Step 2 Fader mode
        };
    }
    reg (resetBtn); resetBtn.onClick = [this] { proc.requestMeterReset(); hasJudgeResult = false; };
    reg (langBtn);  langBtn.onClick  = [this] { proc.uiState.setProperty ("lang", ja() ? "en" : "ja", nullptr); rebuildBackgroundCache(); };

    reg (slotBtn);    slotBtn.onClick    = [this] { showSlotMenu(); };
    reg (stemBtn);    stemBtn.onClick    = [this] { setParam (pid::stemMode, proc.isInternalStemMode() ? 0.0f : 1.0f); };
    reg (varBtn);     varBtn.onClick     = [this] { showStemVarMenu(); };
    reg (preTapBtn);  preTapBtn.onClick  = [this] { setParam (pid::stage, 0.0f); };
    reg (postTapBtn); postTapBtn.onClick = [this] { setParam (pid::stage, 1.0f); };
    reg (blindBtn);
    blindBtn.onClick = [this]
    {
        const bool next = ! blindMode();
        proc.uiState.setProperty ("blind", next, nullptr);
        blindRevealed = false;
    };

    reg (step1Btn); step1Btn.onClick = [this] { setParam (pid::stage, 0.0f); };
    reg (step2Btn); step2Btn.onClick = [this] { setParam (pid::stage, 1.0f); };
    for (int t = 0; t < 3; ++t)
    {
        reg (tolBtn[t]);
        tolBtn[t].onClick = [this, t] { setParam (pid::tolerance, (float) t); };
    }
    reg (randBtn);       randBtn.onClick       = [this] { proc.randomizeInputChallenge(); blindRevealed = false; hasJudgeResult = false; };
    reg (autoTrimBtn);   autoTrimBtn.onClick   = [this] { autoTrimToActiveMetric(); };
    reg (allZeroBtn);    allZeroBtn.onClick    = [this] { proc.resetAllFadersToZero(); };
    reg (applyGenreBtn); applyGenreBtn.onClick = [this] { proc.applyGenreFaders ((int) param (pid::genre)); };

    for (int s = 0; s < 3; ++s)
    {
        reg (snapBtn[s]);
        snapBtn[s].setColour (juce::TextButton::buttonOnColourId, kGreen);
        snapBtn[s].onClick = [this, s]
        {
            HubSnapshot hs; proc.copyDisplayState (hs);
            if (juce::ModifierKeys::currentModifiers.isShiftDown() || ! hs.snaps[(size_t) s].occupied)
                proc.saveCurrentToSnapshot (s);
            else
                proc.recallSnapshotSlot (s);
        };
    }
    reg (saveSnapBtn);  saveSnapBtn.onClick  = [this] { showSnapSaveMenu(); };
    reg (loudMatchBtn);
    loudMatchBtn.setColour (juce::TextButton::buttonOnColourId, kGreen);
    loudMatchBtn.onClick = [this] { setParam (pid::loudMatch, param (pid::loudMatch) > 0.5f ? 0.0f : 1.0f); };

    reg (judgeBtn);
    judgeBtn.setColour (juce::TextButton::buttonColourId, kGreen.withAlpha (0.88f));
    judgeBtn.setColour (juce::TextButton::textColourOffId, juce::Colour (0xff121e0f));
    judgeBtn.onClick = [this] { startJudgeHold(); };

    reg (lessonMenuBtn);  lessonMenuBtn.onClick  = [this] { showLessonMenu(); };
    reg (presetMenuBtn);  presetMenuBtn.onClick  = [this] { showPresetMenu(); };
    reg (prevLessonBtn);
    prevLessonBtn.onClick = [this]
    {
        proc.uiState.setProperty ("lesson", juce::jmax (0, lessonIdx() - 1), nullptr);
    };
    reg (nextLessonBtn);
    nextLessonBtn.onClick = [this]
    {
        proc.uiState.setProperty ("lesson", juce::jmin ((int) mbl::lessons().size() - 1, lessonIdx() + 1), nullptr);
    };
    reg (applyLessonBtn);
    applyLessonBtn.onClick = [this]
    {
        const auto& L = mbl::lessons()[(size_t) lessonIdx()];
        setParam (pid::stage,  (float) L.recStage);
        setParam (pid::metric, (float) L.recMetric);
        setParam (pid::genre,  (float) L.recGenre);
        proc.uiState.setProperty ("viewMode", L.recView, nullptr);
        if (! proc.isInternalStemMode())
            setParam (pid::stemMode, 1.0f);
    };

    addAndMakeVisible (zoom);
    proc.copyDisplayState (hubSnap);
    clearHold();
    rebuildBackgroundCache();
    refreshButtons();
    resized();
    startTimerHz (30);
}

MixBalanceView::~MixBalanceView()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void MixBalanceView::setParam (const char* id, float v)
{
    if (auto* p = proc.apvts.getParameter (id))
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost (p->convertTo0to1 (v));
        p->endChangeGesture();
    }
}

int MixBalanceView::resolvedSkin() const
{
    return mbl::resolveConsoleSkin ((int) param (pid::consoleSkin), (int) param (pid::genre));
}

void MixBalanceView::resized()
{
    // Row 1 Header (fits inside 720px whether drawer is open or closed!)
    zoom.setBounds (140, 8, 42, 24);
    viewBtn[0].setBounds (186, 8, 84, 24);
    viewBtn[1].setBounds (273, 8, 84, 24);
    viewBtn[2].setBounds (360, 8, 86, 24);
    consoleBtn.setBounds (450, 8, 102, 24);
    colorBtn.setBounds   (555, 8, 54,  24);
    drawerBtn.setBounds  (612, 8, 102, 24);

    // Row 2 Sub-bar (Metrics + All 9 Genres + Reset + Lang)
    metricBtn[0].setBounds (12,  49, 48, 22);
    metricBtn[1].setBounds (62,  49, 32, 22);
    metricBtn[2].setBounds (96,  49, 36, 22);
    metricBtn[3].setBounds (134, 49, 40, 22);

    const int gw[9] = { 38, 46, 48, 38, 38, 54, 42, 56, 60 };
    int gx = 182;
    for (int g = 0; g < 9; ++g)
    {
        genreBtn[g].setBounds (gx, 49, gw[g], 22);
        gx += gw[g] + 3;
    }
    resetBtn.setBounds (630, 49, 40, 22);
    langBtn.setBounds  (672, 49, 40, 22);

    // Master Meter Bridge Pod controls (mx..mx+mw)
    const int mx = masterBridgeBounds.getX() + 6;
    const int mw = masterBridgeBounds.getWidth() - 12;
    const int tw3 = (mw - 6) / 3;
    slotBtn.setBounds    (mx,                 108, tw3, 21);
    stemBtn.setBounds    (mx + tw3 + 3,       108, tw3, 21);
    varBtn.setBounds     (mx + 2 * (tw3 + 3), 108, mw - 2 * (tw3 + 3), 21);
    preTapBtn.setBounds  (mx,                 132, tw3, 20);
    postTapBtn.setBounds (mx + tw3 + 3,       132, tw3, 20);
    blindBtn.setBounds   (mx + 2 * (tw3 + 3), 132, mw - 2 * (tw3 + 3), 20);

    // Master Console Strip controls
    const int sy = masterStripBounds.getY();
    step1Btn.setBounds (mx, sy + 30, mw, 26);
    step2Btn.setBounds (mx, sy + 60, mw, 26);

    for (int t = 0; t < 3; ++t)
        tolBtn[t].setBounds (mx + t * (tw3 + 3), sy + 106, tw3, 22);

    const int hw = (mw - 4) / 2;
    randBtn.setBounds       (mx,          sy + 136, hw,          24);
    autoTrimBtn.setBounds   (mx + hw + 4, sy + 136, mw - hw - 4, 24);
    allZeroBtn.setBounds    (mx,          sy + 164, hw,          24);
    applyGenreBtn.setBounds (mx + hw + 4, sy + 164, mw - hw - 4, 24);

    for (int s = 0; s < 3; ++s)
        snapBtn[s].setBounds (mx + s * (tw3 + 3), sy + 212, tw3, 24);
    saveSnapBtn.setBounds  (mx, sy + 240, mw, 22);
    loudMatchBtn.setBounds (mx, sy + 266, mw, 23);

    judgeBtn.setBounds (mx, sy + 304, mw, 48);

    // Right Collapsible Drawer controls
    const bool open = drawerOpen();
    for (auto* b : { &lessonMenuBtn, &presetMenuBtn, &prevLessonBtn, &nextLessonBtn, &applyLessonBtn })
        b->setVisible (open);
    if (open)
    {
        const int dx = kDeskW + 14;
        const int dw = kDrawerW - 26;
        lessonMenuBtn.setBounds  (dx + dw - 122, 47, 122, 20);
        presetMenuBtn.setBounds  (dx + dw - 124, 267, 116, 20);
        prevLessonBtn.setBounds  (dx, 696, 82, 26);
        applyLessonBtn.setBounds (dx + 88, 696, dw - 176, 26);
        nextLessonBtn.setBounds  (dx + dw - 82, 696, 82, 26);
    }
}

void MixBalanceView::refreshButtons()
{
    const int vm = viewMode();
    viewBtn[0].setButtonText (tr ("① Gate", "1 Gate"));     viewBtn[0].setToggleState (vm == 0, juce::dontSendNotification);
    viewBtn[1].setButtonText (tr ("② Anchor", "2 Anchor")); viewBtn[1].setToggleState (vm == 1, juce::dontSendNotification);
    viewBtn[2].setButtonText (tr ("③ Matrix", "3 Matrix")); viewBtn[2].setToggleState (vm == 2, juce::dontSendNotification);

    const int skin = resolvedSkin();
    static const char* skinShort[5] = { "Lab", "Lab", "4K Solid", "73 Class-A", "US Disc" };
    const bool isAuto = ((int) param (pid::consoleSkin) == 0);
    consoleBtn.setButtonText (juce::String (isAuto ? "Auto:" : "") + skinShort[skin] + juce::String::fromUTF8 (" \xe2\x96\xbe"));

    const bool colOn = param (pid::consoleCol) > 0.5f;
    colorBtn.setButtonText ("COLOR");
    colorBtn.setToggleState (colOn, juce::dontSendNotification);
    colorBtn.setTooltip (tr ("コンソール倍音・微細EQの付加 (OFFで完全無音差)", "Subtle analog console harmonics & EQ (bit-transparent when OFF)"));

    drawerBtn.setButtonText (drawerOpen() ? tr ("解説を閉じる ▸", "Hide Guide >") : tr ("◂ 解説を開く", "< Show Guide"));
    drawerBtn.setToggleState (drawerOpen(), juce::dontSendNotification);

    const int met = (int) param (pid::metric);
    const char* mNames[4] = { "LUFS", "VU", "RMS", "Peak" };
    for (int i = 0; i < 4; ++i)
    {
        metricBtn[i].setButtonText (mNames[i]);
        metricBtn[i].setToggleState (met == i, juce::dontSendNotification);
    }

    const int gen = (int) param (pid::genre);
    const auto& G = mbl::genres();
    for (int g = 0; g < 9; ++g)
    {
        genreBtn[g].setButtonText (G[(size_t) g].shortName);
        genreBtn[g].setToggleState (gen == g, juce::dontSendNotification);
    }

    resetBtn.setButtonText ("Reset");
    langBtn.setButtonText (ja() ? "EN" : juce::String::fromUTF8 ("日本語"));

    slotBtn.setButtonText (juce::String (proc.ownSlot() + 1) + ":" + stripDisplayName (proc.ownSlot()) + juce::String::fromUTF8 (" \xe2\x96\xbe"));
    slotBtn.setEnabled (! proc.isInternalStemMode());

    const bool stems = proc.isInternalStemMode();
    stemBtn.setButtonText (stems ? tr ("▶4Stem", "4Stem ON") : "4Stem");
    stemBtn.setToggleState (stems, juce::dontSendNotification);
    stemBtn.setTooltip (tr ("単体でも練習できる内蔵4ステムループ再生", "Play built-in 4-stem musical loop (Kick/Bass/Snare/Vocal)"));

    const int sv = (int) param (pid::stemVar);
    varBtn.setButtonText (juce::String (StemSynth::variationShort (sv)) + juce::String::fromUTF8 (" \xe2\x96\xbe"));
    varBtn.setTooltip (tr ("サンプル音源の演奏パターンと音色を選択", "Choose internal 4-stem groove & timbre variation"));

    const int stg = (int) param (pid::stage);
    preTapBtn.setButtonText ("Pre");   preTapBtn.setToggleState (stg == 0, juce::dontSendNotification);
    postTapBtn.setButtonText ("Post"); postTapBtn.setToggleState (stg == 1, juce::dontSendNotification);
    blindBtn.setButtonText ("Blind");  blindBtn.setToggleState (blindMode(), juce::dontSendNotification);

    step1Btn.setButtonText (tr ("STEP 1: Input 同音量揃え", "STEP 1: Input Gain Match"));
    step1Btn.setToggleState (stg == 0, juce::dontSendNotification);
    step2Btn.setButtonText (tr ("STEP 2: Fader ジャンル差", "STEP 2: Genre Faders"));
    step2Btn.setToggleState (stg == 1, juce::dontSendNotification);

    const int tol = (int) param (pid::tolerance);
    const char* tNames[3] = { "±1.5", "±0.8", "±0.3" };
    for (int t = 0; t < 3; ++t)
    {
        tolBtn[t].setButtonText (juce::String::fromUTF8 (tNames[t]));
        tolBtn[t].setToggleState (tol == t, juce::dontSendNotification);
    }

    randBtn.setButtonText (tr ("ランダム", "Random"));
    autoTrimBtn.setButtonText (tr ("自動揃え", "Auto Trim"));
    autoTrimBtn.setTooltip (tr ("選択中のメーター（LUFS / VU / RMS / Peak）で全4chの Input Gain を自動調整", "Auto-level all 4 Input Gains to match the selected meter target"));
    allZeroBtn.setButtonText ("Fader 0dB");
    applyGenreBtn.setButtonText (tr ("ジャンル一括", "Apply Genre"));
    applyGenreBtn.setTooltip (tr ("選択中のジャンル目標に全4chの Main Fader を一括設定", "Set all 4 Main Faders to the selected genre's target balance"));

    for (int s = 0; s < 3; ++s)
    {
        snapBtn[s].setButtonText (hubSnap.snaps[(size_t) s].label);
        snapBtn[s].setToggleState (hubSnap.activeSnap == s, juce::dontSendNotification);
    }
    saveSnapBtn.setButtonText (tr ("現在のバランスを A/B/C に保存 ▾", "Save Balance to A/B/C..."));
    loudMatchBtn.setButtonText (tr ("✓ 音量揃えて比較", "Loudness Match"));
    loudMatchBtn.setToggleState (param (pid::loudMatch) > 0.5f, juce::dontSendNotification);

    if (judging)
    {
        const double sec = (kJudgeTotalFrames - judgeFrames) / 30.0;
        judgeBtn.setButtonText (tr ("計測中... ", "Judging... ") + juce::String (sec, 1) + " s");
    }
    else
    {
        judgeBtn.setButtonText (tr ("▶ JUDGE / 判定 (5秒)", "▶ JUDGE (5s Hold)"));
    }

    lessonMenuBtn.setButtonText (tr ("レッスン選択 \xe2\x96\xbe", "Lessons \xe2\x96\xbe"));
    presetMenuBtn.setButtonText (tr ("プリセット \xe2\x96\xbe", "Presets \xe2\x96\xbe"));
    prevLessonBtn.setButtonText (tr ("◀ 前へ", "< Prev"));
    nextLessonBtn.setButtonText (tr ("次へ ▶", "Next >"));
    applyLessonBtn.setButtonText (tr ("この設定を適用", "Apply Setup"));
}

void MixBalanceView::timerCallback()
{
    proc.copyDisplayState (hubSnap);
    const int stage = (int) param (pid::stage);
    const int met   = (int) param (pid::metric);
    const auto& src = (stage == 0) ? hubSnap.pre : hubSnap.post;

    if (stage != lastStageSeen) { clearHold(); lastStageSeen = stage; }
    for (int i = 0; i < 4; ++i)
    {
        const double pk = src[(size_t) i].peakDb;
        dispPeak[(size_t) i] = pk >= dispPeak[(size_t) i] ? pk : std::max (pk, dispPeak[(size_t) i] - 0.5);
        dispLufs[(size_t) i] = src[(size_t) i].lufsM;
        holdPk[(size_t) i][(size_t) holdPos] = (float) src[(size_t) i].peakDb;
        holdVu[(size_t) i][(size_t) holdPos] = (float) src[(size_t) i].vuDb;
        holdRm[(size_t) i][(size_t) holdPos] = (float) src[(size_t) i].rmsDb;
    }
    holdPos = (holdPos + 1) % kHoldFrames;

    if (judging)
    {
        for (int i = 0; i < 4; ++i)
        {
            const double v = heldMetric (src, i, met);
            judgeAccum[(size_t) i] += v;
            judgeMax[(size_t) i] = std::max (judgeMax[(size_t) i], v);
        }

        if (++judgeFrames >= kJudgeTotalFrames)
        {
            judging = false;
            hasJudgeResult = true;
            blindRevealed = true;

            const int gen = (int) param (pid::genre);
            const double tol = mbl::toleranceDb ((int) param (pid::tolerance));
            // LUFS-M: 3 s mean. Peak / VU / RMS: 3 s maximum (silent gaps between hits are ignored)
            auto judged = [this, met] (int c)
            {
                return met == mbl::MetricLUFSM ? judgeAccum[(size_t) c] / kJudgeTotalFrames
                                               : judgeMax[(size_t) c];
            };
            const int anc = anchorChannelIndex();
            const double anchorAvg = judged (anc);

            double maxErr = 0.0;
            for (int i = 0; i < 4; ++i)
            {
                const double avg = judged (i);
                const double tgt = targetForChannel (i, stage, met, gen, anchorAvg);
                const double err = (stage == 1 && i == anc) ? 0.0 : (avg - tgt);
                judgeErrors[(size_t) i] = err;
                maxErr = std::max (maxErr, std::abs (err));
            }
            judgeMaxErr = maxErr;
            judgePassed = (maxErr <= tol);
            judgeScore  = juce::jlimit (0, 100, juce::roundToInt (100.0 - std::max (0.0, maxErr - 0.05) * 28.0));
        }
    }

    const int curSkin = resolvedSkin();
    if (curSkin != cachedSkin || drawerOpen() != cachedDrawer || ja() != cachedJa || proc.ownSlot() != cachedSlot)
        rebuildBackgroundCache();

    refreshButtons();
    repaint();
}

void MixBalanceView::triggerJudgeInstantForTest()
{
    proc.copyDisplayState (hubSnap);
    const int stage = (int) param (pid::stage);
    const int met   = (int) param (pid::metric);
    const int gen   = (int) param (pid::genre);
    const double tol = mbl::toleranceDb ((int) param (pid::tolerance));
    const auto& src = (stage == 0) ? hubSnap.pre : hubSnap.post;
    const int anc = anchorChannelIndex();
    const double anchorVal = heldMetric (src, anc, met);

    double maxErr = 0.0;
    for (int i = 0; i < 4; ++i)
    {
        const double v = heldMetric (src, i, met);
        const double tgt = targetForChannel (i, stage, met, gen, anchorVal);
        const double err = (stage == 1 && i == anc) ? 0.0 : (v - tgt);
        judgeErrors[(size_t) i] = err;
        maxErr = std::max (maxErr, std::abs (err));
    }
    hasJudgeResult = true;
    judgeMaxErr = maxErr;
    judgePassed = (maxErr <= tol);
    judgeScore  = juce::jlimit (0, 100, juce::roundToInt (100.0 - std::max (0.0, maxErr - 0.05) * 28.0));
}

double MixBalanceView::activeMetricValue (const ChannelMeterReading& m, int metricKind) const
{
    switch (metricKind)
    {
        case mbl::MetricLUFSM: return m.lufsM;
        case mbl::MetricVU:    return m.vuDb;
        case mbl::MetricRMS:   return m.rmsDb;
        case mbl::MetricPeak:  return m.peakDb;
        default:               return m.lufsM;
    }
}

void MixBalanceView::clearHold()
{
    for (int c = 0; c < 4; ++c)
    {
        holdPk[(size_t) c].fill (-200.0f);
        holdVu[(size_t) c].fill (-200.0f);
        holdRm[(size_t) c].fill (-200.0f);
    }
    holdPos = 0;
}

double MixBalanceView::heldMetric (const std::array<ChannelMeterReading, 4>& src, int ch, int metricKind) const
{
    ch = juce::jlimit (0, 3, ch);
    if (metricKind == mbl::MetricLUFSM)
        return src[(size_t) ch].lufsM;
    const auto& h = metricKind == mbl::MetricPeak ? holdPk[(size_t) ch]
                  : metricKind == mbl::MetricVU   ? holdVu[(size_t) ch]
                                                  : holdRm[(size_t) ch];
    float m = -200.0f;
    for (float v : h) m = std::max (m, v);
    return (double) m;
}

int MixBalanceView::anchorChannelIndex() const
{
    for (int col = 0; col < 4; ++col)
    {
        const int ch = hubSnap.stripOrder[(size_t) col];
        if (hubSnap.trackRoles[(size_t) ch] == 0)
            return ch;
    }
    return hubSnap.stripOrder[0];
}

juce::String MixBalanceView::stripDisplayName (int slot) const
{
    slot = juce::jlimit (0, 3, slot);
    return hubSnap.trackNames[(size_t) slot];
}

double MixBalanceView::targetForChannel (int ch, int stage, int metricKind, int genreIdx, double anchorRefVal) const
{
    if (stage == 0)
        return mbl::step1ReferenceTarget (metricKind);
    const auto& g = mbl::genres()[(size_t) juce::jlimit (0, (int) mbl::genres().size() - 1, genreIdx)];
    const double base = anchorRefVal > -120.0 ? anchorRefVal : mbl::step1ReferenceTarget (metricKind);
    const int role = juce::jlimit (0, 3, hubSnap.trackRoles[(size_t) juce::jlimit (0, 3, ch)]);
    return base + g.deltaDb[(size_t) role];
}

double MixBalanceView::computeChannelError (int ch, double& outMeasured, double& outTarget) const
{
    const int stage = (int) param (pid::stage);
    const int met   = (int) param (pid::metric);
    const int gen   = (int) param (pid::genre);
    const auto& src = (stage == 0) ? hubSnap.pre : hubSnap.post;
    const int anc = anchorChannelIndex();
    const double anchorVal = heldMetric (src, anc, met);
    outMeasured = heldMetric (src, ch, met);
    outTarget   = targetForChannel (ch, stage, met, gen, anchorVal);
    if (outMeasured <= -120.0) return -999.0;
    return (stage == 1 && ch == anc) ? 0.0 : (outMeasured - outTarget);
}

// Authentic Console Fader Law (+10..0..-10..-30..-48 dB)
double MixBalanceView::faderDbToNorm (double db)
{
    if (db >= 0.0)   return 0.25 * (1.0 - juce::jlimit (0.0, 10.0, db) / 10.0);
    if (db >= -10.0) return 0.25 + 0.28 * (-db / 10.0);
    if (db >= -30.0) return 0.53 + 0.30 * ((-db - 10.0) / 20.0);
    return juce::jlimit (0.0, 1.0, 0.83 + 0.17 * ((-db - 30.0) / 18.0));
}

double MixBalanceView::normToFaderDb (double norm)
{
    norm = juce::jlimit (0.0, 1.0, norm);
    if (norm <= 0.25) return 10.0 * (1.0 - norm / 0.25);
    if (norm <= 0.53) return -10.0 * ((norm - 0.25) / 0.28);
    if (norm <= 0.83) return -10.0 - 20.0 * ((norm - 0.53) / 0.30);
    return -30.0 - 18.0 * ((norm - 0.83) / 0.17);
}

// =============================================================================
//  Cached Static Console Background (per ui-guideline.md)
// =============================================================================
void MixBalanceView::rebuildBackgroundCache()
{
    const int W = drawerOpen() ? kOpenW : kDeskW;
    const int H = kBaseH;
    bgCache = juce::Image (juce::Image::ARGB, W * 2, H * 2, true);
    juce::Graphics g (bgCache);
    g.addTransform (juce::AffineTransform::scale (2.0f));

    cachedSkin   = resolvedSkin();
    cachedDrawer = drawerOpen();
    cachedJa     = ja();
    cachedSlot   = proc.ownSlot();
    const auto pal = paletteFor (cachedSkin);

    g.fillAll (kAppBg);

    // Header
    g.setColour (kHdrBg); g.fillRect (0, 0, W, 40);
    g.setColour (kLineCol); g.drawHorizontalLine (40, 0.0f, (float) W);
    g.setColour (kTextCol); g.setFont (monoFont (11.5f, true));
    g.drawText ("MIX BALANCE LAB", 10, 4, 130, 16, juce::Justification::centredLeft);
    g.setColour (kFaint); g.setFont (uiFont (8.5f));
    g.drawText ("by Johan Plus Kei", 10, 20, 130, 13, juce::Justification::centredLeft);

    // Row 2 Sub-bar frame
    g.setColour (juce::Colour (0xff1a1c20));
    g.fillRoundedRectangle (6.0f, 44.0f, (float) kDeskW - 12.0f, 32.0f, 4.0f);
    g.setColour (kLineCol);
    g.drawRoundedRectangle (6.5f, 44.5f, (float) kDeskW - 13.0f, 31.0f, 4.0f, 1.0f);
    g.drawVerticalLine (178, 49.0f, 71.0f);

    // Console Outer Wood Cheeks (US Discrete) or Metal Frame
    if (pal.hasWoodCheeks)
    {
        g.setColour (juce::Colour (0xff5e3a22));
        g.fillRoundedRectangle (4.0f, 80.0f, (float) kDeskW - 8.0f, 654.0f, 6.0f);
        g.setColour (juce::Colour (0xff382010));
        g.drawRoundedRectangle (4.5f, 80.5f, (float) kDeskW - 9.0f, 653.0f, 6.0f, 1.2f);
    }

    // Meter Bridge Outer Shell
    g.setColour (juce::Colour (0xff181a1f));
    g.fillRoundedRectangle (8.0f, 82.0f, (float) kDeskW - 16.0f, 180.0f, 5.0f);
    g.setColour (pal.stripBorder);
    g.drawRoundedRectangle (8.5f, 82.5f, (float) kDeskW - 17.0f, 179.0f, 5.0f, 1.0f);

    // Console Lower Desk Shell
    g.setColour (pal.deskBg);
    g.fillRoundedRectangle (8.0f, 268.0f, (float) kDeskW - 16.0f, 464.0f, 5.0f);
    g.setColour (pal.stripBorder);
    g.drawRoundedRectangle (8.5f, 268.5f, (float) kDeskW - 17.0f, 463.0f, 5.0f, 1.2f);

    for (int i = 0; i < 4; ++i)
    {
        const auto sr = stripBounds[(size_t) i];

        g.setColour (pal.stripBg);
        g.fillRoundedRectangle (sr, 3.5f);
        g.setColour (pal.stripBorder);
        g.drawRoundedRectangle (sr.reduced (0.5f), 3.5f, 1.0f);

        if (pal.hasScrews)
        {
            for (float dx : { 7.0f, sr.getWidth() - 7.0f })
                for (float dy : { 7.0f, sr.getHeight() - 7.0f })
                {
                    g.setColour (juce::Colour (0xff8e959e));
                    g.fillEllipse (sr.getX() + dx - 2.2f, sr.getY() + dy - 2.2f, 4.4f, 4.4f);
                    g.setColour (juce::Colour (0xff181c20));
                    g.drawLine (sr.getX() + dx - 1.8f, sr.getY() + dy, sr.getX() + dx + 1.8f, sr.getY() + dy, 0.8f);
                }
        }

        // Labels & Divider (CH number & scribble text are drawn dynamically to reflect stripOrder & custom names)
        g.setColour (pal.scaleCol); g.setFont (monoFont (8.2f, true));
        g.drawText ("INPUT GAIN", (int) sr.getX(), (int) sr.getY() + 12, (int) sr.getWidth(), 11, juce::Justification::centred);

        // Knob tick ring
        const juce::Point<float> kc = knobBounds[(size_t) i].getCentre();
        const float kRad = 20.0f;
        for (int t = 0; t <= 10; ++t)
        {
            const float a = juce::degreesToRadians (-135.0f + t * 27.0f);
            const float r1 = kRad + 2.5f, r2 = kRad + (t == 5 ? 6.5f : 4.8f);
            g.setColour (t == 5 ? kGreen : pal.scaleCol.withAlpha (0.55f));
            g.drawLine (kc.x + r1 * std::sin (a), kc.y - r1 * std::cos (a),
                        kc.x + r2 * std::sin (a), kc.y - r2 * std::cos (a), t == 5 ? 1.5f : 1.0f);
        }

        // Groove line
        g.setColour (juce::Colours::black.withAlpha (0.35f));
        g.drawHorizontalLine ((int) sr.getY() + 102, sr.getX() + 6.0f, sr.getRight() - 6.0f);
        g.setColour (juce::Colours::white.withAlpha (0.07f));
        g.drawHorizontalLine ((int) sr.getY() + 103, sr.getX() + 6.0f, sr.getRight() - 6.0f);

        // Fader static scale ticks & slit
        g.setColour (pal.scaleCol.withAlpha (0.72f)); g.setFont (monoFont (7.8f, true));
        g.drawText ("MAIN FADER", (int) sr.getX(), (int) sr.getY() + 128, (int) sr.getWidth(), 11, juce::Justification::centred);

        const float cx = sr.getCentreX() - 2.0f;
        const float fTop = sr.getY() + 148.0f, fTravel = 228.0f;
        struct Mark { double db; const char* txt; };
        const Mark marks[] = { { 10, "+10" }, { 5, "+5" }, { 0, "0" }, { -5, "5" }, { -10, "10" }, { -15, "15" }, { -20, "20" }, { -30, "30" }, { -48, "\xe2\x88\x9e" } };
        for (const auto& m : marks)
        {
            const float my = fTop + (float) faderDbToNorm (m.db) * fTravel;
            const bool isZero = (m.db == 0.0);
            g.setColour (isZero ? kAccent : pal.scaleCol.withAlpha (0.55f));
            g.drawLine (cx - (isZero ? 21.0f : 15.0f), my, cx - 6.0f, my, isZero ? 1.8f : 1.0f);
            g.drawLine (cx + 6.0f, my, cx + (isZero ? 15.0f : 11.0f), my, isZero ? 1.4f : 0.8f);
            g.setFont (monoFont (8.0f, isZero));
            g.drawText (juce::String::fromUTF8 (m.txt), (int) (cx - 45.0f), (int) (my - 6.0f), 22, 12, juce::Justification::centredRight);
        }

        // Fader dark slit
        g.setColour (juce::Colour (0xff08090b));
        g.fillRoundedRectangle (cx - 3.0f, fTop - 6.0f, 6.0f, fTravel + 12.0f, 2.5f);
        g.setColour (juce::Colours::white.withAlpha (0.08f));
        g.drawRoundedRectangle (cx - 3.0f, fTop - 6.0f, 6.0f, fTravel + 12.0f, 2.5f, 1.0f);

        // Classic Console Scribble Tape background
        const juce::Rectangle<float> tape = tapeBounds[(size_t) i];
        g.setColour (pal.tapeBg); g.fillRoundedRectangle (tape, 2.5f);
        g.setColour (juce::Colours::black.withAlpha (0.35f)); g.drawRoundedRectangle (tape, 2.5f, 1.0f);
    }

    // Master Strip Static Background
    const auto mr = masterStripBounds.toFloat();
    g.setColour (pal.wellBg); g.fillRoundedRectangle (mr, 3.5f);
    g.setColour (pal.stripBorder); g.drawRoundedRectangle (mr.reduced (0.5f), 3.5f, 1.0f);
    g.setColour (kAccent); g.setFont (monoFont (9.2f, true));
    g.drawText ("MASTER / TRAINER", masterStripBounds.getX(), masterStripBounds.getY() + 7, masterStripBounds.getWidth(), 14, juce::Justification::centred);
    g.setColour (kMuted); g.setFont (monoFont (8.0f, true));
    g.drawText ("TOLERANCE (dB)", masterStripBounds.getX() + 8, masterStripBounds.getY() + 91, masterStripBounds.getWidth() - 16, 12, juce::Justification::centredLeft);
    g.drawText ("SNAPSHOT A / B / C", masterStripBounds.getX() + 8, masterStripBounds.getY() + 196, masterStripBounds.getWidth() - 16, 12, juce::Justification::centredLeft);

    const juce::Rectangle<float> mTape ((float) masterStripBounds.getX() + 8.0f, mr.getBottom() - 36.0f, mr.getWidth() - 16.0f, 28.0f);
    g.setColour (pal.tapeBg); g.fillRoundedRectangle (mTape, 2.5f);
    g.setColour (pal.tapeInk); g.setFont (monoFont (11.5f, true));
    g.drawText ("MASTER", mTape.toNearestInt(), juce::Justification::centred);

    // Right Collapsible Drawer Static Shell
    if (cachedDrawer)
    {
        const juce::Rectangle<float> dr ((float) kDeskW + 4.0f, 44.0f, (float) kDrawerW - 10.0f, (float) H - 50.0f);
        g.setColour (juce::Colour (0xff1c1a15)); g.fillRoundedRectangle (dr, 6.0f);
        g.setColour (juce::Colour (0xff5a4620)); g.drawRoundedRectangle (dr.reduced (0.5f), 6.0f, 1.2f);
    }
}

// =============================================================================
//  Meter Bridge Views (① Target Gate / ② Anchor ΔdB / ③ Crest Matrix)
// =============================================================================
void MixBalanceView::drawVUFace (juce::Graphics& g, juce::Rectangle<float> face, double vuDb, const juce::String& label, bool hidden) const
{
    g.setColour (kCream); g.fillRoundedRectangle (face, 3.5f);
    g.setColour (juce::Colours::black.withAlpha (0.22f)); g.drawRoundedRectangle (face, 3.5f, 1.0f);

    if (hidden)
    {
        g.setColour (juce::Colour (0xff2b2621).withAlpha (0.8f));
        g.setFont (uiFont (11.0f, true));
        g.drawText (tr ("? BLIND 耳トレ中", "? BLIND MODE"), face, juce::Justification::centred);
        return;
    }

    const float R = std::min (face.getWidth() * 0.45f / std::sin (0.80f), face.getHeight() - 12.0f);
    const juce::Point<float> pivot (face.getCentreX(), face.getY() + 11.0f + R);
    auto angOf = [] (double pct) { return (float) juce::jmap (juce::jlimit (0.0, 145.0, pct), 0.0, 141.25, -0.80, 0.80); };
    auto pct   = [] (double db) { return 100.0 * std::pow (10.0, db / 20.0); };
    auto pt    = [&] (float a, float rad) { return juce::Point<float> (pivot.x + rad * std::sin (a), pivot.y - rad * std::cos (a)); };

    {
        juce::Path redArc, blkArc;
        redArc.addCentredArc (pivot.x, pivot.y, R - 3.0f, R - 3.0f, 0.0f, angOf (pct (0)), angOf (pct (3)), true);
        blkArc.addCentredArc (pivot.x, pivot.y, R - 3.0f, R - 3.0f, 0.0f, angOf (pct (-20)), angOf (pct (0)), true);
        g.setColour (juce::Colour (0xffc8473c)); g.strokePath (redArc, juce::PathStrokeType (3.0f));
        g.setColour (juce::Colour (0xff2b2621)); g.strokePath (blkArc, juce::PathStrokeType (1.1f));
    }
    g.setFont (monoFont (7.2f, true));
    for (int db : { -20, -10, -5, 0, 3 })
    {
        const float a = angOf (pct (db));
        g.setColour (db > 0 ? juce::Colour (0xffc8473c) : juce::Colour (0xff2b2621));
        g.drawLine ({ pt (a, R - 6.0f), pt (a, R) }, 1.1f);
        const auto c = pt (a, R - 13.0f);
        const juce::String t = db > 0 ? "+" + juce::String (db) : (db == 0 ? "0" : juce::String (-db));
        g.drawText (t, juce::Rectangle<float> (c.x - 10.0f, c.y - 5.0f, 20.0f, 10.0f), juce::Justification::centred);
    }
    g.setColour (juce::Colour (0xff2b2621).withAlpha (0.7f)); g.setFont (uiFont (9.0f, true));
    g.drawText ("VU", juce::Rectangle<float> (face.getX(), face.getY() + face.getHeight() * 0.43f, face.getWidth(), 12.0f), juce::Justification::centred);
    g.setFont (monoFont (7.8f, true));
    g.drawText (label, face.reduced (5.0f, 2.0f), juce::Justification::topLeft);

    {
        juce::Graphics::ScopedSaveState ss (g);
        g.reduceClipRegion (face.toNearestInt());
        const float a = angOf (vuDb <= -80.0 ? 0.0 : pct (vuDb));
        g.setColour (juce::Colour (0xff1b1b1b));
        g.drawLine ({ pivot, pt (a, R + 2.0f) }, 1.5f);
        g.fillEllipse (pivot.x - 4.0f, pivot.y - 4.0f, 8.0f, 8.0f);
    }
    g.setColour (juce::Colour (0xff2b2621).withAlpha (0.85f)); g.setFont (monoFont (8.0f, true));
    g.drawText (fmtDb (vuDb, 1, true), face.reduced (4.0f, 2.0f), juce::Justification::bottomRight);
}

void MixBalanceView::drawTargetGateBridge (juce::Graphics& g, const SkinPalette& pal) const
{
    const int stage = (int) param (pid::stage);
    const int met   = (int) param (pid::metric);
    const double tol = mbl::toleranceDb ((int) param (pid::tolerance));
    const auto& src = (stage == 0) ? hubSnap.pre : hubSnap.post;
    const bool hide = blindMode() && ! blindRevealed;

    for (int col = 0; col < 4; ++col)
    {
        const int i = hubSnap.stripOrder[(size_t) col];
        const juce::String chTitle = juce::String (i + 1) + " " + stripDisplayName (i);
        const auto pod = meterPodBounds[(size_t) col];
        g.setColour (juce::Colour (0xff202329)); g.fillRoundedRectangle (pod, 4.0f);
        g.setColour (pal.stripBorder); g.drawRoundedRectangle (pod.reduced (0.5f), 4.0f, 1.0f);

        g.setColour (kTextCol); g.setFont (monoFont (8.6f, true));
        g.drawText (chTitle, (int) pod.getX() + 5, (int) pod.getY() + 3, 56, 13, juce::Justification::centredLeft);

        double meas = -200.0, tgt = -16.0;
        const double err = computeChannelError (i, meas, tgt);
        const bool ok = (err > -900.0) && (std::abs (err) <= tol);
        if (! hide && err > -900.0)
        {
            g.setColour ((ok ? kGreen : kAccent).withAlpha (0.2f));
            g.fillRoundedRectangle (pod.getRight() - 64.0f, pod.getY() + 3.0f, 59.0f, 13.0f, 2.5f);
            g.setColour (ok ? kGreen : kAccent); g.setFont (monoFont (7.8f, true));
            g.drawText (fmtDb (err, 1, true) + (ok ? " OK" : ""), (int) pod.getRight() - 64, (int) pod.getY() + 3, 59, 13, juce::Justification::centred);
        }

        drawVUFace (g, { pod.getX() + 5.0f, pod.getY() + 19.0f, pod.getWidth() - 10.0f, 74.0f }, src[(size_t) i].vuDb, chTitle, hide);

        struct BRow { const char* lbl; double val; int kind; };
        const BRow rows[3] = {
            { "PK",   dispPeak[(size_t) i],       mbl::MetricPeak },
            { "RMS",  src[(size_t) i].rmsDb,      mbl::MetricRMS },
            { "LUFS", src[(size_t) i].lufsM,      mbl::MetricLUFSM }
        };
        float by = pod.getY() + 97.0f;
        for (int r = 0; r < 3; ++r)
        {
            const bool isSel = (met == rows[r].kind);
            g.setColour (isSel ? kAccent : kMuted); g.setFont (monoFont (7.8f, isSel));
            g.drawText (rows[r].lbl, (int) pod.getX() + 5, (int) by, 30, 11, juce::Justification::centredLeft);
            if (! hide)
            {
                g.setColour (isSel && ok ? kGreen : kTextCol); g.setFont (monoFont (8.2f, true));
                g.drawText (fmtDb (rows[r].val, 1), (int) pod.getRight() - 42, (int) by, 37, 11, juce::Justification::centredRight);
            }

            const juce::Rectangle<float> bar (pod.getX() + 5.0f, by + 11.5f, pod.getWidth() - 10.0f, 6.5f);
            g.setColour (juce::Colour (0xff101215)); g.fillRoundedRectangle (bar, 2.0f);

            auto xOf = [&] (double db) { return bar.getX() + bar.getWidth() * (float) juce::jlimit (0.0, 1.0, (db + 34.0) / 34.0); };
            if (! hide && rows[r].val > -100.0)
            {
                const float vx = xOf (rows[r].val);
                g.setColour (isSel ? (ok ? kGreen : kAccent) : kAccent.withAlpha (0.7f));
                g.fillRoundedRectangle (bar.withWidth (std::max (2.0f, vx - bar.getX())), 2.0f);
            }
            if (isSel)
            {
                const float gx0 = xOf (tgt - tol), gx1 = xOf (tgt + tol), gm = xOf (tgt);
                g.setColour (kGreen.withAlpha (0.24f)); g.fillRect (gx0, bar.getY() - 2.0f, std::max (3.0f, gx1 - gx0), bar.getHeight() + 4.0f);
                g.setColour (kGreen); g.drawRect (gx0, bar.getY() - 2.0f, std::max (3.0f, gx1 - gx0), bar.getHeight() + 4.0f, 1.0f);
                g.drawVerticalLine ((int) gm, bar.getY() - 3.0f, bar.getBottom() + 3.0f);
            }
            by += 23.0f;
        }
    }
}

void MixBalanceView::drawAnchorDeltaBridge (juce::Graphics& g, const SkinPalette& pal) const
{
    const int stage = (int) param (pid::stage);
    const int met   = (int) param (pid::metric);
    const int gen   = (int) param (pid::genre);
    const double tol = mbl::toleranceDb ((int) param (pid::tolerance));
    const auto& src = (stage == 0) ? hubSnap.pre : hubSnap.post;
    const bool hide = blindMode() && ! blindRevealed;
    const int anc = anchorChannelIndex();
    const double anchorVal = heldMetric (src, anc, met);
    const auto& G = mbl::genres()[(size_t) juce::jlimit (0, 8, gen)];

    for (int col = 0; col < 4; ++col)
    {
        const int i = hubSnap.stripOrder[(size_t) col];
        const bool isAnc = (i == anc);
        const int role = juce::jlimit (0, 3, hubSnap.trackRoles[(size_t) i]);
        const juce::String chTitle = juce::String (i + 1) + " " + stripDisplayName (i);
        const auto pod = meterPodBounds[(size_t) col];
        g.setColour (juce::Colour (0xff202329)); g.fillRoundedRectangle (pod, 4.0f);
        g.setColour (isAnc ? kAccent.withAlpha (0.75f) : pal.stripBorder);
        g.drawRoundedRectangle (pod.reduced (0.5f), 4.0f, 1.0f);

        g.setColour (isAnc ? kAccent : kTextCol); g.setFont (monoFont (8.6f, true));
        g.drawText (chTitle, (int) pod.getX() + 5, (int) pod.getY() + 3, 62, 13, juce::Justification::centredLeft);

        const double tgtDelta = (stage == 0) ? 0.0 : G.deltaDb[(size_t) role];
        g.setColour (kGreen); g.setFont (monoFont (7.8f, true));
        g.drawText (isAnc && stage == 1 ? "ANCHOR" : ("T:" + fmtDb (tgtDelta, 1, true)),
                    (int) pod.getRight() - 56, (int) pod.getY() + 3, 51, 13, juce::Justification::centredRight);

        const juce::Rectangle<float> plot (pod.getX() + 6.0f, pod.getY() + 20.0f, pod.getWidth() - 12.0f, pod.getHeight() - 42.0f);
        g.setColour (juce::Colour (0xff101216)); g.fillRoundedRectangle (plot, 3.0f);

        auto yOf = [&] (double d) { return plot.getCentreY() - (float) (juce::jlimit (-5.5, 5.5, d) / 5.5) * (plot.getHeight() * 0.44f); };

        g.setFont (monoFont (7.4f));
        for (int d : { -4, -2, 0, 2, 4 })
        {
            const float y = yOf (d);
            g.setColour (d == 0 ? kTextCol.withAlpha (0.4f) : juce::Colour (0xff262932));
            g.drawHorizontalLine ((int) y, plot.getX(), plot.getRight());
            g.setColour (d == 0 ? kTextCol : kFaint);
            g.drawText ((d > 0 ? "+" : "") + juce::String (d), (int) plot.getX() + 2, (int) y - 5, 18, 10, juce::Justification::centredLeft);
        }

        const float ty0 = yOf (tgtDelta + tol), ty1 = yOf (tgtDelta - tol), tm = yOf (tgtDelta);
        g.setColour (kGreen.withAlpha (0.20f)); g.fillRect (plot.getX() + 20.0f, ty0, plot.getWidth() - 24.0f, std::max (4.0f, ty1 - ty0));
        g.setColour (kGreen); g.drawRect (plot.getX() + 20.0f, ty0, plot.getWidth() - 24.0f, std::max (4.0f, ty1 - ty0), 1.0f);
        g.drawHorizontalLine ((int) tm, plot.getX() + 18.0f, plot.getRight() - 2.0f);

        const double heldHere = heldMetric (src, i, met);
        if (! hide && anchorVal > -120.0 && heldHere > -120.0)
        {
            const double curDelta = (stage == 0)
                                  ? (heldHere - mbl::step1ReferenceTarget (met))
                                  : (heldHere - anchorVal);
            const float yZ = yOf (0.0), yC = yOf (curDelta);
            const bool ok = std::abs (curDelta - tgtDelta) <= tol;
            g.setColour (kAccent.withAlpha (0.88f));
            g.fillRoundedRectangle (plot.getX() + 34.0f, std::min (yZ, yC), 20.0f, std::max (3.0f, std::abs (yC - yZ)), 2.0f);
            g.setColour (ok ? kGreen : kRed);
            g.fillEllipse (plot.getX() + 40.0f, yC - 4.0f, 8.0f, 8.0f);

            if (! isAnc || stage == 0)
            {
                const double vuD = (stage == 0) ? src[(size_t) i].vuDb : (src[(size_t) i].vuDb - src[(size_t) anc].vuDb);
                const double pkD = (stage == 0) ? (dispPeak[(size_t) i] + 8.0) : (dispPeak[(size_t) i] - dispPeak[(size_t) anc]);
                g.setColour (kCream); g.fillEllipse (plot.getX() + 66.0f, yOf (vuD) - 3.0f, 6.0f, 6.0f);
                g.setFont (monoFont (7.0f)); g.drawText ("VU", (int) plot.getX() + 74, (int) yOf (vuD) - 5, 18, 10, juce::Justification::centredLeft);
                g.setColour (kRed); g.fillEllipse (plot.getX() + 66.0f, yOf (pkD) - 3.0f, 6.0f, 6.0f);
                g.drawText ("PK", (int) plot.getX() + 74, (int) yOf (pkD) - 5, 18, 10, juce::Justification::centredLeft);
            }

            g.setColour (ok ? kGreen : kAccent); g.setFont (monoFont (8.8f, true));
            g.drawText (juce::String::fromUTF8 ("\xce\x94 ") + fmtDb (curDelta, 1, true) + " dB",
                        (int) pod.getX() + 4, (int) pod.getBottom() - 19, (int) pod.getWidth() - 8, 15, juce::Justification::centred);
        }
        else if (hide)
        {
            g.setColour (kAccent); g.setFont (uiFont (10.0f, true));
            g.drawText (tr ("? BLIND", "? BLIND"), plot, juce::Justification::centred);
        }
    }
}

void MixBalanceView::drawCrestMatrixBridge (juce::Graphics& g, const SkinPalette& pal) const
{
    const float spanX = meterPodBounds[0].getX();
    const float spanW = meterPodBounds[3].getRight() - spanX;
    const juce::Rectangle<float> area (spanX, 88.0f, spanW, 168.0f);
    g.setColour (juce::Colour (0xff111317)); g.fillRoundedRectangle (area, 4.0f);
    g.setColour (pal.stripBorder); g.drawRoundedRectangle (area.reduced (0.5f), 4.0f, 1.0f);

    const int stage = (int) param (pid::stage);
    const int gen   = (int) param (pid::genre);
    const auto& src = (stage == 0) ? hubSnap.pre : hubSnap.post;
    const bool hide = blindMode() && ! blindRevealed;

    auto yOf = [&] (double db) { return area.getBottom() - 20.0f - (float) juce::jlimit (0.0, 1.0, (db + 28.0) / 28.0) * (area.getHeight() - 40.0f); };
    auto xOf = [&] (int idx) { return meterPodBounds[(size_t) idx].getCentreX(); };

    g.setFont (monoFont (7.5f));
    for (int db : { -24, -18, -12, -6, 0 })
    {
        const float y = yOf (db);
        g.setColour (juce::Colour (0xff23262e)); g.drawHorizontalLine ((int) y, area.getX() + 26.0f, area.getRight() - 6.0f);
        g.setColour (kFaint); g.drawText (juce::String (db), (int) area.getX() + 2, (int) y - 5, 22, 10, juce::Justification::centredRight);
    }

    for (int col = 0; col < 4; ++col)
    {
        const int ch = hubSnap.stripOrder[(size_t) col];
        g.setColour (juce::Colour (0xff252830)); g.drawVerticalLine ((int) xOf (col), area.getY() + 18.0f, area.getBottom() - 18.0f);
        g.setColour (kTextCol); g.setFont (monoFont (8.2f, true));
        const double crest = (dispPeak[(size_t) ch] > -100 && src[(size_t) ch].rmsDb > -100) ? (dispPeak[(size_t) ch] - src[(size_t) ch].rmsDb) : 0.0;
        const juce::String lbl = juce::String (ch + 1) + " " + stripDisplayName (ch) + (hide ? "" : (" C:" + juce::String (crest, 1)));
        g.drawText (lbl, (int) xOf (col) - 58, (int) area.getBottom() - 16, 116, 13, juce::Justification::centred);
    }

    // Target dashed curve
    const auto& G = mbl::genres()[(size_t) juce::jlimit (0, 8, gen)];
    const int anc = anchorChannelIndex();
    const double baseRef = (stage == 1 && src[(size_t) anc].lufsM > -120.0) ? src[(size_t) anc].lufsM : -16.0;
    {
        const float dash[2] = { 5.0f, 3.5f };
        g.setColour (kGreen.withAlpha (0.85f));
        for (int col = 0; col < 3; ++col)
        {
            const int r0 = juce::jlimit (0, 3, hubSnap.trackRoles[(size_t) hubSnap.stripOrder[(size_t) col]]);
            const int r1 = juce::jlimit (0, 3, hubSnap.trackRoles[(size_t) hubSnap.stripOrder[(size_t) (col + 1)]]);
            const double t0 = baseRef + (stage == 0 ? 0.0 : G.deltaDb[(size_t) r0]);
            const double t1 = baseRef + (stage == 0 ? 0.0 : G.deltaDb[(size_t) r1]);
            g.drawDashedLine ({ xOf (col), yOf (t0), xOf (col + 1), yOf (t1) }, dash, 2, 1.8f);
        }
    }

    if (! hide)
    {
        double vP[4], vR[4], vL[4], vV[4];
        for (int col = 0; col < 4; ++col)
        {
            const int ch = hubSnap.stripOrder[(size_t) col];
            vP[col] = dispPeak[(size_t) ch];
            vR[col] = src[(size_t) ch].rmsDb;
            vL[col] = src[(size_t) ch].lufsM;
            vV[col] = src[(size_t) ch].vuDb - 18.0;
        }
        auto plotLine = [&] (const double* vals, juce::Colour col, float th)
        {
            juce::Path p; bool started = false;
            for (int i = 0; i < 4; ++i)
            {
                if (vals[i] <= -120.0) { started = false; continue; }
                if (! started) { p.startNewSubPath (xOf (i), yOf (vals[i])); started = true; }
                else p.lineTo (xOf (i), yOf (vals[i]));
            }
            g.setColour (col); g.strokePath (p, juce::PathStrokeType (th));
            for (int i = 0; i < 4; ++i)
                if (vals[i] > -120.0)
                    g.fillEllipse (xOf (i) - 3.8f, yOf (vals[i]) - 3.8f, 7.6f, 7.6f);
        };
        plotLine (vP, kRed,                   1.8f);
        plotLine (vR, kBlue,                  1.6f);
        plotLine (vV, kCream.withAlpha (0.85f), 1.4f);
        plotLine (vL, kAccent,                2.5f);

        // Collision-free per-column numeric labels
        g.setFont (monoFont (7.8f, true));
        for (int i = 0; i < 4; ++i)
        {
            struct Lbl { float y; double v; juce::Colour col; };
            std::vector<Lbl> items;
            if (vP[i] > -120.0) items.push_back ({ yOf (vP[i]) - 11.0f, vP[i], kRed });
            if (vR[i] > -120.0) items.push_back ({ yOf (vR[i]) - 11.0f, vR[i], kBlue });
            if (vL[i] > -120.0) items.push_back ({ yOf (vL[i]) - 11.0f, vL[i], kAccent });
            if (vV[i] > -120.0) items.push_back ({ yOf (vV[i]) + 4.0f,  vV[i], kCream });
            std::sort (items.begin(), items.end(), [] (const Lbl& a, const Lbl& b) { return a.y < b.y; });
            for (size_t k = 1; k < items.size(); ++k)
                if (items[k].y - items[k - 1].y < 10.5f)
                    items[k].y = items[k - 1].y + 10.5f;
            for (const auto& it : items)
            {
                g.setColour (it.col);
                g.drawText (fmtDb (it.v, 1), (int) xOf (i) - 22, (int) juce::jlimit (area.getY() + 16.0f, area.getBottom() - 28.0f, it.y),
                            44, 11, juce::Justification::centred);
            }
        }
    }
    else
    {
        g.setColour (kAccent); g.setFont (uiFont (13.0f, true));
        g.drawText (tr ("? BLIND 耳トレ中 — 耳だけで揃えて JUDGE で答えを開示", "? BLIND MODE — Match by ear and press JUDGE to reveal"), area, juce::Justification::centred);
    }

    g.setColour (kMuted); g.setFont (uiFont (8.2f, true));
    g.drawText (tr ("●Peak(赤)  ●RMS(青)  ●LUFS-M(橙)  ●VU換算(白)  --目標ライン(緑)  C=Crest",
                    "Peak(Red)  RMS(Blue)  LUFS-M(Amber)  VU(Cream)  --Target(Green)  C=Crest"),
                (int) area.getX() + 28, (int) area.getY() + 3, (int) area.getWidth() - 34, 13, juce::Justification::centredLeft);
}

void MixBalanceView::drawMasterBridgePod (juce::Graphics& g, juce::Rectangle<int> r, const SkinPalette& pal) const
{
    g.setColour (juce::Colour (0xff202329)); g.fillRoundedRectangle (r.toFloat(), 4.0f);
    g.setColour (pal.stripBorder); g.drawRoundedRectangle (r.toFloat().reduced (0.5f), 4.0f, 1.0f);
    g.setColour (kAccent); g.setFont (monoFont (8.8f, true));
    g.drawText ("MASTER BRIDGE", r.getX() + 6, r.getY() + 4, r.getWidth() - 12, 13, juce::Justification::centred);

    // Live 4-channel status box below Pre/Post/Blind buttons (y = r.getY() + 68 .. bottom)
    const juce::Rectangle<int> box (r.getX() + 6, r.getY() + 68, r.getWidth() - 12, r.getHeight() - 74);
    g.setColour (juce::Colour (0xff111317)); g.fillRoundedRectangle (box.toFloat(), 3.5f);

    const double tol = mbl::toleranceDb ((int) param (pid::tolerance));
    const bool hide = blindMode() && ! blindRevealed;

    g.setFont (monoFont (8.3f, true));
    double maxErr = 0.0;
    bool allValid = true;
    for (int col = 0; col < 4; ++col)
    {
        const int i = hubSnap.stripOrder[(size_t) col];
        double meas = 0, tgt = 0;
        const double err = computeChannelError (i, meas, tgt);
        if (err <= -900.0) allValid = false;
        else maxErr = std::max (maxErr, std::abs (err));
        const bool ok = (err > -900.0 && std::abs (err) <= tol);

        const int ry = box.getY() + 4 + col * 16;
        g.setColour (hubSnap.slotOnline[(size_t) i] ? kTextCol : kFaint);
        g.drawText (juce::String (i + 1) + " " + stripDisplayName (i), box.getX() + 6, ry, 58, 14, juce::Justification::centredLeft);

        if (hide)
        {
            g.setColour (kMuted);
            g.drawText ("? ? ?", box.getX() + 60, ry, box.getWidth() - 66, 14, juce::Justification::centredRight);
        }
        else if (err <= -900.0)
        {
            g.setColour (kFaint);
            g.drawText (tr ("未信号", "No sig"), box.getX() + 60, ry, box.getWidth() - 66, 14, juce::Justification::centredRight);
        }
        else
        {
            g.setColour (ok ? kGreen : kAccent);
            g.drawText (fmtDb (err, 1, true) + " dB" + (ok ? " \xe2\x9c\x93" : ""),
                        box.getX() + 56, ry, box.getWidth() - 62, 14, juce::Justification::centredRight);
        }
    }

    // Bottom status line inside Master Bridge Pod
    g.setFont (uiFont (8.8f, true));
    if (! hide && allValid)
    {
        const bool ok = maxErr <= tol;
        g.setColour (ok ? kGreen : kAccent);
        g.drawText ((ok ? "MATCH! " : "Spread: ") + tr ("最大差 ", "Max ") + fmtDb (maxErr, 1) + " dB",
                    box.getX() + 4, box.getBottom() - 18, box.getWidth() - 8, 15, juce::Justification::centred);
    }
    else
    {
        g.setColour (kMuted);
        g.drawText (proc.isInternalStemMode() ? tr ("内蔵4ステム動作中", "Internal 4-Stem Active")
                                              : tr ("DAW 4トラックに挿して再生", "Insert on 4 DAW tracks"),
                    box.getX() + 4, box.getBottom() - 18, box.getWidth() - 8, 15, juce::Justification::centred);
    }
}

void MixBalanceView::drawMeterBridge (juce::Graphics& g, const SkinPalette& pal) const
{
    const int vm = viewMode();
    if (vm == 0)      drawTargetGateBridge (g, pal);
    else if (vm == 1) drawAnchorDeltaBridge (g, pal);
    else              drawCrestMatrixBridge (g, pal);
    drawMasterBridgePod (g, masterBridgeBounds, pal);
}

// =============================================================================
//  Console Dynamic Elements (Knobs, Switches, Long Faders, Judge Score)
// =============================================================================
void MixBalanceView::drawConsoleKnob (juce::Graphics& g, juce::Point<float> c, float rad, float norm01, bool selected, const SkinPalette& pal) const
{
    if (selected)
    {
        g.setColour (kAccent.withAlpha (0.45f));
        g.drawEllipse (c.x - rad - 3.5f, c.y - rad - 3.5f, (rad + 3.5f) * 2.0f, (rad + 3.5f) * 2.0f, 1.5f);
    }
    g.setColour (juce::Colours::black.withAlpha (0.45f));
    g.fillEllipse (c.x - rad, c.y - rad + 2.0f, rad * 2.0f, rad * 2.0f);

    const float ang = juce::degreesToRadians (-135.0f + juce::jlimit (0.0f, 1.0f, norm01) * 270.0f);
    if (! pal.wingedKnob)
    {
        g.setColour (pal.knobBody); g.fillEllipse (c.x - rad, c.y - rad, rad * 2.0f, rad * 2.0f);
        g.setColour (juce::Colour (0xff191b1f)); g.drawEllipse (c.x - rad, c.y - rad, rad * 2.0f, rad * 2.0f, 1.2f);
        const float cr = rad * 0.72f;
        g.setColour (pal.knobCap); g.fillEllipse (c.x - cr, c.y - cr, cr * 2.0f, cr * 2.0f);
        g.setColour (juce::Colours::white);
        g.drawLine (c.x, c.y, c.x + rad * 0.88f * std::sin (ang), c.y - rad * 0.88f * std::cos (ang), 1.9f);
    }
    else
    {
        const float br = rad * 0.92f;
        g.setColour (juce::Colour (0xff1a1e24)); g.fillEllipse (c.x - br, c.y - br, br * 2.0f, br * 2.0f);
        juce::Path wing;
        const float perp = ang + juce::MathConstants<float>::halfPi;
        const float wHalf = rad * 0.36f * 0.55f;
        wing.startNewSubPath (c.x + rad * 1.02f * std::sin (ang) + wHalf * std::sin (perp),
                              c.y - rad * 1.02f * std::cos (ang) - wHalf * std::cos (perp));
        wing.lineTo (c.x + rad * 1.02f * std::sin (ang) - wHalf * std::sin (perp),
                     c.y - rad * 1.02f * std::cos (ang) + wHalf * std::cos (perp));
        wing.lineTo (c.x - rad * 0.85f * std::sin (ang) - wHalf * std::sin (perp),
                     c.y + rad * 0.85f * std::cos (ang) + wHalf * std::cos (perp));
        wing.lineTo (c.x - rad * 0.85f * std::sin (ang) + wHalf * std::sin (perp),
                     c.y + rad * 0.85f * std::cos (ang) - wHalf * std::cos (perp));
        wing.closeSubPath();
        g.setColour (pal.knobBody); g.fillPath (wing);
        g.setColour (juce::Colours::black.withAlpha (0.4f)); g.strokePath (wing, juce::PathStrokeType (1.0f));

        const float cr = rad * 0.42f;
        g.setColour (pal.knobCap); g.fillEllipse (c.x - cr, c.y - cr, cr * 2.0f, cr * 2.0f);
        g.setColour (juce::Colours::white);
        g.drawLine (c.x + rad * 0.2f * std::sin (ang), c.y - rad * 0.2f * std::cos (ang),
                    c.x + rad * 0.98f * std::sin (ang), c.y - rad * 0.98f * std::cos (ang), 1.9f);
    }
}

void MixBalanceView::drawConsoleFaderCap (juce::Graphics& g, float cx, float topY, float travel, double faderDb,
                                          double targetDb, bool showTarget, double liveLufs, bool selected, const SkinPalette& pal) const
{
    const double tol = mbl::toleranceDb ((int) param (pid::tolerance));

    // Green target zone bracket across fader slit
    if (showTarget)
    {
        const float ty0 = topY + (float) faderDbToNorm (targetDb + tol) * travel;
        const float ty1 = topY + (float) faderDbToNorm (targetDb - tol) * travel;
        const float tMid = topY + (float) faderDbToNorm (targetDb) * travel;
        g.setColour (kGreen.withAlpha (0.22f));
        g.fillRoundedRectangle (cx - 16.0f, ty0, 32.0f, std::max (6.0f, ty1 - ty0), 2.0f);
        g.setColour (kGreen.withAlpha (0.9f));
        g.drawRoundedRectangle (cx - 16.0f, ty0, 32.0f, std::max (6.0f, ty1 - ty0), 2.0f, 1.1f);
        g.drawLine (cx - 19.0f, tMid, cx + 19.0f, tMid, 1.8f);
    }

    // 26-segment vertical LED ladder beside fader (+23 px right of slit)
    const float ledX = cx + 23.0f;
    g.setColour (juce::Colour (0xff0c0e11));
    g.fillRoundedRectangle (ledX - 1.0f, topY - 2.0f, 7.0f, travel + 4.0f, 2.0f);
    const int nSegs = 26;
    const float segH = (travel - (nSegs - 1) * 1.8f) / (float) nSegs;
    const bool hide = blindMode() && ! blindRevealed;
    const double normVal = hide ? 0.0 : juce::jlimit (0.0, 1.0, (liveLufs + 36.0) / 36.0);
    for (int s = 0; s < nSegs; ++s)
    {
        const float sy = topY + s * (segH + 1.8f);
        const double segLv = 1.0 - (double) s / (nSegs - 1);
        const bool lit = normVal >= segLv;
        const juce::Colour col = segLv > 0.90 ? kRed : (segLv > 0.72 ? kAccent : kGreen);
        g.setColour (col.withAlpha (lit ? 0.92f : 0.13f));
        g.fillRoundedRectangle (ledX, sy, 5.0f, segH, 1.0f);
    }

    // 3D Tall Console Fader Cap (26 x 42 px)
    const float cy = topY + (float) faderDbToNorm (faderDb) * travel;
    const float cw = 26.0f, ch = 42.0f;
    const juce::Rectangle<float> cap (cx - cw * 0.5f, cy - ch * 0.5f, cw, ch);

    g.setColour (juce::Colours::black.withAlpha (0.58f));
    g.fillRoundedRectangle (cap.translated (0.0f, 3.5f), 3.0f);
    g.setColour (pal.faderCap);
    g.fillRoundedRectangle (cap, 3.0f);
    g.setColour (juce::Colours::black.withAlpha (0.18f));
    g.fillRoundedRectangle (cap.getX() + 1.5f, cy - 7.0f, cw - 3.0f, 14.0f, 1.5f);
    g.setColour (selected ? kAccent : juce::Colours::black.withAlpha (0.55f));
    g.drawRoundedRectangle (cap, 3.0f, selected ? 1.5f : 1.0f);
    g.setColour (pal.faderLine);
    g.drawLine (cap.getX() + 1.5f, cy, cap.getRight() - 1.5f, cy, 2.2f);
}

void MixBalanceView::drawConsoleDynamic (juce::Graphics& g, const SkinPalette& pal) const
{
    const int stage = (int) param (pid::stage);
    const int met   = (int) param (pid::metric);
    const int gen   = (int) param (pid::genre);
    const double tol = mbl::toleranceDb ((int) param (pid::tolerance));
    const auto& G = mbl::genres()[(size_t) juce::jlimit (0, 8, gen)];
    const bool hide = blindMode() && ! blindRevealed;
    const int anc = anchorChannelIndex();

    for (int col = 0; col < 4; ++col)
    {
        const int i = hubSnap.stripOrder[(size_t) col];
        const auto sr = stripBounds[(size_t) col];
        const float trimDb  = hubSnap.trimDb[(size_t) i];
        const float faderDb = hubSnap.faderDb[(size_t) i];
        const bool isOwn = (! proc.isInternalStemMode() && i == proc.ownSlot());

        if (isOwn)
        {
            g.setColour (kAccent.withAlpha (0.85f));
            g.drawRoundedRectangle (sr.reduced (0.5f), 3.5f, 1.2f);
        }

        // Dynamic CH label & Reorder arrows (< / >)
        g.setColour (pal.scaleCol.withAlpha (0.72f)); g.setFont (monoFont (8.0f, true));
        g.drawText ("CH " + juce::String (i + 1), (int) sr.getX(), (int) sr.getY() + 2, (int) sr.getWidth(), 11, juce::Justification::centred);
        g.setFont (uiFont (8.5f, true));
        if (col > 0)
        {
            g.setColour (pal.scaleCol.withAlpha (0.55f));
            g.drawText (juce::String::fromUTF8 ("\xe2\x97\x82"), moveLeftBounds[(size_t) col].toNearestInt(), juce::Justification::centred);
        }
        if (col < 3)
        {
            g.setColour (pal.scaleCol.withAlpha (0.55f));
            g.drawText (juce::String::fromUTF8 ("\xe2\x96\xb8"), moveRightBounds[(size_t) col].toNearestInt(), juce::Justification::centred);
        }

        // 1. Input Gain Knob + Readout + Pre-Fader TRIM OK LED
        const float trimNorm = (trimDb + 24.0f) / 48.0f;
        drawConsoleKnob (g, knobBounds[(size_t) col].getCentre(), 21.0f, trimNorm, (selCh == i && ! selIsFader), pal);

        const juce::Rectangle<float> trBox (sr.getX() + 8.0f, sr.getY() + 82.0f, 56.0f, 16.0f);
        g.setColour (pal.wellBg); g.fillRoundedRectangle (trBox, 2.5f);
        g.setColour (kTextCol); g.setFont (monoFont (8.3f, true));
        g.drawText (fmtDb (trimDb, 1, true) + "dB", trBox.toNearestInt(), juce::Justification::centred);

        const double preVal = heldMetric (hubSnap.pre, i, met);
        const bool trimOk = ! hide && (preVal > -120.0) && (std::abs (preVal - mbl::step1ReferenceTarget (met)) <= tol);
        const juce::Rectangle<float> okBox (sr.getX() + 67.0f, sr.getY() + 82.0f, sr.getWidth() - 75.0f, 16.0f);
        g.setColour (trimOk ? kGreen.withAlpha (0.22f) : pal.wellBg);
        g.fillRoundedRectangle (okBox, 2.5f);
        g.setColour (trimOk ? kGreen : kFaint);
        g.fillEllipse (okBox.getX() + 5.0f, okBox.getCentreY() - 3.0f, 6.0f, 6.0f);
        g.setFont (uiFont (8.0f, true));
        g.drawText (tr ("揃い", "TRIM"), (int) okBox.getX() + 13, (int) okBox.getY(), (int) okBox.getWidth() - 15, 16, juce::Justification::centredLeft);

        // 2. Illuminated SOLO / CUT / 0 dB switches
        auto drawLitSwitch = [&] (juce::Rectangle<float> br, const char* txt, bool on, juce::Colour litCol)
        {
            g.setColour (on ? litCol : juce::Colour (0xff21242a));
            g.fillRoundedRectangle (br, 2.5f);
            g.setColour (on ? juce::Colours::white.withAlpha (0.5f) : juce::Colour (0xff101216));
            g.drawRoundedRectangle (br, 2.5f, 1.0f);
            g.setColour (on ? juce::Colour (0xff141414) : juce::Colour (0xffb0b6c0));
            g.setFont (monoFont (8.0f, true));
            g.drawText (txt, br.toNearestInt(), juce::Justification::centred);
        };
        drawLitSwitch (soloBounds[(size_t) col], "SOLO", hubSnap.solo[(size_t) i], juce::Colour (0xfff0c24b));
        drawLitSwitch (cutBounds[(size_t) col],  "CUT",  hubSnap.cut[(size_t) i],  juce::Colour (0xffe85a4f));
        drawLitSwitch (zeroBounds[(size_t) col], "0 dB", std::abs (faderDb) < 0.06f, kBlue);

        // 3. Long-Throw Console Fader + Genre Target Bracket
        const float cx = sr.getCentreX() - 2.0f;
        const float fTop = sr.getY() + 148.0f, fTravel = 228.0f;
        const int role = juce::jlimit (0, 3, hubSnap.trackRoles[(size_t) i]);
        const double tgtFader = (stage == 0) ? 0.0 : (hubSnap.faderDb[(size_t) anc] + G.deltaDb[(size_t) role]);
        const double liveLufs = (stage == 0 ? hubSnap.pre[(size_t) i].lufsM : hubSnap.post[(size_t) i].lufsM);
        drawConsoleFaderCap (g, cx, fTop, fTravel, faderDb, tgtFader, (stage == 1 || std::abs (faderDb) > 0.2f), liveLufs,
                             (selCh == i && selIsFader), pal);

        // 4. Fader dB Readout
        const juce::Rectangle<float> fdBox (sr.getX() + 8.0f, sr.getBottom() - 59.0f, sr.getWidth() - 16.0f, 19.0f);
        g.setColour (pal.wellBg); g.fillRoundedRectangle (fdBox, 2.5f);
        const bool fOk = std::abs (faderDb - tgtFader) <= tol;
        g.setColour (fOk ? kGreen : kAccent); g.setFont (monoFont (8.8f, true));
        const juce::String fStr = faderDb <= -47.9f ? juce::String::fromUTF8 ("FADER -\xe2\x88\x9e") : ("FDR " + fmtDb (faderDb, 1, true) + " dB");
        g.drawText (fStr, fdBox.toNearestInt(), juce::Justification::centred);

        // 5. Dynamic Scribble Tape Name (click for role/rename menu)
        g.setColour (pal.tapeInk); g.setFont (monoFont (11.5f, true));
        g.drawText (stripDisplayName (i), tapeBounds[(size_t) col].toNearestInt(), juce::Justification::centred);
    }

    // Master Judge Score Readout Box below JUDGE button
    const juce::Rectangle<int> resBox (masterStripBounds.getX() + 6, masterStripBounds.getY() + 356,
                                       masterStripBounds.getWidth() - 12, 52);
    g.setColour (juce::Colour (0xff101216)); g.fillRoundedRectangle (resBox.toFloat(), 3.5f);
    if (hasJudgeResult)
    {
        g.setColour (judgePassed ? kGreen : kRed);
        g.drawRoundedRectangle (resBox.toFloat().reduced (0.5f), 3.5f, 1.2f);
        g.setFont (uiFont (10.5f, true));
        g.drawText ((judgePassed ? "PASS! " : "RETRY ") + juce::String (judgeScore) + tr ("点", " pts"),
                    resBox.getX() + 4, resBox.getY() + 5, resBox.getWidth() - 8, 18, juce::Justification::centred);
        g.setColour (kTextCol); g.setFont (monoFont (8.4f));
        g.drawText (tr ("最大誤差: ", "Max err: ") + fmtDb (judgeMaxErr, 2) + " dB",
                    resBox.getX() + 4, resBox.getY() + 26, resBox.getWidth() - 8, 18, juce::Justification::centred);
    }
    else
    {
        g.setColour (kMuted); g.setFont (uiFont (8.8f));
        g.drawFittedText (tr ("揃えたら JUDGE を押して\n5秒間の計測で採点", "Press JUDGE when ready\nto score 5s window"),
                          resBox.reduced (6, 4), juce::Justification::centred, 2);
    }
}

// =============================================================================
//  Right Collapsible Lesson & Genre Commentary Drawer
// =============================================================================
void MixBalanceView::drawRightDrawer (juce::Graphics& g) const
{
    if (! drawerOpen()) return;

    const int dx = kDeskW + 14;
    const int dw = kDrawerW - 26;
    const auto& L = mbl::lessons()[(size_t) lessonIdx()];
    const int gen = juce::jlimit (0, 8, (int) param (pid::genre));
    const auto& G = mbl::genres()[(size_t) gen];

    g.setColour (kAccent); g.setFont (monoFont (9.5f, true));
    g.drawText ("LESSON & GENRE GUIDE", dx, 50, dw - 130, 14, juce::Justification::centredLeft);
    g.setColour (juce::Colour (0xff3d311a)); g.drawHorizontalLine (70, (float) dx, (float) (dx + dw));

    // Section 1: Guided Lesson Card
    const juce::Rectangle<float> card1 ((float) dx, 76.0f, (float) dw, 178.0f);
    g.setColour (juce::Colour (0xff14130f)); g.fillRoundedRectangle (card1, 5.0f);
    g.setColour (kAccent); g.setFont (monoFont (9.0f, true));
    g.drawText (ja() ? L.badgeJa : L.badgeEn, dx + 10, 83, dw - 20, 13, juce::Justification::centredLeft);
    g.setColour (kTextCol); g.setFont (uiFont (11.8f, true));
    g.drawFittedText (juce::String::fromUTF8 (ja() ? L.titleJa : L.titleEn), dx + 10, 100, dw - 20, 32, juce::Justification::topLeft, 2);
    g.setColour (juce::Colour (0xffd8d2c5)); g.setFont (uiFont (10.0f));
    g.drawFittedText (juce::String::fromUTF8 (ja() ? L.bodyJa : L.bodyEn), dx + 10, 136, dw - 20, 112, juce::Justification::topLeft, 7);

    // Section 2: Selected Genre & Console Insight
    const juce::Rectangle<float> card2 ((float) dx, 262.0f, (float) dw, 186.0f);
    g.setColour (juce::Colour (0xff14130f)); g.fillRoundedRectangle (card2, 5.0f);
    g.setColour (kGreen); g.setFont (uiFont (10.2f, true));
    g.drawText (juce::String::fromUTF8 (ja() ? G.titleJa : G.titleEn), dx + 10, 270, dw - 138, 16, juce::Justification::centredLeft);
    g.setColour (kAccent); g.setFont (monoFont (8.5f, true));
    g.drawText (juce::String ("Console: ") + G.consoleLabel, dx + 10, 288, dw - 20, 13, juce::Justification::centredLeft);
    g.setColour (kTextCol); g.setFont (uiFont (9.8f));
    const juce::String gText = juce::String::fromUTF8 (ja() ? G.guideJa : G.guideEn) + "\n\n"
                             + juce::String::fromUTF8 (ja() ? G.whyJa : G.whyEn);
    g.drawFittedText (gText, dx + 10, 306, dw - 20, 136, juce::Justification::topLeft, 9);

    // Section 3: All 9 Genres Quick Reference Table
    const juce::Rectangle<float> card3 ((float) dx, 456.0f, (float) dw, 232.0f);
    g.setColour (juce::Colour (0xff14130f)); g.fillRoundedRectangle (card3, 5.0f);
    g.setColour (kAccent); g.setFont (uiFont (9.5f, true));
    g.drawText (tr ("全9ジャンル 目標フェーダー段差 (Kick = 0 dB)", "All 9 Genres Fader Offsets (Kick = 0 dB)"),
                dx + 10, 463, dw - 20, 14, juce::Justification::centredLeft);

    g.setColour (kMuted); g.setFont (monoFont (8.2f, true));
    g.drawText ("Genre       Kick   Bass  Snare  Vocal   Desk", dx + 10, 481, dw - 20, 13, juce::Justification::centredLeft);

    const auto& allG = mbl::genres();
    for (int i = 0; i < (int) allG.size(); ++i)
    {
        const int ry = 498 + i * 20;
        const bool sel = (i == gen);
        if (sel)
        {
            g.setColour (kAccent.withAlpha (0.18f));
            g.fillRoundedRectangle ((float) dx + 6.0f, (float) ry - 1.0f, (float) dw - 12.0f, 18.0f, 3.0f);
        }
        const auto& gi = allG[(size_t) i];
        static const char* dShort[5] = { "", "Lab", "4K", "73-A", "US" };
        char lineBuf[96];
        std::snprintf (lineBuf, sizeof (lineBuf), "%-9s  %+4.1f  %+5.1f  %+5.1f  %+5.1f   %s",
                       gi.shortName, gi.deltaDb[0], gi.deltaDb[1], gi.deltaDb[2], gi.deltaDb[3],
                       dShort[gi.defaultConsole]);
        g.setColour (sel ? kAccent : kTextCol);
        g.setFont (monoFont (8.4f, sel));
        g.drawText (juce::String (lineBuf), dx + 10, ry, dw - 20, 16, juce::Justification::centredLeft);
    }
}

void MixBalanceView::paint (juce::Graphics& g)
{
    if (bgCache.isValid())
        g.drawImage (bgCache, getLocalBounds().toFloat());

    const auto pal = paletteFor (resolvedSkin());
    drawMeterBridge (g, pal);
    drawConsoleDynamic (g, pal);
    drawRightDrawer (g);
}

// =============================================================================
//  Mouse & Keyboard Interaction (Shift fine, Option/Double-click reset, Inertia guard)
// =============================================================================
void MixBalanceView::mouseDown (const juce::MouseEvent& e)
{
    grabKeyboardFocus();
    if (e.mods.isPopupMenu())
    {
        lastRightClickMs = juce::Time::getMillisecondCounter();
        return;
    }

    const auto pt = e.position;
    for (int col = 0; col < 4; ++col)
    {
        const int i = hubSnap.stripOrder[(size_t) col];
        if (col > 0 && moveLeftBounds[(size_t) col].contains (pt))
        {
            proc.hub->moveStripOrder (col, -1);
            repaint();
            return;
        }
        if (col < 3 && moveRightBounds[(size_t) col].contains (pt))
        {
            proc.hub->moveStripOrder (col, +1);
            repaint();
            return;
        }
        if (tapeBounds[(size_t) col].contains (pt))
        {
            showTrackMenu (col, i);
            return;
        }
        if (soloBounds[(size_t) col].contains (pt)) { proc.hub->toggleSolo (i); repaint(); return; }
        if (cutBounds[(size_t) col].contains (pt))  { proc.hub->toggleCut (i);  repaint(); return; }
        if (zeroBounds[(size_t) col].contains (pt))
        {
            proc.beginChannelGesture (i, true);
            proc.setChannelFaderDb (i, 0.0f);
            proc.endChannelGesture (i, true);
            return;
        }
        if (knobBounds[(size_t) col].contains (pt))
        {
            selCh = i; selIsFader = false;
            if (e.mods.isAltDown())
            {
                proc.beginChannelGesture (i, false);
                proc.setChannelTrimDb (i, 0.0f);
                proc.endChannelGesture (i, false);
                return;
            }
            dragKind = DragTrim; dragCh = i; dragStartY = e.y;
            dragStartVal = proc.getChannelTrimDb (i);
            proc.beginChannelGesture (i, false);
            repaint();
            return;
        }
        if (faderBounds[(size_t) col].contains (pt))
        {
            selCh = i; selIsFader = true;
            if (e.mods.isAltDown())
            {
                proc.beginChannelGesture (i, true);
                proc.setChannelFaderDb (i, 0.0f);
                proc.endChannelGesture (i, true);
                return;
            }
            dragKind = DragFader; dragCh = i; dragStartY = e.y;
            dragStartVal = (float) faderDbToNorm (proc.getChannelFaderDb (i));
            proc.beginChannelGesture (i, true);
            repaint();
            return;
        }
    }
}

void MixBalanceView::mouseDrag (const juce::MouseEvent& e)
{
    if (dragKind == DragNone || dragCh < 0) return;
    const float fine = e.mods.isShiftDown() ? 0.2f : 1.0f;
    const float dy = (float) (e.y - dragStartY);

    if (dragKind == DragTrim)
    {
        const float newDb = dragStartVal - (dy / 130.0f) * 36.0f * fine;
        proc.setChannelTrimDb (dragCh, std::round (newDb * 10.0f) / 10.0f);
    }
    else if (dragKind == DragFader)
    {
        const float travel = 228.0f;
        const float newNorm = juce::jlimit (0.0f, 1.0f, dragStartVal + (dy / travel) * fine);
        const float newDb = (float) normToFaderDb (newNorm);
        proc.setChannelFaderDb (dragCh, std::round (newDb * 10.0f) / 10.0f);
    }
}

void MixBalanceView::mouseUp (const juce::MouseEvent&)
{
    if (dragKind == DragTrim)       proc.endChannelGesture (dragCh, false);
    else if (dragKind == DragFader) proc.endChannelGesture (dragCh, true);
    dragKind = DragNone;
    dragCh = -1;
}

void MixBalanceView::mouseDoubleClick (const juce::MouseEvent& e)
{
    for (int col = 0; col < 4; ++col)
    {
        const int i = hubSnap.stripOrder[(size_t) col];
        if (tapeBounds[(size_t) col].contains (e.position))
        {
            beginInlineRename (col, i);
            return;
        }
        if (knobBounds[(size_t) col].contains (e.position))
        {
            proc.beginChannelGesture (i, false);
            proc.setChannelTrimDb (i, 0.0f);
            proc.endChannelGesture (i, false);
            return;
        }
        if (faderBounds[(size_t) col].contains (e.position))
        {
            proc.beginChannelGesture (i, true);
            proc.setChannelFaderDb (i, 0.0f);
            proc.endChannelGesture (i, true);
            return;
        }
    }
}

void MixBalanceView::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel)
{
    // Per ui-guideline.md: ignore zero delta, inertial trackpad scroll, and 500 ms after right-click!
    if (wheel.isInertial || std::abs (wheel.deltaY) < 1e-4f) return;
    if (juce::Time::getMillisecondCounter() - lastRightClickMs < 500) return;

    const float step = (e.mods.isShiftDown() ? 0.1f : 0.5f) * (wheel.deltaY > 0 ? 1.0f : -1.0f);
    for (int col = 0; col < 4; ++col)
    {
        const int i = hubSnap.stripOrder[(size_t) col];
        if (knobBounds[(size_t) col].contains (e.position))
        {
            proc.beginChannelGesture (i, false);
            proc.setChannelTrimDb (i, proc.getChannelTrimDb (i) + step);
            proc.endChannelGesture (i, false);
            return;
        }
        if (faderBounds[(size_t) col].contains (e.position))
        {
            proc.beginChannelGesture (i, true);
            proc.setChannelFaderDb (i, proc.getChannelFaderDb (i) + step);
            proc.endChannelGesture (i, true);
            return;
        }
    }
}

bool MixBalanceView::keyPressed (const juce::KeyPress& key)
{
    if (key.getKeyCode() == juce::KeyPress::upKey || key.getKeyCode() == juce::KeyPress::downKey)
    {
        const float dir = (key.getKeyCode() == juce::KeyPress::upKey) ? 1.0f : -1.0f;
        const float step = (key.getModifiers().isShiftDown() ? 0.1f : 0.5f) * dir;
        proc.beginChannelGesture (selCh, selIsFader);
        if (selIsFader) proc.setChannelFaderDb (selCh, proc.getChannelFaderDb (selCh) + step);
        else            proc.setChannelTrimDb  (selCh, proc.getChannelTrimDb (selCh)  + step);
        proc.endChannelGesture (selCh, selIsFader);
        return true;
    }
    return false;
}

// =============================================================================
//  Menus & Judge Trigger
// =============================================================================
void MixBalanceView::showConsoleMenu()
{
    juce::PopupMenu m;
    const int cur = (int) param (pid::consoleSkin);
    m.addItem (1, tr ("Auto (ジャンル連動)", "Auto (Follow Genre)"), true, cur == 0);
    m.addSeparator();
    m.addItem (2, "Lab Reference (Neutral Dark)", true, cur == 1);
    m.addItem (3, "4K Solid-State (Grey / Red Cap)", true, cur == 2);
    m.addItem (4, "73 Class-A (RAF Blue-Grey / Winged)", true, cur == 3);
    m.addItem (5, "US Discrete (Wood Trim / Blue Winged)", true, cur == 4);

    juce::Component::SafePointer<MixBalanceView> sp (this);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&consoleBtn),
                     [sp] (int r) { if (sp != nullptr && r >= 1 && r <= 5) sp->setParam (pid::consoleSkin, (float) (r - 1)); });
}

void MixBalanceView::showSlotMenu()
{
    juce::PopupMenu m;
    const int cur = proc.ownSlot();
    for (int i = 0; i < 4; ++i)
        m.addItem (i + 1, "Slot " + juce::String (i + 1) + ": " + stripDisplayName (i), true, cur == i);

    juce::Component::SafePointer<MixBalanceView> sp (this);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&slotBtn),
                     [sp] (int r) { if (sp != nullptr && r >= 1 && r <= 4) sp->setParam (pid::slot, (float) (r - 1)); });
}

void MixBalanceView::showTrackMenu (int visualCol, int slot)
{
    juce::PopupMenu m;
    const int curRole = hubSnap.trackRoles[(size_t) slot];
    m.addSectionHeader ("CH " + juce::String (slot + 1) + tr (" 役割と名前", " Role & Name"));
    m.addItem (1,  tr ("KICK (基準 0dB)", "KICK (Anchor 0dB)"), true, curRole == 0 && stripDisplayName (slot) == "KICK");
    m.addItem (2,  "BASS",       true, curRole == 1 && stripDisplayName (slot) == "BASS");
    m.addItem (3,  "SNARE",      true, curRole == 2 && stripDisplayName (slot) == "SNARE");
    m.addItem (4,  "VOCAL",      true, curRole == 3 && stripDisplayName (slot) == "VOCAL");
    m.addItem (5,  "LEAD SYNTH", true, curRole == 3 && stripDisplayName (slot) == "LEAD");
    m.addItem (6,  "GUITAR",     true, stripDisplayName (slot) == "GUITAR");
    m.addItem (7,  "KEYS / PAD", true, stripDisplayName (slot) == "KEYS");
    m.addItem (8,  "HI-HAT",     true, stripDisplayName (slot) == "HI-HAT");
    m.addSeparator();
    m.addItem (10, tr ("名前を自由に入力...", "Rename Track..."));
    if (visualCol > 0) m.addItem (20, tr ("左へ移動 ◂", "Move Left <"));
    if (visualCol < 3) m.addItem (21, tr ("右へ移動 ▸", "Move Right >"));
    if (! proc.isInternalStemMode())
    {
        m.addSeparator();
        m.addItem (30, tr ("この画面を CH ", "Assign this window to CH ") + juce::String (slot + 1) + (ja() ? juce::String::fromUTF8 (" に割り当て") : ""),
                   true, proc.ownSlot() == slot);
    }

    juce::Component::SafePointer<MixBalanceView> sp (this);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetScreenArea (localAreaToGlobal (tapeBounds[(size_t) visualCol].toNearestInt())),
                     [sp, visualCol, slot] (int r)
                     {
                         if (sp == nullptr || r == 0) return;
                         if (r == 1)      { sp->proc.hub->setTrackRole (slot, 0); sp->proc.hub->setTrackName (slot, "KICK"); }
                         else if (r == 2) { sp->proc.hub->setTrackRole (slot, 1); sp->proc.hub->setTrackName (slot, "BASS"); }
                         else if (r == 3) { sp->proc.hub->setTrackRole (slot, 2); sp->proc.hub->setTrackName (slot, "SNARE"); }
                         else if (r == 4) { sp->proc.hub->setTrackRole (slot, 3); sp->proc.hub->setTrackName (slot, "VOCAL"); }
                         else if (r == 5) { sp->proc.hub->setTrackRole (slot, 3); sp->proc.hub->setTrackName (slot, "LEAD"); }
                         else if (r == 6) { sp->proc.hub->setTrackRole (slot, 3); sp->proc.hub->setTrackName (slot, "GUITAR"); }
                         else if (r == 7) { sp->proc.hub->setTrackRole (slot, 3); sp->proc.hub->setTrackName (slot, "KEYS"); }
                         else if (r == 8) { sp->proc.hub->setTrackRole (slot, 2); sp->proc.hub->setTrackName (slot, "HI-HAT"); }
                         else if (r == 10) { sp->beginInlineRename (visualCol, slot); }
                         else if (r == 20) { sp->proc.hub->moveStripOrder (visualCol, -1); }
                         else if (r == 21) { sp->proc.hub->moveStripOrder (visualCol, +1); }
                         else if (r == 30) { sp->setParam (pid::slot, (float) slot); }
                         sp->repaint();
                     });
}

void MixBalanceView::beginInlineRename (int visualCol, int slot)
{
    renameSlot = slot;
    renameEditor = std::make_unique<juce::TextEditor>();
    renameEditor->setBounds (tapeBounds[(size_t) visualCol].toNearestInt().reduced (2, 2));
    renameEditor->setFont (monoFont (11.0f, true));
    renameEditor->setJustification (juce::Justification::centred);
    renameEditor->setText (stripDisplayName (slot), false);
    renameEditor->selectAll();
    addAndMakeVisible (*renameEditor);
    renameEditor->grabKeyboardFocus();

    auto commit = [this]
    {
        if (renameEditor != nullptr && renameSlot >= 0)
        {
            proc.hub->setTrackName (renameSlot, renameEditor->getText());
            renameEditor.reset();
            renameSlot = -1;
            grabKeyboardFocus();
            repaint();
        }
    };
    renameEditor->onReturnKey = commit;
    renameEditor->onFocusLost = commit;
    renameEditor->onEscapeKey = [this] { renameEditor.reset(); renameSlot = -1; grabKeyboardFocus(); repaint(); };
}

void MixBalanceView::showLessonMenu()
{
    juce::PopupMenu m;
    const auto& L = mbl::lessons();
    const int cur = lessonIdx();
    for (int i = 0; i < (int) L.size(); ++i)
        m.addItem (i + 1, juce::String (i + 1).paddedLeft ('0', 2) + ": " + juce::String::fromUTF8 (ja() ? L[(size_t) i].titleJa : L[(size_t) i].titleEn),
                   true, cur == i);

    juce::Component::SafePointer<MixBalanceView> sp (this);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&lessonMenuBtn),
                     [sp] (int r)
                     {
                         if (sp != nullptr && r >= 1 && r <= (int) mbl::lessons().size())
                         {
                             sp->proc.uiState.setProperty ("lesson", r - 1, nullptr);
                             sp->repaint();
                         }
                     });
}

void MixBalanceView::showPresetMenu()
{
    juce::PopupMenu m;
    const auto& G = mbl::genres();
    const int cur = (int) param (pid::genre);
    m.addSectionHeader (tr ("ジャンル＆フェーダー一括プリセット", "Genre & Fader Presets"));
    for (int i = 0; i < (int) G.size(); ++i)
    {
        const auto& gi = G[(size_t) i];
        m.addItem (i + 1, juce::String::fromUTF8 (ja() ? gi.titleJa : gi.titleEn) + " [" + gi.consoleLabel + "]",
                   true, cur == i);
    }

    juce::Component::SafePointer<MixBalanceView> sp (this);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&presetMenuBtn),
                     [sp] (int r)
                     {
                         if (sp != nullptr && r >= 1 && r <= (int) mbl::genres().size())
                         {
                             sp->proc.applyGenreFaders (r - 1);
                             sp->repaint();
                         }
                     });
}

void MixBalanceView::showStemVarMenu()
{
    juce::PopupMenu m;
    const int cur = (int) param (pid::stemVar);
    m.addSectionHeader (tr ("サンプル演奏・音色バリエーション", "4-Stem Groove & Timbre"));
    for (int i = 0; i < StemSynth::kNumVariations; ++i)
        m.addItem (i + 1, StemSynth::variationName (i, ja()), true, cur == i);

    juce::Component::SafePointer<MixBalanceView> sp (this);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&varBtn),
                     [sp] (int r)
                     {
                         if (sp != nullptr && r >= 1 && r <= StemSynth::kNumVariations)
                         {
                             sp->setParam (pid::stemVar, (float) (r - 1));
                             if (! sp->proc.isInternalStemMode())
                                 sp->setParam (pid::stemMode, 1.0f);
                             sp->clearHold();
                             sp->repaint();
                         }
                     });
}

void MixBalanceView::autoTrimToActiveMetric()
{
    proc.copyDisplayState (hubSnap);
    const int met = (int) param (pid::metric);
    const double target = mbl::step1ReferenceTarget (met);
    for (int ch = 0; ch < 4; ++ch)
    {
        const double cur = heldMetric (hubSnap.pre, ch, met);
        if (cur > -120.0)
        {
            const float delta = (float) (target - cur);
            const float nextTrim = juce::jlimit (-24.0f, 24.0f, proc.getChannelTrimDb (ch) + delta);
            proc.beginChannelGesture (ch, false);
            proc.setChannelTrimDb (ch, std::round (nextTrim * 10.0f) / 10.0f);
            proc.endChannelGesture (ch, false);
        }
    }
    clearHold();
    hasJudgeResult = false;
    repaint();
}

void MixBalanceView::showSnapSaveMenu()
{
    juce::PopupMenu m;
    m.addItem (1, tr ("スロット A に現在のフェーダーを保存", "Save current faders to Slot A"));
    m.addItem (2, tr ("スロット B に現在のフェーダーを保存", "Save current faders to Slot B"));
    m.addItem (3, tr ("スロット C に現在のフェーダーを保存", "Save current faders to Slot C"));

    juce::Component::SafePointer<MixBalanceView> sp (this);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&saveSnapBtn),
                     [sp] (int r) { if (sp != nullptr && r >= 1 && r <= 3) sp->proc.saveCurrentToSnapshot (r - 1); });
}

void MixBalanceView::startJudgeHold()
{
    judging = true;
    judgeFrames = 0;
    judgeAccum.fill (0.0);
    judgeMax.fill (-200.0);
}
