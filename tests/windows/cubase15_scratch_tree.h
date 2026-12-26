// SPDX-License-Identifier: Apache-2.0
// Local diagnostic, NOT a production resolver. Exact Cubase 15.0.6 x64
// evidence was observed in a user-authorized disposable project. A one-shot
// per-process arm file is required. No project edits, no names or audio logged.
#pragma once
#include <windows.h>
#include <bcrypt.h>
#include <array>
#include <cstdint>
#include <cwchar>
#include <cstdio>
#include <cstring>

namespace Cubase15Scratch {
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
inline bool checkWitnesses (uintptr_t base) {
    BCRYPT_ALG_HANDLE algorithm = nullptr;
    if (BCryptOpenAlgorithmProvider (&algorithm, BCRYPT_SHA256_ALGORITHM, nullptr, 0) < 0) return false;
    bool ok = true;
    for (auto w : witnesses) {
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
inline bool armPath (wchar_t (&path)[MAX_PATH]) {
    const auto n = GetTempPathW (MAX_PATH, path);
    if (!n || n >= MAX_PATH) return false;
    return swprintf_s (path + n, MAX_PATH - n, L"CubaseMCPProbe_TrackRead_%lu.txt", GetCurrentProcessId ()) > 0;
}
inline bool consumeArmFile () {
    wchar_t path[MAX_PATH] {};
    if (!armPath (path)) return false;
    // Explicit, freshly created one-shot marker for this exact process.
    HANDLE file = CreateFileW (path, GENERIC_READ | DELETE, FILE_SHARE_READ, nullptr,
                               OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL | FILE_FLAG_DELETE_ON_CLOSE, nullptr);
    if (file == INVALID_HANDLE_VALUE) return false;
    char data[64] {};
    DWORD n = 0;
    const bool ok = ReadFile (file, data, sizeof data - 1, &n, nullptr) &&
        n == 28 && std::memcmp (data, "Cubase15 scratch track count", 28) == 0;
    CloseHandle (file);
    return ok;
}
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
enum class Result { NotArmed, WitnessMismatch, RootMismatch, NoIterator, IteratorMismatch, Limit, Fault, Complete };
struct Count { Result result; unsigned count; };
struct ChildShape { uintptr_t secondaryTableRva, primaryTableRva, nameSlotRva, nodeTableRva, nodeNameSlotRva, stringTableRva, stringReadSlotRva; unsigned fixtureNameMatch; unsigned encoding; uintptr_t routingTableRva, routingSlotRva; };
inline bool imageAddress (uintptr_t at, uintptr_t base) {
    MEMORY_BASIC_INFORMATION m {};
    return at >= base && VirtualQuery (reinterpret_cast<void*> (at), &m, sizeof m) &&
        m.State == MEM_COMMIT && m.Type == MEM_IMAGE &&
        reinterpret_cast<uintptr_t> (m.AllocationBase) == base &&
        !(m.Protect & (PAGE_GUARD | PAGE_NOACCESS));
}
// Match only the four public test labels, never emit arbitrary project text.
// Direct read avoids the host getter's possible in-place encoding conversion.
inline unsigned matchFixtureName (uintptr_t string, unsigned& encoding) {
    const auto data = pointer (string + 8);
    uint32_t flags = 0;
    if (!data || !read (string + 0x10, &flags, sizeof flags) || !(flags & 0x3FFFFFFF)) return 0;
    const bool wide = (flags & 0x40000000) != 0;
    encoding = wide ? 16 : 8;
    constexpr const char* labels[] = {"Input/Output", "Audio 01", "MIDI 01", "Folder 01", "Stereo Out"};
    for (unsigned index = 0; index < 5; ++index) {
        bool equal = true;
        const char* expected = labels[index];
        for (size_t i = 0; i <= std::strlen (expected); ++i) {
            uint16_t unit = 0;
            const size_t width = wide ? 2 : 1;
            if (!read (data + i * width, &unit, width) || unit != static_cast<unsigned char> (expected[i])) {
                equal = false; break;
            }
        }
        if (equal) return index + 1;
    }
    return 0;
}
inline ChildShape shapeOf (uintptr_t child, uintptr_t base) {
    ChildShape shape {};
    if (child < 0x20) return shape;
    const auto secondary = pointer (child);
    const auto primary = pointer (child - 0x20);
    const auto name = imageAddress (secondary, base) ? pointer (secondary + 10 * sizeof (void*)) : 0;
    if (imageAddress (secondary, base)) shape.secondaryTableRva = secondary - base;
    if (imageAddress (primary, base)) shape.primaryTableRva = primary - base;
    if (code (name, base)) shape.nameSlotRva = name - base;
    // Three exact co-installed primary/secondary table pairs from the scratch
    // project. Slot 70 was independently confirmed to return primary+0x58.
    // Read only those candidate fields; do not invoke the node or string slot.
    const bool outputPair = shape.secondaryTableRva == 0x6101B60 && shape.primaryTableRva == 0x61016A0;
    const bool knownPair = outputPair ||
        (shape.secondaryTableRva == 0x6103AD0 && shape.primaryTableRva == 0x6103610) ||
        (shape.secondaryTableRva == 0x5EC5F98 && shape.primaryTableRva == 0x5EC5AD8) ||
        (shape.secondaryTableRva == 0x5E64F60 && shape.primaryTableRva == 0x5E64A98);
    if (knownPair && shape.nameSlotRva == 0x1B74B10 &&
        slot (primary, 70, 0x31A1510, base)) {
        if (outputPair && slot (primary, 55, 0x31CC3C0, base)) {
            // Output name may resolve through an alternate routing object.
            // Observe its table and slot candidate, never invoke the method.
            const auto routing = pointer (child - 0x20 + 0x50);
            const auto rt = pointer (routing);
            if (imageAddress (rt, base)) {
                shape.routingTableRva = rt - base;
                const auto fn = pointer (rt + 28 * sizeof (void*));
                if (code (fn, base)) shape.routingSlotRva = fn - base;
            }
        }
        const auto node = pointer (child - 0x20 + 0x58);
        const auto nt = pointer (node);
        if (imageAddress (nt, base)) {
            shape.nodeTableRva = nt - base;
            const auto candidate = pointer (nt + 26 * sizeof (void*));
            if (code (candidate, base)) shape.nodeNameSlotRva = candidate - base;
            // Live node table evidence plus verified getter returning node+0x18.
            // Read only the embedded string table and its read-slot candidate.
            if ((shape.nodeTableRva == 0x60FE5A0 || shape.nodeTableRva == 0x60F51B0) &&
                shape.nodeNameSlotRva == 0x1B73830) {
                const auto st = pointer (node + 0x18);
                if (imageAddress (st, base)) {
                    shape.stringTableRva = st - base;
                    const auto readSlot = pointer (st + 4 * sizeof (void*));
                    if (code (readSlot, base)) shape.stringReadSlotRva = readSlot - base;
                    const auto nameImplementation = outputPair ? 0x31CC3C0 : shape.primaryTableRva == 0x5EC5AD8 ? 0x1E83CC0 : 0x315B9E0;
                    if (shape.stringTableRva == 0x5DEC510 && shape.stringReadSlotRva == 0x19319D0 &&
                        slot (st, 3, 0x1931A40, base) && slot (primary, 55, nameImplementation, base))
                        shape.fixtureNameMatch = matchFixtureName (node + 0x18, shape.encoding);
                }
            }
        }
    }
    return shape;
}

inline Count readCount (uintptr_t root, uintptr_t base, ChildShape* shapes) {
    // The local signature/ownership was independently followed in the image.
    using PointerCall = uintptr_t (*) (uintptr_t);
    using VoidCall = void (*) (uintptr_t);
    using ReleaseCall = uint32_t (*) (uintptr_t);
    auto children = reinterpret_cast<PointerCall> (base + 0x315F400);
    uintptr_t iterator = children (root);
    if (!iterator) return {Result::NoIterator, 0};
    if (!iteratorChain (iterator, base)) return {Result::IteratorMismatch, 0}; // no unverified release
    auto release = reinterpret_cast<ReleaseCall> (base + 0x1D99448);
    auto first = reinterpret_cast<VoidCall> (base + 0x316F6F0);
    auto next = reinterpret_cast<PointerCall> (base + 0x311DB50);
    uintptr_t seen[128] {};
    unsigned count = 0;
    first (iterator);
    for (;;) {
        auto child = next (iterator);
        if (!child) { release (iterator); return {Result::Complete, count}; }
        if (count >= 128) { release (iterator); return {Result::Limit, count}; }
        for (unsigned i = 0; i < count; ++i)
            if (seen[i] == child) { release (iterator); return {Result::Limit, count}; }
        shapes[count] = shapeOf (child, base); // pointers only; never invoke candidate name getter
        seen[count++] = child; // borrowed; never addRef or release
    }
}
inline Count guardedCount (uintptr_t root, uintptr_t base, ChildShape* shapes) {
    __try { return readCount (root, base, shapes); }
    __except (EXCEPTION_EXECUTE_HANDLER) { return {Result::Fault, 0}; }
}
inline Count attempt (uintptr_t root, ChildShape* shapes) {
#if defined(_M_X64) && !defined(_M_ARM64EC)
    wchar_t path[MAX_PATH] {};
    if (!armPath (path) || GetFileAttributesW (path) == INVALID_FILE_ATTRIBUTES) return {Result::NotArmed, 0};
    auto base = reinterpret_cast<uintptr_t> (GetModuleHandleW (nullptr));
    if (!consumeArmFile ()) return {Result::NotArmed, 0};
    if (!checkWitnesses (base)) return {Result::WitnessMismatch, 0};
    if (!rootChain (root, base)) return {Result::RootMismatch, 0};
    return guardedCount (root, base, shapes);
#else
    (void)root; (void)shapes;
    return {Result::NotArmed, 0};
#endif
}
inline const char* resultName (Result result) {
    switch (result) {
    case Result::NotArmed: return "not_armed";
    case Result::WitnessMismatch: return "witness_mismatch";
    case Result::RootMismatch: return "root_mismatch";
    case Result::NoIterator: return "no_iterator";
    case Result::IteratorMismatch: return "iterator_mismatch";
    case Result::Limit: return "limit_or_cycle";
    case Result::Fault: return "fault";
    case Result::Complete: return "complete";
    }
    return "unknown";
}
}
