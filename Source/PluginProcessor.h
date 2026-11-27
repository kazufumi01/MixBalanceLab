#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "MeterDSP.h"
#include "ConsoleDSP.h"
#include "StemSynth.h"
#include "BalanceHub.h"
#include "PresetsAndLessons.h"

namespace pid
{
static const char* slot        = "slot";        // 0..3: Kick, Bass, Snare, Vocal (DAW 4-Track mode)
static const char* trim        = "trim";        // Own slot Input Gain (-24..+24 dB, default 0.0)
static const char* fader       = "fader";       // Own slot Main Fader (-48..+10 dB, default 0.0)
static const char* stemMode    = "stemMode";    // false = DAW 4-Track (default), true = Internal 4-Stem
static const char* stemTrim0   = "stemTrim0";
static const char* stemTrim1   = "stemTrim1";
static const char* stemTrim2   = "stemTrim2";
static const char* stemTrim3   = "stemTrim3";
static const char* stemFader0  = "stemFader0";
static const char* stemFader1  = "stemFader1";
static const char* stemFader2  = "stemFader2";
static const char* stemFader3  = "stemFader3";
static const char* metric      = "metric";      // 0:LUFS-M, 1:VU, 2:RMS, 3:Peak
static const char* genre       = "genre";       // 0..8 (Flat..IndieRock)
static const char* stage       = "stage";       // 0: Step 1 (Input Trim), 1: Step 2 (Main Fader)
static const char* tolerance   = "tolerance";   // 0: +-1.5, 1: +-0.8, 2: +-0.3 dB
static const char* consoleSkin = "consoleSkin"; // 0:Auto, 1:Lab, 2:4K, 3:73, 4:US
static const char* consoleCol  = "consoleCol";  // false (default = bit-transparent), true = Console Color ON
static const char* loudMatch   = "loudMatch";   // Auto Loudness Match ON/OFF
static const char* vuRef       = "vuRef";       // 0:-18, 1:-14, 2:-20 dBFS
static const char* stemVar     = "stemVar";     // 0..4: Internal 4-Stem pattern/timbre variation
}

inline const char* stemTrimId (int ch)
{
    static const char* ids[4] = { pid::stemTrim0, pid::stemTrim1, pid::stemTrim2, pid::stemTrim3 };
    return ids[juce::jlimit (0, 3, ch)];
}

inline const char* stemFaderId (int ch)
{
    static const char* ids[4] = { pid::stemFader0, pid::stemFader1, pid::stemFader2, pid::stemFader3 };
    return ids[juce::jlimit (0, 3, ch)];
}

inline double vuRefDbFromChoice (int c)
{
    static const double v[3] = { -18.0, -14.0, -20.0 };
    return v[juce::jlimit (0, 2, c)];
}

class MixBalanceProcessor : public juce::AudioProcessor, private juce::Timer
{
public:
    MixBalanceProcessor();
    ~MixBalanceProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Mix Balance Lab"; }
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

    // Unified getters/setters that transparently handle both Internal 4-Stem mode and DAW 4-Track mode
    bool isInternalStemMode() const { return apvts.getRawParameterValue (pid::stemMode)->load() > 0.5f; }
    int ownSlot() const { return juce::jlimit (0, 3, (int) apvts.getRawParameterValue (pid::slot)->load()); }

    float getChannelTrimDb (int ch) const;
    float getChannelFaderDb (int ch) const;
    void setChannelTrimDb (int ch, float db);
    void setChannelFaderDb (int ch, float db);
    void beginChannelGesture (int ch, bool isFader);
    void endChannelGesture (int ch, bool isFader);

    void resetAllFadersToZero();
    void applyGenreFaders (int genreIdx);
    void randomizeInputChallenge();
    void requestMeterReset() { audioResetRequested = true; }

    void saveCurrentToSnapshot (int snapIdx);
    void recallSnapshotSlot (int snapIdx);

    void copyDisplayState (HubSnapshot& out) const;
    double getRawChallengeOffsetDb (int ch) const { return stemRawOffsetDb[(size_t) juce::jlimit (0, 3, ch)].load(); }

    juce::AudioProcessorValueTreeState apvts;
    juce::ValueTree uiState { "UI" };
    juce::SharedResourcePointer<BalanceHub> hub;

private:
    void timerCallback() override;
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void setParamValue (const char* id, float plainVal);

    double sr = 48000.0;
    StemSynth stemSynth;
    bool lastStemMode = false;

    // Raw uncalibrated recording offsets for Internal 4-Stem drill (so 0 dB Trim needs real leveling!)
    std::array<std::atomic<float>, 4> stemRawOffsetDb;
    juce::Random challengeRng;

    // Per-channel smoothed gains (used in Internal 4-Stem mode; index 0 used for DAW single-channel mode)
    std::array<juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear>, 4> smoothTrim, smoothFader;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> smoothLoudMatch;

    // Console Color per channel
    std::array<console_dsp::ConsoleChannelColor, 4> consoleColorDsp;

    // Pre-Fader & Post-Fader Meter Probes (4 channels for Internal 4-Stem; index 0 for DAW mode)
    std::array<meter::ChannelProbe, 4> preProbes, postProbes;
    mutable juce::SpinLock probeLock;
    std::array<ChannelMeterReading, 4> latestStemPre, latestStemPost;
    ChannelMeterReading latestDawPre, latestDawPost;

    std::atomic<bool> audioResetRequested { false };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MixBalanceProcessor)
};
