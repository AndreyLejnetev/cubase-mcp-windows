// SPDX-License-Identifier: Apache-2.0
// Independent project class and ordinary insert control. No server or project edits.
#include "windows_status.h"
#include "cubase15_scratch_tree.h"
#include "projectplugin_iface.h"
#include "version.h"
#include "public.sdk/source/main/pluginfactory.h"
#include "public.sdk/source/vst/vstsinglecomponenteffect.h"
#include "pluginterfaces/vst/ivsthostapplication.h"
#include <windows.h>
#include <algorithm>
#include <cstdio>
#include <cstring>

using namespace Steinberg;
using namespace Steinberg::Vst;

namespace {

void record (const char* role, const char* event, tresult result = kResultOk)
{
	wchar_t path[MAX_PATH], exe[MAX_PATH] = {};
	DWORD n = GetTempPathW (MAX_PATH, path);
	if (!n || n >= MAX_PATH || wcscat_s (path, L"CubaseMCPProbe.log") != 0)
		return;
	GetModuleFileNameW (nullptr, exe, MAX_PATH - 1);
	const wchar_t* name = wcsrchr (exe, L'\\');
	SYSTEMTIME t;
	GetSystemTime (&t);
	FILE* f = nullptr;
	if (_wfopen_s (&f, path, L"a") == 0)
	{
		fprintf (f, "%04u-%02u-%02uT%02u:%02u:%02uZ %ls pid=%lu %s %s 0x%08X\n",
		         t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond,
		         name ? name + 1 : exe, GetCurrentProcessId (), role, event, unsigned (result));
		fclose (f);
	}
}

// Read only the interface pointer returned by the already verified host query.
// These are local diagnostic candidate offsets, never passed to a call or MCP client.
bool readLocal (const void* at, void* out, size_t size)
{
    SIZE_T n = 0;
    return at && ReadProcessMemory (GetCurrentProcess (), at, out, size, &n) && n == size;
}

void moduleCandidate (const char* role, const char* label, const void* address, bool executable)
{
    MEMORY_BASIC_INFORMATION mem {};
    if (!address || !VirtualQuery (address, &mem, sizeof mem) || mem.State != MEM_COMMIT ||
        mem.Type != MEM_IMAGE || (mem.Protect & (PAGE_GUARD | PAGE_NOACCESS)) ||
        (executable && !(mem.Protect & (PAGE_EXECUTE | PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY)))) {
        record (role, label, kResultFalse);
        return;
    }
    HMODULE module = nullptr;
    if (!GetModuleHandleExW (GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                             reinterpret_cast<LPCWSTR> (address), &module)) {
        record (role, label, kResultFalse);
        return;
    }
    wchar_t path[MAX_PATH] {};
    if (!GetModuleFileNameW (module, path, MAX_PATH - 1)) {
        record (role, label, kResultFalse);
        return;
    }
    const wchar_t* name = wcsrchr (path, L'\\');
    char event[256] {};
    auto offset = reinterpret_cast<uintptr_t> (address) - reinterpret_cast<uintptr_t> (module);
    std::snprintf (event, sizeof event, "%s module=%ls rva=0x%llX semantic=unverified",
                   label, name ? name + 1 : path, static_cast<unsigned long long> (offset));
    record (role, event);
}

// A second, bounded metadata-only observation of folder children. This runs
// solely after the original one-shot scratch count succeeded and is never part
// of the production plugin. No unknown function pointers are invoked.
struct NestedShape { unsigned parent; Cubase15Scratch::ChildShape shape; };
unsigned inspectNested (uintptr_t root, NestedShape* results) {
    using namespace Cubase15Scratch;
    namespace Layout = CubaseMcp::Windows::Tracks::Layout;
    const auto base = reinterpret_cast<uintptr_t> (GetModuleHandleW (nullptr));
    if (!rootChain (root, base)) return 0;
    using PointerCall = uintptr_t (*) (uintptr_t);
    using VoidCall = void (*) (uintptr_t);
    using ReleaseCall = uint32_t (*) (uintptr_t);
    const auto it = reinterpret_cast<PointerCall> (base + 0x315F400) (root);
    if (!iteratorChain (it, base)) return 0;
    const auto first = reinterpret_cast<VoidCall> (base + 0x316F6F0);
    const auto next = reinterpret_cast<PointerCall> (base + 0x311DB50);
    const auto release = reinterpret_cast<ReleaseCall> (base + 0x1D99448);
    first (it);
    unsigned n = 0;
    for (unsigned parent = 0; parent < 128 && n < 128; ++parent) {
        const auto child = next (it);
        if (!child) break;
        if (!Layout::folderChain (child, base)) continue;
        ChildShape shapes[128] {};
        const auto count = readCount (child, base, shapes);
        if (count.result != Result::Complete) break;
        for (unsigned i = 0; i < count.count && n < 128; ++i) results[n++] = {parent,shapes[i]};
    }
    release (it);
    return n;
}
unsigned guardedNested (uintptr_t root, NestedShape* results) {
    __try { return inspectNested (root, results); }
    __except (EXCEPTION_EXECUTE_HANDLER) { return 0; }
}
void observeRootLayout (const char* role, FUnknown* root)
{
    // Do not sample mock objects, validator instances or the scanner.
    wchar_t exe[MAX_PATH] {};
    GetModuleFileNameW (nullptr, exe, MAX_PATH - 1);
    auto name = wcsrchr (exe, L'\\');
    if (_wcsicmp (name ? name + 1 : exe, L"Cubase15.exe") != 0) return;
    const void* const* table = nullptr;
    if (!readLocal (root, &table, sizeof table) || !table) {
        record (role, "root.layout.unreadable", kResultFalse);
        return;
    }
    moduleCandidate (role, "root.table.candidate", table, false);
    // New capability stays disabled unless the one-shot scratch marker is present.
    Cubase15Scratch::ChildShape shapes[128] {};
    auto count = CubaseMcp::Windows::Tracks::Layout::supportedHost () ? Cubase15Scratch::attempt (reinterpret_cast<uintptr_t> (root), shapes) : Cubase15Scratch::Count {Cubase15Scratch::Result::NotArmed, 0};
    if (count.result != Cubase15Scratch::Result::NotArmed) {
        char result[96] {};
        std::snprintf (result, sizeof result, "scratch.tree.%s count=%u", Cubase15Scratch::resultName (count.result), count.count);
        record (role, result, count.result == Cubase15Scratch::Result::Complete ? kResultOk : kResultFalse);
        if (count.result == Cubase15Scratch::Result::Complete) {
            for (unsigned i = 0; i < count.count; ++i) {
                char child[1024] {};
                std::snprintf (child, sizeof child, "scratch.child.%u secondary=0x%llX primary=0x%llX nameCandidate=0x%llX nodeTable=0x%llX nodeNameCandidate=0x%llX stringTable=0x%llX stringReadCandidate=0x%llX fixtureNameMatch=%u encoding=%u routingTable=0x%llX routingSlot=0x%llX channelTable=0x%llX channelInterface=0x%llX controller=0x%llX controllerLookup=0x%llX binding=0x%llX bindingLookup=0x%llX registry=0x%llX valueTables=[0x%llX,0x%llX,0x%llX,0x%llX,0x%llX,0x%llX] lookupTables=[0x%llX,0x%llX,0x%llX,0x%llX] valid=%u gain=%.6f mute=%.0f solo=%.0f panNorm=%.6f",
                    i, static_cast<unsigned long long> (shapes[i].secondaryTableRva),
                    static_cast<unsigned long long> (shapes[i].primaryTableRva),
                    static_cast<unsigned long long> (shapes[i].nameSlotRva),
                    static_cast<unsigned long long> (shapes[i].nodeTableRva),
                    static_cast<unsigned long long> (shapes[i].nodeNameSlotRva),
                    static_cast<unsigned long long> (shapes[i].stringTableRva),
                    static_cast<unsigned long long> (shapes[i].stringReadSlotRva),
                    shapes[i].fixtureNameMatch, shapes[i].encoding, static_cast<unsigned long long>(shapes[i].routingTableRva), static_cast<unsigned long long>(shapes[i].routingSlotRva), static_cast<unsigned long long>(shapes[i].channelTableRva), static_cast<unsigned long long>(shapes[i].channelInterfaceTableRva), static_cast<unsigned long long>(shapes[i].controllerTableRva), static_cast<unsigned long long>(shapes[i].controllerLookupRva), static_cast<unsigned long long>(shapes[i].bindingTableRva), static_cast<unsigned long long>(shapes[i].bindingLookupRva), static_cast<unsigned long long>(shapes[i].registryTableRva), static_cast<unsigned long long>(shapes[i].valueTables[0]), static_cast<unsigned long long>(shapes[i].valueTables[1]), static_cast<unsigned long long>(shapes[i].valueTables[2]), static_cast<unsigned long long>(shapes[i].valueTables[3]), static_cast<unsigned long long>(shapes[i].valueTables[4]), static_cast<unsigned long long>(shapes[i].valueTables[5]), static_cast<unsigned long long>(shapes[i].lookupTables[0]), static_cast<unsigned long long>(shapes[i].lookupTables[1]), static_cast<unsigned long long>(shapes[i].lookupTables[2]), static_cast<unsigned long long>(shapes[i].lookupTables[3]), shapes[i].mixerValid, double(shapes[i].mixerValues[0]), double(shapes[i].mixerValues[1]), double(shapes[i].mixerValues[2]), double(shapes[i].mixerValues[3]));
                record (role, child);
            }
        }
    }
    if (count.result == Cubase15Scratch::Result::Complete) {
        NestedShape nested[128] {};
        const auto n = guardedNested (reinterpret_cast<uintptr_t> (root), nested);
        for (unsigned i = 0; i < n; ++i) {
            char event[1024] {};
            const auto& s = nested[i].shape;
            std::snprintf (event, sizeof event, "scratch.nested.%u parent=%u secondary=0x%llX primary=0x%llX nameCandidate=0x%llX nodeTable=0x%llX nodeName=0x%llX stringTable=0x%llX stringRead=0x%llX match=%u routingTable=0x%llX routingSlot=0x%llX channelTable=0x%llX channelInterface=0x%llX controller=0x%llX controllerLookup=0x%llX binding=0x%llX bindingLookup=0x%llX registry=0x%llX valueTables=[0x%llX,0x%llX,0x%llX,0x%llX,0x%llX,0x%llX] lookupTables=[0x%llX,0x%llX,0x%llX,0x%llX] valid=%u gain=%.6f mute=%.0f solo=%.0f panNorm=%.6f",
                i, nested[i].parent, static_cast<unsigned long long> (s.secondaryTableRva),
                static_cast<unsigned long long> (s.primaryTableRva), static_cast<unsigned long long> (s.nameSlotRva),
                static_cast<unsigned long long> (s.nodeTableRva), static_cast<unsigned long long> (s.nodeNameSlotRva),
                static_cast<unsigned long long> (s.stringTableRva), static_cast<unsigned long long> (s.stringReadSlotRva), s.fixtureNameMatch,
                static_cast<unsigned long long> (s.routingTableRva), static_cast<unsigned long long> (s.routingSlotRva), static_cast<unsigned long long> (s.channelTableRva), static_cast<unsigned long long> (s.channelInterfaceTableRva), static_cast<unsigned long long>(s.controllerTableRva), static_cast<unsigned long long>(s.controllerLookupRva), static_cast<unsigned long long>(s.bindingTableRva), static_cast<unsigned long long>(s.bindingLookupRva), static_cast<unsigned long long>(s.registryTableRva), static_cast<unsigned long long>(s.valueTables[0]), static_cast<unsigned long long>(s.valueTables[1]), static_cast<unsigned long long>(s.valueTables[2]), static_cast<unsigned long long>(s.valueTables[3]), static_cast<unsigned long long>(s.valueTables[4]), static_cast<unsigned long long>(s.valueTables[5]), static_cast<unsigned long long>(s.lookupTables[0]), static_cast<unsigned long long>(s.lookupTables[1]), static_cast<unsigned long long>(s.lookupTables[2]), static_cast<unsigned long long>(s.lookupTables[3]), s.mixerValid, double(s.mixerValues[0]), double(s.mixerValues[1]), double(s.mixerValues[2]), double(s.mixerValues[3]));
            record (role,event);
        }
    }
    // Candidate logging below does not invoke any functions; the gated test above is separate.
    for (int slot : {0, 1, 2, 28}) {
        const void* target = nullptr;
        char label[64] {};
        std::snprintf (label, sizeof label, "root.slot%d.candidate", slot);
        auto at = reinterpret_cast<uintptr_t> (table) + sizeof (void*) * slot;
        if (readLocal (reinterpret_cast<void*> (at), &target, sizeof target))
            moduleCandidate (role, label, target, true);
        else
            record (role, label, kResultFalse);
    }
}

class Probe final : public SingleComponentEffect, public IProjectPlugin, public IProjectPlugin2
{
	const char* role;
	CubaseMcp::Windows::StatusProvider provider;
	explicit Probe (const char* role) : role (role) { record (role, "created"); }

public:
	static FUnknown* project (void*) { return static_cast<IAudioProcessor*> (new Probe ("project")); }
	static FUnknown* control (void*) { return static_cast<IAudioProcessor*> (new Probe ("insert")); }

