#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
inline float dbToGain (float db) { return std::pow (10.0f, db / 20.0f); }
const double kBpm[StemSynth::kNumVariations] { 96.0, 116.0, 84.0, 124.0, 92.0 };
using ms60::kTracks;
}

juce::AudioProcessorValueTreeState::ParameterLayout BalanceProcessor::createLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout l;
    const auto fr = NormalisableRange<float> (kFaderMin, kFaderMax, 0.1f);
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { pid::source, 1 }, "Source", StringArray { "DAW tracks", "Demo" }, 1));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { pid::slot, 1 }, "This track",
                                                   StringArray { "Track 1", "Track 2", "Track 3", "Track 4", "Track 5", "Track 6", "Track 7", "Track 8" }, 0));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { pid::fader, 1 }, "Fader", fr, 0.0f));
    for (int i = 0; i < kTracks; ++i)
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { stemFaderId (i), 1 }, "Demo Fader " + String (i + 1), fr, 0.0f));
    StringArray g; for (const auto& x : ms60::genres()) g.add (x.name);
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { pid::genre, 1 }, "Genre", g, 0));
    l.add (std::make_unique<AudioParameterBool> (ParameterID { pid::loudMatch, 1 }, "Loudness Match", true));
    return l;
}

BalanceProcessor::BalanceProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "MSN060", createLayout())
{
    for (int i = 0; i < kTracks; ++i) { hiddenDb[(size_t) i] = 0.0f; refDb[(size_t) i] = 0.0f; }
    setParamValue (pid::slot, (float) hub->claimInitialSlot (this));
    lastSlot = ownSlot();   // so a restored session that moves to another track frees this first claim
    const bool ja = juce::SystemStats::getUserLanguage().startsWithIgnoreCase ("ja")
                 || juce::SystemStats::getDisplayLanguage().startsWithIgnoreCase ("ja");
    uiState.setProperty ("ja", ja, nullptr);
    challenge = ms60::makeChallenge (0, (uint32_t) juce::Random::getSystemRandom().nextInt() | 1u);
    publishChallenge (true);
    modeA = (int) jpk::lab::ModePrefs::startMode (wrapperType == wrapperType_Standalone);
    if (isMyMix()) enterMyMix();
    uiState.setProperty ("mode", modeA.load(), nullptr);
    startTimerHz (30);
}

BalanceProcessor::~BalanceProcessor()
{
    stopTimer();
    hub->releaseOwner (this);
}

bool BalanceProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto out = l.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::stereo() && out != juce::AudioChannelSet::mono()) return false;
    return l.getMainInputChannelSet() == out;
}

int BalanceProcessor::windowBlocks() const
{
    if (! isDemo()) return 30;
    return juce::jlimit (10, WindowLoudness::kMaxBlocks, (int) std::round (8.0 * 60.0 / kBpm[juce::jlimit (0, 4, variation.load())] / 0.1));
}

int BalanceProcessor::refTrack (const std::array<int, kTracks>& roles)
{
    for (int i = 0; i < kTracks; ++i) if (roles[(size_t) i] == ms60::RKick) return i;
    for (int i = 0; i < kTracks; ++i) if (roles[(size_t) i] == ms60::RLoop) return i;
    return -1;
}

void BalanceProcessor::setDrumLoop (bool on)
{
    auto r = hub->getRoles();
    if (on) { r[0] = ms60::RLoop; r[2] = ms60::ROff; r[3] = ms60::ROff; }
    else    { r[0] = ms60::RKick; r[2] = ms60::RSnare; r[3] = ms60::RHat; }
    hub->setRoles (r);
    meterReset = true;
    lastToolChange = juce::Time::getMillisecondCounterHiRes();
}

