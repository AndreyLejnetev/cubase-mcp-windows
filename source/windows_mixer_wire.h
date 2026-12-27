// SPDX-License-Identifier: Apache-2.0
// Separate MIX1 transport. Track wire TRK1 is unchanged.
#pragma once
#include "windows_track_wire.h"
#include <cmath>

namespace CubaseMcp::Windows::Mixer {
using Tracks::State;
inline constexpr UINT getMixer = WM_APP + 0x344;
inline constexpr uint32_t magic = 0x4D495831, version = 1;
enum class ChannelState : uint32_t { NotApplicable, Unavailable, Partial, Complete };
struct Values {
    ChannelState state = ChannelState::NotApplicable;
    uint32_t valid = 0;
    float gain = 0, mute = 0, solo = 0, pan = 0;
};
struct Snapshot {
    uint32_t signature = magic, protocol = version, hostPid = 0, clientPid = 0;
    uint64_t nonce = 0;
    State state = State::Request;
    uint32_t count = 0;
    Tracks::Snapshot tracks {};
    Values values[Tracks::maxObjects] {};
};
static_assert (std::is_trivially_copyable_v<Snapshot> && sizeof (Snapshot) < 170000);
inline bool mappingName (wchar_t (&name)[128], DWORD host, DWORD client, uint64_t nonce) {
    return host && client && nonce && swprintf_s (name, 128, L"Local\\CubaseMCP.Mixer.1.%lu.%lu.%016llX",
        host, client, static_cast<unsigned long long> (nonce)) > 0;
}
using Mapping = Tracks::LocalMapping<Snapshot, mappingName, magic, version>;
inline bool eligible (Tracks::Type type) { return type == Tracks::Type::Audio || type == Tracks::Type::AudioBus; }
inline bool responseValid (const Snapshot& s, DWORD host, DWORD client, uint64_t nonce) {
    if (s.signature != magic || s.protocol != version || s.hostPid != host || s.clientPid != client ||
        s.nonce != nonce || s.state < State::Complete || s.state > State::Fault ||
        s.count != s.tracks.count || s.state != s.tracks.state ||
        !Tracks::responseValid (s.tracks,host,client,nonce)) return false;
    for (uint32_t i=0;i<s.count;++i) {
        const auto& v=s.values[i];
        if (v.state > ChannelState::Complete || v.valid > 15) return false;
        if (!eligible (s.tracks.rows[i].type)) {
            if (v.state != ChannelState::NotApplicable || v.valid) return false;
            continue;
        }
        if (v.state == ChannelState::NotApplicable ||
            (v.state == ChannelState::Unavailable && v.valid) ||
            (v.state == ChannelState::Partial && (!v.valid || v.valid==15)) ||
            (v.state == ChannelState::Complete && v.valid!=15) ||
            (s.state == State::Complete && v.state != ChannelState::Complete)) return false;
        if ((v.valid&1) && (!std::isfinite(v.gain) || v.gain<0 || v.gain>8)) return false;
        if ((v.valid&2) && v.mute!=0 && v.mute!=1) return false;
        if ((v.valid&4) && v.solo!=0 && v.solo!=1) return false;
        if ((v.valid&8) && (!std::isfinite(v.pan) || v.pan<0 || v.pan>1)) return false;
    }
    return true;
}
}