	tresult PLUGIN_API initialize (FUnknown* context) override
	{
		auto r = SingleComponentEffect::initialize (context);
		record (role, "initialize", r);
		if (r != kResultOk)
			return r;
		addAudioInput (STR16 ("In"), SpeakerArr::kStereo);
		addAudioOutput (STR16 ("Out"), SpeakerArr::kStereo);
		if (context)
		{
			check<IHostApplication> (context, "IHostApplication");
			check<IProjectPluginHost> (context, "IProjectPluginHost");
			checkProject (context, "initialize.IHostClasses");
			provider.start (context, !std::strcmp (role, "project"));
		}
		else
			record (role, "no-context", kInvalidArgument);
		return kResultOk;
	}

	tresult PLUGIN_API setComponentHandler (IComponentHandler* handler) override
	{
		auto result = SingleComponentEffect::setComponentHandler (handler);
		if (result == kResultOk && handler)
			checkProject (handler, "handler.IHostClasses");
		return result;
	}

	IPlugView* PLUGIN_API createView (FIDString name) override
	{
		// During project restore, initialize may run before the project becomes active.
		if (getHostContext () && name && !std::strcmp (name, ViewType::kEditor))
			checkProject (getHostContext (), "editor.IHostClasses");
		return SingleComponentEffect::createView (name);
	}

