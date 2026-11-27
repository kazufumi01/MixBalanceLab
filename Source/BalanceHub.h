#pragma once
#include <juce_core/juce_core.h>
#include <array>
#include <atomic>
#include <cmath>
#include <algorithm>

// =============================================================================
//  Shared 4-Track Hub across all MixBalanceLab instances in the same DAW process
//  NOTE per ui-guideline.md:
//    Solo / Cut states live ONLY in transient runtime hub state and are NEVER
//    serialized to plugin session state, preventing accidental muted bounces!
// =============================================================================
struct ChannelMeterReading
{
    double peakDb = -200.0, tpDb = -200.0, rmsDb = -200.0, vuDb = -200.0, lufsM = -200.0, energyK = 0.0;
};

struct SnapshotSlot
{
    bool occupied = false;
    int genreIdx = 0;
    std::array<float, 4> faderDb { 0.0f, 0.0f, 0.0f, 0.0f };
    juce::String label;
};

struct HubSnapshot
{
    std::array<ChannelMeterReading, 4> pre;
    std::array<ChannelMeterReading, 4> post;
    std::array<float, 4> trimDb  { 0.0f, 0.0f, 0.0f, 0.0f };
    std::array<float, 4> faderDb { 0.0f, 0.0f, 0.0f, 0.0f };
    std::array<bool, 4> solo     { false, false, false, false };
    std::array<bool, 4> cut      { false, false, false, false };
    std::array<bool, 4> slotOnline { false, false, false, false };
    std::array<juce::String, 4> trackNames { "KICK", "BASS", "SNARE", "VOCAL" };
    std::array<int, 4> trackRoles { 0, 1, 2, 3 };
    std::array<int, 4> stripOrder { 0, 1, 2, 3 };
    std::array<SnapshotSlot, 3> snaps;
    int activeSnap = -1;
};

class BalanceHub
{
public:
    BalanceHub()
    {
        // Pre-populate Snapshot A with Flat (0.0 dB) so A/B comparison works immediately!
        snaps[0].occupied = true;
        snaps[0].genreIdx = 0;
        snaps[0].faderDb = { 0.0f, 0.0f, 0.0f, 0.0f };
        snaps[0].label = "A:Flat";
        snaps[1].label = "B:Empty";
        snaps[2].label = "C:Empty";
    }

    int claimInitialSlot (void* owner)
    {
        const juce::SpinLock::ScopedLockType l (lock);
        for (int i = 0; i < 4; ++i)
        {
            if (owners[(size_t) i] == nullptr)
            {
                owners[(size_t) i] = owner;
                lastBeatMs[(size_t) i] = juce::Time::getMillisecondCounter();
                return i;
            }
        }
        return 0;
    }

    void releaseOwner (void* owner)
    {
        const juce::SpinLock::ScopedLockType l (lock);
        for (int i = 0; i < 4; ++i)
            if (owners[(size_t) i] == owner)
                owners[(size_t) i] = nullptr;
    }

    // Called from each DAW instance's 30 Hz timer to publish its own slot's meters & params
    void publishSlot (int slot, void* owner, float trim, float fader,
                      const ChannelMeterReading& preM, const ChannelMeterReading& postM)
    {
        if (slot < 0 || slot >= 4) return;
        const juce::SpinLock::ScopedLockType l (lock);
        owners[(size_t) slot] = owner;
        lastBeatMs[(size_t) slot] = juce::Time::getMillisecondCounter();
        pre[(size_t) slot] = preM;
        post[(size_t) slot] = postM;
        if (! hasPendingTrim[(size_t) slot])  trimDb[(size_t) slot]  = trim;
        if (! hasPendingFader[(size_t) slot]) faderDb[(size_t) slot] = fader;
    }

