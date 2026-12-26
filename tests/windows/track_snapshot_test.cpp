// SPDX-License-Identifier: Apache-2.0
// Host-independent tests of the wire validation and bounded track-name reader.
#include "windows_track_snapshot.h"
#include <memory>
#include <cstdio>

using namespace CubaseMcp::Windows::Tracks;

struct FakeString { uintptr_t table = 0, data = 0; uint32_t flags = 0; };
static bool testNames () {
    uint16_t decoded[maxName + 1] {};
    // UTF-16 Cyrillic, CJK, and a surrogate pair, all without source encoding assumptions.
    uint16_t unicode[] = {0x041C,0x0438,0x0434,0x0438,0x0020,0x97F3,0xD83C,0xDFB5,0};
    FakeString text {0,reinterpret_cast<uintptr_t> (unicode),0x40000000u | 8u};
    auto source = reinterpret_cast<uintptr_t> (&text);
    if (Layout::readName (source, decoded) != NameState::Present || std::memcmp (decoded, unicode, sizeof unicode)) return false;
    char ascii[] = "Audio 01";
    text.data = reinterpret_cast<uintptr_t> (ascii); text.flags = 8;
    std::memset (decoded,0,sizeof decoded);
    if (Layout::readName (source, decoded) != NameState::Present || decoded[0] != 'A' || decoded[7] != '1' || decoded[8]) return false;
    unsigned char narrow[] = {0xC0,0}; text.data = reinterpret_cast<uintptr_t> (narrow); text.flags = 1;
    if (Layout::readName (source, decoded) != NameState::UnsupportedEncoding) return false;
    uint16_t overlong[maxName + 2] {};
    for (size_t i = 0; i <= maxName; ++i) overlong[i] = 'x';
    text.data = reinterpret_cast<uintptr_t> (overlong); text.flags = 0x40000000u | (maxName + 1);
    if (Layout::readName (source, decoded) != NameState::Truncated || decoded[maxName] != 0) return false;
    text.flags = 0x40000000u | 1u;
    if (Layout::readName (source, decoded) != NameState::Invalid) return false;
    text.data = 0; text.flags = 1;
    if (Layout::readName (source, decoded) != NameState::Invalid) return false;
    text.flags = 0;
    return Layout::readName (source, decoded) == NameState::Present;
}
static bool testWire () {
    const DWORD pid = GetCurrentProcessId ();
    const auto nonce = makeNonce ();
    Mapping client, host, invalid;
    if (!nonce || !client.create (pid, pid, nonce) || invalid.open (pid, pid, nonce ^ 1) || !host.open (pid,pid,nonce)) return false;
    host.data->state = State::Complete;
    host.data->count = 2;
    host.data->rows[0].type = Type::Folder;
    host.data->rows[1].type = Type::Midi;
    host.data->rows[1].parent = 0;
    if (!responseValid (*client.data,pid,pid,nonce)) return false;
    client.data->rows[1].parent = 1;
    if (responseValid (*client.data,pid,pid,nonce)) return false;
    client.data->rows[1].parent = 0;
    client.data->rows[1].name[maxName] = 1;
    if (responseValid (*client.data,pid,pid,nonce)) return false;
    client.data->rows[1].name[maxName] = 0;
    client.data->count = maxObjects + 1;
    if (responseValid (*client.data,pid,pid,nonce)) return false;
    client.data->count = 2; client.data->state = State::Fault;
    if (responseValid (*client.data,pid,pid,nonce)) return false;
    client.data->count = 0;
    return responseValid (*client.data,pid,pid,nonce);
}
int main () {
    auto s = std::make_unique<Snapshot> ();
    if (!testNames ()) { std::puts ("bounded Unicode/name tests failed"); return 1; }
    if (!testWire ()) { std::printf ("local mapping validation failed: %lu\n",GetLastError ()); return 2; }
    if (Layout::capture (0, *s) != State::Unsupported) { std::puts ("unsupported host check failed"); return 3; }
    std::puts ("Track name bounds, wire validation, same-owner mapping and unsupported host passed");
    return 0;
}