	tresult PLUGIN_API terminate () override
	{
		provider.stop ();
		return SingleComponentEffect::terminate ();
	}

	void checkProject (FUnknown* context, const char* event)
	{
		auto status = CubaseHost::readProject (context, [&] (const char* step, tresult result) {
			record (role, std::strcmp (step, "IHostClasses") ? step : event, result);
		}, [&] (FUnknown* root) { observeRootLayout (role, root); });
		if (status.information)
		{
			char countEvent[64];
			std::snprintf (countEvent, sizeof countEvent, "projectCount=%d", int (status.count));
			record (role, countEvent, status.count < 0 ? kInternalError : kResultOk);
		}
	}

	template<class T> void check (FUnknown* context, const char* what)
	{
		tresult result;
		CubaseHost::query<T> (context, T::iid, result);
		record (role, what, result);
	}

	tresult PLUGIN_API queryInterface (const TUID iid, void** obj) override
	{
		if (FUnknownPrivate::iidEqual (iid, IProjectPlugin::iid))
		{
			record (role, "host-queried-IProjectPlugin");
			*obj = static_cast<IProjectPlugin*> (this);
		}
		else if (FUnknownPrivate::iidEqual (iid, IProjectPlugin2::iid))
		{
			record (role, "host-queried-IProjectPlugin2");
			*obj = static_cast<IProjectPlugin2*> (this);
		}
		else
			return SingleComponentEffect::queryInterface (iid, obj);
		addRef ();
		return kResultOk;
	}
	REFCOUNT_METHODS (SingleComponentEffect)
	void PLUGIN_API projectPluginReserved0 () override {}
	int32 PLUGIN_API projectPluginFlag () override { return 1; }

