// MSN060: for every fader mission and several problems, check that the start position fails and that moving the
// faders by (target − measured) passes. Check stopped / 0 dB pass-through. Then render screens to PNG.
#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"
#include "PluginEditor.h"

static void run (BalanceProcessor& p, double sec, float in = 0.0f)
{
    juce::AudioBuffer<float> buf (2, 512); juce::MidiBuffer midi;
    for (int b = 0; b < (int) (sec * 48000 / 512); ++b)
    {
        for (int i = 0; i < 512; ++i) { buf.setSample (0, i, in); buf.setSample (1, i, in); }
        p.processBlock (buf, midi);
    }
    p.pumpForSnapshot();
}

static void answer (BalanceProcessor& p)
{
    bool ok = false;
    const auto d = p.measuredDelta (&ok);
    const auto t = p.targetDelta();
    const auto roles = p.getRoles();
    const int ref = BalanceProcessor::refTrack (roles);
    for (int c = 0; c < ms60::kTracks; ++c)
    {
        if (c == ref || roles[(size_t) c] == ms60::ROff || ! std::isfinite (d[(size_t) c])) continue;
        const int g = ms60::roleGroup (roles[(size_t) c]);
        if (g < 0 || ! (ms60::missionAt (p.getChallenge().mission).scoreMask & (1 << g))) continue;
        p.setChannelFaderDb (c, std::round ((p.getChannelFaderDb (c) + t[(size_t) c] - d[(size_t) c]) * 10.0f) * 0.1f);
    }
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    const juce::File dir (juce::File::getCurrentWorkingDirectory().getChildFile (argc > 1 ? argv[1] : "shots"));
    dir.createDirectory();
    auto& prefs = ZoomPrefs::file();
    const auto savedPassed = prefs.getValue ("MSN060.passed"), savedHints = prefs.getValue ("MSN060.hints");
    BalanceProcessor p;
    p.setPlayConfigDetails (2, 2, 48000.0, 512);
    p.prepareToPlay (48000.0, 512);
    auto set = [&] (const juce::String& id, float v) { auto* q = p.apvts.getParameter (id); q->setValueNotifyingHost (q->convertTo0to1 (v)); };
    set (pid::source, 1);
    p.setMode (jpk::lab::Mode::Lessons);   // the lesson checks below run in Lessons
    p.setLevel (2);
    p.setPlaying (true);
    int fails = 0;
    for (int mi = 0; mi < ms60::numMissions(); ++mi)
    {
        const auto& m = ms60::missionAt (mi);
        if (m.kind != ms60::Kind::Fader) continue;
        p.setMission (mi);
        for (int k = 0; k < 3; ++k)
        {
            p.newChallenge();
            run (p, 7.0);
            const auto before = p.currentScore();
            answer (p);
            run (p, 7.0);
            const auto after = p.currentScore();
            const bool ok = before.valid && after.valid && after.passed && ! before.passed;
            if (! ok) ++fails;
            const auto& c = p.getChallenge();
            std::printf ("%s %-4s %-10s var %d hidden %+4.1f/%+4.1f/%+4.1f/%+4.1f  start: pass=%d %5.1f | answer: pass=%d %5.1f  errs",
                         ok ? "OK" : "NG", m.code, ms60::genres()[(size_t) c.genre].name, c.variation, c.hidden[1], c.hidden[2], c.hidden[3], c.hidden[5],
                         (int) before.passed, before.score, (int) after.passed, after.score);
            for (const auto& it : after.items) std::printf (" %+5.2f", it.error());
            std::printf ("  tol %.2f\n", p.tolerance());
        }
    }
    {   // stopped Demo and a DAW instance at 0 dB pass the input untouched
        BalanceProcessor q; q.setPlayConfigDetails (2, 2, 48000.0, 512); q.prepareToPlay (48000.0, 512);
        juce::AudioBuffer<float> buf (2, 512); juce::MidiBuffer midi;
        auto fill = [&] { for (int i = 0; i < 512; ++i) { buf.setSample (0, i, 0.25f); buf.setSample (1, i, -0.25f); } };
        fill(); q.processBlock (buf, midi);
        bool same = std::abs (buf.getSample (0, 300) - 0.25f) < 1e-9f && std::abs (buf.getSample (1, 300) + 0.25f) < 1e-9f;
        std::printf ("%s stopped Demo passes the input\n", same ? "OK" : "NG"); if (! same) ++fails;
        auto* s = q.apvts.getParameter (pid::source); s->setValueNotifyingHost (s->convertTo0to1 (0.0f));
        auto* lm = q.apvts.getParameter (pid::loudMatch); lm->setValueNotifyingHost (0.0f);
        for (int b = 0; b < 4; ++b) { fill(); q.processBlock (buf, midi); }
        same = buf.getSample (0, 300) == 0.25f && buf.getSample (1, 300) == -0.25f;
        std::printf ("%s DAW track at 0 dB is bit-exact\n", same ? "OK" : "NG"); if (! same) ++fails;
    }
    {   // Kick meter repro: Demo selected but stopped, a kick-like input must still be metered on its own slot
        BalanceProcessor q; q.setPlayConfigDetails (2, 2, 48000.0, 512); q.prepareToPlay (48000.0, 512);
        juce::AudioBuffer<float> buf (2, 512); juce::MidiBuffer midi;
        for (int b = 0; b < 400; ++b)
        {
            for (int i = 0; i < 512; ++i) { const float v = 0.4f * std::sin (6.2831853f * 60.0f * (float) (b * 512 + i) / 48000.0f); buf.setSample (0, i, v); buf.setSample (1, i, v); }
            q.processBlock (buf, midi);
        }
        q.pumpForSnapshot();
        HubSnapshot hs; q.copyDisplayState (hs);
        const double l = hs.post[(size_t) q.ownSlot()].lufsM;
        const bool ok = l > -40.0;
        std::printf ("%s Kick meter with the Demo stopped: own slot %d reads %.1f LUFS-M\n", ok ? "OK" : "NG", q.ownSlot(), l); if (! ok) ++fails;
    }
    {   // Drum Loop role: reference becomes the loop; answer passes with Kick replaced by a loop
        p.setMission (1); p.newChallenge();
        p.setRole (0, ms60::RLoop);   // track 0 (Kick) becomes the Drum Loop
        p.setRole (2, ms60::ROff); p.setRole (3, ms60::ROff);
        run (p, 7.0);
        const bool refOk = BalanceProcessor::refTrack (p.getRoles()) == 0 && p.isDrumLoop();
        std::printf ("%s Drum Loop becomes the reference\n", refOk ? "OK" : "NG"); if (! refOk) ++fails;
        p.resetLayout();
    }
    {   // A/B: the reference plays the target balance, loudness matched (same integrated level within 1.5 dB)
        p.setMission (1); run (p, 6.0);
        auto level = [&] (bool ref)
        {
            p.setReference (ref); run (p, 0.2);
            juce::AudioBuffer<float> buf (2, 512); juce::MidiBuffer midi; double e = 0; int n = 0;
            for (int b = 0; b < 500; ++b) { buf.clear(); p.processBlock (buf, midi); for (int i = 0; i < 512; ++i) { e += buf.getSample (0, i) * buf.getSample (0, i); ++n; } }
            return 10.0 * std::log10 (e / n);
        };
        const double a = level (true), b = level (false);
        const bool ok = std::abs (a - b) < 1.5;
        std::printf ("%s A/B loudness: reference %.2f dB, yours %.2f dB\n", ok ? "OK" : "NG", a, b); if (! ok) ++fails;
        p.setReference (false);
    }
    std::function<void()> pre;
    auto shot = [&] (int mi, int hintsOpen, bool reveal, int level, const juce::String& name)
    {
        p.setLevel (level); p.setMission (mi);
        run (p, 6.0);
        if (pre) { pre(); pre = nullptr; }
        for (int i = 0; i < hintsOpen; ++i) p.hints.openNext();
        p.revealed = reveal;
        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
        ed->setSize (BalanceView::kW, BalanceView::kH);
        juce::Image img;
        for (int k = 0; k < 3; ++k) { run (p, 0.2); if (auto* pe = dynamic_cast<BalanceEditor*> (ed.get())) pe->getView().tickForSnapshot(); img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f); }
        juce::File f = dir.getChildFile (name + ".png"); f.deleteFile();
        juce::FileOutputStream os (f); juce::PNGImageFormat png; png.writeImageToStream (img, os);
    };
    shot (0, 2, false, 0, "m11_start_hints");
    pre = [&] { answer (p); run (p, 7.0); p.judged = p.currentScore(); p.hasJudged = true; };
    shot (1, 0, false, 0, "m21_judged");
    shot (2, 0, false, 1, "m22_addBC");
    shot (6, 0, false, 1, "m31_hidden");
    pre = [&] { p.setLiveScore (true); p.setReference (true); };
    shot (7, 0, true, 0, "m32_reveal_live");
    p.setLiveScore (false); p.setReference (false);
    pre = [&] { p.setBlind (true); };
    shot (9, 0, false, 2, "m41_blind");
    p.setBlind (false);
    p.setMode (jpk::lab::Mode::MyMix);
    p.applyGenreFaders (1);
    run (p, 6.0, 0.3f);
    {
        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
        ed->setSize (BalanceView::kW, BalanceView::kH);
        juce::Image img;
        for (int k = 0; k < 3; ++k) { run (p, 0.2, 0.3f); if (auto* pe = dynamic_cast<BalanceEditor*> (ed.get())) pe->getView().tickForSnapshot(); img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f); }
        juce::File f2 = dir.getChildFile ("mymix.png"); f2.deleteFile();
        juce::FileOutputStream os (f2); juce::PNGImageFormat png; png.writeImageToStream (img, os);
    }
    {   // ---------------- My Mix ----------------
        int mf = 0;
        auto check = [&] (bool ok, const char* what) { std::printf ("  my mix: %-58s %s\n", what, ok ? "OK" : "NG"); if (! ok) ++mf; };
        auto mk = [] (BalanceProcessor& q) { q.setPlayConfigDetails (2, 2, 48000.0, 512); q.prepareToPlay (48000.0, 512); };
        auto setp = [] (BalanceProcessor& q, const char* id, float v) { auto* x = q.apvts.getParameter (id); x->setValueNotifyingHost (x->convertTo0to1 (v)); };
        p.resetLayout(); p.setMode (jpk::lab::Mode::Lessons); p.setMode (jpk::lab::Mode::MyMix);
        BalanceProcessor q; mk (q);
        check (q.isMyMix() && ! q.isDemo() && q.apvts.getRawParameterValue (pid::source)->load() < 0.5f, "new instance starts in My Mix on the DAW audio");
        juce::AudioBuffer<float> buf (2, 512); juce::MidiBuffer midi;
        auto fill = [&] (float a) { for (int i = 0; i < 512; ++i) { buf.setSample (0, i, a); buf.setSample (1, i, -a); } };
        bool same = true;
        for (int b = 0; b < 6; ++b) { fill (0.25f); q.processBlock (buf, midi); }
        same = buf.getSample (0, 300) == 0.25f && buf.getSample (1, 300) == -0.25f;
        check (same, "0 dB, Loudness Match on: bit-exact passthrough");
        q.setChannelFaderDb (q.ownSlot(), 6.0f);   // through the hub, as the other windows do
        for (int b = 0; b < 20; ++b) { fill (0.1f); q.processBlock (buf, midi); }
        check (std::abs (buf.getSample (0, 300) - 0.1f * std::pow (10.0f, 6.0f / 20.0f)) < 0.002f, "fader +6 dB acts on the input");
        // guide
        { auto gd = q.guideItems(); check (! gd.empty(), "guide present"); }
        for (int b = 0; b < 400; ++b) { for (int i = 0; i < 512; ++i) { const float v = 0.5f * std::sin (6.2831853f * 220.0f * (float) (b * 512 + i) / 48000.0f); buf.setSample (0, i, v); buf.setSample (1, i, v); } q.processBlock (buf, midi); }
        q.pumpForSnapshot();
        bool peakRed = false; for (auto& it : q.guideItems()) if (juce::String::fromUTF8 (it.name.ja) == "このトラックのピーク" && it.lamp == jpk::lab::Lamp::Red) peakRed = true;
        check (peakRed, "hot track (+6 dB fader on a 0.5 sine) -> peak lamp red");
        // Lessons borrows faders and roles, My Mix gives them back
        q.setRole (0, ms60::RSnare);
        q.setMode (jpk::lab::Mode::Lessons);
        check (! q.isMyMix() && q.isDemo() && q.getMission() < ms60::numLessons(), "Lessons: Demo and a judged mission");
        check (q.getRoles()[0] != ms60::RSnare, "Lessons resets the roles");
        q.setMode (jpk::lab::Mode::MyMix);
        check (std::abs (q.apvts.getRawParameterValue (pid::fader)->load() - 6.0f) < 0.05f && q.getRoles()[0] == ms60::RSnare && q.getMission() == ms60::freeMission(), "back to My Mix restores fader and roles");
        // saved in Lessons -> reopens in My Mix with your values
        q.setMode (jpk::lab::Mode::Lessons);
        juce::MemoryBlock mb; q.getStateInformation (mb);
        BalanceProcessor q2; mk (q2); q2.setStateInformation (mb.getData(), (int) mb.getSize());
        check (q2.isMyMix() && std::abs (q2.apvts.getRawParameterValue (pid::fader)->load() - 6.0f) < 0.05f, "saved in Lessons -> reopens in My Mix with your fader");
        q.setMode (jpk::lab::Mode::MyMix);
        p.resetLayout();
        std::printf ("my mix checks: fails=%d\n", mf);
        fails += mf;
    }
    prefs.setValue ("MSN060.passed", savedPassed); prefs.setValue ("MSN060.hints", savedHints);
    if (savedPassed.isEmpty()) prefs.removeValue ("MSN060.passed");
    if (savedHints.isEmpty()) prefs.removeValue ("MSN060.hints");
    prefs.saveIfNeeded();
    std::printf ("fails=%d\n", fails);
    return fails == 0 ? 0 : 1;
}
