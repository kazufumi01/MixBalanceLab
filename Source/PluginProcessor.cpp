#include "PluginProcessor.h"
#include "PluginEditor.h"

juce::AudioProcessorValueTreeState::ParameterLayout MixBalanceProcessor::createLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout l;

    l.add (std::make_unique<AudioParameterChoice> (
        ParameterID { pid::slot, 1 }, "Track Slot",
        StringArray { "1 Kick", "2 Bass", "3 Snare", "4 Vocal / Lead" }, 0));

    auto trimRange  = NormalisableRange<float> (-24.0f, 24.0f, 0.1f);
    auto faderRange = NormalisableRange<float> (-48.0f, 10.0f, 0.1f);

    l.add (std::make_unique<AudioParameterFloat> (ParameterID { pid::trim,  1 }, "Input Gain", trimRange,  0.0f));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { pid::fader, 1 }, "Main Fader", faderRange, 0.0f));

    l.add (std::make_unique<AudioParameterBool> (ParameterID { pid::stemMode, 1 }, "Internal 4-Stem", false));

    for (int i = 0; i < 4; ++i)
    {
        const String n = String (i + 1);
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { stemTrimId (i),  1 }, "Stem " + n + " Input Gain", trimRange,  0.0f));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { stemFaderId (i), 1 }, "Stem " + n + " Main Fader", faderRange, 0.0f));
    }

    l.add (std::make_unique<AudioParameterChoice> (
        ParameterID { pid::metric, 1 }, "Target Metric",
        StringArray { "LUFS-M", "VU", "RMS", "Peak" }, 0));

    l.add (std::make_unique<AudioParameterChoice> (
        ParameterID { pid::genre, 1 }, "Genre Target",
        StringArray { "Flat", "J-Pop", "K-Pop", "R&B", "EDM", "Hip-Hop", "Rock", "Indie Pop", "Indie Rock" }, 0));

    l.add (std::make_unique<AudioParameterChoice> (
        ParameterID { pid::stage, 1 }, "Training Stage",
        StringArray { "Step 1: Input Trim", "Step 2: Genre Fader" }, 0));

    l.add (std::make_unique<AudioParameterChoice> (
        ParameterID { pid::tolerance, 1 }, "Tolerance",
        StringArray { "Easy (+-1.5 dB)", "Normal (+-0.8 dB)", "Pro (+-0.3 dB)" }, 1));

    l.add (std::make_unique<AudioParameterChoice> (
        ParameterID { pid::consoleSkin, 1 }, "Console Type",
        StringArray { "Auto (by Genre)", "Lab Reference", "4K Solid-State", "73 Class-A", "US Discrete" }, 0));

    l.add (std::make_unique<AudioParameterBool> (ParameterID { pid::consoleCol, 1 }, "Console Color", false));
    l.add (std::make_unique<AudioParameterBool> (ParameterID { pid::loudMatch,  1 }, "Auto Loudness Match", true));

    l.add (std::make_unique<AudioParameterChoice> (
        ParameterID { pid::vuRef, 1 }, "VU Reference",
        StringArray { "-18 dBFS", "-14 dBFS", "-20 dBFS" }, 0));

    l.add (std::make_unique<AudioParameterChoice> (
        ParameterID { pid::stemVar, 1 }, "Stem Variation",
        StringArray { "Pop Groove (96 BPM)", "Dance / K-Pop (116 BPM)", "R&B / Neo-Soul (84 BPM)", "Rock / Indie (124 BPM)", "Hip-Hop / Trap (92 BPM)" }, 0));

    return l;
}