void BalanceProcessor::prepareToPlay (double sampleRate, int)
{
    sr = std::max (8000.0, sampleRate);
    demo.prepare (sr);
    for (int c = 0; c < kTracks; ++c)
    {
        for (auto* s : { &smoothFader[(size_t) c], &smoothHidden[(size_t) c], &smoothRef[(size_t) c] }) s->reset (sr, 0.02);
        smoothFader[(size_t) c].setCurrentAndTargetValue (dbToGain (getChannelFaderDb (c)));
        smoothHidden[(size_t) c].setCurrentAndTargetValue (dbToGain (hiddenDb[(size_t) c].load()));
        smoothRef[(size_t) c].setCurrentAndTargetValue (dbToGain (refDb[(size_t) c].load()));
        probes[(size_t) c].prepare (sr);
        win[(size_t) c].prepare (sr);
    }
    for (auto* s : { &smoothMatch, &smoothRefMatch, &smoothAB }) s->reset (sr, 0.03);
    smoothMatch.setCurrentAndTargetValue (1.0f); smoothRefMatch.setCurrentAndTargetValue (1.0f); smoothAB.setCurrentAndTargetValue (0.0f);
    fade = 0.0f;
}

void BalanceProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals nd;
    const int N = buffer.getNumSamples();
    const int numIn = getTotalNumInputChannels(), numOut = getTotalNumOutputChannels();
    for (int c = numIn; c < numOut; ++c) buffer.clear (c, 0, N);
    if (N == 0 || numOut == 0) return;

    {   // host transport (AUTO): the message-thread timer decides whether to switch the source
        bool hp = false;
        if (auto* ph = getPlayHead()) if (auto pos = ph->getPosition()) hp = pos->getIsPlaying();
        hostPlaying = hp;
        if (hp && ! hostWasPlaying.load() && autoSrc.load()) autoSwitchPending = true;
        hostWasPlaying = hp;
    }
    const bool demoSel = isDemo();
    if (demoSel != lastDemo) { lastDemo = demoSel; meterReset = true; }
    const int wb = windowBlocks();
    for (auto& w : win) w.setWindow (wb);

    bool runDemo = false;
    bool play = false;
    if (demoSel)
    {
        demo.setVariation (variation.load());
        if (restartSource.exchange (false)) { demo.resetPosition(); for (auto& w : win) w.reset(); }
        play = playing.load();
        runDemo = play || fade > 0.0f;
    }
    demoRunning = runDemo;
    if (runDemo != lastRun) { lastRun = runDemo; meterReset = true; }
    if (meterReset.exchange (false))
        for (int c = 0; c < kTracks; ++c) { probes[(size_t) c].reset(); win[(size_t) c].reset(); }

    const bool loud = apvts.getRawParameterValue (pid::loudMatch)->load() > 0.5f;
    float* L = buffer.getWritePointer (0);
    float* R = numOut > 1 ? buffer.getWritePointer (1) : nullptr;

    if (runDemo)
    {
        const auto roles = hub->getRoles();
        std::array<bool, kTracks> aud {};
        double sumU = 0, sumR = 0; int active = 0;
        for (int s = 0; s < kTracks; ++s)
        {
            const float f = apvts.getRawParameterValue (stemFaderId (s))->load(), h = hiddenDb[(size_t) s].load(), r = refDb[(size_t) s].load();
            smoothFader[(size_t) s].setTargetValue (dbToGain (f));
            smoothHidden[(size_t) s].setTargetValue (dbToGain (h));
            smoothRef[(size_t) s].setTargetValue (dbToGain (r));
            aud[(size_t) s] = hub->isChannelAudible (s);
            if (roles[(size_t) s] != ms60::ROff) { sumU += std::pow (10.0, (f + h) / 10.0); sumR += std::pow (10.0, r / 10.0); ++active; }
        }
        // Loudness Match: both balances back to the loudness of Flat (equal tracks), so A/B compares only the balance
        const double nAct = std::max (1, active);
        smoothMatch.setTargetValue (loud && sumU > 1e-9 ? (float) std::pow (10.0, juce::jlimit (-9.0, 9.0, -10.0 * std::log10 (sumU / nAct)) / 20.0) : 1.0f);
        smoothRefMatch.setTargetValue (loud && sumR > 1e-9 ? (float) std::pow (10.0, juce::jlimit (-9.0, 9.0, -10.0 * std::log10 (sumR / nAct)) / 20.0) : 1.0f);
        smoothAB.setTargetValue (reference.load() ? 1.0f : 0.0f);
        const float fadeStep = 1.0f / (float) (0.02 * sr);
        const float demoOut = demo.outGain();

        for (int i = 0; i < N; ++i)
        {
            float fl[ms60::kNumRoles], fr[ms60::kNumRoles];
            demo.getFrame (i, fl, fr);
            const float gm = smoothMatch.getNextValue(), grm = smoothRefMatch.getNextValue(), ab = smoothAB.getNextValue();
            float uL = 0, uR = 0, rL = 0, rR = 0;
            for (int s = 0; s < kTracks; ++s)
            {
                const float gh = smoothHidden[(size_t) s].getNextValue(), gf = smoothFader[(size_t) s].getNextValue(), gr = smoothRef[(size_t) s].getNextValue();
                const int role = roles[(size_t) s];
                const float yl = fl[role] * gh * gf, yr = fr[role] * gh * gf;   // recording level × your fader (Off = silence)
                probes[(size_t) s].processStereo (yl, yr);                       // metered before Solo / Cut and Loudness Match
                win[(size_t) s].process (yl, yr, true);
                if (aud[(size_t) s]) { uL += yl; uR += yr; rL += fl[role] * gr; rR += fr[role] * gr; }
            }
            // Demo output level (DemoBank::outGain): eight tracks at 0 dB faders = average -18 dBFS at most, peak -6 dBFS at most
            const float oL = demoOut * ((1.0f - ab) * uL * gm + ab * rL * grm);
            const float oR = demoOut * ((1.0f - ab) * uR * gm + ab * rR * grm);
            fade = play ? std::min (1.0f, fade + fadeStep) : std::max (0.0f, fade - fadeStep);
            const float inL = L[i], inR = R != nullptr ? R[i] : inL;
            L[i] = inL * (1.0f - fade) + oL * fade;
            if (R != nullptr) R[i] = inR * (1.0f - fade) + oR * fade;
        }
        demo.advance (N);
        return;
    }

    // DAW: this instance is one track. With the Demo selected but stopped it passes the audio and only measures.
    const int slot = ownSlot();
    const float fdb = demoSel ? 0.0f : apvts.getRawParameterValue (pid::fader)->load();
    const bool audible = demoSel ? true : hub->isChannelAudible (slot);
    const float matchDb = (loud && ! demoSel && ! isMyMix()) ? hub->currentDawLoudnessMatchDb() : 0.0f;   // My Mix: the output is only your fader
    smoothFader[0].setTargetValue (dbToGain (fdb));
    smoothHidden[0].setTargetValue (audible ? 1.0f : 0.0f);   // Solo / Cut / Off gate
    smoothMatch.setTargetValue (dbToGain (matchDb));
    const bool unity = audible && std::abs (fdb) < 1e-4f && std::abs (matchDb) < 1e-4f
                    && ! smoothFader[0].isSmoothing() && ! smoothHidden[0].isSmoothing() && ! smoothMatch.isSmoothing();
    for (int i = 0; i < N; ++i)
    {
        const float xl = L[i], xr = R != nullptr ? R[i] : xl;
        if (unity)   // bit-exact pass-through at 0 dB
        {
            probes[0].processStereo (xl, xr);
            win[0].process (xl, xr, false);
            continue;
        }
        const float gf = smoothFader[0].getNextValue(), ga = smoothHidden[0].getNextValue(), gm = smoothMatch.getNextValue();
        const float yl = xl * gf, yr = xr * gf;
        probes[0].processStereo (yl, yr);
        win[0].process (yl, yr, false);
        L[i] = yl * ga * gm;
        if (R != nullptr) R[i] = yr * ga * gm;
    }
}

