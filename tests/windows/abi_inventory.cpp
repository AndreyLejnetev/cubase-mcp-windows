// SPDX-License-Identifier: Apache-2.0
// Read-only compatibility inventory for a Windows x64 host image.
// This is NOT a live test. Map the image without loading or running it;
// report only pattern states, never addresses, bytes, or project data.
#include "abi_resolver.h"
#include "compat.h"
#include <windows.h>
#include <iostream>
#include <stdexcept>
#include <vector>
#include <string>
#include <algorithm>
#include <cstring>

namespace Abi {
void setImageForTests (const void*);
const nlohmann::json& catalogForTests ();
nlohmann::json interfaceShapeForTests (const std::string&, const std::string&, const std::vector<int>&);
}

namespace Compat {
const Build& build ()
{
    static const Build imageOnly {false, "unverified", "", "x86_64", "windows-x64"};
    return imageOnly;
}
}

struct FileHandle
{
    HANDLE value;
    explicit FileHandle (HANDLE h) : value (h) {}
    FileHandle (const FileHandle&) = delete;
    FileHandle& operator= (const FileHandle&) = delete;
    ~FileHandle () { if (value && value != INVALID_HANDLE_VALUE) CloseHandle (value); }
};
struct ImageView
{
    const void* value;
    explicit ImageView (const void* p) : value (p) {}
    ImageView (const ImageView&) = delete;
    ImageView& operator= (const ImageView&) = delete;
    ~ImageView () { if (value) UnmapViewOfFile (value); }
};

// Read only the mapped PE's RTTI metadata. SEC_IMAGE may leave image-relative
// absolute pointers at their preferred load address, so normalize these locally.
// Never call the pointers; this is a shape inventory, not semantic evidence.
struct StaticTrackShapes
{
    const unsigned char* base;
    uint64_t preferred;
    uint32_t size;
    struct Section { uint32_t rva, length; bool code; };
    std::vector<Section> sections;

    bool valid (uint64_t rva, size_t n) const {
        return rva < size && n <= size - rva;
    }
    template<class T> bool read (uint64_t rva, T& data) const {
        return valid (rva, sizeof data) && Abi::read (base + rva, &data, sizeof data);
    }
    uint32_t pointerRva (uint64_t p) const {
        auto actual = reinterpret_cast<uint64_t> (base);
        const bool a = p >= actual && p - actual < size;
        const bool b = p >= preferred && p - preferred < size;
        if (a && b && actual != preferred) return 0; // ambiguous
        if (a) return uint32_t (p - actual);
        if (b) return uint32_t (p - preferred);
        return 0;
    }
    bool code (uint32_t rva) const {
        if (!rva) return false;
        for (const auto& s : sections)
            if (s.code && rva >= s.rva && rva - s.rva < s.length) return true;
        return false;
    }
    std::string typeName (uint32_t rva) const {
        char raw[256] {};
        if (!valid (uint64_t (rva) + 16, sizeof raw - 1) ||
            !Abi::read (base + rva + 16, raw, sizeof raw - 1) ||
            (strncmp (raw, ".?AV", 4) && strncmp (raw, ".?AU", 4))) return {};
        std::string result;
        for (const char* p = raw + 4; *p && *p != '@'; ) {
            auto end = strchr (p, '@');
            if (!end) return {};
            result = std::string (p, end) + (result.empty () ? "" : "::" + result);
            p = end + 1;
        }
        return result;
    }
    struct Locator { uint32_t signature, offset, construction, type, hierarchy, self; };
    struct Hierarchy { uint32_t signature, flags, count, array; };
    struct Base { uint32_t type, count; int32_t offset, vbptr, vbase; };
    struct Table { std::string type; std::vector<std::string> bases; int entries; };
    std::vector<Table> tables;
    StaticTrackShapes (const void* image, const IMAGE_DOS_HEADER& dos, const IMAGE_NT_HEADERS64& nt)
        : base (static_cast<const unsigned char*> (image)), preferred (nt.OptionalHeader.ImageBase),
          size (nt.OptionalHeader.SizeOfImage)
    {
        const auto first = uint64_t (dos.e_lfanew) + sizeof (DWORD) + sizeof (IMAGE_FILE_HEADER) + nt.FileHeader.SizeOfOptionalHeader;
        if (!size || nt.FileHeader.NumberOfSections > 96) throw std::runtime_error ("Invalid mapped section count");
        for (unsigned i = 0; i < nt.FileHeader.NumberOfSections; ++i) {
            IMAGE_SECTION_HEADER s {};
            if (!read (first + i * sizeof s, s) || !valid (s.VirtualAddress, s.Misc.VirtualSize))
                throw std::runtime_error ("Invalid mapped section");
            sections.push_back ({s.VirtualAddress, s.Misc.VirtualSize, (s.Characteristics & IMAGE_SCN_MEM_EXECUTE) != 0});
        }
        for (const auto& sec : sections) {
            if (sec.code || sec.length < 16) continue;
            for (uint64_t rva = sec.rva; rva + 16 <= uint64_t (sec.rva) + sec.length; rva += 8) {
                uint64_t raw = 0, fn = 0;
                if (!read (rva, raw) || !read (rva + 8, fn)) continue;
                auto locRva = pointerRva (raw);
                if (!locRva || !code (pointerRva (fn))) continue;
                Locator loc {};
                if (!read (locRva, loc) || loc.signature != 1 || loc.construction ||
                    loc.self != locRva || loc.offset > 0x100000) continue;
                auto name = typeName (loc.type);
                if (name.empty ()) continue;
                Hierarchy h {};
                if (!read (loc.hierarchy, h) || !h.count || h.count > 512) continue;
                std::vector<std::string> bases;
                for (uint32_t j = 0; j < h.count; ++j) {
                    uint32_t desc = 0;
                    Base b {};
                    if (!read (uint64_t (h.array) + j * 4, desc) || !read (desc, b)) continue;
                    if (b.vbptr == -1 && b.offset >= 0 && uint32_t (b.offset) == loc.offset)
                        bases.push_back (typeName (b.type));
                }
                bool target = false;
                for (const auto& b : bases)
                    if (b == "Steinberg::IProjectObject2" || b == "Steinberg::IProjectObject" ||
                        b == "Steinberg::IProjectIterator") target = true;
                if (!target) continue;
                int entries = 0;
                while (entries < 512 && read (rva + 8 + uint64_t (entries) * 8, fn) &&
                       code (pointerRva (fn))) ++entries;
                tables.push_back ({name, bases, entries});
            }
        }
    }
    nlohmann::json report (const std::string& baseName, const std::string& type,
                           const std::vector<int>& slots) const
    {
        using nlohmann::json;
        json classes = json::object ();
        size_t count = 0;
        for (const auto& t : tables) {
            if ((!type.empty () && type != t.type) ||
                std::find (t.bases.begin (), t.bases.end (), baseName) == t.bases.end ()) continue;
            ++count;
            if (!classes.contains (t.type))
                classes[t.type] = {{"candidateTables", 0}, {"executableSlots", json::object ()}};
            auto& row = classes[t.type];
            row["candidateTables"] = row["candidateTables"].get<size_t> () + 1;
            for (int slot : slots) {
                auto k = std::to_string (slot);
                auto& s = row["executableSlots"];
                if (!s.contains (k)) s[k] = 0;
                if (slot >= 0 && slot < t.entries) s[k] = s[k].get<size_t> () + 1;
            }
        }
        return {{"base", baseName}, {"concreteTypeFilter", type}, {"candidateTables", count},
                {"classes", classes}, {"semanticVerified", false}, {"hostExecuted", false}};
    }
};