	tresult PLUGIN_API process (ProcessData& data) override
	{
		if (!data.numInputs || !data.numOutputs || data.numSamples <= 0)
			return kResultOk;
		auto& in = data.inputs[0];
		auto& out = data.outputs[0];
		if (data.symbolicSampleSize != kSample32)
			return kResultFalse;
		for (int32 c = 0; c < std::min (in.numChannels, out.numChannels); ++c)
			if (in.channelBuffers32[c] != out.channelBuffers32[c])
				std::memcpy (out.channelBuffers32[c], in.channelBuffers32[c], data.numSamples * sizeof (Sample32));
		out.silenceFlags = in.silenceFlags;
		return kResultOk;
	}
};
} // namespace

BEGIN_FACTORY_DEF (CUBASE_MCP_VENDOR, "https://github.com/johannhartmann/cubase-mcp", "")
	DEF_CLASS2 (INLINE_UID (0x55DA4009, 0x104A4BCA, 0xA72A7FDC, 0x52CC1F93), PClassInfo::kManyInstances,
	            CUBASE_PROJECT_PLUGIN_CLASS, "MCP Project Probe", Vst::kDistributable, "Fx",
	            CUBASE_MCP_VERSION_STR, kVstVersionString, Probe::project)
	DEF_CLASS2 (INLINE_UID (0x08DB20A3, 0x63234104, 0xABB749EE, 0x038E53B1), PClassInfo::kManyInstances,
	            kVstAudioEffectClass, "MCP Insert Probe", Vst::kDistributable, "Fx|Tools",
	            CUBASE_MCP_VERSION_STR, kVstVersionString, Probe::control)
END_FACTORY

bool InitModule () { record ("module", "loaded"); return true; }
bool DeinitModule () { return true; }
