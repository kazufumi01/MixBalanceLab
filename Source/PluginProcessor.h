#pragma once
// Mix Study Note 060 Balance — processor (8 tracks).
//   Demo: one instance plays the built-in tracks (each track plays the stem of its role) through eight faders
//         (hidden recording levels for 1-1, a reference balance for the A/B) and meters each track after its fader.
//   DAW:  one instance per track (track id 1..8); the shared hub lets any window move all the faders, change roles
//         and reorder. While the Demo is stopped the DAW audio passes untouched and this track is still metered.
#include <juce_audio_processors/juce_audio_processors.h>
#include "MeterDSP.h"
#include "LabMission.h"
#include "BalanceHub.h"
#include "Missions.h"
#include "DemoBank.h"
#include "MyMix.h"

namespace pid
{
static const char* source     = "source";     // 0: DAW tracks, 1: Demo (default)
static const char* slot       = "slot";       // DAW: which track this instance is (0..7)
static const char* fader      = "fader";      // DAW: this track's fader (dB)
static const char* stemFader0 = "stemFader0";
static const char* stemFader1 = "stemFader1";
static const char* stemFader2 = "stemFader2";
static const char* stemFader3 = "stemFader3";
static const char* stemFader4 = "stemFader4";
static const char* stemFader5 = "stemFader5";
static const char* stemFader6 = "stemFader6";
static const char* stemFader7 = "stemFader7";
static const char* genre      = "genre";      // free practice: last genre put on the faders
static const char* loudMatch  = "loudMatch";  // loudness-matched A/B (output only; meters read before it)
}

inline const char* stemFaderId (int ch)
{
    static const char* ids[ms60::kTracks] = { pid::stemFader0, pid::stemFader1, pid::stemFader2, pid::stemFader3,
                                              pid::stemFader4, pid::stemFader5, pid::stemFader6, pid::stemFader7 };
    return ids[juce::jlimit (0, ms60::kTracks - 1, ch)];
}

constexpr float kFaderMin = -24.0f, kFaderMax = 12.0f;

/** Loudness over a sliding window of 100 ms blocks (K-weighted mean energy, stereo sum, as LUFS).
    Window = one Demo loop (so the arrangement can't move the reading), or 3 s for DAW tracks.
    Silent blocks are skipped for DAW tracks; in the Demo they are part of the material. */
class WindowLoudness
{
public:
    static constexpr int kMaxBlocks = 64;
    void prepare (double fs) { for (auto& k : kw) k.prepare (fs); blockLen = std::max (1, (int) std::round (fs * 0.1)); reset(); }
    void reset() { for (auto& k : kw) k.reset(); filled = pos = count = 0; acc = raw = 0; ring.fill (0); aL = -200.0f; aValid = false; }
    void setWindow (int blocks) { blocks = juce::jlimit (10, kMaxBlocks, blocks); if (blocks != window) { window = blocks; reset(); } }
    int getWindow() const { return window; }
    inline void process (float l, float r, bool countSilence)
    {
        const double a = kw[0].process (l), b = kw[1].process (r);
        acc += a * a + b * b; raw += (double) l * l + (double) r * r;
        if (++count >= blockLen)
        {
            if (countSilence || raw / count > 1.0e-9)
            {
                ring[(size_t) pos] = acc / count; pos = (pos + 1) % window; filled = std::min (window, filled + 1);
                double e = 0; for (int i = 0; i < filled; ++i) e += ring[(size_t) i];
                aL = (float) meter::ldb (e / filled); aValid = filled >= window;
            }
            acc = raw = 0; count = 0;
        }
    }
    float lufs() const { return aL.load(); }
    bool valid() const { return aValid.load(); }

private:
    meter::KWeighting kw[2];
    std::array<double, kMaxBlocks> ring {};
    int window = 30, filled = 0, pos = 0, count = 0, blockLen = 4800;
    double acc = 0, raw = 0;
    std::atomic<float> aL { -200.0f }; std::atomic<bool> aValid { false };
};

class BalanceProcessor : public juce::AudioProcessor, private juce::Timer
{
public:
    BalanceProcessor();
    ~BalanceProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState apvts;
    juce::ValueTree uiState { "UI" };
    juce::SharedResourcePointer<BalanceHub> hub;

    // tracks: Demo = the eight stem faders; DAW = own track via apvts, the others via the hub
    bool isDemo() const { return ! isMyMix() && apvts.getRawParameterValue (pid::source)->load() > 0.5f; }

    // ---- My Mix / Lessons (common spec: Claude doc "MSN共通仕様案：自分の曲モード") ----
    // My Mix: this instance is one real track of your song (fader on the DAW audio, up to 8 tracks via the hub); no Demo, no judging.
    jpk::lab::Mode getMode() const { return (jpk::lab::Mode) modeA.load(); }
    bool isMyMix() const { return modeA.load() == (int) jpk::lab::Mode::MyMix; }
    void setMode (jpk::lab::Mode m);
    std::vector<jpk::lab::GuideItem> guideItems() const;
    juce::String trackLabel (int t) const { return ms60::roleName (hub->getRoles()[(size_t) juce::jlimit (0, ms60::kTracks - 1, t)], false); }   // role of a track
    bool isTrackUsedByOther (int t) const { return hub->isUsedByOther (t, this); }
    int ownSlot() const { return juce::jlimit (0, ms60::kTracks - 1, (int) apvts.getRawParameterValue (pid::slot)->load()); }
    bool isDemoRunning() const { return demoRunning.load(); }
    float getChannelFaderDb (int ch) const;
    void setChannelFaderDb (int ch, float db);
    void beginChannelGesture (int ch);
    void endChannelGesture (int ch);
    void setAllFaders (const std::array<float, ms60::kTracks>& db);
    void applyGenreFaders (int genreIdx);
    void saveSnapshot (int idx);
    void recallSnapshot (int idx);
    void copyDisplayState (HubSnapshot& out) const;
    void pumpForSnapshot() { timerCallback(); }