MixBalanceProcessor::MixBalanceProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "MixBalanceLab", createLayout())
{
    // Default uncalibrated multitrack offsets for Internal 4-Stem practice
    const float defaults[4] = { -2.4f, +2.8f, -3.6f, +1.6f };
    for (int i = 0; i < 4; ++i)
        stemRawOffsetDb[(size_t) i].store (defaults[i]);

    const int claimed = hub->claimInitialSlot (this);
    setParamValue (pid::slot, (float) claimed);

    const bool isJa = juce::SystemStats::getUserLanguage().startsWithIgnoreCase ("ja")
                   || juce::SystemStats::getDisplayLanguage().startsWithIgnoreCase ("ja");
    uiState.setProperty ("lang", isJa ? "ja" : "en", nullptr);
    uiState.setProperty ("viewMode", 0, nullptr);
    uiState.setProperty ("drawerOpen", true, nullptr);
    uiState.setProperty ("blind", false, nullptr);
    uiState.setProperty ("lesson", 0, nullptr);

    startTimerHz (30);
}

MixBalanceProcessor::~MixBalanceProcessor()
{
    stopTimer();
    hub->releaseOwner (this);
}

bool MixBalanceProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto out = l.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::stereo() && out != juce::AudioChannelSet::mono())
        return false;
    return l.getMainInputChannelSet() == out;
}

void MixBalanceProcessor::prepareToPlay (double sampleRate, int)
{
    sr = std::max (8000.0, sampleRate);
    stemSynth.prepare (sr);
    for (int c = 0; c < 4; ++c)
    {
        smoothTrim[(size_t) c].reset (sr, 0.020);
        smoothFader[(size_t) c].reset (sr, 0.020);
        smoothTrim[(size_t) c].setCurrentAndTargetValue ((float) meter::fromDb (getChannelTrimDb (c)));
        const float fd = getChannelFaderDb (c);
        smoothFader[(size_t) c].setCurrentAndTargetValue (fd <= -47.9f ? 0.0f : (float) meter::fromDb (fd));
        consoleColorDsp[(size_t) c].prepare (sr);
        preProbes[(size_t) c].prepare (sr);
        postProbes[(size_t) c].prepare (sr);
    }
    smoothLoudMatch.reset (sr, 0.030);
    smoothLoudMatch.setCurrentAndTargetValue (1.0f);
}

void MixBalanceProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals nd;
    const int N = buffer.getNumSamples();
    const int numIn  = getTotalNumInputChannels();
    const int numOut = getTotalNumOutputChannels();
    for (int c = numIn; c < numOut; ++c)
        buffer.clear (c, 0, N);

    const bool stemsOn = isInternalStemMode();
    stemSynth.setVariation ((int) apvts.getRawParameterValue (pid::stemVar)->load());
    if (stemsOn != lastStemMode)
    {
        lastStemMode = stemsOn;
        audioResetRequested = true;
    }

    if (audioResetRequested.exchange (false))
    {
        for (int c = 0; c < 4; ++c)
        {
            preProbes[(size_t) c].reset();
            postProbes[(size_t) c].reset();
            consoleColorDsp[(size_t) c].reset();
        }
        stemSynth.resetPosition();
    }

    const int genreIdx = (int) apvts.getRawParameterValue (pid::genre)->load();
    const int skinChoice = (int) apvts.getRawParameterValue (pid::consoleSkin)->load();
    const int resolvedSkin = mbl::resolveConsoleSkin (skinChoice, genreIdx); // 1:Lab, 2:4K, 3:73, 4:US
    const int colorModel = resolvedSkin - 1;                                // 0:Lab, 1:4K, 2:73, 3:US
    const bool colorOn = apvts.getRawParameterValue (pid::consoleCol)->load() > 0.5f;
    const bool loudMatchOn = apvts.getRawParameterValue (pid::loudMatch)->load() > 0.5f;
    const int stageIdx = (int) apvts.getRawParameterValue (pid::stage)->load();

    if (! stemsOn)
    {
        // ── DAW 4-Track Mode (Default) ─────────────────────────────────────────
        const int mySlot = ownSlot();
        const float trimDb  = apvts.getRawParameterValue (pid::trim)->load();
        const float faderDb = apvts.getRawParameterValue (pid::fader)->load();
        const bool audible  = hub->isChannelAudible (mySlot);

        const float targetTrimLin  = (float) meter::fromDb (trimDb);
        const float targetFaderLin = (! audible || faderDb <= -47.9f) ? 0.0f : (float) meter::fromDb (faderDb);
        const float matchDb = (loudMatchOn && stageIdx == 1) ? hub->currentDawLoudnessMatchDb() : 0.0f;
        const float targetMatchLin = (float) meter::fromDb (matchDb);

        smoothTrim[0].setTargetValue (targetTrimLin);
        smoothFader[0].setTargetValue (targetFaderLin);
        smoothLoudMatch.setTargetValue (targetMatchLin);

        // Exact bit-transparent fast path when all gains are unity (0.0 dB), audible, and Console Color is settled OFF!
        const bool isUnityBypass = audible
                                && std::abs (trimDb) < 1e-4f
                                && std::abs (faderDb) < 1e-4f
                                && std::abs (matchDb) < 1e-4f
                                && ! smoothTrim[0].isSmoothing()
                                && ! smoothFader[0].isSmoothing()
                                && ! smoothLoudMatch.isSmoothing()
                                && ! colorOn;

        float* chL = numOut > 0 ? buffer.getWritePointer (0) : nullptr;
        float* chR = numOut > 1 ? buffer.getWritePointer (1) : nullptr;

        for (int i = 0; i < N; ++i)
        {
            float l = (numIn > 0) ? buffer.getSample (0, i) : 0.0f;
            float r = (numIn > 1) ? buffer.getSample (1, i) : l;

            if (isUnityBypass)
            {
                consoleColorDsp[0].processStereo (l, r, false, colorModel);
                preProbes[0].processStereo (l, r);
                postProbes[0].processStereo (l, r);
                // Leave buffer samples 100% untouched for bit-exact pass-through!
            }
            else
            {
                const float gTrim  = smoothTrim[0].getNextValue();
                const float gFader = smoothFader[0].getNextValue();
                const float gMatch = smoothLoudMatch.getNextValue();

                l *= gTrim;
                r *= gTrim;
                consoleColorDsp[0].processStereo (l, r, colorOn, colorModel);
                preProbes[0].processStereo (l, r);

                const float postL = l * gFader;
                const float postR = r * gFader;
                postProbes[0].processStereo (postL, postR);

                if (chL) chL[i] = postL * gMatch;
                if (chR) chR[i] = postR * gMatch;
            }
        }
    }
    else
    {
        // ── Internal 4-Stem Mode (Single-instance / Standalone full 4ch mixer) ─
        std::array<float, 4> fadersNow {};
        std::array<bool, 4> aud {};
        for (int s = 0; s < 4; ++s)
        {
            const float rawOff = stemRawOffsetDb[(size_t) s].load();
            const float tDb = apvts.getRawParameterValue (stemTrimId (s))->load();
            const float fDb = apvts.getRawParameterValue (stemFaderId (s))->load();
            fadersNow[(size_t) s] = fDb;
            aud[(size_t) s] = hub->isChannelAudible (s);

            smoothTrim[(size_t) s].setTargetValue ((float) meter::fromDb (rawOff + tDb));
            smoothFader[(size_t) s].setTargetValue ((! aud[(size_t) s] || fDb <= -47.9f) ? 0.0f : (float) meter::fromDb (fDb));
        }

        // Loudness Match across the 4 stems (in Step 2 Genre comparison)
        double sumRef = 4.0, sumCur = 0.0;
        for (int s = 0; s < 4; ++s)
            sumCur += fadersNow[(size_t) s] <= -47.9f ? 0.0 : std::pow (10.0, (double) fadersNow[(size_t) s] / 10.0);
        const double matchDb = (loudMatchOn && stageIdx == 1 && sumCur > 1e-6)
                             ? juce::jlimit (-9.0, 9.0, -10.0 * std::log10 (sumCur / sumRef))
                             : 0.0;
        smoothLoudMatch.setTargetValue ((float) meter::fromDb (matchDb));

        float* outL = numOut > 0 ? buffer.getWritePointer (0) : nullptr;
        float* outR = numOut > 1 ? buffer.getWritePointer (1) : nullptr;

        for (int i = 0; i < N; ++i)
        {
            float sL[4], sR[4];
            stemSynth.getSampleFrame (i, sL, sR);
            const float gMatch = smoothLoudMatch.getNextValue();
            float mixL = 0.0f, mixR = 0.0f;

            for (int s = 0; s < 4; ++s)
            {
                const float gT = smoothTrim[(size_t) s].getNextValue();
                const float gF = smoothFader[(size_t) s].getNextValue();

                float l = sL[s] * gT;
                float r = sR[s] * gT;
                consoleColorDsp[(size_t) s].processStereo (l, r, colorOn, colorModel);
                preProbes[(size_t) s].processStereo (l, r);

                const float pL = l * gF;
                const float pR = r * gF;
                postProbes[(size_t) s].processStereo (pL, pR);

                mixL += pL;
                mixR += pR;
            }
            if (outL) outL[i] = mixL * gMatch * 0.7071f; // -3 dB summing headroom so 4 stems at -16 LUFS never clip
            if (outR) outR[i] = mixR * gMatch * 0.7071f;
        }
        stemSynth.advance (N);
    }
}

