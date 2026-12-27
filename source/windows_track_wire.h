// SPDX-License-Identifier: Apache-2.0
// Local, versioned track snapshot wire. No process pointers or on-disk project data.
#pragma once
#include <windows.h>
#include <bcrypt.h>
#include <aclapi.h>
#include <cstdint>
#include <cwchar>
#include <cstring>
#include <array>
#include <type_traits>

namespace CubaseMcp::Windows::Tracks {
inline constexpr UINT getTracks = WM_APP + 0x343;
inline constexpr uint32_t magic = 0x54524B31; // TRK1
inline constexpr uint32_t version = 1;
inline constexpr uint32_t maxObjects = 256;
inline constexpr uint32_t maxName = 256;
inline constexpr uint32_t maxDepth = 8;

enum class Type : uint32_t { Unknown, Audio, Midi, Folder, AudioBus };
enum class NameState : uint32_t { Unavailable, Present, Invalid, Truncated, UnsupportedEncoding };
enum class State : uint32_t { Request, Complete, Partial, Unsupported, NoProject, Busy, Fault };
enum class Children : uint32_t { NotApplicable, Listed, Unknown, Limit };
struct Row {
    int32_t parent = -1; // snapshot-local index, never a persistent identity
    Type type = Type::Unknown;
    NameState nameState = NameState::Unavailable;
    Children children = Children::Unknown;
    uint16_t name[maxName + 1] {};
};
struct Snapshot {
    uint32_t signature = magic, protocol = version, hostPid = 0, clientPid = 0;
    uint64_t nonce = 0;
    State state = State::Request;
    uint32_t count = 0;
    Row rows[maxObjects] {};
};
static_assert (std::is_trivially_copyable_v<Snapshot> && sizeof (Snapshot) < 160000);

inline bool mappingName (wchar_t (&name)[128], DWORD host, DWORD client, uint64_t nonce) {
    return host && client && nonce && swprintf_s (name, 128, L"Local\\CubaseMCP.Tracks.1.%lu.%lu.%016llX",
        host, client, static_cast<unsigned long long> (nonce)) > 0;
}
inline uint64_t makeNonce () {
    uint64_t n = 0;
    return BCryptGenRandom (nullptr, reinterpret_cast<PUCHAR> (&n), sizeof n, BCRYPT_USE_SYSTEM_PREFERRED_RNG) >= 0 ? n : 0;
}
inline bool currentUser (std::array<unsigned char, 512>& buffer) {
    HANDLE token = nullptr; DWORD got = 0;
    if (!OpenProcessToken (GetCurrentProcess (), TOKEN_QUERY, &token)) return false;
    const bool ok = GetTokenInformation (token, TokenUser, buffer.data (), DWORD (buffer.size ()), &got) != FALSE;
    CloseHandle (token);
    return ok;
}
template<class Wire, auto Name, uint32_t Signature, uint32_t Protocol>
class LocalMapping {
    HANDLE h = nullptr;
public:
    Wire* data = nullptr;
    LocalMapping () = default;
    LocalMapping (const LocalMapping&) = delete;
    LocalMapping& operator= (const LocalMapping&) = delete;
    ~LocalMapping () { if (data) UnmapViewOfFile (data); if (h) CloseHandle (h); }
    bool create (DWORD host, DWORD client, uint64_t nonce) {
        if (h) return false;
        wchar_t name[128] {};
        if (!Name (name, host, client, nonce)) return false;
        // Explicit DACL: only the current Windows user can open the section.
        alignas (void*) std::array<unsigned char, 512> tokenData {};
        if (!currentUser (tokenData)) return false;
        auto sid = reinterpret_cast<TOKEN_USER*> (tokenData.data ())->User.Sid;
        alignas (void*) std::array<unsigned char, 256> aclData {};
        auto acl = reinterpret_cast<PACL> (aclData.data ());
        SECURITY_DESCRIPTOR sd {};
        if (!IsValidSid (sid) || !InitializeAcl (acl, DWORD (aclData.size ()), ACL_REVISION) ||
            !AddAccessAllowedAce (acl, ACL_REVISION, FILE_MAP_ALL_ACCESS, sid) ||
            !InitializeSecurityDescriptor (&sd, SECURITY_DESCRIPTOR_REVISION) ||
            !SetSecurityDescriptorDacl (&sd, TRUE, acl, FALSE) ||
            !SetSecurityDescriptorOwner (&sd, sid, FALSE)) return false;
        SECURITY_ATTRIBUTES sa {sizeof sa, &sd, FALSE};
        SetLastError (ERROR_SUCCESS);
        h = CreateFileMappingW (INVALID_HANDLE_VALUE, &sa, PAGE_READWRITE, 0, DWORD (sizeof (Wire)), name);
        if (!h || GetLastError () == ERROR_ALREADY_EXISTS) return false;
        data = static_cast<Wire*> (MapViewOfFile (h, FILE_MAP_WRITE | FILE_MAP_READ, 0, 0, sizeof (Wire)));
        if (!data) return false;
        // The entire object is initialized through a single typed copy.
        const Wire initial {};
        std::memcpy (data, &initial, sizeof initial);
        data->hostPid = host; data->clientPid = client; data->nonce = nonce;
        return true;
    }
    bool open (DWORD host, DWORD client, uint64_t nonce) {
        if (h) return false;
        wchar_t name[128] {};
        if (!Name (name, host, client, nonce)) return false;
        h = OpenFileMappingW (FILE_MAP_WRITE | FILE_MAP_READ | READ_CONTROL, FALSE, name);
        if (!h) return false;
        // A sender from another user can forge the message parameters and grant
        // us access to its mapping. Refuse sections not owned by our own SID.
        alignas (void*) std::array<unsigned char, 512> tokenData {};
        if (!currentUser (tokenData)) return false;
        PSID owner = nullptr;
        PSECURITY_DESCRIPTOR descriptor = nullptr;
        const DWORD security = GetSecurityInfo (h, SE_KERNEL_OBJECT, OWNER_SECURITY_INFORMATION,
                                                &owner, nullptr, nullptr, nullptr, &descriptor);
        const bool sameOwner = security == ERROR_SUCCESS && owner &&
            EqualSid (owner, reinterpret_cast<TOKEN_USER*> (tokenData.data ())->User.Sid);
        if (descriptor) LocalFree (descriptor);
        if (!sameOwner) return false;
        data = static_cast<Wire*> (MapViewOfFile (h, FILE_MAP_WRITE | FILE_MAP_READ, 0, 0, sizeof (Wire)));
        return data && data->signature == Signature && data->protocol == Protocol &&
            data->hostPid == host && data->clientPid == client && data->nonce == nonce && data->state == State::Request;
    }
};
using Mapping = LocalMapping<Snapshot, mappingName, magic, version>;
inline bool responseValid (const Snapshot& s, DWORD host, DWORD client, uint64_t nonce) {
    if (s.signature != magic || s.protocol != version || s.hostPid != host || s.clientPid != client ||
        s.nonce != nonce || s.state < State::Complete || s.state > State::Fault || s.count > maxObjects) return false;
    if (s.state != State::Complete && s.state != State::Partial && s.count) return false;
    for (uint32_t i = 0; i < s.count; ++i) {
        const auto& row = s.rows[i];
        if (row.parent < -1 || row.parent >= int32_t (i) || row.type > Type::AudioBus ||
            row.nameState > NameState::UnsupportedEncoding || row.children > Children::Limit || row.name[maxName] != 0)
            return false;
        if (row.parent >= 0 && s.rows[row.parent].type != Type::Folder) return false;
    }
    return true;
}
}