void BalanceProcessor::updateRefDb()
{
    const auto roles = hub->getRoles();
    const auto& m = ms60::missionAt (challenge.mission);
    const int gi = m.kind == ms60::Kind::Free ? juce::jlimit (0, 8, (int) apvts.getRawParameterValue (pid::genre)->load()) : juce::jlimit (0, 8, challenge.genre);
    const auto& d = ms60::genres()[(size_t) gi].delta;
    for (int i = 0; i < kTracks; ++i) refDb[(size_t) i] = d[(size_t) roles[(size_t) i]];
}

void BalanceProcessor::timerCallback()
{
    auto readProbe = [] (meter::ChannelProbe& pr, const WindowLoudness& w)
    {
        ChannelMeterReading r;
        r.peakDb = pr.takePeakDb(); r.tpDb = pr.takeTpDb(); r.rmsDb = pr.rmsDb(); r.vuDb = pr.vuDb (-18.0);
        r.lufsM = pr.lufsM(); r.energyK = pr.energyK();
        r.lufsW = w.lufs(); r.validW = w.valid();
        return r;
    };
    updateRefDb();
    {   // "This track" was changed: clear what this instance left on the previous track (hub and local)
        const int cur = ownSlot();
        if (lastSlot >= 0 && lastSlot != cur)
        {
            hub->clearSlot (lastSlot, this);
            const juce::SpinLock::ScopedLockType l (probeLock);
            latest[(size_t) lastSlot] = ChannelMeterReading();
        }
        lastSlot = cur;
    }
    if (autoSwitchPending.exchange (false) && ! isMyMix() && autoSrc.load() && isDemo() && ! ms60::missionAt (challenge.mission).demoOnly)
    { playing = false; setParamValue (pid::source, 0.0f); }
    if (demoRunning.load())
    {
        std::array<ChannelMeterReading, kTracks> r;
        for (int s = 0; s < kTracks; ++s) r[(size_t) s] = readProbe (probes[(size_t) s], win[(size_t) s]);
        const juce::SpinLock::ScopedLockType l (probeLock);
        latest = r;
        return;
    }
    // DAW (or Demo stopped): measure this track and publish it
    const int slot = ownSlot();
    float newFader = 0;
    if (hub->consumePendingFader (slot, newFader) && ! isDemo()) setParamValue (pid::fader, newFader);
    const float fdb = isDemo() ? 0.0f : apvts.getRawParameterValue (pid::fader)->load();
    auto post = readProbe (probes[0], win[0]);
    auto pre = post; pre.energyK = post.energyK / std::pow (10.0, fdb / 10.0);   // pre-fader energy for Loudness Match
    { const juce::SpinLock::ScopedLockType l (probeLock); latest[(size_t) slot] = post; }
    hub->publishSlot (slot, this, fdb, pre, post);
}

