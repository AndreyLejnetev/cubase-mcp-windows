// SPDX-License-Identifier: Apache-2.0
// Route by the running host's reported entry point, independently of its version.
// --status uses the read-only compatibility endpoint.
#include "windows_status.h"
#include "version.h"
#include "host_image.h"
#include "nlohmann/json.hpp"
#include <iostream>
#include <string>
#include <vector>
#include <memory>
#include <cmath>

using json = nlohmann::json;
using namespace CubaseMcp::Windows;

namespace {

int majorVersion (DWORD pid)
{
	HANDLE process = OpenProcess (PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
	if (!process) return -1;
	wchar_t path[32768];
	DWORD n = 32768;
	BOOL ok = QueryFullProcessImageNameW (process, 0, path, &n);
	CloseHandle (process);
	if (!ok) return -1;
	const auto* name = wcsrchr (path, L'\\');
	if (!name || !CubaseMcp::HostImage::isCubaseExecutable (name + 1)) return -1;
	if (int major = CubaseMcp::HostImage::majorFromName (name + 1)) return major;
	DWORD unused = 0, bytes = GetFileVersionInfoSizeW (path, &unused);
	std::vector<char> info (bytes);
	VS_FIXEDFILEINFO* version = nullptr; UINT size = 0;
	if (bytes && GetFileVersionInfoW (path, 0, bytes, info.data ()) &&
	    VerQueryValueW (info.data (), L"\\", (void**)&version, &size) && size >= sizeof (*version))
		return HIWORD (version->dwFileVersionMS);
	return 0;
}

json status (int target, HWND* chosen = nullptr, DWORD* chosenPid = nullptr)
{
	json result = {{"version", CUBASE_MCP_VERSION_STR}, {"connected", false},
	               {"cubase", {{"running_in_cubase", false}}}};
	DWORD selected = 0;
	int version = 0;
	DWORD_PTR best = 0;
	HWND bestWindow = nullptr;
	bool ambiguous = false;
	for (HWND h = nullptr; (h = FindWindowExW (HWND_MESSAGE, h, L"Static", endpoint));)
	{
		DWORD pid = 0;
		GetWindowThreadProcessId (h, &pid);
		int major = majorVersion (pid);
		if (major < 0 || (target && major != target)) continue;
		if (selected && pid != selected) { ambiguous = true; break; }
		selected = pid;
		version = major;
		DWORD_PTR flags = 0;
		if (!SendMessageTimeoutW (h, getStatus, 0, 0, SMTO_ABORTIFHUNG | SMTO_BLOCK | SMTO_ERRORONEXIT,
		                          1500, &flags))
			break;
		if (!(flags & Ready)) continue;
		auto rank = [] (DWORD_PTR f) {
			return 8 * !!(f & Root) + 4 * !!(f & HostClasses) + 2 * !!(f & ProjectHost) + !!(f & ProjectPlugin);
		};
		if (!best || rank (flags) > rank (best)) { best = flags; bestWindow = h; }
	}
	if (ambiguous)
		result["note"] = "Multiple hosts detected. Select a single running version with --cubase MAJOR.";
	else if (!selected)
		result["note"] = "For Cubase 15, insert Cubase MCP Insert on a channel in the active project; for newer hosts use Project Plug-ins.";
	else if (!best)
		result["note"] = "Cubase did not answer the status request. Retry when its UI is responsive.";
	else
	{
		if (chosen) *chosen = bestWindow;
		if (chosenPid) *chosenPid = selected;
		result["connected"] = !!(best & (HostClasses | ProjectHost));
		result["cubase"] = {{"running_in_cubase", true}, {"major", version}, {"pid", selected},
		                    {"entry", best & ProjectPlugin ? "project" : "insert"}};
		result["host_interfaces"] = {{"IProjectPluginHost", !!(best & ProjectHost)}, {"IHostClasses", !!(best & HostClasses)},
		                             {"IProjectInformation", !!(best & ProjectInfo)}, {"IProjectObject2", !!(best & Root)}};
		result["project"] = {{"count", best & CountKnown ? json (best >> countShift) : json (nullptr)},
		                     {"open", best & CountKnown ? json (!!(best & Active)) : json (nullptr)}};
	}
	return result;
}

const char* rowType (Tracks::Type type) {
    switch (type) {
    case Tracks::Type::Audio: return "audio";
    case Tracks::Type::Midi: return "midi";
    case Tracks::Type::Folder: return "folder";
    case Tracks::Type::AudioBus: return "audio_bus";
    default: return "unknown";
    }
}
const char* nameState (Tracks::NameState name) {
    switch (name) {
    case Tracks::NameState::Present: return "present";
    case Tracks::NameState::Invalid: return "invalid";
    case Tracks::NameState::Truncated: return "too_long";
    case Tracks::NameState::UnsupportedEncoding: return "unsupported_encoding";
    default: return "unavailable";
    }
}
const char* childrenState (Tracks::Children children) {
    switch (children) {
    case Tracks::Children::NotApplicable: return "not_applicable";
    case Tracks::Children::Listed: return "listed";
    case Tracks::Children::Limit: return "limit";
    default: return "unknown";
    }
}
const char* snapshotState (Tracks::State state) {
    switch (state) {
    case Tracks::State::Complete: return "complete";
    case Tracks::State::Partial: return "partial";
    case Tracks::State::Unsupported: return "unsupported_host";
    case Tracks::State::NoProject: return "no_active_project";
    case Tracks::State::Busy: return "busy";
    case Tracks::State::Fault: return "guarded_fault";
    default: return "unavailable";
    }
}
json trackRow (const Tracks::Row& row, uint32_t i, json& result) {
    using namespace Tracks;
        json name = nullptr;
        auto state = row.nameState;
        if (state == NameState::Present) {
            static_assert (sizeof (wchar_t) == sizeof (uint16_t));
            // Explicit copy avoids aliasing the wire's fixed-width array.
            wchar_t wide[maxName + 1] {};
            for (size_t j = 0; j < maxName; ++j) wide[j] = wchar_t (row.name[j]);
            const int length = int (wcslen (wide));
            if (!length) name = "";
            else {
                int bytes = WideCharToMultiByte (CP_UTF8, WC_ERR_INVALID_CHARS, wide, length, nullptr, 0, nullptr, nullptr);
                if (bytes > 0) {
                    std::string utf8 (size_t (bytes), '\0');
                    if (WideCharToMultiByte (CP_UTF8, WC_ERR_INVALID_CHARS, wide, length, utf8.data (), bytes, nullptr, nullptr) == bytes)
                        name = std::move (utf8);
                }
                if (name.is_null ()) { state = NameState::Invalid; result["complete"] = false; result["state"] = "partial"; }
            }
        }
    return json ({{"index",i}, {"parent_index",row.parent < 0 ? json (nullptr) : json (row.parent)},
                                     {"type",rowType (row.type)}, {"name",name}, {"name_state",nameState (state)}, {"name_source",name.is_null () ? json (nullptr) : json ("project_node")},
                                     {"children",childrenState (row.children)}});

}
json trackList (int target) {
    using namespace Tracks;
    HWND hwnd = nullptr;
    DWORD hostPid = 0;
    auto host = status (target ? target : 15, &hwnd, &hostPid);
    json result = {{"connected",host["connected"]}, {"state","disconnected"}, {"complete",false},
                   {"tracks",json::array ()}, {"limits",{{"objects",maxObjects},{"depth",maxDepth},{"name_utf16_units",maxName}}}};
    if (!hwnd || !hostPid) { if (host.contains ("note")) result["note"] = host["note"]; return result; }
    if (host["cubase"].value ("major",0) != 15 || host["cubase"].value ("entry","") != "insert") {
        result["state"] = "unsupported_host"; return result;
    }
    result["cubase"] = host["cubase"];
    const DWORD clientPid = GetCurrentProcessId ();
    const uint64_t nonce = makeNonce ();
    Mapping mapped;
    if (!nonce || !mapped.create (hostPid, clientPid, nonce)) { result["state"] = "local_transport_error"; return result; }
    DWORD_PTR done = 0;
    if (!SendMessageTimeoutW (hwnd, getTracks, WPARAM (clientPid), LPARAM (nonce),
                            SMTO_ABORTIFHUNG | SMTO_BLOCK | SMTO_ERRORONEXIT, 5000, &done) || done != 1) {
        result["state"] = "not_available_or_timeout"; return result;
    }
    // Host finishes its private snapshot before sending the acknowledgement.
    // Copy again before validation to avoid changing count while parsing.
    auto snapshot = std::make_unique<Snapshot> ();
    std::memcpy (snapshot.get (), mapped.data, sizeof (Snapshot));
    if (!responseValid (*snapshot, hostPid, clientPid, nonce)) { result["state"] = "invalid_response"; return result; }
    result["state"] = snapshotState (snapshot->state);
    result["complete"] = snapshot->state == State::Complete;
    for (uint32_t i = 0; i < snapshot->count; ++i) {
        const auto& row = snapshot->rows[i];
        result["tracks"].push_back (trackRow (row,i,result));
    }
    result["count"] = snapshot->count;
    result["note"] = "Indices are snapshot-local; unknown kinds and incomplete branches are reported explicitly.";
    return result;
}
json mixerList (int target) {
    using namespace Tracks;
    HWND hwnd=nullptr;
    DWORD hostPid=0;
    auto host=status(target?target:15,&hwnd,&hostPid);
    json result={{"connected",host["connected"]},{"state","disconnected"},{"complete",false},
        {"channels",json::array()},{"count",0},{"unsupported_track_count",0},
        {"note","Read-only audio tracks and audio buses; solo is the effective Cubase state. Null means unavailable, not zero."}};
    if (!hwnd || !hostPid) { if (host.contains("note")) result["note"]=host["note"]; return result; }
    if (host["cubase"].value("major",0)!=15 || host["cubase"].value("entry","")!="insert") {
        result["state"]="unsupported_host"; return result;
    }
    result["cubase"]=host["cubase"];
    const DWORD clientPid=GetCurrentProcessId();
    const auto nonce=makeNonce();
    Mixer::Mapping mapping;
    if (!nonce || !mapping.create(hostPid,clientPid,nonce)) { result["state"]="local_transport_error"; return result; }
    DWORD_PTR done=0;
    if (!SendMessageTimeoutW(hwnd,Mixer::getMixer,WPARAM(clientPid),LPARAM(nonce),
        SMTO_ABORTIFHUNG|SMTO_BLOCK|SMTO_ERRORONEXIT,5000,&done) || done!=1) {
        result["state"]="not_available_or_timeout"; return result;
    }
    auto snapshot=std::make_unique<Mixer::Snapshot>();
    std::memcpy(snapshot.get(),mapping.data,sizeof(Mixer::Snapshot));
    if(!Mixer::responseValid(*snapshot,hostPid,clientPid,nonce)) { result["state"]="invalid_response"; return result; }
    result["state"]=snapshotState(snapshot->state);
    result["complete"]=snapshot->state==State::Complete;
    uint32_t unsupported=0;
    for(uint32_t i=0;i<snapshot->count;++i) {
        const auto& row=snapshot->tracks.rows[i];
        if(!Mixer::eligible(row.type)) {
            if(row.type!=Type::Folder) ++unsupported;
            continue;
        }
        const auto& v=snapshot->values[i];
        auto channel=trackRow(row,i,result);
        channel.erase("children");
        channel["state"]=v.state==Mixer::ChannelState::Complete?"complete":v.state==Mixer::ChannelState::Partial?"partial":"unavailable";
        channel["gain_linear"]=v.valid&1?json(v.gain):json(nullptr);
        channel["gain_db"]=v.valid&1 && v.gain>0?json(std::round(2000.0*std::log10(double(v.gain)))/100.0):json(nullptr);
        channel["gain_is_negative_infinity"]=v.valid&1?json(v.gain==0):json(nullptr);
        channel["mute"]=v.valid&2?json(v.mute!=0):json(nullptr);
        channel["solo_effective"]=v.valid&4?json(v.solo!=0):json(nullptr);
        channel["pan_normalized"]=v.valid&8?json(v.pan):json(nullptr);
        channel["pan_percent"]=v.valid&8?json(int(std::round((double(v.pan)-0.5)*200.0))):json(nullptr);
        result["channels"].push_back(std::move(channel));
    }
    result["count"]=result["channels"].size();
    result["unsupported_track_count"]=unsupported;
    result["note"]="Audio tracks and audio buses only. Indices refer to the current project snapshot; solo is effective; null is unavailable (or -inf for gain_db when gain_is_negative_infinity is true).";
    return result;
}
json dispatch (const json& request, int target)
{
	json id = request.is_object () && request.contains ("id") ? request["id"] : json (nullptr);
	auto error = [&] (int code, const char* message) {
		return json {{"jsonrpc","2.0"}, {"id", id}, {"error", {{"code", code}, {"message", message}}}};
	};
	if (request.is_discarded ()) return error (-32700, "Parse error");
	if (!request.is_object () || !request.contains ("jsonrpc") || request["jsonrpc"] != "2.0" ||
	    !request.contains ("method") || !request["method"].is_string () ||
	    (request.contains ("id") && !id.is_string () && !id.is_number_integer ()))
		return error (-32600, "Invalid Request");
	if (!request.contains ("id")) return nullptr;
	auto method = request["method"].get<std::string> ();
	auto params = request.value ("params", json::object ());
	if (!params.is_object ()) return error (-32602, "Invalid params");
	json result = json::object ();
	if (method == "initialize")
	{
		auto version = params.value ("protocolVersion", json (nullptr));
		if (!version.is_string ()) return error (-32602, "Missing protocolVersion");
		if (version != "2024-11-05" && version != "2025-03-26" && version != "2025-06-18")
			version = "2025-11-25";
		result = {{"protocolVersion", version}, {"capabilities", {{"tools", json::object ()}}},
		          {"serverInfo", {{"name","cubase-mcp"}, {"version", CUBASE_MCP_VERSION_STR}}}};
	}
	else if (method == "tools/list")
	{
		json tool = {{"name","cubase_status"}, {"description","Check Cubase host interfaces and the active project."},
		             {"inputSchema", {{"type","object"}, {"properties",json::object ()}, {"additionalProperties",false}}},
		             {"annotations", {{"readOnlyHint",true}}}};
		result["tools"] = json::array ({tool});
        if (!target || target == 15) result["tools"].push_back ({
            {"name","cubase_list_tracks"}, {"description","Read the active Cubase 15 project track names, types and folder hierarchy (supported Windows x64 builds only)."},
            {"inputSchema",{{"type","object"},{"properties",json::object ()},{"additionalProperties",false}}},
            {"annotations",{{"readOnlyHint",true}}}});
        if (!target || target == 15) result["tools"].push_back ({
            {"name","cubase_get_mixer"}, {"description","Read audio track and audio bus gain, pan, mute and effective solo in supported Windows Cubase 15 builds."},
            {"inputSchema",{{"type","object"},{"properties",json::object ()},{"additionalProperties",false}}},
            {"annotations",{{"readOnlyHint",true}}}});
	}
	else if (method == "tools/call")
	{
        if (!params.contains ("name") || !params["name"].is_string () ||
            (params.contains ("arguments") && params["arguments"] != json::object ()))
            return error (-32602, "Expected a supported read-only tool with no arguments");
        json data;
        if (params["name"] == "cubase_status") data = status (target);
        else if (params["name"] == "cubase_list_tracks" && (!target || target == 15)) data = trackList (target);
        else if (params["name"] == "cubase_get_mixer" && (!target || target == 15)) data = mixerList (target);
        else return error (-32602, "Unknown tool for this Cubase target");
        if ((params["name"] == "cubase_list_tracks" || params["name"] == "cubase_get_mixer") && data["state"] != "complete" && data["state"] != "partial")
            result["isError"] = true;
		result["content"] = json::array ({{{"type","text"}, {"text", data.dump ()}}});
		result["structuredContent"] = data;
	}
	else if (method != "ping")
		return error (-32601, "Method not found");
	return {{"jsonrpc","2.0"}, {"id",id}, {"result",std::move (result)}};
}

} // namespace

int bridgeMain (int, char**);

int main (int argc, char** argv)
{
	if (argc > 1 && std::string (argv[1]) != "--cubase" && std::string (argv[1]) != "--status")
		return bridgeMain (argc, argv);
	bool statusOnly = argc > 1 && std::string (argv[1]) == "--status";
	if (statusOnly) { --argc; ++argv; }
	int target = 0;
	if (argc == 3 && std::string (argv[1]) == "--cubase")
	{
		target = CubaseMcp::HostImage::majorSelector (argv[2]);
	}
	if (argc != 1 && !target)
	{
		std::cerr << "Usage: cubase-mcp-stdio [--status] [--cubase MAJOR]\n";
		return 2;
	}
	// The shared bridge handles reconnects even when the client starts before Cubase.
	if (!statusOnly && target != 15)
	{ // Explicit Cubase 15 uses the compatibility path even before the host starts.
	  // Offline or unknown hosts retain reconnect support through the shared bridge.
		auto host = status (target);
		if (host["cubase"].value ("entry", "") != "insert")
			return bridgeMain (argc, argv);
	}
	std::string line;
	while (std::getline (std::cin, line))
	{
		auto response = dispatch (json::parse (line, nullptr, false), target);
		if (!response.is_null ()) std::cout << response.dump () << std::endl;
	}
}
