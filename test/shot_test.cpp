#include <juce_audio_utils/juce_audio_utils.h>
#include <cstdio>
#include "PluginProcessor.h"
#include "PluginEditor.h"

static void setP (MixBalanceProcessor& p, const char* id, float plain)
{
    if (auto* param = p.apvts.getParameter (id))
        param->setValueNotifyingHost (param->convertTo0to1 (plain));
}

static void renderScenario (const char* outPath, int viewMode, int genreIdx, bool colorOn, bool drawerOpen)
{
    MixBalanceProcessor proc;
    proc.setPlayConfigDetails (2, 2, 48000.0, 512);
    proc.prepareToPlay (48000.0, 512);

    setP (proc, pid::stemMode, 1.0f);
    setP (proc, pid::genre, (float) genreIdx);
    setP (proc, pid::stage, genreIdx == 0 ? 0.0f : 1.0f);
    setP (proc, pid::consoleCol, colorOn ? 1.0f : 0.0f);

    // Match Input Gain to raw stem offsets (Step 1 completed!)
    for (int c = 0; c < 4; ++c)
        proc.setChannelTrimDb (c, (float) -proc.getRawChallengeOffsetDb (c));

    // Set Main Faders to the genre's target deltas (with tiny +-0.1 dB realistic touch)
    const auto& G = mbl::genres()[(size_t) genreIdx];
    const float tweak[4] = { 0.0f, -0.1f, +0.1f, -0.1f };
    for (int c = 0; c < 4; ++c)
        proc.setChannelFaderDb (c, genreIdx == 0 ? 0.0f : (float) G.deltaDb[(size_t) c] + tweak[c]);

    proc.saveCurrentToSnapshot (1); // Save into Slot B for realistic display

    proc.uiState.setProperty ("lang", "ja", nullptr);
    proc.uiState.setProperty ("viewMode", viewMode, nullptr);
    proc.uiState.setProperty ("drawerOpen", drawerOpen, nullptr);
    proc.uiState.setProperty ("lesson", genreIdx == 2 ? 3 : (genreIdx == 3 ? 4 : 5), nullptr);
    proc.uiState.setProperty ("zoom", 1.0f, nullptr);

    // Feed 3.0 seconds of Internal 4-Stem audio so 2.5s phrase LUFS, VU, RMS, and Peak settle naturally
    juce::AudioBuffer<float> buf (2, 512);
    juce::MidiBuffer midi;
    for (int k = 0; k < 285; ++k)
        proc.processBlock (buf, midi);

    std::unique_ptr<MixBalanceEditor> ed (static_cast<MixBalanceEditor*> (proc.createEditor()));
    for (int k = 0; k < 18; ++k)
    {
        for (int b = 0; b < 4; ++b) proc.processBlock (buf, midi);
        juce::MessageManager::getInstance()->runDispatchLoopUntil (35);
    }
    ed->getView().triggerJudgeInstantForTest();
    ed->getView().repaint();
    juce::MessageManager::getInstance()->runDispatchLoopUntil (35);

    auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 2.0f);
    juce::File outFile (outPath);
    outFile.deleteFile();
    juce::FileOutputStream os (outFile);
    juce::PNGImageFormat().writeImageToStream (img, os);
    std::printf ("Wrote %s (%dx%d)\n", outPath, img.getWidth(), img.getHeight());
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    const juce::String dir = argc > 1 ? juce::String (argv[1]) : "/tmp";

    // 1. 4K Solid-State + Gate Bridge + K-Pop + Drawer Open
    renderScenario ((dir + "/impl_1_4k_kpop_open.png").toRawUTF8(), 0, 2, true, true);
    // 2. 73 Class-A + Anchor Delta Bridge + R&B + Drawer Open
    renderScenario ((dir + "/impl_2_73_rnb_open.png").toRawUTF8(), 1, 3, true, true);
    // 3. US Discrete Wood + Crest Matrix + Indie Rock + Drawer Closed (Compact 720x740 console ratio!)
    renderScenario ((dir + "/impl_3_us_indierock_closed.png").toRawUTF8(), 2, 8, true, false);

    return 0;
}