void BalanceProcessor::setParamValue (const char* id, float plainVal)
{
    if (auto* p = apvts.getParameter (id)) p->setValueNotifyingHost (p->convertTo0to1 (plainVal));
}

float BalanceProcessor::getChannelFaderDb (int ch) const
{
    ch = juce::jlimit (0, kTracks - 1, ch);
    if (isDemo()) return apvts.getRawParameterValue (stemFaderId (ch))->load();
    if (ch == ownSlot()) return apvts.getRawParameterValue (pid::fader)->load();
    HubSnapshot hs; hub->copyHubSnapshot (hs);
    return hs.faderDb[(size_t) ch];
}

void BalanceProcessor::beginChannelGesture (int ch)
{
    const char* id = isDemo() ? stemFaderId (ch) : (ch == ownSlot() ? pid::fader : nullptr);
    if (id != nullptr) if (auto* p = apvts.getParameter (id)) p->beginChangeGesture();
}

void BalanceProcessor::endChannelGesture (int ch)
{
    const char* id = isDemo() ? stemFaderId (ch) : (ch == ownSlot() ? pid::fader : nullptr);
    if (id != nullptr) if (auto* p = apvts.getParameter (id)) p->endChangeGesture();
}

void BalanceProcessor::setChannelFaderDb (int ch, float db)
{
    ch = juce::jlimit (0, kTracks - 1, ch);
    db = juce::jlimit (kFaderMin, kFaderMax, db);
    if (isDemo()) { setParamValue (stemFaderId (ch), db); return; }
    if (ch == ownSlot()) setParamValue (pid::fader, db);
    hub->setRemoteFader (ch, db);
}

