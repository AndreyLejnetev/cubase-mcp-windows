// SPDX-License-Identifier: Apache-2.0
// Bounded, read-only Cubase 15.0.6.139 x64 track reader. Fail closed on any
// unverified host, receiver shape or code witness. See docs/windows-cubase15-port.md.
#pragma once
#include "windows_track_wire.h"
#include <array>
#include <atomic>
#include <cstdio>
#include <cstring>
#include <vector>

namespace CubaseMcp::Windows::Tracks::Layout {
struct Witness { uintptr_t rva; ULONG size; const char* sha; };
inline constexpr Witness witnesses[] = {
    {0x315F400, 0x29, "C7B3A6B4BBFFA7C7AD1DA5A02121038907C18DF0E5B08550DE1067A124D88A82"},
    {0x315C390, 0x33, "7F0E3C13BBE16C58190E45110BEAE8F75A7CE1C124AF35B19675CDF7D7E2FCD7"},
    {0x3170A60, 5, "091F5E45F0BE74D7EE4478154027E057C5C9D8B9D8F3CE62E44700EE355C23DE"},
    {0x31A1510, 5, "091F5E45F0BE74D7EE4478154027E057C5C9D8B9D8F3CE62E44700EE355C23DE"},
    {0x1B73830, 5, "813B00F48D4CF0D99DEA047AB4852415937C2C310855EC0EC2BDA6184B705BA3"},
    {0x19319D0, 7, "9AB398C21F09391ED385DAD3E04C2C99A2C7D965C45C80828EFB731F8A617DE6"},
    {0x1931A40, 0x46, "BFD343FA7983E36A5E4188F1F6E5A7B379852FE63607D410A08DEB89DA14F9B4"},
    {0x1B74B10, 0xF, "9632DE9E83845FE23D9F79A6BB9BFF9CCD00C61A398A1DB6CA2A24EFD0BE40D1"},
    {0x315B9E0, 0x44, "B45999EF5A45746DCD3677E82EC6157F1B55C6058AB41AA2114481AF51EFF26B"},
    {0x1E83CC0, 5, "E10A74AF34280B18483EA3E10B6E3F75599382357A41041C874DF8B8903ABEC9"},
    {0x31CC3C0, 0x48, "77776113EE4635B4F115CA8D50712085A12FADA41DCAD8E5376E028D7FC29014"},
    {0x31AE380, 0x74, "A693803FFC56CB28A24BF010C3D19B69B354A13BAF39CCBD314E19EF760B01B2"},
    {0x316F4E0, 0x7B, "B56E10C3D2BB12D2E9B0280369313AE89F8C5ADDCFC3F21068B641315C663B2C"},
    {0x316F6F0, 0x5C, "D8C625FD0DD682CCBA51161767F5D5DDC0772EE306F3DCACB315735613EB5E0C"},
    {0x311DB50, 0x27, "9C3DE77353CC8F265EDD9454EAB6E1AA48C06758E7D4EEB0DB6E28C71F359216"},
    {0x316F5F0, 0x64, "BB28407C3AB9236324F2B881D3A2BFE77DBEF26A49368A8729094D1B962C2547"},
    {0x1D99448, 9, "24B4A5C68846BFA4F0E283AD960F888CFEA595812A5D63EE25ADE548B282633C"},
    {0x1D99440, 5, "B9A4AE02D1DB2F280C921AD75B03ED018F8205787F1550E13385A8A5B1248B1C"},
    {0x3968E70, 0x41, "F91A4633F2234F4F690B7F5628991EEA8DF55AE0FF9F8C88CCBC4F44376A45F7"},
};
inline bool read (uintptr_t at, void* out, size_t n) {
    SIZE_T got = 0;
    return at && ReadProcessMemory (GetCurrentProcess (), reinterpret_cast<void*> (at), out, n, &got) && got == n;
}
inline uintptr_t pointer (uintptr_t at) {
    uintptr_t result = 0;
    return read (at, &result, sizeof result) ? result : 0;
}
inline bool code (uintptr_t at, uintptr_t base) {
    MEMORY_BASIC_INFORMATION m {};
    return at && VirtualQuery (reinterpret_cast<void*> (at), &m, sizeof m) &&
        m.State == MEM_COMMIT && m.Type == MEM_IMAGE &&
        reinterpret_cast<uintptr_t> (m.AllocationBase) == base &&
        !(m.Protect & (PAGE_GUARD | PAGE_NOACCESS)) &&
        (m.Protect & (PAGE_EXECUTE | PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY));
}
template<size_t N>
inline bool checkWitnessSet (uintptr_t base, const Witness (&set)[N]) {
    BCRYPT_ALG_HANDLE algorithm = nullptr;
    if (BCryptOpenAlgorithmProvider (&algorithm, BCRYPT_SHA256_ALGORITHM, nullptr, 0) < 0) return false;
    bool ok = true;
    for (auto w : set) {
        std::array<unsigned char, 256> bytes {};
        std::array<unsigned char, 32> digest {};
        char hex[65] {};
        if (w.size > bytes.size () || !code (base + w.rva, base) ||
            !read (base + w.rva, bytes.data (), w.size) ||
            BCryptHash (algorithm, nullptr, 0, bytes.data (), w.size, digest.data (), ULONG (digest.size ())) < 0) { ok = false; break; }
        for (size_t i = 0; i < digest.size (); ++i) std::snprintf (hex + i * 2, 3, "%02X", unsigned (digest[i]));
        if (std::strcmp (hex, w.sha)) { ok = false; break; }
    }
    BCryptCloseAlgorithmProvider (algorithm, 0);
    return ok;
}
inline bool checkWitnesses (uintptr_t base) { return checkWitnessSet (base, witnesses); }
inline bool table (uintptr_t object, uintptr_t expected, uintptr_t base) {
    return object && pointer (object) == base + expected;
}
inline bool slot (uintptr_t tableAddress, int index, uintptr_t expected, uintptr_t base) {
    auto entry = pointer (tableAddress + uintptr_t (index) * sizeof (void*));
    return entry == base + expected && code (entry, base);
}
inline bool rootChain (uintptr_t root, uintptr_t base) {
    // Constructor co-installs these primary and secondary tables. The observed
    // slot forwards to the node at primary+0x58, and the node creates an iterator.
    if (root < 0x20 || !table (root, 0x60F6868, base) ||
        !table (root - 0x20, 0x60F6490, base)) return false;
    const auto node = pointer (root - 0x20 + 0x58);
    return table (node, 0x60FE5A0, base) &&
        slot (base + 0x60F6868, 28, 0x315F400, base) &&
        slot (base + 0x60F6490, 72, 0x315C390, base) &&
        slot (base + 0x60F6490, 70, 0x3170A60, base) &&
        slot (base + 0x60FE5A0, 29, 0x31AE380, base);
}
inline bool iteratorChain (uintptr_t it, uintptr_t base) {
    return it >= 0x10 && table (it, 0x60FE890, base) && table (it - 0x10, 0x60FE730, base) &&
        slot (base + 0x60FE890, 2, 0x1D99448, base) &&
        slot (base + 0x60FE890, 3, 0x311DB50, base) &&
        slot (base + 0x60FE890, 5, 0x316F6F0, base) &&
        slot (base + 0x60FE730, 25, 0x316F5F0, base);
}

inline bool supportedHost () {
#if defined(_M_X64) && !defined(_M_ARM64EC)
    wchar_t path[32768] {};
    const DWORD n = GetModuleFileNameW (nullptr, path, DWORD (std::size (path)));
    if (!n || n >= std::size (path)) return false;
    const auto name = wcsrchr (path, L'\\');
    if (!name || _wcsicmp (name + 1, L"Cubase15.exe")) return false;
    DWORD unused = 0;
    const DWORD size = GetFileVersionInfoSizeW (path, &unused);
    if (!size || size > 1u << 20) return false;
    std::vector<char> buffer (size);
    VS_FIXEDFILEINFO* info = nullptr; UINT bytes = 0;
    return GetFileVersionInfoW (path, 0, size, buffer.data ()) &&
        VerQueryValueW (buffer.data (), L"\\", reinterpret_cast<void**> (&info), &bytes) &&
        bytes >= sizeof (VS_FIXEDFILEINFO) && info->dwSignature == 0xFEEF04BD &&
        HIWORD (info->dwFileVersionMS) == 15 && LOWORD (info->dwFileVersionMS) == 0 &&
        HIWORD (info->dwFileVersionLS) == 6 && LOWORD (info->dwFileVersionLS) == 139;
#else
    return false;
#endif
}

// The string read is intentionally a bounded direct read: the verified host
// accessor may convert its backing encoding in place. Do not invoke it.
inline NameState readName (uintptr_t string, uint16_t (&out)[maxName + 1]) {
    const auto data = pointer (string + 8);
    uint32_t flags = 0;
    if (!read (string + 0x10, &flags, sizeof flags)) return NameState::Unavailable;
    const uint32_t bound = flags & 0x3FFFFFFF;
    if (!bound) return NameState::Present; // zero-length string
    if (!data || bound > 1u << 20) return NameState::Invalid;
    const bool wide = (flags & 0x40000000) != 0;
    const size_t width = wide ? 2 : 1;
    for (uint32_t i = 0; i <= maxName && i <= bound; ++i) {
        uint16_t unit = 0;
        if (data > UINTPTR_MAX - i * width || !read (data + i * width, &unit, width)) return NameState::Invalid;
        if (!wide && unit > 0x7F) return NameState::UnsupportedEncoding; // no guessed code page
        if (!unit) return NameState::Present;
        if (i == maxName) return NameState::Truncated;
        out[i] = unit;
    }
    return NameState::Invalid;
}
inline Type kind (uintptr_t child, uintptr_t base) {
    if (child < 0x20) return Type::Unknown;
    if (table (child, 0x6103AD0, base) && table (child - 0x20, 0x6103610, base)) return Type::Folder;
    if (table (child, 0x5EC5F98, base) && table (child - 0x20, 0x5EC5AD8, base)) return Type::Audio;
    if (table (child, 0x5E64F60, base) && table (child - 0x20, 0x5E64A98, base)) return Type::Midi;
    if (table (child, 0x6101B60, base) && table (child - 0x20, 0x61016A0, base)) return Type::AudioBus;
    return Type::Unknown;
}
inline uintptr_t namedString (uintptr_t child, uintptr_t base, Type type) {
    if (type == Type::Unknown || child < 0x20) return 0;
    const auto secondary = pointer (child), primary = pointer (child - 0x20);
    if (!slot (secondary, 10, 0x1B74B10, base) || !slot (primary, 70, 0x31A1510, base) ||
        !slot (primary, 55, type == Type::AudioBus ? 0x31CC3C0 : type == Type::Audio ? 0x1E83CC0 : 0x315B9E0, base)) return 0;
    // Audio buses have an optional separate routing/device alias. This tool
    // returns the stored project-node name, not a mutable device alias. The
    // exact bus pair and its node string were confirmed on Stereo Out.
    const auto node = pointer (child - 0x20 + 0x58);
    const auto nodeTable = type == Type::Folder ? 0x60FE5A0 : 0x60F51B0;
    if (!table (node, nodeTable, base) || !slot (base + nodeTable, 26, 0x1B73830, base)) return 0;
    const auto string = node + 0x18;
    if (!table (string, 0x5DEC510, base) || !slot (base + 0x5DEC510, 4, 0x19319D0, base) ||
        !slot (base + 0x5DEC510, 3, 0x1931A40, base)) return 0;
    return string;
}
inline bool folderChain (uintptr_t folder, uintptr_t base) {
    if (kind (folder, base) != Type::Folder) return false;
    const auto node = pointer (folder - 0x20 + 0x58);
    // The folder's secondary/primary slots and its node factory share exactly
    // the already verified root iterator chain, independently checked in image.
    return table (node, 0x60FE5A0, base) && slot (base + 0x6103AD0, 28, 0x315F400, base) &&
        slot (base + 0x6103610, 72, 0x315C390, base) &&
        slot (base + 0x6103610, 70, 0x31A1510, base) && slot (base + 0x60FE5A0, 29, 0x31AE380, base);
}

struct Walk {
    Snapshot* output;
    uintptr_t base;
    uintptr_t seen[maxObjects] {};
    bool partial = false, fault = false;
    using Visitor = bool (*) (uintptr_t, uintptr_t, uint32_t, const Row&, void*);
    Visitor visitor = nullptr;
    void* visitorData = nullptr;
    bool walk (uintptr_t container, int32_t parent, unsigned depth) {
        if (depth >= maxDepth || output->count >= maxObjects) { partial = true; return false; }
        if (!(parent == -1 ? rootChain (container, base) : folderChain (container, base))) { partial = true; return false; }
        using PointerCall = uintptr_t (*) (uintptr_t);
        using VoidCall = void (*) (uintptr_t);
        using ReleaseCall = uint32_t (*) (uintptr_t);
        const auto iterator = reinterpret_cast<PointerCall> (base + 0x315F400) (container);
        if (!iterator) { partial = true; return false; }
        // Never invoke an unrecognized release function, even on failure.
        if (!iteratorChain (iterator, base)) { fault = true; return false; }
        const auto release = reinterpret_cast<ReleaseCall> (base + 0x1D99448);
        const auto first = reinterpret_cast<VoidCall> (base + 0x316F6F0);
        const auto next = reinterpret_cast<PointerCall> (base + 0x311DB50);
        first (iterator);
        bool listed = true;
        for (;;) {
            const auto child = next (iterator);
            if (!child) break;
            if (child == container || output->count >= maxObjects) { partial = true; listed = false; break; }
            bool repeated = false;
            for (uint32_t i = 0; i < output->count; ++i) if (seen[i] == child) { repeated = true; break; }
            if (repeated) { partial = true; listed = false; break; }
            const uint32_t index = output->count++;
            seen[index] = child;
            auto& row = output->rows[index];
            row.parent = parent;
            row.type = kind (child, base);
            const auto string = namedString (child, base, row.type);
            if (string) row.nameState = readName (string, row.name);
            if (row.nameState != NameState::Present) { partial = true; std::memset (row.name, 0, sizeof row.name); }
            if (visitor && !visitor (child, base, index, row, visitorData)) partial = true;
            if (row.type == Type::Folder) {
                if (depth + 1 >= maxDepth || output->count >= maxObjects) { row.children = Children::Limit; partial = true; }
                else row.children = walk (child, int32_t (index), depth + 1) ? Children::Listed : Children::Unknown;
                if (fault) { listed = false; break; }
            } else if (row.type == Type::Unknown) {
                row.children = Children::Unknown; partial = true;
            } else row.children = Children::NotApplicable;
        }
        release (iterator);
        return listed;
    }
};
// Keep SEH in a POD-only scope; an access violation disables the entire reader
// for this host process. No partially read names are returned on this path.
inline State guard (uintptr_t root, uintptr_t base, Snapshot* output, Walk::Visitor visitor = nullptr, void* visitorData = nullptr) {
    __try {
        Walk walk {output, base};
        walk.visitor = visitor; walk.visitorData = visitorData;
        const bool ok = walk.walk (root, -1, 0);
        return walk.fault ? State::Fault : (walk.partial || !ok) ? State::Partial : State::Complete;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return State::Fault; }
}
inline State capture (uintptr_t root, Snapshot& output) {
#if defined(_M_X64) && !defined(_M_ARM64EC)
    static std::atomic<bool> disabled {false};
    if (disabled.load ()) return State::Fault;
    const auto base = reinterpret_cast<uintptr_t> (GetModuleHandleW (nullptr));
    if (!supportedHost () || !checkWitnesses (base) || !rootChain (root, base)) return State::Unsupported;
    auto state = guard (root, base, &output);
    if (state == State::Fault) { disabled.store (true); output.count = 0; }
    return state;
#else
    (void)root; (void)output;
    return State::Unsupported;
#endif
}
}