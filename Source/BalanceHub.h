#pragma once
#include <juce_core/juce_core.h>
#include <array>
#include <atomic>
#include <cmath>
#include <algorithm>
#include "Roles.h"

// =============================================================================
//  Shared 8-track hub across all MSN060 instances in the same DAW process.
//  Track ids 0..7 are fixed (one instance per track id). Roles (Kick, Snare, … Off) and the display order are shared,
//  so any window can reassign and move tracks.
//  Solo / Cut live ONLY in transient runtime state and are NEVER saved in the session (no muted bounces).
// =============================================================================
using ms60::kTracks;

struct ChannelMeterReading
{
    double peakDb = -200.0, tpDb = -200.0, rmsDb = -200.0, vuDb = -200.0, lufsM = -200.0, energyK = 0.0;
    double lufsW = -200.0;   // loudness over the scoring window (one Demo loop / 3 s), post-fader
    bool validW = false;     // the window is full
};

struct SnapshotSlot
{
    bool occupied = false;
    int genreIdx = 0;
    std::array<float, kTracks> faderDb {};
    juce::String label;
};

struct HubSnapshot
{
    std::array<ChannelMeterReading, kTracks> pre, post;
    std::array<float, kTracks> faderDb {};
    std::array<bool, kTracks> solo {}, cut {}, slotOnline {};
    std::array<int, kTracks> roles = ms60::defaultRoles();
    std::array<int, kTracks> order = ms60::defaultOrder();   // display position -> track id
    std::array<SnapshotSlot, 3> snaps;
    int activeSnap = -1;
};

class BalanceHub
{
public:
    BalanceHub()
    {
        snaps[0].occupied = true;   // Snapshot A starts as Flat so A/B works at once
        snaps[0].genreIdx = 0;
        snaps[0].label = "A:Flat";
        snaps[1].label = "B:Empty";
        snaps[2].label = "C:Empty";
    }

    int claimInitialSlot (void* owner)
    {
        const juce::SpinLock::ScopedLockType l (lock);
        for (int i = 0; i < kTracks; ++i)
            if (owners[(size_t) i] == nullptr)
            {
                owners[(size_t) i] = owner;
                lastBeatMs[(size_t) i] = juce::Time::getMillisecondCounter();
                return i;
            }
        return 0;
    }

    void releaseOwner (void* owner)
    {
        const juce::SpinLock::ScopedLockType l (lock);
        for (int i = 0; i < kTracks; ++i)
            if (owners[(size_t) i] == owner) owners[(size_t) i] = nullptr;
    }

    // An instance moved to another track: wipe the readings it left on the old track so its meters stop showing stale values
    void clearSlot (int slot, void* owner)
    {
        if (slot < 0 || slot >= kTracks) return;
        const juce::SpinLock::ScopedLockType l (lock);
        if (owners[(size_t) slot] != owner) return;   // someone else already took this track
        owners[(size_t) slot] = nullptr;
        lastBeatMs[(size_t) slot] = 0;
        pre[(size_t) slot] = ChannelMeterReading();
        post[(size_t) slot] = ChannelMeterReading();
        hasPendingFader[(size_t) slot] = false;
    }

    // True when a different instance has registered on this track (shown as "in use" in the This track menu)
    bool isUsedByOther (int slot, const void* me) const
    {
        if (slot < 0 || slot >= kTracks) return false;
        const juce::SpinLock::ScopedLockType l (lock);
        return owners[(size_t) slot] != nullptr && owners[(size_t) slot] != me;
    }

    // Called from each DAW instance's 30 Hz timer to publish its own track's meters and fader
    void publishSlot (int slot, void* owner, float fader, const ChannelMeterReading& preM, const ChannelMeterReading& postM)
    {
        if (slot < 0 || slot >= kTracks) return;
        const juce::SpinLock::ScopedLockType l (lock);
        owners[(size_t) slot] = owner;
        lastBeatMs[(size_t) slot] = juce::Time::getMillisecondCounter();
        pre[(size_t) slot] = preM;
        post[(size_t) slot] = postM;
        if (! hasPendingFader[(size_t) slot]) faderDb[(size_t) slot] = fader;
    }

    // Remote UI edit of any track's fader from any instance window
    void setRemoteFader (int slot, float db)
    {
        if (slot < 0 || slot >= kTracks) return;
        const juce::SpinLock::ScopedLockType l (lock);
        faderDb[(size_t) slot] = db;
        pendingFader[(size_t) slot] = db;
        hasPendingFader[(size_t) slot] = true;
        activeSnap = -1;
    }

    bool consumePendingFader (int slot, float& out)
    {
        if (slot < 0 || slot >= kTracks) return false;
        const juce::SpinLock::ScopedLockType l (lock);
        if (! hasPendingFader[(size_t) slot]) return false;
        out = pendingFader[(size_t) slot];
        hasPendingFader[(size_t) slot] = false;
        return true;
    }