void BalanceProcessor::setAllFaders (const std::array<float, kTracks>& db)
{
    for (int c = 0; c < kTracks; ++c) { beginChannelGesture (c); setChannelFaderDb (c, db[(size_t) c]); endChannelGesture (c); }
}

void BalanceProcessor::applyGenreFaders (int gi)
{
    gi = juce::jlimit (0, (int) ms60::genres().size() - 1, gi);
    const auto roles = hub->getRoles();
    std::array<float, kTracks> f {};
    for (int c = 0; c < kTracks; ++c) f[(size_t) c] = ms60::genres()[(size_t) gi].delta[(size_t) roles[(size_t) c]];
    setAllFaders (f);
    setParamValue (pid::genre, (float) gi);
}

void BalanceProcessor::saveSnapshot (int idx)
{
    std::array<float, kTracks> f {};
    for (int c = 0; c < kTracks; ++c) f[(size_t) c] = getChannelFaderDb (c);
    const int gi = juce::jlimit (0, 8, (int) apvts.getRawParameterValue (pid::genre)->load());
    hub->saveSnapshot (idx, gi, ms60::genres()[(size_t) gi].name, f);
}

void BalanceProcessor::recallSnapshot (int idx)
{
    std::array<float, kTracks> f {}; int gi = 0;
    if (hub->recallSnapshot (idx, f, gi)) setAllFaders (f);
}

void BalanceProcessor::copyDisplayState (HubSnapshot& out) const
{
    hub->copyHubSnapshot (out);
    const juce::SpinLock::ScopedLockType l (probeLock);
    const int s = ownSlot();
    if (isDemo())
    {
        for (int c = 0; c < kTracks; ++c)
        {
            out.faderDb[(size_t) c] = apvts.getRawParameterValue (stemFaderId (c))->load();
            out.slotOnline[(size_t) c] = true;
        }
        if (demoRunning.load()) out.post = latest; else out.post[(size_t) s] = latest[(size_t) s];
    }
    else
    {
        out.post[(size_t) s] = latest[(size_t) s];
        out.faderDb[(size_t) s] = apvts.getRawParameterValue (pid::fader)->load();
        out.slotOnline[(size_t) s] = true;
    }
}

//==============================================================================
std::array<float, kTracks> BalanceProcessor::targetDelta() const
{
    const auto roles = hub->getRoles();
    const auto& m = ms60::missionAt (challenge.mission);
    const int gi = m.kind == ms60::Kind::Free ? juce::jlimit (0, 8, (int) apvts.getRawParameterValue (pid::genre)->load()) : juce::jlimit (0, 8, challenge.genre);
    std::array<float, kTracks> t {};
    for (int c = 0; c < kTracks; ++c) t[(size_t) c] = ms60::genres()[(size_t) gi].delta[(size_t) roles[(size_t) c]];
    return t;
}

std::array<float, kTracks> BalanceProcessor::measuredDelta (bool* valid) const
{
    HubSnapshot hs; copyDisplayState (hs);
    const int ref = refTrack (hs.roles);
    const float nan = std::numeric_limits<float>::quiet_NaN();
    std::array<float, kTracks> d; d.fill (nan);
    bool ok = ref >= 0;
    if (ref >= 0)
    {
        const double k = hs.post[(size_t) ref].lufsW;
        for (int c = 0; c < kTracks; ++c)
        {
            if (hs.roles[(size_t) c] == ms60::ROff) continue;
            ok = ok && hs.post[(size_t) c].validW && hs.post[(size_t) c].lufsW > -70.0;
            if (hs.post[(size_t) c].lufsW > -150.0 && k > -150.0) d[(size_t) c] = (float) (hs.post[(size_t) c].lufsW - k);
        }
    }
    if (valid != nullptr) *valid = ok;
    return d;
}