void MixBalanceProcessor::timerCallback()
{
    const double refDb = vuRefDbFromChoice ((int) apvts.getRawParameterValue (pid::vuRef)->load());
    auto readProbe = [refDb] (meter::ChannelProbe& pr) -> ChannelMeterReading
    {
        ChannelMeterReading r;
        r.peakDb  = pr.takePeakDb();
        r.tpDb    = pr.takeTpDb();
        r.rmsDb   = pr.rmsDb();
        r.vuDb    = pr.vuDb (refDb);
        r.lufsM   = pr.lufsM();
        r.energyK = pr.energyK();
        return r;
    };

    if (! isInternalStemMode())
    {
        const int mySlot = ownSlot();
        float newTrim = 0.0f, newFader = 0.0f;
        bool gotTrim = false, gotFader = false;
        if (hub->consumePendingForSlot (mySlot, newTrim, gotTrim, newFader, gotFader))
        {
            if (gotTrim)  setParamValue (pid::trim,  newTrim);
            if (gotFader) setParamValue (pid::fader, newFader);
        }

        const ChannelMeterReading preM  = readProbe (preProbes[0]);
        const ChannelMeterReading postM = readProbe (postProbes[0]);
        {
            const juce::SpinLock::ScopedLockType l (probeLock);
            latestDawPre = preM;
            latestDawPost = postM;
        }
        hub->publishSlot (mySlot, this,
                          apvts.getRawParameterValue (pid::trim)->load(),
                          apvts.getRawParameterValue (pid::fader)->load(),
                          preM, postM);
    }
    else
    {
        std::array<ChannelMeterReading, 4> pr, po;
        for (int s = 0; s < 4; ++s)
        {
            pr[(size_t) s] = readProbe (preProbes[(size_t) s]);
            po[(size_t) s] = readProbe (postProbes[(size_t) s]);
        }
        const juce::SpinLock::ScopedLockType l (probeLock);
        latestStemPre = pr;
        latestStemPost = po;
    }
}

void MixBalanceProcessor::setParamValue (const char* id, float plainVal)
{
    if (auto* p = apvts.getParameter (id))
        p->setValueNotifyingHost (p->convertTo0to1 (plainVal));
}

float MixBalanceProcessor::getChannelTrimDb (int ch) const
{
    ch = juce::jlimit (0, 3, ch);
    if (isInternalStemMode())
        return apvts.getRawParameterValue (stemTrimId (ch))->load();
    if (ch == ownSlot())
        return apvts.getRawParameterValue (pid::trim)->load();
    HubSnapshot hs;
    hub->copyHubSnapshot (hs);
    return hs.trimDb[(size_t) ch];
}

float MixBalanceProcessor::getChannelFaderDb (int ch) const
{
    ch = juce::jlimit (0, 3, ch);
    if (isInternalStemMode())
        return apvts.getRawParameterValue (stemFaderId (ch))->load();
    if (ch == ownSlot())
        return apvts.getRawParameterValue (pid::fader)->load();
    HubSnapshot hs;
    hub->copyHubSnapshot (hs);
    return hs.faderDb[(size_t) ch];
}

