// SPDX-License-Identifier: Apache-2.0
#pragma once

#include <windows.h>
#include <commctrl.h>
#include "host_classes.h"
#include "projectplugin_iface.h"
#include "windows_track_wire.h"
#include "windows_mixer_wire.h"

#ifdef CUBASE_MCP_STATUS_PROVIDER
#include "windows_track_snapshot.h"
#include "windows_mixer_snapshot.h"
#include <memory>
#endif

namespace CubaseMcp::Windows {

// A message-only window dispatches bounded reads on Cubase's UI thread. Status
// carries scalar flags and count; track requests use a same-owner local section.
inline constexpr wchar_t endpoint[] = L"CubaseMCP.Status.1.1AE541B1";
inline constexpr UINT getStatus = WM_APP + 0x341;
enum Flags : DWORD_PTR
{
	Ready = 1, ProjectHost = 2, HostClasses = 4, ProjectInfo = 8,
	Active = 16, Root = 32, ProjectPlugin = 64, CountKnown = 128
};
inline constexpr int countShift = 8;

#ifdef CUBASE_MCP_STATUS_PROVIDER
class StatusProvider
{
	HWND window = nullptr;
	Steinberg::FUnknown* context = nullptr; // held by SingleComponentEffect through terminate
	bool projectPlugin = false;
	bool reading = false;
	DWORD owner = 0; // the thread that made the window: only it can remove the subclass and destroy the window
	static constexpr UINT closeMessage = WM_APP + 0x342; // from this process only (SendMessage from stop)

	DWORD_PTR read ()
	{
		using namespace Steinberg;
		tresult result;
		auto host = CubaseHost::query<IProjectPluginHost> (context, IProjectPluginHost::iid, result);
		auto s = CubaseHost::readProject (context, [] (const char*, tresult) {});
		DWORD_PTR flags = Ready;
		if (projectPlugin) flags |= ProjectPlugin;
		if (host) flags |= ProjectHost;
		if (s.classes) flags |= HostClasses;
		if (s.information) flags |= ProjectInfo;
		if (s.active) flags |= Active;
		if (s.root) flags |= Root;
		if (s.count >= 0) flags |= CountKnown | (DWORD_PTR (s.count) << countShift);
		return flags;
	}