    void toggleSolo (int slot) { if (slot >= 0 && slot < kTracks) { const juce::SpinLock::ScopedLockType l (lock); solo[(size_t) slot] = ! solo[(size_t) slot]; } }
    void toggleCut (int slot)  { if (slot >= 0 && slot < kTracks) { const juce::SpinLock::ScopedLockType l (lock); cut[(size_t) slot] = ! cut[(size_t) slot]; } }
    void clearSoloAndCut() { const juce::SpinLock::ScopedLockType l (lock); solo.fill (false); cut.fill (false); }

    bool isChannelAudible (int slot) const
    {
        if (slot < 0 || slot >= kTracks) return true;
        const juce::SpinLock::ScopedLockType l (lock);
        if (roles[(size_t) slot] == ms60::ROff || cut[(size_t) slot]) return false;
        bool anySolo = false;
        for (int i = 0; i < kTracks; ++i) anySolo = anySolo || solo[(size_t) i];
        return ! anySolo || solo[(size_t) slot];
    }

    // Loudness Match offset (dB): the total of the tracks that are in use, back to the total of Flat (all faders 0 dB)
    float computeLoudnessMatchDb (const std::array<float, kTracks>& faders) const
    {
        const juce::SpinLock::ScopedLockType l (lock);
        double sumBase = 0.0, sumScaled = 0.0;
        for (int i = 0; i < kTracks; ++i)
        {
            if (roles[(size_t) i] == ms60::ROff) continue;
            const double e = pre[(size_t) i].energyK > 1e-12 ? pre[(size_t) i].energyK : 1.0;
            sumBase += e;
            sumScaled += e * std::pow (10.0, (double) faders[(size_t) i] / 10.0);
        }
        if (sumBase <= 0.0 || sumScaled <= 0.0) return 0.0f;
        return (float) std::max (-9.0, std::min (9.0, -10.0 * std::log10 (sumScaled / sumBase)));
    }

    float currentDawLoudnessMatchDb() const
    {
        std::array<float, kTracks> f;
        { const juce::SpinLock::ScopedLockType l (lock); f = faderDb; }
        return computeLoudnessMatchDb (f);
    }

    void saveSnapshot (int idx, int genreIdx, const juce::String& shortGenreName, const std::array<float, kTracks>& currentFaders)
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

    bool recallSnapshot (int idx, std::array<float, kTracks>& outFaders, int& outGenreIdx)
    {
        if (idx < 0 || idx >= 3) return false;
        const juce::SpinLock::ScopedLockType l (lock);
        if (! snaps[(size_t) idx].occupied) return false;
        outFaders = snaps[(size_t) idx].faderDb;
        outGenreIdx = snaps[(size_t) idx].genreIdx;
        for (int c = 0; c < kTracks; ++c)
        {
            faderDb[(size_t) c] = outFaders[(size_t) c];
            pendingFader[(size_t) c] = outFaders[(size_t) c];
            hasPendingFader[(size_t) c] = true;
        }
        activeSnap = idx;
        return true;
    }

    // roles and order
    void setRole (int slot, int role)
    {
        if (slot < 0 || slot >= kTracks) return;
        const juce::SpinLock::ScopedLockType l (lock);
        roles[(size_t) slot] = juce::jlimit (0, ms60::kNumRoles - 1, role);
    }
    void setRoles (const std::array<int, kTracks>& r) { const juce::SpinLock::ScopedLockType l (lock); roles = r; }
    std::array<int, kTracks> getRoles() const { const juce::SpinLock::ScopedLockType l (lock); return roles; }
    void setOrder (const std::array<int, kTracks>& o) { const juce::SpinLock::ScopedLockType l (lock); order = o; }
    std::array<int, kTracks> getOrder() const { const juce::SpinLock::ScopedLockType l (lock); return order; }
    void moveOrder (int visualPos, int delta)
    {
        const int target = visualPos + delta;
        if (visualPos < 0 || visualPos >= kTracks || target < 0 || target >= kTracks) return;
        const juce::SpinLock::ScopedLockType l (lock);
        std::swap (order[(size_t) visualPos], order[(size_t) target]);
    }

    void copyHubSnapshot (HubSnapshot& dst) const
    {
        const juce::uint32 now = juce::Time::getMillisecondCounter();
        const juce::SpinLock::ScopedLockType l (lock);
        dst.pre = pre; dst.post = post; dst.faderDb = faderDb;
        dst.solo = solo; dst.cut = cut; dst.roles = roles; dst.order = order;
        dst.snaps = snaps; dst.activeSnap = activeSnap;
        for (int i = 0; i < kTracks; ++i)
            dst.slotOnline[(size_t) i] = (owners[(size_t) i] != nullptr) && ((now - lastBeatMs[(size_t) i]) < 1500);
    }

private:
    mutable juce::SpinLock lock;
    std::array<void*, kTracks> owners {};
    std::array<juce::uint32, kTracks> lastBeatMs {};
    std::array<ChannelMeterReading, kTracks> pre, post;
    std::array<float, kTracks> faderDb {}, pendingFader {};
    std::array<bool, kTracks> hasPendingFader {}, solo {}, cut {};
    std::array<int, kTracks> roles = ms60::defaultRoles();
    std::array<int, kTracks> order = ms60::defaultOrder();
    std::array<SnapshotSlot, 3> snaps;
    int activeSnap = 0;
};
