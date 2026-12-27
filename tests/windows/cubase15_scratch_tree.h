// SPDX-License-Identifier: Apache-2.0
// Local diagnostic, NOT a production resolver. Exact Cubase 15.0.6 x64
// evidence was observed in a user-authorized disposable project. A one-shot
// per-process arm file is required. No project edits or arbitrary names/audio logged.
#pragma once
#include <windows.h>
#include <bcrypt.h>
#include <array>
#include <cstdint>
#include <cwchar>
#include <cstdio>
#include <cstring>
#include <cmath>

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
    {0x31A4060, 0x32, "CF74812B52777E1E81019245FB228292193CFBB2AEBBA734035511A5AEA4936A"},
    {0x319ADF0, 0x8, "91ED29B082D18B62357DCF699B30FCB449BBDE5A1E5D7C02DE24AC4258667854"},
    {0x46180E0, 0x80, "80CCAA992675BFB390034F96A961E34B3C2924B1488B717A8E4DBA0E9C1E7E35"},
    {0x4618160, 0xAE, "8E94A234A4059F1183029D89DD98D7AD77399AF6AE7C15F15190469DAB404CFD"},
    {0x461CCA0, 0x56, "7E21D229D0FD359FAF46C63D3B8F0004F45C8DAFB4E3CB97AAD6E0D4BF30BE14"},
    {0x37EC530, 0xB, "1586C0C7EB58DD36154749F00ABB1117AB20FE260DCB47AF5ADDBB3C3F18013B"},
    {0x34B2510, 0x5C, "7285ECE31A1DFC8264E41FC9B71608C69288660B1630E0A8DBD1D8CD80BF495D"},
    {0x34B5C00, 0x29, "9A20C62FED95F2026C1D2B7A5AF243759EC968421D4700C895AEE2D98BE97397"},
    {0x44CDC00, 0x2B, "580F6D8D20E39B747395D261C93FAC35D3CAEB80B10AB22EF6A375304DAACFD5"},
    {0x4436F60, 0x100, "FA70E344851564C9E93152F595430AF4C7BCAA3117BDA51208B7860F0B68D612"},
    {0x4437060, 0x2C, "06AC7E53BC7A623934F45FC7B4140312F50ED9B422E2E5D5B92F00FB8275E416"},
    {0x44A3250, 0xA, "862B93DFE7E8F1019A79A78BA3247D24E4C9C17ECBC0225C22265E12E7F1D3EE"},
    {0x44CD490, 0x6, "CB7317412F65B38C998CCEB6A8A7EB00B87DEFA800EAD1B9F4AC7927A712C319"},
    {0x351AB80, 0x100, "DACA70F08B179255C6B1A2365C58A4B9FACB82E1B1BBFE8AA3BFDA253E4DF69A"},
    {0x351AC80, 0x100, "DB50CECBF58C9BAE825020FE273072EDABCFF54E78529E3F8B79845D94B3CBB4"},
    {0x351AD80, 0x100, "2A5CE6261D80BD0D1013EED59EE53AB5408A3208DB1960FD25FEE9BEE0AE6AE3"},
    {0x351AE80, 0x100, "A7CFC871B1940C89924809CEABBAB5C3D6703BD8A5333C929F4A256C3B4BBAB7"},
    {0x351AF80, 0x100, "5AC3375C0909829ACCAC97115976A13317E09E665D0EF3A8F3AE9A3E47B5EE14"},
    {0x351B080, 0x100, "DB3824197D76BDCE7E2D81AF28C59FCD25A15BF422F1239A7DD2FD43886D10C8"},
    {0x351B180, 0x100, "DE42A8D809056884C5542BA2BBB58F1B89BE4C3563FE90ED95E30AB7F00CC878"},
    {0x351B280, 0x100, "7B4573AA47E3DB5463F4E078B419DEA1994853515C26B2ACA6C116D04311682A"},
    {0x351B380, 0x100, "3706963CFFEF35B64D5C7D3DB1E7F28DC9E88F50E5216AD211F53F24E7F4C127"},
    {0x351B480, 0x100, "56BB985675FA6CAE342AEEE17A974C89BF873ECA15C891390CFFFB5E8C31C6F5"},
    {0x351B580, 0x100, "3B014FCF5F715AC35EDEC9AD882407849C42F2E848B590C55EE5C08968D7DFB7"},
    {0x351B680, 0x100, "51C9D6B55861EA148CE187FAF0327B4A5E85109D12643D2232441858F1DDB35D"},
    {0x351B780, 0x100, "5DB50C88E5D4FEE82A4F5D17AAAB1FC9EC6A29B33DC92C3AF105479B358D7554"},
    {0x351B880, 0x100, "AD8F32CE4E63B6596721ED01C8CB8503C1B9DEC5BBA3A801C8BE22D09F2EC8B8"},
    {0x351B980, 0xC1, "F040D2F2D8318A10E497674553231C9C82461081E572855C2CB757716146B2D0"},
    {0x3588C50, 0x100, "C47BAE00CE473888D7D0CA37E6250161DFB909B95B6391D084F0615E27F7DE30"},
    {0x3588D50, 0x42, "60FA117FDECC01BA8A9D98241FE26688637A0346B8A72B65CE1AF422395499DE"},
    {0x32D09E0, 0x100, "EBD125495B6E12672EDFFBD3041BF7F9CCEBA50928D30AD2A780A877F34EA6F2"},
    {0x32D0AE0, 0x100, "CF2BABA578034530BEE4208F836A934808379C70C3CC9A15C802B0D5B6FE657B"},
    {0x32D0BE0, 0x100, "130F5DA7B0BC23C0A68DD8C0B60A424B677430E0CE9CECFDF3B4421546D03ADB"},
    {0x32D0CE0, 0x26, "2566793BD9D75DCED7D80680AB37DC90E7120A3AE8A1FBC51C0C07B6B660C3A0"},
    {0x31A72A0, 0x100, "63FC0BECAFA3A50C4D672910B1C386F7A9204A61A34A6E92D1DC59F9C1A115C3"},
    {0x31A73A0, 0x2D, "1582599D60518998AFE44A89B02FFDCCFCB8DFF6F07FC354876EBC447F4E776D"},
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
struct ChildShape { uintptr_t secondaryTableRva, primaryTableRva, nameSlotRva, nodeTableRva, nodeNameSlotRva, stringTableRva, stringReadSlotRva; unsigned fixtureNameMatch; unsigned encoding; uintptr_t routingTableRva, routingSlotRva, channelTableRva, channelInterfaceTableRva, controllerTableRva, controllerLookupRva, bindingTableRva, bindingLookupRva, registryTableRva; uintptr_t valueTables[6], lookupTables[4]; float mixerValues[4]; uint32_t mixerValid; };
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
// A direct, bounded read of the observed binding registry. The original host
// lookup has lazy allocation paths; do not invoke it. The nested registry's
// lookup and FNV hash have separately inspected, read-only implementations.
inline uint64_t hashKey (const char* key) {
    uint64_t hash = 0xcbf29ce484222325ULL;
    for (; *key; ++key) hash = (hash ^ static_cast<uint8_t>(*key)) * 0x100000001b3ULL;
    return hash;
}
inline uintptr_t existingBinding (uintptr_t nested, uintptr_t base, const char* key) {
    if (!table (nested, 0x64D9538, base) || !slot (base + 0x64D9538, 4, 0x46180E0, base)) return 0;
    const auto begin = pointer(nested + 0x18), end = pointer(nested + 0x20);
    const auto sentinel = pointer(nested + 0x38), buckets = pointer(nested + 0x48), mask = pointer(nested + 0x60);
    if (!begin || end <= begin || (end - begin) % 40 || (end - begin) / 40 > 1024 ||
        !sentinel || !buckets || buckets > UINTPTR_MAX - 65536 || mask > 4095 || (mask & (mask + 1))) return 0;
    const uint64_t keyHash = hashKey(key);
    uint64_t bucketHash = 0xcbf29ce484222325ULL;
    for (unsigned i=0; i!=8; ++i) bucketHash = (bucketHash ^ uint8_t(keyHash >> (8*i))) * 0x100000001b3ULL;
    const auto bucket = buckets + (bucketHash & mask) * 16;
    const auto first = pointer(bucket), last = pointer(bucket + 8);
    auto node = last;
    for (unsigned walked=0; node && node != sentinel && walked<128; ++walked) {
        if (node > UINTPTR_MAX - 32) return 0;
        uint64_t candidate=0, index=0;
        if (!read(node + 0x10, &candidate, sizeof candidate)) return 0;
        if (candidate == keyHash) {
            if (!read(node + 0x18, &index, sizeof index) || index >= (end - begin) / 40) return 0;
            const auto entry = begin + index * 40;
            return pointer(entry + 0x18) ? pointer(entry) : 0;
        }
        if (node == first) break;
        auto next = pointer(node + 8);
        if (next == node) break;
        node = next;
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
        if ((outputPair && slot (primary, 55, 0x31CC3C0, base)) || (shape.primaryTableRva == 0x5EC5AD8 && slot (primary, 55, 0x1E83CC0, base))) {
            // Output name may resolve through an alternate routing object.
            // Observe its routing table; the separate mixer probe is gated below.
            const auto routing = pointer (child - 0x20 + 0x50);
            const auto rt = pointer (routing);
            if (imageAddress (rt, base)) {
                shape.routingTableRva = rt - base;
                const auto fn = pointer (rt + 28 * sizeof (void*));
                if (code (fn, base)) shape.routingSlotRva = fn - base;
                // Static analysis: ITrack candidate slot 7 forwards through routing+0xc8
                // then adds 0x48. Observe only the two table identities, never call.
                const bool audio = shape.primaryTableRva == 0x5EC5AD8;
                const auto trackTable = audio ? 0x5EC60A0 : 0x6101C68;
                if (table (child + 0x20, trackTable, base) &&
                    slot (base + trackTable, 7, 0x31A4060, base) &&
                    (rt == base + 0x5EC6310 || rt == base + 0x5E63F48) &&
                    fn == base + 0x319ADF0) {
                    const auto channel = pointer (routing + 0xC8);
                    const auto ct = pointer (channel), ci = channel ? pointer (channel + 0x48) : 0;
                    if (imageAddress (ct, base)) shape.channelTableRva = ct - base;
                    if (imageAddress (ci, base)) shape.channelInterfaceTableRva = ci - base;
                    if (ct == base + (audio ? 0x6195818 : 0x61AE460) &&
                        ci == base + (audio ? 0x6195D68 : 0x61AE9A8)) {
                        const auto controller = channel + 0x40;
                        const auto controllerTable = pointer (controller);
                        if (controllerTable == base + (audio ? 0x6195D10 : 0x61AE950)) {
                            shape.controllerTableRva = controllerTable - base;
                            const auto lookup = pointer (controllerTable + 4 * sizeof (void*));
                            if (code (lookup, base)) shape.controllerLookupRva = lookup - base;
                            const auto binding = pointer (controller + 0x4A8);
                            const auto bt = pointer (binding);
                            if (imageAddress (bt, base)) {
                                shape.bindingTableRva = bt - base;
                                const auto bl = pointer (bt + 4 * sizeof (void*));
                                if (code (bl, base)) shape.bindingLookupRva = bl - base;
                                if (bt == base + 0x60FC518 && bl == base + 0x31A72A0) {
                                    const auto registry = binding + 0x48;
                                    const auto registryTable = pointer(registry);
                                    if (imageAddress(registryTable, base)) shape.registryTableRva = registryTable - base;
                                    constexpr const char* keys[] = {"volume", "mute", "solo", "panX", "panner", "name"};
                                    for (unsigned i=0; i!=6; ++i) {
                                        const auto value = existingBinding(registry, base, keys[i]);
                                        const auto vt = pointer(value);
                                        if (imageAddress(vt, base)) shape.valueTables[i] = vt - base;
                                    }
                                    // Scratch-only: the direct track registry has no four mixer
                                    // values. Validate complete controller lookup code, exact
                                    // current receiver/table and scratch identity before asking
                                    // the existing host API for these fixed borrowed bindings.
                                    // The host may instantiate a binding wrapper; never perform
                                    // an edit or release a borrowed object. Not a production path.
                                    unsigned encoding = 0;
                                    const auto expectedLabel = audio ? 2u : 5u;
                                    const auto node = pointer(child - 0x20 + 0x58);
                                    const auto exactLookup = audio ? 0x351AB80 : 0x3588C50;
                                    if (table(node,0x60F51B0,base) && table(node+0x18,0x5DEC510,base) &&
                                        matchFixtureName(node+0x18,encoding)==expectedLabel &&
                                        slot(controllerTable,4,exactLookup,base) &&
                                        table(registry,0x64D9538,base)) {
                                        using Lookup = uintptr_t (*) (uintptr_t,const char*);
                                        const auto fn = reinterpret_cast<Lookup>(base+exactLookup);
                                        constexpr const char* names[] = {"volume","mute","solo","panner/PanPosCenterX"};
                                        for(unsigned i=0;i!=4;++i) {
                                            const auto value=fn(controller,names[i]);
                                            const auto vt=pointer(value);
                                            if (imageAddress(vt,base)) shape.lookupTables[i]=vt-base;
                                            // Fixed fixture-only value readers, with separately observed
                                            // table identity and verified getter semantics. The two
                                            // flags and normalized pan need no host function call.
                                            if (i==0 && vt==base+0x618D240 &&
                                                table(value+0x10,0x618D4D0,base) &&
                                                slot(vt,77,0x34B2510,base) && slot(vt,81,0x34B5C00,base) &&
                                                slot(base+0x618D4D0,28,0x44CDC00,base)) {
                                                using Gain = float (*) (uintptr_t);
                                                const float gain=reinterpret_cast<Gain>(base+0x34B2510)(value);
                                                if (std::isfinite(gain) && gain>=0 && gain<=8) {
                                                    shape.mixerValues[0]=gain; shape.mixerValid|=1u;
                                                }
                                            } else if ((i==1 && vt==base+0x64B0BA0) || (i==2 && vt==base+0x5E874F8)) {
                                                uint32_t flags=0;
                                                if(slot(vt,28,0x44A3250,base) && read(value+0x20,&flags,sizeof flags)) {
                                                    shape.mixerValues[i]=float((flags>>8)&1u); shape.mixerValid|=1u<<i;
                                                }
                                            } else if(i==3 && vt==base+0x609B4F0 && slot(vt,70,0x44CD490,base)) {
                                                float v[3]{};
                                                if(read(value+0x50,v,sizeof v) && std::isfinite(v[0]) && std::isfinite(v[1]) &&
                                                    std::isfinite(v[2]) && v[2]>v[1] && v[0]>=v[1] && v[0]<=v[2]) {
                                                    shape.mixerValues[3]=(v[0]-v[1])/(v[2]-v[1]); shape.mixerValid|=8u;
                                                }
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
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