    LRESULT snapshot (WPARAM sender, LPARAM requestNonce)
    {
        using namespace Tracks;
        if (!sender || !requestNonce || uint64_t (sender) > MAXDWORD) return 0;
        const auto client = DWORD (sender);
        const auto nonce = uint64_t (requestNonce);
        Mapping wire;
        if (!wire.open (GetCurrentProcessId (), client, nonce)) return 0;
        // Never traverse against shared memory, which the caller could change
        // while the request is in flight. Work on a private bounded snapshot.
        auto output = std::make_unique<Snapshot> ();
        output->hostPid = GetCurrentProcessId ();
        output->clientPid = client;
        output->nonce = nonce;
        output->state = State::Unsupported;
        if (reading || !context) output->state = State::Busy;
        else if (!projectPlugin && Layout::supportedHost ()) {
            reading = true;
            try {
                output->state = State::NoProject;
                auto status = Steinberg::CubaseHost::readProject (context, [] (const char*, Steinberg::tresult) {},
                    [&] (Steinberg::FUnknown* root) { output->state = Layout::capture (reinterpret_cast<uintptr_t> (root), *output); });
                if (!status.information || (status.active && !status.root)) output->state = State::Unsupported;
            } catch (...) { output->state = State::Fault; output->count = 0; }
            reading = false;
        }
        if (output->state != State::Complete && output->state != State::Partial) output->count = 0;
        std::memcpy (wire.data, output.get (), sizeof (Snapshot));
        return 1;
    }
    LRESULT mixerSnapshot (WPARAM sender, LPARAM requestNonce)
    {
        if (!sender || !requestNonce || uint64_t(sender)>MAXDWORD) return 0;
        const auto client=DWORD(sender);
        const auto nonce=uint64_t(requestNonce);
        Mixer::Mapping wire;
        if (!wire.open(GetCurrentProcessId(),client,nonce)) return 0;
        auto output=std::make_unique<Mixer::Snapshot>();
        output->hostPid=output->tracks.hostPid=GetCurrentProcessId();
        output->clientPid=output->tracks.clientPid=client;
        output->nonce=output->tracks.nonce=nonce;
        output->state=Tracks::State::Unsupported;
        if (reading || !context) output->state=Tracks::State::Busy;
        else if (!projectPlugin && Tracks::Layout::supportedHost()) {
            reading=true;
            try {
                output->state=Tracks::State::NoProject;
                auto status=Steinberg::CubaseHost::readProject(context,[] (const char*, Steinberg::tresult) {},
                    [&] (Steinberg::FUnknown* root) { output->state=Mixer::Layout::capture(reinterpret_cast<uintptr_t>(root),*output); });
                if (!status.information || (status.active && !status.root)) output->state=Tracks::State::Unsupported;
            } catch (...) { output->state=Tracks::State::Fault; }
            reading=false;
        }
        if (output->state!=Tracks::State::Complete && output->state!=Tracks::State::Partial) {
            output->tracks.count=0;
            // Do not retain any partially obtained names/values in the wire
            // when the snapshot has failed.
            for (auto& row : output->tracks.rows) row=Tracks::Row{};
            for (auto& values : output->values) values=Mixer::Values{};
        }
        output->tracks.state=output->state;
        output->count=output->tracks.count;
        std::memcpy(wire.data,output.get(),sizeof(Mixer::Snapshot));
        return 1;
    }
	static LRESULT CALLBACK dispatch (HWND hwnd, UINT msg, WPARAM w, LPARAM l, UINT_PTR id, DWORD_PTR data)
	{
		auto& self = *reinterpret_cast<StatusProvider*> (data);
        if (msg == Mixer::getMixer) {
            try { return self.mixerSnapshot(w,l); } catch (...) { return 0; }
        }
        if (msg == Tracks::getTracks) {
            try { return self.snapshot (w, l); } catch (...) { return 0; }
        }
		if (msg == getStatus && !w && !l)
		{
			if (self.reading || !self.context) return 0;
			self.reading = true;
			DWORD_PTR value = 0;
			try { value = self.read (); } catch (...) {}
			self.reading = false;
			return static_cast<LRESULT> (value);
		}
		if (msg == closeMessage && w == 0x5354 && GetCurrentThreadId () == self.owner)
		{
			RemoveWindowSubclass (hwnd, dispatch, id);
			DestroyWindow (hwnd);
			return 1;
		}
		if (msg == WM_NCDESTROY)
		{
			self.window = nullptr;
			RemoveWindowSubclass (hwnd, dispatch, id);
		}
		return DefSubclassProc (hwnd, msg, w, l);
	}

public:
	bool start (Steinberg::FUnknown* ctx, bool project)
	{
		if (!ctx || window) return false;
		context = ctx;
		projectPlugin = project;
		owner = GetCurrentThreadId ();
		window = CreateWindowExW (0, L"STATIC", endpoint, 0, 0, 0, 0, 0, HWND_MESSAGE, nullptr, nullptr, nullptr);
		if (window && SetWindowSubclass (window, dispatch, 1, reinterpret_cast<DWORD_PTR> (this)))
			return true;
		stop ();
		return false;
	}

	void stop ()
	{
		context = nullptr;
		if (!window) return;
		if (GetCurrentThreadId () == owner)
		{
			RemoveWindowSubclass (window, dispatch, 1);
			DestroyWindow (window);
		}
		else
		{ // another thread cannot remove the subclass: the owner does it, or the window would keep a dangling 'this'
			DWORD_PTR done = 0;
			SendMessageTimeoutW (window, closeMessage, 0x5354, 0, SMTO_BLOCK, 5000, &done);
		}
		window = nullptr;
	}
	~StatusProvider () { stop (); }
};
#endif
} // namespace CubaseMcp::Windows