jpk::lab::ScoreResult BalanceProcessor::currentScore() const
{
    const auto& m = ms60::missionAt (challenge.mission);
    if (m.kind != ms60::Kind::Fader) return {};
    bool ok = false;
    const auto d = measuredDelta (&ok);
    const auto t = targetDelta();
    const auto roles = hub->getRoles();
    const int ref = refTrack (roles);
    // the display order decides the order of the items
    const auto order = hub->getOrder();
    std::vector<jpk::lab::Criterion> items;
    for (int v = 0; v < kTracks; ++v)
    {
        const int c = order[(size_t) v], role = roles[(size_t) c], g = ms60::roleGroup (role);
        if (c == ref || role == ms60::ROff || g < 0 || ! (m.scoreMask & (1 << g))) continue;
        items.push_back ({ jpk::lab::Text { ms60::roleName (role, true), ms60::roleName (role, false) }, "dB",
                           t[(size_t) c], std::isfinite (d[(size_t) c]) ? d[(size_t) c] : 0.0f, tolerance (g) });
    }
    return jpk::lab::ScoreResult::from (std::move (items), ok);
}

void BalanceProcessor::publishChallenge (bool resetFaders)
{
    const auto& m = ms60::missionAt (challenge.mission);
    hints.reset(); revealed = false; hasJudged = false; judgedStale = false; judgePendingAt = 0.0; reference = false;
    for (int i = 0; i < kTracks; ++i) hiddenDb[(size_t) i] = challenge.hidden[(size_t) i];
    if (m.kind == ms60::Kind::Fader)
    {
        if (resetFaders) { hub->setRoles (ms60::defaultRoles()); hub->setOrder (ms60::defaultOrder()); }
        if (m.demoOnly) setParamValue (pid::source, 1.0f);
        variation = challenge.variation;
        if (resetFaders)
        {
            const auto roles = ms60::defaultRoles();
            std::array<float, kTracks> f {};
            const auto& g = ms60::genres()[(size_t) juce::jlimit (0, 8, m.start)];
            for (int i = 0; i < kTracks; ++i)
            {
                const int grp = ms60::roleGroup (roles[(size_t) i]);
                f[(size_t) i] = (grp >= 0 && (m.startMask & (1 << grp))) ? g.delta[(size_t) roles[(size_t) i]] : 0.0f;
            }
            setAllFaders (f);
        }
    }
    uiState.setProperty ("mission", challenge.mission, nullptr);
    if (! isMyMix()) uiState.setProperty ("lessonMission", challenge.mission, nullptr);
    uiState.setProperty ("seed", (int) challenge.seed, nullptr);
    meterReset = true;
    lastToolChange = juce::Time::getMillisecondCounterHiRes();
}

void BalanceProcessor::setMission (int idx)
{
    challenge = ms60::makeChallenge (idx, (uint32_t) juce::Random::getSystemRandom().nextInt() | 1u);
    publishChallenge (true);
}

void BalanceProcessor::newChallenge()
{
    uint32_t s;
    do s = (uint32_t) juce::Random::getSystemRandom().nextInt() | 1u; while (s == challenge.seed);
    challenge = ms60::makeChallenge (challenge.mission, s);
    publishChallenge (true);
}

void BalanceProcessor::retry() { publishChallenge (true); }

//==============================================================================
void BalanceProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    const auto roles = hub->getRoles(), order = hub->getOrder();
    for (int i = 0; i < kTracks; ++i)
    {
        uiState.setProperty ("role" + juce::String (i), roles[(size_t) i], nullptr);
        uiState.setProperty ("ord" + juce::String (i), order[(size_t) i], nullptr);
    }
    juce::ValueTree root ("MSN060State");
    root.addChild (apvts.copyState(), -1, nullptr);
    root.addChild (uiState.createCopy(), -1, nullptr);
    if (auto xml = root.createXml()) copyXmlToBinary (*xml, dest);
}