// Synthetic mapped-image fixture tests normalization, exact secondary-interface
// matching, slot boundaries and failure on a malformed locator. No host files.
int selfTestTrackShapes ()
{
    std::vector<unsigned char> data (0x6000, 0);
    IMAGE_DOS_HEADER dos {}; dos.e_lfanew = 0x80;
    IMAGE_NT_HEADERS64 nt {};
    nt.FileHeader.NumberOfSections = 2;
    nt.FileHeader.SizeOfOptionalHeader = sizeof (IMAGE_OPTIONAL_HEADER64);
    nt.OptionalHeader.ImageBase = 0x140000000ULL;
    nt.OptionalHeader.SizeOfImage = static_cast<DWORD> (data.size ());
    auto put = [&] (size_t rva, const auto& object) {
        if (rva + sizeof object > data.size ()) throw std::runtime_error ("Fixture bounds");
        memcpy (data.data () + rva, &object, sizeof object);
    };
    IMAGE_SECTION_HEADER code {}, rdata {};
    code.VirtualAddress = 0x1000; code.Misc.VirtualSize = 0x1000;
    code.Characteristics = IMAGE_SCN_MEM_EXECUTE | IMAGE_SCN_MEM_READ;
    rdata.VirtualAddress = 0x2000; rdata.Misc.VirtualSize = 0x3000;
    rdata.Characteristics = IMAGE_SCN_MEM_READ;
    const auto first = size_t (dos.e_lfanew) + sizeof (DWORD) + sizeof (IMAGE_FILE_HEADER) + nt.FileHeader.SizeOfOptionalHeader;
    put (first, code); put (first + sizeof code, rdata);
    StaticTrackShapes::Locator loc {1, 16, 0, 0x2500, 0x2600, 0x2100};
    StaticTrackShapes::Hierarchy hierarchy {0, 0, 1, 0x2700};
    StaticTrackShapes::Base iface {0x2800, 0, 16, -1, 0};
    const char root[] = ".?AVMRoot@Steinberg@@";
    const char base[] = ".?AVIProjectObject2@Steinberg@@";
    put (0x2100, loc); put (0x2500 + 16, root); put (0x2600, hierarchy);
    const uint32_t descriptor = 0x2750;
    put (0x2700, descriptor); put (descriptor, iface); put (0x2800 + 16, base);
    const uint64_t locatorPointer = nt.OptionalHeader.ImageBase + 0x2100;
    const uint64_t functionPointer = nt.OptionalHeader.ImageBase + 0x1010;
    put (0x2A00, locatorPointer);
    for (int i = 0; i <= 28; ++i) put (0x2A08 + i * 8, functionPointer);
    const auto good = StaticTrackShapes (data.data (), dos, nt).report (
        "Steinberg::IProjectObject2", "Steinberg::MRoot", {0, 28, 29});
    const auto& slots = good.at ("classes").at ("Steinberg::MRoot").at ("executableSlots");
    if (good.at ("candidateTables") != 1 || good.at ("semanticVerified") != false ||
        slots.at ("0") != 1 || slots.at ("28") != 1 || slots.at ("29") != 0)
        throw std::runtime_error ("Synthetic table shape mismatch");
    loc.self++;
    put (0x2100, loc);
    const auto bad = StaticTrackShapes (data.data (), dos, nt).report (
        "Steinberg::IProjectObject2", "Steinberg::MRoot", {28});
    if (bad.at ("candidateTables") != 0) throw std::runtime_error ("Malformed locator accepted");
    std::cout << "synthetic PE shape: passed; method semantics remain unverified\n";
    return 0;
}