void MixBalanceProcessor::beginChannelGesture (int ch, bool isFader)
{
    ch = juce::jlimit (0, 3, ch);
    const char* id = nullptr;
    if (isInternalStemMode())
        id = isFader ? stemFaderId (ch) : stemTrimId (ch);
    else if (ch == ownSlot())
        id = isFader ? pid::fader : pid::trim;
    if (id != nullptr)
        if (auto* p = apvts.getParameter (id))
            p->beginChangeGesture();
}

void MixBalanceProcessor::endChannelGesture (int ch, bool isFader)
{
    ch = juce::jlimit (0, 3, ch);
    const char* id = nullptr;
    if (isInternalStemMode())
        id = isFader ? stemFaderId (ch) : stemTrimId (ch);
    else if (ch == ownSlot())
        id = isFader ? pid::fader : pid::trim;
    if (id != nullptr)
        if (auto* p = apvts.getParameter (id))
            p->endChangeGesture();
}

void MixBalanceProcessor::setChannelTrimDb (int ch, float db)
{
    ch = juce::jlimit (0, 3, ch);
    db = juce::jlimit (-24.0f, 24.0f, db);
    if (isInternalStemMode())
        setParamValue (stemTrimId (ch), db);
    else if (ch == ownSlot())
    {
        setParamValue (pid::trim, db);
        hub->setRemoteTrim (ch, db);
    }
    else
        hub->setRemoteTrim (ch, db);
}

void MixBalanceProcessor::setChannelFaderDb (int ch, float db)
{
    ch = juce::jlimit (0, 3, ch);
    db = juce::jlimit (-48.0f, 10.0f, db);
    if (isInternalStemMode())
        setParamValue (stemFaderId (ch), db);
    else if (ch == ownSlot())
    {
        setParamValue (pid::fader, db);
        hub->setRemoteFader (ch, db);
    }
    else
        hub->setRemoteFader (ch, db);
}

void MixBalanceProcessor::resetAllFadersToZero()
{
    for (int c = 0; c < 4; ++c)
    {
        beginChannelGesture (c, true);
        setChannelFaderDb (c, 0.0f);
        endChannelGesture (c, true);
    }
}

void MixBalanceProcessor::applyGenreFaders (int genreIdx)
{
    const auto& allG = mbl::genres();
    const int gi = juce::jlimit (0, (int) allG.size() - 1, genreIdx);
    const auto& G = allG[(size_t) gi];
    HubSnapshot hs;
    copyDisplayState (hs);

    for (int c = 0; c < 4; ++c)
    {
        const int role = juce::jlimit (0, 3, hs.trackRoles[(size_t) c]);
        const float targetDb = (float) G.deltaDb[(size_t) role];
        beginChannelGesture (c, true);
        setChannelFaderDb (c, targetDb);
        endChannelGesture (c, true);
    }
    setParamValue (pid::genre, (float) gi);
    if (gi > 0)
        setParamValue (pid::stage, 1.0f);
}

void MixBalanceProcessor::randomizeInputChallenge()
{
    // If in Internal 4-Stem mode, randomize hidden raw offsets (-6.5 .. +6.5 dB) and reset Trim knobs to 0 dB!
    // If in DAW 4-Track mode, apply random starting offsets directly to the 4 Trim knobs so user levels them!
    if (isInternalStemMode())
    {
        for (int c = 0; c < 4; ++c)
        {
            const float r = std::round ((challengeRng.nextFloat() * 13.0f - 6.5f) * 10.0f) / 10.0f;
            stemRawOffsetDb[(size_t) c].store (std::abs (r) < 0.8f ? (r >= 0 ? 1.8f : -1.8f) : r);
            beginChannelGesture (c, false);
            setChannelTrimDb (c, 0.0f);
            endChannelGesture (c, false);
        }
    }
    else
    {
        for (int c = 0; c < 4; ++c)
        {
            const float r = std::round ((challengeRng.nextFloat() * 12.0f - 6.0f) * 10.0f) / 10.0f;
            beginChannelGesture (c, false);
            setChannelTrimDb (c, r);
            endChannelGesture (c, false);
        }
    }
    resetAllFadersToZero();
    setParamValue (pid::stage, 0.0f);
}