void BalanceProcessor::setStateInformation (const void* data, int size)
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
            autoSrc = (bool) u.getProperty ("autoSrc", true);
            auto roles = ms60::defaultRoles(); auto order = ms60::defaultOrder();
            for (int i = 0; i < kTracks; ++i)
            {
                roles[(size_t) i] = juce::jlimit (0, ms60::kNumRoles - 1, (int) u.getProperty ("role" + juce::String (i), roles[(size_t) i]));
                order[(size_t) i] = juce::jlimit (0, kTracks - 1, (int) u.getProperty ("ord" + juce::String (i), order[(size_t) i]));
            }
            std::array<bool, kTracks> seen {}; bool okOrder = true;
            for (int v : order) { if (seen[(size_t) v]) okOrder = false; seen[(size_t) v] = true; }
            hub->setRoles (roles); hub->setOrder (okOrder ? order : ms60::defaultOrder());
            challenge = ms60::makeChallenge ((int) u.getProperty ("mission", 0), (uint32_t) (int) u.getProperty ("seed", 1));
            publishChallenge (false);   // keep the saved faders, roles and order

            // My Mix is the start mode in a DAW (also for a reopened session); Standalone starts in Lessons
            const auto savedMode = (jpk::lab::Mode) (int) u.getProperty ("mode", 0);
            const auto start = jpk::lab::ModePrefs::startMode (wrapperType == wrapperType_Standalone);
            modeA = (int) start;
            if (start == jpk::lab::Mode::MyMix)
            {
                if (savedMode == jpk::lab::Mode::Lessons) restoreMyMix();
                enterMyMix();
            }
            else if (savedMode == jpk::lab::Mode::MyMix)
            {
                saveMyMix();                                   // your mix is kept while the lessons borrow the faders
                setParamValue (pid::source, 1.0f);
                challenge = ms60::makeChallenge (juce::jlimit (0, ms60::numLessons() - 1, (int) uiState.getProperty ("lessonMission", 0)), (uint32_t) juce::Random::getSystemRandom().nextInt() | 1u);
                publishChallenge (true);
            }
            uiState.setProperty ("mode", (int) start, nullptr);
        }
    }
    hub->clearSoloAndCut();   // Solo / Cut are never restored (no muted bounces)
}

//==============================================================================
// My Mix / Lessons
void BalanceProcessor::saveMyMix()
{
    jpk::lab::MyMixSnapshot::save (apvts, uiState, { pid::fader, pid::stemFader0, pid::stemFader1, pid::stemFader2, pid::stemFader3,
                                                    pid::stemFader4, pid::stemFader5, pid::stemFader6, pid::stemFader7, pid::genre });
    const auto r = hub->getRoles(), o = hub->getOrder();
    juce::StringArray rs, os;
    for (int i = 0; i < kTracks; ++i) { rs.add (juce::String (r[(size_t) i])); os.add (juce::String (o[(size_t) i])); }
    uiState.setProperty ("myRoles", rs.joinIntoString (","), nullptr);
    uiState.setProperty ("myOrder", os.joinIntoString (","), nullptr);
}

void BalanceProcessor::restoreMyMix()
{
    if (! jpk::lab::MyMixSnapshot::restore (apvts, uiState)) setParamValue (pid::fader, 0.0f);
    if (uiState.hasProperty ("myRoles") && uiState.hasProperty ("myOrder"))
    {
        auto roles = ms60::defaultRoles(); auto order = ms60::defaultOrder();
        const auto rs = juce::StringArray::fromTokens (uiState.getProperty ("myRoles").toString(), ",", ""),
                   os = juce::StringArray::fromTokens (uiState.getProperty ("myOrder").toString(), ",", "");
        if (rs.size() == kTracks && os.size() == kTracks)
        {
            std::array<bool, kTracks> seen {}; bool ok = true;
            for (int i = 0; i < kTracks; ++i)
            {
                roles[(size_t) i] = juce::jlimit (0, ms60::kNumRoles - 1, rs[i].getIntValue());
                order[(size_t) i] = juce::jlimit (0, kTracks - 1, os[i].getIntValue());
                if (seen[(size_t) order[(size_t) i]]) ok = false;
                seen[(size_t) order[(size_t) i]] = true;
            }
            hub->setRoles (roles); hub->setOrder (ok ? order : ms60::defaultOrder());
        }
        uiState.removeProperty ("myRoles", nullptr); uiState.removeProperty ("myOrder", nullptr);
    }
}