    // Remote UI edit of any channel's Trim or Fader from any instance window
    void setRemoteTrim (int slot, float db)
    {
        if (slot < 0 || slot >= 4) return;
        const juce::SpinLock::ScopedLockType l (lock);
        trimDb[(size_t) slot] = db;
        pendingTrim[(size_t) slot] = db;
        hasPendingTrim[(size_t) slot] = true;
    }

    void setRemoteFader (int slot, float db)
    {
        if (slot < 0 || slot >= 4) return;
        const juce::SpinLock::ScopedLockType l (lock);
        faderDb[(size_t) slot] = db;
        pendingFader[(size_t) slot] = db;
        hasPendingFader[(size_t) slot] = true;
        activeSnap = -1;
    }

    bool consumePendingForSlot (int slot, float& outTrim, bool& gotTrim, float& outFader, bool& gotFader)
    {
        gotTrim = gotFader = false;
        if (slot < 0 || slot >= 4) return false;
        const juce::SpinLock::ScopedLockType l (lock);
        if (hasPendingTrim[(size_t) slot])
        {
            outTrim = pendingTrim[(size_t) slot];
            hasPendingTrim[(size_t) slot] = false;
            gotTrim = true;
        }
        if (hasPendingFader[(size_t) slot])
        {
            outFader = pendingFader[(size_t) slot];
            hasPendingFader[(size_t) slot] = false;
            gotFader = true;
        }
        return gotTrim || gotFader;
    }

    void toggleSolo (int slot)
    {
        if (slot < 0 || slot >= 4) return;
        const juce::SpinLock::ScopedLockType l (lock);
        solo[(size_t) slot] = ! solo[(size_t) slot];
    }

    void toggleCut (int slot)
    {
        if (slot < 0 || slot >= 4) return;
        const juce::SpinLock::ScopedLockType l (lock);
        cut[(size_t) slot] = ! cut[(size_t) slot];
    }

    void clearSoloAndCut()
    {
        const juce::SpinLock::ScopedLockType l (lock);
        solo.fill (false);
        cut.fill (false);
    }

    bool isChannelAudible (int slot) const
    {
        if (slot < 0 || slot >= 4) return true;
        const juce::SpinLock::ScopedLockType l (lock);
        if (cut[(size_t) slot]) return false;
        const bool anySolo = solo[0] || solo[1] || solo[2] || solo[3];
        return ! anySolo || solo[(size_t) slot];
    }

    // Loudness Match gain offset (in dB) so total 4-track loudness matches Flat (all faders 0 dB)
    float computeLoudnessMatchDb (const std::array<float, 4>& faders) const
    {
        const juce::SpinLock::ScopedLockType l (lock);
        double sumBase = 0.0, sumScaled = 0.0;
        for (int i = 0; i < 4; ++i)
        {
            const double e = pre[(size_t) i].energyK > 1e-12 ? pre[(size_t) i].energyK : 1.0;
            const double lin2 = std::pow (10.0, (double) faders[(size_t) i] / 10.0);
            sumBase += e;
            sumScaled += e * lin2;
        }
        if (sumBase <= 0.0 || sumScaled <= 0.0) return 0.0f;
        const double compDb = -10.0 * std::log10 (sumScaled / sumBase);
        return (float) std::max (-9.0, std::min (9.0, compDb));
    }

    float currentDawLoudnessMatchDb() const
    {
        std::array<float, 4> f;
        {
            const juce::SpinLock::ScopedLockType l (lock);
            f = faderDb;
        }
        return computeLoudnessMatchDb (f);
    }

    void saveSnapshot (int idx, int genreIdx, const juce::String& shortGenreName, const std::array<float, 4>& currentFaders)
    {
        if (idx < 0 || idx >= 3) return;
        const juce::SpinLock::ScopedLockType l (lock);
        static const char* letters[3] = { "A:", "B:", "C:" };
        snaps[(size_t) idx].occupied = true;
        snaps[(size_t) idx].genreIdx = genreIdx;
        snaps[(size_t) idx].faderDb = currentFaders;
        snaps[(size_t) idx].label = juce::String (letters[idx]) + shortGenreName;
        activeSnap = idx;
    }