void MixBalanceProcessor::saveCurrentToSnapshot (int snapIdx)
{
    std::array<float, 4> f {};
    for (int c = 0; c < 4; ++c) f[(size_t) c] = getChannelFaderDb (c);
    const int gi = juce::jlimit (0, (int) mbl::genres().size() - 1, (int) apvts.getRawParameterValue (pid::genre)->load());
    hub->saveSnapshot (snapIdx, gi, mbl::genres()[(size_t) gi].shortName, f);
}

void MixBalanceProcessor::recallSnapshotSlot (int snapIdx)
{
    std::array<float, 4> f {};
    int gi = 0;
    if (hub->recallSnapshot (snapIdx, f, gi))
    {
        setParamValue (pid::genre, (float) gi);
        for (int c = 0; c < 4; ++c)
        {
            beginChannelGesture (c, true);
            setChannelFaderDb (c, f[(size_t) c]);
            endChannelGesture (c, true);
        }
    }
}

void MixBalanceProcessor::copyDisplayState (HubSnapshot& out) const
{
    hub->copyHubSnapshot (out);
    if (isInternalStemMode())
    {
        const juce::SpinLock::ScopedLockType l (probeLock);
        out.pre  = latestStemPre;
        out.post = latestStemPost;
        for (int c = 0; c < 4; ++c)
        {
            out.trimDb[(size_t) c]  = apvts.getRawParameterValue (stemTrimId (c))->load();
            out.faderDb[(size_t) c] = apvts.getRawParameterValue (stemFaderId (c))->load();
            out.slotOnline[(size_t) c] = true;
        }
    }
    else
    {
        const int s = ownSlot();
        const juce::SpinLock::ScopedLockType l (probeLock);
        out.pre[(size_t) s]  = latestDawPre;
        out.post[(size_t) s] = latestDawPost;
        out.trimDb[(size_t) s]  = apvts.getRawParameterValue (pid::trim)->load();
        out.faderDb[(size_t) s] = apvts.getRawParameterValue (pid::fader)->load();
        out.slotOnline[(size_t) s] = true;
    }
}

void MixBalanceProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    HubSnapshot hs;
    hub->copyHubSnapshot (hs);
    for (int i = 0; i < 4; ++i)
    {
        uiState.setProperty ("trkName" + juce::String (i), hs.trackNames[(size_t) i], nullptr);
        uiState.setProperty ("trkRole" + juce::String (i), hs.trackRoles[(size_t) i], nullptr);
        uiState.setProperty ("trkOrd"  + juce::String (i), hs.stripOrder[(size_t) i], nullptr);
    }

    juce::ValueTree root ("MixBalanceLabState");
    root.addChild (apvts.copyState(), -1, nullptr);
    root.addChild (uiState.createCopy(), -1, nullptr);
    if (auto xml = root.createXml())
        copyXmlToBinary (*xml, dest);
}

void MixBalanceProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
    {
        auto root = juce::ValueTree::fromXml (*xml);
        auto p = root.getChildWithName (apvts.state.getType());
        if (p.isValid()) apvts.replaceState (p);
        auto u = root.getChildWithName ("UI");
        if (u.isValid())
        {
            uiState.copyPropertiesAndChildrenFrom (u, nullptr);
            for (int i = 0; i < 4; ++i)
            {
                if (u.hasProperty ("trkName" + juce::String (i)))
                    hub->setTrackName (i, u.getProperty ("trkName" + juce::String (i)).toString());
                if (u.hasProperty ("trkRole" + juce::String (i)))
                    hub->setTrackRole (i, (int) u.getProperty ("trkRole" + juce::String (i)));
            }
        }
    }
    // Per ui-guideline.md: NEVER restore Solo/Cut from session state (prevent bounce accidents!)
    hub->clearSoloAndCut();
}

juce::AudioProcessorEditor* MixBalanceProcessor::createEditor() { return new MixBalanceEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new MixBalanceProcessor(); }