/** My Mix runs on the DAW audio and uses the free mission only for its genre reference; nothing is reset. */
void BalanceProcessor::enterMyMix()
{
    setParamValue (pid::source, 0.0f);
    reference = false;
    challenge = ms60::makeChallenge (ms60::freeMission(), (uint32_t) juce::Random::getSystemRandom().nextInt() | 1u);
    publishChallenge (false);
}

void BalanceProcessor::setMode (jpk::lab::Mode m)
{
    if (m == getMode()) return;
    if (m == jpk::lab::Mode::Lessons)
    {
        saveMyMix();
        modeA = (int) m;
        setParamValue (pid::source, 1.0f);
        setMission (juce::jlimit (0, ms60::numLessons() - 1, (int) uiState.getProperty ("lessonMission", 0)));
    }
    else
    {
        modeA = (int) m;
        restoreMyMix();
        enterMyMix();
    }
    uiState.setProperty ("mode", (int) m, nullptr);
}

std::vector<jpk::lab::GuideItem> BalanceProcessor::guideItems() const
{
    using jpk::lab::GuideItem; using jpk::lab::Lamp; using T = jpk::lab::Text;
    std::vector<GuideItem> g;
    HubSnapshot hs; copyDisplayState (hs);
    const int gi = juce::jlimit (0, 8, (int) apvts.getRawParameterValue (pid::genre)->load());
    bool ok = false;
    const auto d = measuredDelta (&ok);
    const auto t = targetDelta();
    const int ref = refTrack (hs.roles);
    if (ref < 0)
    {
        g.push_back ({ T { "基準トラックなし", "No reference track" }, {}, Lamp::Off,
                       T { "Kick か Drum Loop がないと、基準比が出せません", "Without a Kick or Drum Loop there is nothing to measure against" } });
    }
    else if (gi == 0)
    {
        g.push_back ({ T { "ジャンルの目安", "Genre guide" }, {}, Lamp::Off,
                       T { "下のジャンルボタンを選ぶと、各トラックの目安との差が出ます", "Pick a genre below to see each track against its guide" } });
    }
    else
    {
        const auto order = hub->getOrder();
        for (int v = 0; v < kTracks; ++v)
        {
            const int c = order[(size_t) v], role = hs.roles[(size_t) c];
            if (c == ref || role == ms60::ROff || ms60::roleGroup (role) < 0) continue;
            GuideItem it { T { ms60::roleName (role, true), ms60::roleName (role, false) }, {}, Lamp::Off, {} };
            if (ok && std::isfinite (d[(size_t) c]))
            {
                const float diff = d[(size_t) c] - t[(size_t) c];
                it.value = (diff >= 0 ? "+" : "") + juce::String (diff, 1) + " dB";
                const float a = std::abs (diff);
                if (a > 3.0f || a > 1.5f)
                {
                    it.lamp = a > 3.0f ? Lamp::Red : Lamp::Yellow;
                    it.reason = diff > 0 ? T { "ジャンルの目安より大きめです。フェーダーを下げてみる", "Louder than the genre guide: try pulling the fader down" }
                                         : T { "ジャンルの目安より小さめです。フェーダーを上げてみる", "Quieter than the genre guide: try pushing the fader up" };
                }
                else it.lamp = Lamp::Green;
            }
            g.push_back (it);
        }
    }
    {   // this instance's own track: true peak after the fader
        const auto& p = hs.post[(size_t) ownSlot()];
        GuideItem it { T { "このトラックのピーク", "This track's peak" }, p.tpDb > -150.0f ? juce::String (p.tpDb, 1) + " dBTP" : juce::String(), Lamp::Off, {} };
        if (p.tpDb > -150.0f)
        {
            if (p.tpDb > -1.0f) { it.lamp = Lamp::Red; it.reason = T { "-1 dBTPを超えています。フェーダーを下げる", "Above -1 dBTP: pull the fader down" }; }
            else it.lamp = Lamp::Green;
        }
        g.push_back (it);
    }
    return g;
}

juce::AudioProcessorEditor* BalanceProcessor::createEditor() { return new BalanceEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new BalanceProcessor(); }