int wmain (int argc, wchar_t** argv)
try
{
    if (argc == 2 && !wcscmp (argv[1], L"--selftest")) return selfTestTrackShapes ();
    if (argc != 2) {
        std::cerr << "usage: cubase-mcp-windows-image-inventory <installed-host.exe>\n";
        return 2;
    }
    FileHandle file (CreateFileW (argv[1], GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_DELETE,
                               nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr));
    if (file.value == INVALID_HANDLE_VALUE)
        throw std::runtime_error ("Unable to open image for reading");
    FileHandle section (CreateFileMappingW (file.value, nullptr, PAGE_READONLY | SEC_IMAGE, 0, 0, nullptr));
    if (!section.value) throw std::runtime_error ("Not a readable executable image");
    ImageView view (MapViewOfFile (section.value, FILE_MAP_READ, 0, 0, 0));
    if (!view.value) throw std::runtime_error ("Unable to map executable image");
    IMAGE_DOS_HEADER dos {};
    IMAGE_NT_HEADERS64 nt {};
    if (!Abi::read (view.value, &dos, sizeof dos) || dos.e_magic != IMAGE_DOS_SIGNATURE ||
        dos.e_lfanew < sizeof (dos) || dos.e_lfanew > 0x100000 ||
        !Abi::read (static_cast<const unsigned char*> (view.value) + dos.e_lfanew, &nt, sizeof nt) ||
        nt.Signature != IMAGE_NT_SIGNATURE || nt.FileHeader.Machine != IMAGE_FILE_MACHINE_AMD64 ||
        nt.OptionalHeader.Magic != IMAGE_NT_OPTIONAL_HDR64_MAGIC)
        throw std::runtime_error ("Expected a Windows AMD64 PE image");

    Abi::setImageForTests (view.value);
    const auto& catalog = Abi::catalogForTests ();
    std::vector<std::string> ids;
    for (const auto& pair : catalog.at ("patterns").items ()) ids.push_back (pair.key ());
    if (ids.empty ()) throw std::runtime_error ("Empty pattern inventory");
    // probe() does not call host functions. Missing and ambiguous evidence
    // are not treated as verified capabilities, even on a known Cubase build.
    const auto states = Abi::probe (ids);
    nlohmann::json summary = nlohmann::json::object ();
    for (const auto& pair : states.items ()) {
        const auto state = pair.value ().get<std::string> ();
        if (!summary.contains (state)) summary[state] = 0;
        summary[state] = summary[state].get<size_t> () + 1;
    }
    const StaticTrackShapes shape (view.value, dos, nt);
    const nlohmann::json trackReadShapes = {
        {"projectRoot", shape.report ("Steinberg::IProjectObject2", "Steinberg::MRoot", {0, 1, 2, 28})},
        {"projectObject", shape.report ("Steinberg::IProjectObject2", "", {0, 1, 2, 10, 28})},
        {"iterator", shape.report ("Steinberg::IProjectIterator", "", {0, 1, 2, 3, 5})}
    };
    const nlohmann::json report {
        {"schemaVersion", 2},
        {"type", "static_pattern_inventory"},
        {"architecture", "x86_64"},
        {"hostExecuted", false},
        {"liveCompatibility", "not_checked"},
        {"patterns", ids.size ()},
        {"methodGroupsNotLiveTested", catalog.at ("methods").size ()},
        {"summary", summary},
        {"states", states},
        {"trackReadShapes", trackReadShapes}
    };
    std::cout << report.dump (2) << '\n';
    return 0;
}
catch (const std::exception& e)
{
    std::cerr << e.what () << '\n';
    return 1;
}
