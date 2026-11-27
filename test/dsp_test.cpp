#include <juce_audio_utils/juce_audio_utils.h>
#include <cstdio>
#include <cmath>
#include "PluginProcessor.h"

static void setP (MixBalanceProcessor& p, const char* id, float plain)
{
    if (auto* param = p.apvts.getParameter (id))
        param->setValueNotifyingHost (param->convertTo0to1 (plain));
}

int main()
{
    juce::ScopedJuceInitialiser_GUI gui;
    int fails = 0;
    auto check = [&] (bool ok, const char* msg)
    {
        std::printf ("[%s] %s\n", ok ? "PASS" : "FAIL", msg);
        if (! ok) ++fails;
    };

    // 1. Default bit-exact pass-through test
    {
        MixBalanceProcessor proc;
        proc.setPlayConfigDetails (2, 2, 48000.0, 512);
        proc.prepareToPlay (48000.0, 512);

        juce::AudioBuffer<float> inBuf (2, 512), outBuf (2, 512);
        juce::MidiBuffer midi;
        for (int i = 0; i < 512; ++i)
        {
            const float l = 0.42f * std::sin (2.0f * 3.14159265f * 440.0f * i / 48000.0f);
            const float r = 0.31f * std::cos (2.0f * 3.14159265f * 220.0f * i / 48000.0f);
            inBuf.setSample (0, i, l);  inBuf.setSample (1, i, r);
            outBuf.setSample (0, i, l); outBuf.setSample (1, i, r);
        }
        proc.processBlock (outBuf, midi);

        float maxDiff = 0.0f;
        for (int c = 0; c < 2; ++c)
            for (int i = 0; i < 512; ++i)
                maxDiff = std::max (maxDiff, std::abs (outBuf.getSample (c, i) - inBuf.getSample (c, i)));

        std::printf ("  default maxDiff = %.9f\n", maxDiff);
        check (maxDiff == 0.0f, "Default state is 100% bit-transparent (zero sample difference)");
    }

    // 2. All 9 Genres & All 6 Lessons validation + Console Color click/spike test
    {
        check (mbl::genres().size() == 9, "All 9 genres registered (Flat..IndieRock)");
        check (mbl::lessons().size() == 6, "All 6 lessons registered");

        MixBalanceProcessor proc;
        proc.setPlayConfigDetails (2, 2, 48000.0, 256);
        proc.prepareToPlay (48000.0, 256);

        juce::MidiBuffer midi;
        juce::AudioBuffer<float> buf (2, 256);
        float prev1 = 0.0f, prev2 = 0.0f;
        float maxCurvature = 0.0f;
        long sampleIdx = 0;

        for (int g = 0; g < 9; ++g)
        {
            setP (proc, pid::genre, (float) g);
            setP (proc, pid::consoleCol, (g % 2 == 0) ? 1.0f : 0.0f);
            setP (proc, pid::trim,  (g % 2 == 0) ? +3.0f : -3.0f);
            setP (proc, pid::fader, (float) mbl::genres()[(size_t) g].deltaDb[3]);

            for (int blk = 0; blk < 8; ++blk)
            {
                for (int i = 0; i < 256; ++i, ++sampleIdx)
                {
                    // Low 55 Hz + 440 Hz test wave (catches ADAA small-dx or bias spikes!)
                    const double t = sampleIdx / 48000.0;
                    const float v = (float) (0.45 * std::sin (6.2831853 * 55.0 * t) + 0.15 * std::sin (6.2831853 * 440.0 * t));
                    buf.setSample (0, i, v);
                    buf.setSample (1, i, v);
                }
                proc.processBlock (buf, midi);
                for (int i = 0; i < 256; ++i)
                {
                    const float cur = buf.getSample (0, i);
                    if (sampleIdx > 300)
                        maxCurvature = std::max (maxCurvature, std::abs (cur - 2.0f * prev1 + prev2));
                    prev2 = prev1;
                    prev1 = cur;
                }
            }
        }
        std::printf ("  max 2nd-order click/impulse curvature across all genres/ConsoleColor/gain jumps = %.6f\n", maxCurvature);
        check (maxCurvature < 0.015f && std::isfinite (maxCurvature), "Zero clicks or ADAA spikes during Console Color & Fader transitions");
    }

    // 3. 4-Instance BalanceHub cross-track sync + Solo non-persistence test
    {
        MixBalanceProcessor p0, p1, p2, p3;
        setP (p0, pid::slot, 0); setP (p1, pid::slot, 1); setP (p2, pid::slot, 2); setP (p3, pid::slot, 3);
        p0.prepareToPlay (48000.0, 256); p1.prepareToPlay (48000.0, 256);

        // Adjust Track 2 (Bass) fader remotely from Track 1 (Kick) processor!
        p0.setChannelFaderDb (1, -1.5f);
        for (int k = 0; k < 4; ++k) juce::MessageManager::getInstance()->runDispatchLoopUntil (40);
        const float syncedBassFader = p1.getChannelFaderDb (1);
        std::printf ("  remote synced Bass fader = %.2f dB\n", syncedBassFader);
        check (std::abs (syncedBassFader - (-1.5f)) < 0.05f, "4-Track BalanceHub syncs fader changes across instances");

        // Verify Solo is NOT persisted across state save/load (ui-guideline.md safety rule)
        p0.hub->toggleSolo (0);
        check (! p0.hub->isChannelAudible (1), "Solo mutes non-soloed channels during audition");
        juce::MemoryBlock state;
        p0.getStateInformation (state);
        p0.setStateInformation (state.getData(), (int) state.getSize());
        check (p0.hub->isChannelAudible (1), "Session load resets Solo/Cut to OFF (prevents bounce accidents)");
    }

    // 4. Internal 4-Stem Loudness Match accuracy test
    {
        MixBalanceProcessor proc;
        proc.setPlayConfigDetails (2, 2, 48000.0, 512);
        proc.prepareToPlay (48000.0, 512);
        setP (proc, pid::stemMode, 1.0f);
        setP (proc, pid::stage, 1.0f);
        setP (proc, pid::loudMatch, 1.0f);

        // Compensate default raw offsets with matching Input Trim so Pre-Fader stems are matched at -16 LUFS
        for (int c = 0; c < 4; ++c)
            proc.setChannelTrimDb (c, (float) -proc.getRawChallengeOffsetDb (c));

        auto measureMixLufs = [&] () -> double
        {
            proc.requestMeterReset();
            meter::KWeighting kwL, kwR;
            kwL.prepare (48000.0); kwR.prepare (48000.0);
            juce::AudioBuffer<float> b (2, 512);
            juce::MidiBuffer m;
            double sumE = 0.0;
            int totalSamples = 0;
            // Warm up 20 blocks (smoothing settled), then measure exact 10.0 s 4-bar loop (938 blocks)
            for (int blk = 0; blk < 958; ++blk)
            {
                proc.processBlock (b, m);
                if (blk >= 20)
                {
                    for (int i = 0; i < 512; ++i)
                    {
                        const double yl = kwL.process (b.getSample (0, i));
                        const double yr = kwR.process (b.getSample (1, i));
                        sumE += yl * yl + yr * yr;
                        ++totalSamples;
                    }
                }
            }
            return meter::ldb (sumE / std::max (1, totalSamples));
        };

        // Flat (0, 0, 0, 0)
        for (int c = 0; c < 4; ++c) proc.setChannelFaderDb (c, 0.0f);
        const double lufsFlat = measureMixLufs();

        // J-Pop (0, -1.5, +0.5, +3.0) with Auto Loudness Match ON
        proc.setChannelFaderDb (0, 0.0f);
        proc.setChannelFaderDb (1, -1.5f);
        proc.setChannelFaderDb (2, +0.5f);
        proc.setChannelFaderDb (3, +3.0f);
        const double lufsJpop = measureMixLufs();

        const double diffLu = std::abs (lufsJpop - lufsFlat);
        std::printf ("  Loudness Match: Flat=%.2f LUFS, J-Pop=%.2f LUFS (diff=%.2f LU)\n", lufsFlat, lufsJpop, diffLu);
        check (diffLu < 0.45, "Auto Loudness Match keeps total mix loudness equal across genres");
    }

    // 5. Track Rename, Role Mapping, Strip Reorder & Apply Genre Faders test
    {
        MixBalanceProcessor proc;
        setP (proc, pid::stemMode, 1.0f);
        proc.hub->setTrackName (1, "LEAD SYNTH");
        proc.hub->setTrackRole (1, 3); // Role 3 = Vocal/Lead
        proc.hub->moveStripOrder (0, +1); // Swap col 0 and col 1 -> {1, 0, 2, 3}

        HubSnapshot hs;
        proc.copyDisplayState (hs);
        check (hs.trackNames[1] == "LEAD SYNTH", "Track rename updates BalanceHub name");
        check (hs.stripOrder[0] == 1 && hs.stripOrder[1] == 0, "Strip reorder swaps visual column order");

        // Apply J-Pop (Kick=0.0, Bass=-1.5, Snare=+0.5, Vocal/Lead=+3.0)
        proc.applyGenreFaders (1);
        check (std::abs (proc.getChannelFaderDb (1) - 3.0f) < 0.05f, "Apply Genre Faders follows reassigned track role (+3.0 dB for Lead Synth)");
    }

    // 6. All 5 StemSynth Variations produce finite audio & switch cleanly
    {
        MixBalanceProcessor proc;
        proc.setPlayConfigDetails (2, 2, 48000.0, 512);
        proc.prepareToPlay (48000.0, 512);
        setP (proc, pid::stemMode, 1.0f);
        juce::AudioBuffer<float> buf (2, 512);
        juce::MidiBuffer midi;
        bool allOk = true;
        for (int v = 0; v < StemSynth::kNumVariations; ++v)
        {
            setP (proc, pid::stemVar, (float) v);
            proc.processBlock (buf, midi);
            const float mag = buf.getMagnitude (0, 512);
            if (! std::isfinite (mag) || mag < 1e-4f) allOk = false;
        }
        check (allOk, "All 5 StemSynth variations render finite musical audio");
    }

    std::printf ("\nResult: %d failure(s)\n", fails);
    return fails == 0 ? 0 : 1;
}