    bool recallSnapshot (int idx, std::array<float, 4>& outFaders, int& outGenreIdx)
    {
        if (idx < 0 || idx >= 3) return false;
        const juce::SpinLock::ScopedLockType l (lock);
        if (! snaps[(size_t) idx].occupied) return false;
        outFaders = snaps[(size_t) idx].faderDb;
        outGenreIdx = snaps[(size_t) idx].genreIdx;
        for (int c = 0; c < 4; ++c)
        {
            faderDb[(size_t) c] = outFaders[(size_t) c];
            pendingFader[(size_t) c] = outFaders[(size_t) c];
            hasPendingFader[(size_t) c] = true;
        }
        activeSnap = idx;
        return true;
    }

    void setTrackName (int slot, const juce::String& name)
    {
        if (slot < 0 || slot >= 4) return;
        const juce::SpinLock::ScopedLockType l (lock);
        const auto trimmed = name.trim();
        if (trimmed.isNotEmpty())
            trackNames[(size_t) slot] = trimmed.substring (0, 12);
    }

    void setTrackRole (int slot, int role)
    {
        if (slot < 0 || slot >= 4) return;
        const juce::SpinLock::ScopedLockType l (lock);
        trackRoles[(size_t) slot] = juce::jlimit (0, 3, role);
    }

    void moveStripOrder (int visualCol, int delta)
    {
        const int target = visualCol + delta;
        if (visualCol < 0 || visualCol >= 4 || target < 0 || target >= 4) return;
        const juce::SpinLock::ScopedLockType l (lock);
        std::swap (stripOrder[(size_t) visualCol], stripOrder[(size_t) target]);
    }

    void copyHubSnapshot (HubSnapshot& dst) const
    {
        const juce::uint32 now = juce::Time::getMillisecondCounter();
        const juce::SpinLock::ScopedLockType l (lock);
        dst.pre = pre;
        dst.post = post;
        dst.trimDb = trimDb;
        dst.faderDb = faderDb;
        dst.solo = solo;
        dst.cut = cut;
        dst.trackNames = trackNames;
        dst.trackRoles = trackRoles;
        dst.stripOrder = stripOrder;
        dst.snaps = snaps;
        dst.activeSnap = activeSnap;
        for (int i = 0; i < 4; ++i)
            dst.slotOnline[(size_t) i] = (owners[(size_t) i] != nullptr) && ((now - lastBeatMs[(size_t) i]) < 1500);
    }

private:
    mutable juce::SpinLock lock;
    std::array<void*, 4> owners { nullptr, nullptr, nullptr, nullptr };
    std::array<juce::uint32, 4> lastBeatMs { 0, 0, 0, 0 };
    std::array<ChannelMeterReading, 4> pre, post;
    std::array<float, 4> trimDb  { 0.0f, 0.0f, 0.0f, 0.0f };
    std::array<float, 4> faderDb { 0.0f, 0.0f, 0.0f, 0.0f };
    std::array<float, 4> pendingTrim  { 0.0f, 0.0f, 0.0f, 0.0f };
    std::array<float, 4> pendingFader { 0.0f, 0.0f, 0.0f, 0.0f };
    std::array<bool, 4> hasPendingTrim  { false, false, false, false };
    std::array<bool, 4> hasPendingFader { false, false, false, false };
    std::array<bool, 4> solo { false, false, false, false };
    std::array<bool, 4> cut  { false, false, false, false };
    std::array<juce::String, 4> trackNames { "KICK", "BASS", "SNARE", "VOCAL" };
    std::array<int, 4> trackRoles { 0, 1, 2, 3 };
    std::array<int, 4> stripOrder { 0, 1, 2, 3 };
    std::array<SnapshotSlot, 3> snaps;
    int activeSnap = 0;
};