    // roles and order (shared by the hub)
    std::array<int, ms60::kTracks> getRoles() const { return hub->getRoles(); }
    void setRole (int track, int role) { hub->setRole (track, role); meterReset = true; lastToolChange = juce::Time::getMillisecondCounterHiRes(); }
    void moveStrip (int visualPos, int delta) { hub->moveOrder (visualPos, delta); }
    void resetLayout() { hub->setRoles (ms60::defaultRoles()); hub->setOrder (ms60::defaultOrder()); meterReset = true; lastToolChange = juce::Time::getMillisecondCounterHiRes(); }
    bool isDrumLoop() const { for (int r : hub->getRoles()) if (r == ms60::RLoop) return true; return false; }
    void setDrumLoop (bool on);
    /** The track every other one is measured against: the first Kick, else the first Drum Loop (-1 if none). */
    static int refTrack (const std::array<int, ms60::kTracks>& roles);

    // missions (message thread). A new mission or problem puts the faders, roles and order at the mission's start.
    int getMission() const { return challenge.mission; }
    void setMission (int idx);
    void newChallenge();
    void retry();
    const ms60::Challenge& getChallenge() const { return challenge; }
    /** The balance the mission asks for: dB vs the reference per track (by its role). */
    std::array<float, ms60::kTracks> targetDelta() const;
    /** Each track's loudness minus the reference's, over the scoring window (NaN where not measured). */
    std::array<float, ms60::kTracks> measuredDelta (bool* valid = nullptr) const;
    jpk::lab::ScoreResult currentScore() const;
    /** Tolerance per track at the current level: the mission's advanced value × 1.5 / 1.25 / 1.0; groups B and C ×1.5. */
    float tolerance (int group = 0) const
    {
        return ms60::missionAt (challenge.mission).tolerance * jpk::lab::toleranceScale (getLevel(), 1.5f, 1.25f) * (group >= 1 ? 1.5f : 1.0f);
    }
    double scoreWindowSec() const { return 0.1 * windowBlocks(); }
    jpk::lab::Progress& getProgress() { return progress; }
    jpk::lab::HintLadder hints;
    bool revealed = false;

    bool isLiveScore() const { return (bool) uiState.getProperty ("liveScore", false); }
    void setLiveScore (bool b) { uiState.setProperty ("liveScore", b, nullptr); }
    bool isBlind() const { return (bool) uiState.getProperty ("blind", false); }
    void setBlind (bool b) { uiState.setProperty ("blind", b, nullptr); }
    jpk::lab::ScoreResult judged;
    bool hasJudged = false, judgedStale = false;
    double judgePendingAt = 0.0, lastToolChange = 0.0;

    // A/B: hear the reference balance (the mission's target, or the chosen genre in free practice)
    bool isReference() const { return reference.load(); }
    void setReference (bool b) { reference = b; }

    // Demo transport: starts stopped; when stopped the DAW input passes
    bool isPlaying() const { return playing.load(); }
    void setPlaying (bool p) { if (p && ! playing.load()) restartSource = true; playing = p; }
    int getVariation() const { return variation.load(); }
    void setVariation (int v) { variation = juce::jlimit (0, StemSynth::kNumVariations - 1, v); meterReset = true; }

    // SOURCE / AUTO (flat UI): AUTO = when the DAW starts playing in Lessons, the Demo stops and the source becomes TRACK (DAW tracks)
    bool isAutoSource() const { return autoSrc.load(); }
    void setAutoSource (bool a) { autoSrc = a; uiState.setProperty ("autoSrc", a, nullptr); }
    bool isHostPlaying() const { return hostPlaying.load(); }
    bool isJapanese() const { return (bool) uiState.getProperty ("ja", true); }
    void setJapanese (bool ja) { uiState.setProperty ("ja", ja, nullptr); }
    int getLevel() const { return jpk::lab::clampLevel ((int) uiState.getProperty ("level", 0)); }
    void setLevel (int l) { uiState.setProperty ("level", jpk::lab::clampLevel (l), nullptr); }

private:
    void timerCallback() override;
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void setParamValue (const char* id, float plainVal);
    void publishChallenge (bool resetFaders = true);
    void saveMyMix();
    void restoreMyMix();
    void enterMyMix();
    void updateRefDb();
    int windowBlocks() const;

    static constexpr int N8 = ms60::kTracks;
    double sr = 48000.0;
    DemoBank demo;
    ms60::Challenge challenge;
    std::array<std::atomic<float>, N8> hiddenDb, refDb;
    std::atomic<bool> reference { false }, playing { false }, restartSource { false }, meterReset { false }, demoRunning { false };
    std::atomic<int> variation { 0 };
    std::atomic<bool> autoSrc { true }, hostPlaying { false }, hostWasPlaying { false }, autoSwitchPending { false };
    std::atomic<int> modeA { (int) jpk::lab::Mode::MyMix };
    bool lastDemo = true, lastRun = false;
    int lastSlot = -1;   // message thread only: previous "This track"
    float fade = 0.0f;

    std::array<juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear>, N8> smoothFader, smoothHidden, smoothRef;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> smoothMatch, smoothRefMatch, smoothAB;

    std::array<meter::ChannelProbe, N8> probes;
    std::array<WindowLoudness, N8> win;
    mutable juce::SpinLock probeLock;
    std::array<ChannelMeterReading, N8> latest;

    jpk::lab::Progress progress { uiState, "MSN060" };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BalanceProcessor)
};
