# Windows / Cubase 15 compatibility workstream (development plan)

Status: read-only alpha candidate verified on Cubase Pro 15.0.6.139 Windows x64; no editing or broader host compatibility is claimed.
Base: upstream `fc883e1599745bb35202fdb93704a938e682b97a` (1.0.3 source).
Target: Windows x64, Cubase Pro 15 first; preserve existing Cubase 16 and macOS paths.

## Existing evidence

- Upstream `docs/windows.md` records live Cubase 16 tests, and an experimental
  Cubase Pro 15.0.40.324 diagnostic insert. The 15 insert obtains
  `IHostClasses` and an active project, but the tested context does not expose
  `IProjectPluginHost`. It has not been demonstrated to edit or render audio.
- On Windows, `source/plugin.cpp` starts the existing status provider and
  returns early for a mixer insert. Do not remove that guard merely to make
  an MCP endpoint appear. A connection is not proof of safe editing.
- The documented Steinberg MIDI Remote API 1.3 is available starting with
  Cubase 15.0.20. It is an alternative for capabilities that the Cubase 15
  extension genuinely cannot provide; do not make a fake full-project API.
- Upstream has native runtime dependency validation and portable tests.
  Maintain those boundaries; use host evidence, not hardcoded version gates.

## Milestones and acceptance

1. **Build baseline.** Install a supported x64 MSVC/Windows SDK/CMake
   toolchain only with approval. Run upstream offline suite and VST3
   validator against the unmodified commit. Record the toolchain, SDK commit,
   and exact Cubase version. Use `scripts/windows_port_preflight.ps1`
   to inventory prerequisites without touching the DAW.
2. **Isolated 15 investigation.** Use a disposable empty project, with
   explicit observe-only permissions. Check status provider lifecycle and
   actual IHostClasses/project context. No arbitrary native method calls,
   no fixed RVA shortcuts and no arbitrary debug/JSON requests. Observe
   legitimate publicly documented MIDI Remote capabilities and determine
   which interface dependencies are verified. Preserve distinction between
   read-only diagnostic, unavailable tool and verified edit.
3. **Implement first useful edit path.** Prove the read-back of track
   identity/volume/pan/mute/solo and named EQ/plugin parameters against
   a scratch project before enabling any writes. Refuse missing/ambiguous
   capabilities. Implement explicit permissions, safe undo/revert/change
   scope, and do not activate an edit-enabled server merely because someone
   opens a project containing an insert. Avoid writes on the audio thread.
4. **Verify real output.** Import an original synthetic test tone to a
   disposable project; measure the baseline and a -6 dB level change;
   compare exported PCM and measured peak (expected -6 dB within tolerance).
   Test specified EQ on a known test signal; verify gain change in the target
   band, no accidental changes to other channels, and restoration.
   Exercise MIDI, marker, import/export, save-copy, and project switching
   separately, as their actual supported paths become available.
   A mock or UI display cannot pass a real-output acceptance test.
5. **Compatibility.** Re-run upstream 16 tests unchanged on an actual
   Cubase 16 Windows host when available. Run portable and platform-specific
   tests including absent interfaces, unknown builds and rejected writes.
   Never represent a version as verified based on a test on another host.
6. **Publication.** Keep upstream license, NOTICE, copyright and history;
   mark modifications and unofficial status. Add reproducible build
   instructions, test evidence, compatibility matrix, and release notes.
   Review the entire diff, remove personal paths, audio/project files,
   credentials and secrets. Publish a GitHub fork or focused Pull Requests
   only after the user approves the reviewed release. Do not reuse upstream
   signing identity or distribute Steinberg proprietary binaries.

## Sources

- https://github.com/johannhartmann/cubase-mcp/blob/main/docs/windows.md
- https://github.com/johannhartmann/cubase-mcp/blob/main/docs/compatibility.md
- https://github.com/johannhartmann/cubase-mcp/blob/main/CONTRIBUTING.md
- https://steinbergmedia.github.io/midiremote_api_doc/versions/

### Static dependency inventory on any installed x64 build

The new diagnostic intentionally does not compare the image to the reference
RVA table. From an x64 Release build, run:

```powershell
.\build\vs\bin\Release\cubase-mcp-windows-image-inventory.exe 'C:\Program Files\Steinberg\Cubase 15\Cubase15.exe'
```

This opens the file read-only, maps it as an image without executing it, and
uses the upstream dependency resolver to report status for the existing
fingerprints. No pointers, offsets, bytes, installed file paths or music are
included in the output. A resolved pattern demonstrates static evidence only;
it does not establish a callable interface or live feature support. Missing
or ambiguous patterns remain unavailable until independently investigated.
The invalid-image CTest checks that non-PE inputs are refused.

## Local baseline results (2026-12-26)

- Windows x64; MSVC 19.44.35230, CMake 3.31.6, Windows SDK 10.0.26100.0.
- Upstream source fc883e1599745bb35202fdb93704a938e682b97a with pinned VST3 SDK
  3cdf9ca5d1f5b1b21e0a86832aa4abe55607bd96: Release build and all 13 CTest
  cases passed. The added read-only inventory brings the suite to 14/14.
- Static inventory of installed Cubase 15.0.6.139: 46 of 135 existing pattern
  identifiers resolved by code evidence; 89 unresolved. The 23 method groups
  are not live tested. SHA-256 of the host executable was identical before
  and after the inventory. No executable host code was run. This does not
  certify any editing or rendering operation.
- Steinberg VST3 validator: diagnostic probe module, 47 passed / 0 failed.
- No Cubase 16 installation was detected locally. The 16-compatible stdio
  and portable tests ran but do not constitute a live Cubase 16 regression.
- Next step: user-approved diagnostic probe on a new disposable Cubase 15
  project, followed by capability-specific validation before enabling edits.

## Live Cubase 15.0.6.139 diagnostic (2026-12-26)

- Installed only the locally built `CubaseMCPProbe.vst3` temporarily in
  the per-user VST3 location. Scanner and actual Cubase process loaded it.
- New empty project: no existing projects or audio content opened. Right-zone
  tab setup exposed VSTi, Media, CR and Meter only; the Project Probe was not
  offered in this tested configuration.
- Insert Probe on Stereo Out, both initialization and editor queries:
  `IHostApplication`, `IHostClasses`, `IProjectInformation`, active project,
  `IProjectObject2` succeeded (0x00000000). `IProjectPluginHost` and handler
  `IHostClasses` returned E_NOINTERFACE (0x80004002).
- Actual JSON-RPC `tools/call` / `cubase_status` through `--status` returned
  `connected=true`, `major=15`, `entry=insert`, `project.count=1`,
  `project.open=true`. `--status --cubase 15` matched automatic selection;
  targeting 16 with only 15 running returned `connected=false`.
- Normal stdio tool enumeration for the 15 insert exposes only
  `cubase_status` with readOnlyHint. This is diagnostic compatibility,
  not track enumeration, editing, transport, mixing, or export support.
- Closed the disposable project without saving and quit the DAW. Verified only
  the temporary probe bundle was removed and status subsequently disconnected.
  No existing project, audio driver, or installed third-party plug-in changed.

The next implementation milestone is capability-gated read-only project/track
inspection, with real in-host evidence for each call and a separate scratch
fixture. Do not enable the Cubase 16 native edit path solely because an insert
can resolve `IProjectObject2`. Missing static patterns remain unavailable.

### ABI gate for the next milestone

Review of the existing Windows resolver: for `I*` interface methods,
`Abi::slotOf` checks whether the existing reference-slot entry points into
executable image memory, then caches that address. It does not independently
prove that the method at the slot retains its meaning or signature. For the
new 15 insert path, that is insufficient to authorize `children`, iterator
`first`/`next`, name or mixer methods. An IID match is not a semantic witness.

The next probe should first gather read-only RTTI/code evidence for the actual
root receiver and iterator chain without invoking unverified virtual methods.
Only after confirming signatures and return ownership should the gated probe
read the root's children. Limit enumeration, reject null/unexpected objects,
release verified owned interfaces, and log categories/counts only in scratch.
Use two distinct fixtures (empty, and manually authored dummy audio/MIDI/folder
tracks), compare exact order/count/type with the UI, test project close and
switch, and refuse all unknown layouts. This preserves current 16 behavior
and avoids turning a successful status handshake into a false edit capability.

## Phase 2 diagnostics (2026-12-26)

- Extended the standalone x64 read-only image inventory with RTTI/PE section
  structural observations for project root, object and iterator interfaces.
  The installed Cubase 15 executable returned no matching named RTTI tables;
  this is not evidence that the interfaces are unavailable, because the prior
  live query succeeded. Structural observations do not verify method semantics.
- Added a diagnostic-probe-only root observer. After the previously validated
  `IProjectObject2` query, it checks readable table candidates with
  `ReadProcessMemory` in its own process and logs their module-relative
  positions (locally only). It never calls the candidate `children` slot.
  No production edit command or new MCP capability is exposed.
- Release build, 14/14 CTest cases and 47/47 Steinberg VST3 validation passed.
- The second isolated live test is for locating the implementation module and
  candidate receiver structure; do not infer working track enumeration from it.

### Phase 2 live observation and bounded first read

- Synthetic PE structural test passed, raising CTest to 15/15. The test
  confirms preferred-image pointer normalization, secondary interface matching,
  refusal of invalid locators and exact slot limits without host code execution.
- R2 actual Cubase 15.0.6.139: the root interface's secondary table and sampled
  slots resolved to the same module-relative candidates on initialization and
  editor opening; MCP status continued to report connected=true and one project.
- Offline disassembly of the observed root table's candidate traced five
  constructor references to the root's primary/secondary tables; the candidate
  forwards to the root's node and a new iterator allocation. The iterator's
  reset/advance and refcount paths independently match the expected semantics.
  The installed image lacks named RTTI at this table, so generic RTTI-only
  support would incorrectly reject this host. No addresses are used for production.
- Created `build/vs/scratch-probe-15-r2/MCP_Probe_Scratch.cpr` as a local,
  ignored, empty fixture with the diagnostic insert for reproducible testing.
- A test-only x64 header now validates the exact root/node/iterator tables and
  SHA-256 witnesses before a bounded, one-shot root-object count. It requires a
  manually created per-process arm marker, never logs track names/audio,
  never edits the project, and refuses unknown code. The marker is consumed
  before invocation. This experiment is NOT an enabled production MCP tool.
- Rebuilt the diagnostic bundle; 15/15 CTest and 47/47 VST3 validator tests passed.

### Confirmed live root enumeration (2026-12-26)

- Exact installed host file SHA-256 verified before launch; temporary Probe
  built and validated (15/15 CTest, 47/47 VST3 validator).
- Scratch fixture opened with one-shot arm marker: root child count **1**,
  matching the visible Input/Output folder. `scratch.tree.complete` and MCP
  `connected=true` were observed in the actual Cubase process.
- Added exactly two empty audio tracks through the project UI (Audio 01 and
  Audio 02, no clips, no recording). Armed again and reopened the Probe editor.
  Root child count **3**, matching the folder plus both tracks. Status still
  connected and Cubase responded normally. Both arm files were consumed.
- Closed the scratch project without saving the two temporary tracks; the
  original empty fixture remains available, ignored by Git. Quit Cubase,
  removed the verified temporary probe bundle, and checked disconnection.
- This confirms live root iteration on this exact build, but not nested track
  enumeration, names/types, channel parameters, transport, write or export.
  The diagnostic count is not yet a production MCP tool. Next: collect the
  returned child interface variants and confirm name/type getters per variant;
  then implement a stable, bounded read-only MCP snapshot with explicit
  capability/refusal diagnostics and verify its results against the project UI.

## Release policy (agreed 2026-12-26)

- Publish the first public Windows port as **v0.1.0-alpha** only after a stable,
  reproducible read-only project/track inspection path is verified on Cubase 15.
  The diagnostic probes and their experimental guards are not a public release.
- Increment minor versions for independently tested new capabilities and patch
  versions for fixes. Use prerelease labels where compatibility remains
  experimental. Reserve **v1.0.0** for tested production-grade support on both
  targeted host versions, with the compatibility matrix stating exact builds.
- Public README, source comments, release notes, changelog, issues and
  compatibility documentation are in English. Preserve the upstream Apache
  license, notices, attribution and commit history. Publish to the user's
  GitHub account only after inspection of the release diff and artifacts;
  never publish user projects, private logs, installed binaries or credentials.

## Phase 3: Track surface and name evidence (2026-12-26)

- In a disposable, manually authored project, the root iterator returned four
  objects in the same order as the UI: Input/Output, Audio 01, MIDI 01 and
  Folder 01. The audio, MIDI, and folder receiver shapes are distinct; the
  Input/Output object shares the folder shape and cannot be distinguished by
  that shape alone. No nested enumeration or other kind is claimed.
- Saved `build/vs/scratch-probe-15-r2/MCP_Probe_Scratch_Types.cpr`, ignored by
  Git. The project is silent; it contains no music, no recorded clips, and no
  personal project data. Reopening it in new Cubase processes reproduced the
  same four shapes and name-receiver chain in original order.
- Each step was gated by independently checked local code hashes, precise
  object/table pairs and a consumed per-process marker. The node and embedded
  string slots are now corroborated by the actual host, not inferred merely
  from the upstream SDK or the Windows vtable index.
- The string getter may convert the backing encoding in place. The final
  diagnostic therefore uses bounded direct reads of verified string fields,
  compares only the four known fixture labels, and records the match numbers
  and encoding, never arbitrary project names. This is diagnostic only;
  ordinary MCP still exposes status, not a production track-list tool.
- The next milestone is a tested, capability-gated read-only snapshot with
  bounded Unicode conversion, unknown-object reporting, nested-folder and
  project lifecycle checks, and safe handling of unsupported host builds.
### Phase 3 final live result

- Cubase 15.0.6.139, independent process, final one-shot fixture match:
  Input/Output (folder shape), Audio 01 (audio shape), MIDI 01 (MIDI shape),
  Folder 01 (folder shape). All **4/4** exact names and their ordering matched
  on screen. The four names were stored as UTF-16. No host string conversion
  call was made and the project remained responsive.
- Final diagnostic build passed **15/15 CTest** and **47/47 VST3 validator**
  cases. Arm marker consumed; Cubase quit normally; the temporary probe was
  removed. No user music session was opened. No new public release yet.
## Phase 4: Local Windows track-list tool (2026-12-26)

- Added `cubase_list_tracks` to the explicit `--cubase 15` stdio compatibility
  server. All reads occur on the Cubase UI thread; the result is a fixed-size
  local same-owner Windows mapping protected by an explicit user SID ACL and
  random request nonce. The host builds a private snapshot before sending it.
- The current exact version gate is Cubase Pro 15.0.6.139 Windows x64, with
  method hashes and runtime receiver/iterator checks. It is not a blanket
  claim of compatibility across Cubase 15 or Windows 16. The snapshot reports
  unknown types, invalid names, incompleteness and disconnected hosts instead
  of presenting guessed data. Limits: 256 objects, 8 levels, 256 UTF-16 units
  per name. Indices are temporary within a single snapshot, never edit IDs.
- Host-independent tests cover Unicode, input bounds, unknown hosts, the
  same-owner mapping and malformed wire data. Stdio protocol tests verify
  tool advertisement only for the 15 selector. The real MCP request returned
  explicit `disconnected` when the test project was closed.
- Live test using the production snapshot provider compiled into the Probe
  insert: four verified object names matched the project, including a MIDI
  track renamed `MIDI Тест 音` with Cyrillic and CJK characters and moved under
  Folder 01. The JSON name and parent index matched exactly. Closing the
  project returned no cached tracks; reopening the separate original fixture
  returned its original MIDI 01 at root. A system Stereo Out row was properly
  represented as unknown pending its separate ABI verification.
- Production DLL VST3 validation revealed a pre-existing component/controller
  state mismatch for the standard Bypass parameter. Introduced a small,
  versioned component state that synchronizes both values and accepts legacy
  empty state. All 47 validator checks then passed on both plugin bundles.
- Test fixtures remain in the ignored build directory: `MCP_Probe_Scratch_Types.cpr`
  and `MCP_Scratch_TrackSnapshot.cpr`. No personal session or audio was loaded.
  The actual production insert class was built and validated; manually replacing
  the Probe in the Cubase insert menu remains a separate live integration test.
### System bus follow-up

- Expanded Input/Output in the Cubase project UI and verified the previously
  unknown child was Stereo Out. A separate one-shot metadata probe established
  its receiver table pair, project-node/string chain and exact name match.
- Added `audio_bus` as a distinct recognized type. Its name is the stored
  project-node name, not a mutable device/mixer routing alias; the tool provides
  `name_source: project_node`. No potentially mutating string conversion or
  device alias getter is invoked. All unrecognized classes remain explicit.
- Final build passed 16/16 CTest and 47/47 VST3 checks on each bundle. The
  actual production plugin class has not yet been inserted in a live project;
  the shared reader and stdio transport are exercised through the Probe.
### Final integrated read-only fixture result

- Fresh process, no diagnostic arm marker, ordinary MCP `tools/call` request:
  the saved nested Unicode fixture returned `state: complete`, `complete: true`
  and all five objects, in the correct traversal order, on three consecutive
  independent calls. Input/Output and Folder 01 were folders, Stereo Out was
  an audio bus with parent 0, Audio 01 was audio, and `MIDI Тест 音` was MIDI
  with parent 3. All names/types and the hierarchy matched the visible project.
- Final Cubase quit normally; the temporary Probe and production test bundles
  were both removed. A new request returned disconnected with an empty list.
- No publication yet. Before the alpha release, complete a production insert
  class smoke test independent of the Probe, document supported/unknown track
  classes and build reproducibility, and audit release files for personal data.
## Production Insert live smoke test (2026-12-27)

- Installed the locally built production Cubase MCP Insert only (the Probe was
  absent). Loaded a disposable copy of the nested Unicode scratch project and
  replaced its missing Probe with the production Insert on Stereo Out.
- A real MCP status call confirmed connected=true, major 15, entry=insert,
  one open project, and the expected host interfaces. Four independent track
  calls returned complete=true, count=5, exact fixture names/types/parent indices.
- Cubase remained responsive. Saved only the isolated scratch copy and quit
  normally; the temporary plugin was removed. Fresh MCP call returned
  disconnected and an empty list. No music or personal project was opened.
- This confirms the production class entry path. Other host builds, editions,
  track kinds and write/render operations remain unverified. See the separate
  alpha quick start for supported usage and build instructions.

## Phase 3: mixer read-only diagnostic (2026-12-27)

- Tested on the exact Cubase Pro 15.0.6.139 Windows x64 build in a separate,
  disposable copy of the nested/Unicode fixture. No personal music project was
  opened. The released production insert and MCP wire remain unchanged.
- Static code review and successive metadata-only Probe passes verified the audio
  track and output bus receiver/table chains, including the controller's
  name-based lookup. During insert initialization the routing object can exist
  before its channel is assigned; a later UI-thread request after loading must
  report unavailable rather than interpreting zero as a valid parameter.
- The first candidate binding registry was observed on both channels. A bounded
  direct registry lookup found no existing bindings for the requested mixer
  keys. The full controller lookup is not generally pure: some unrelated keys
  lazily allocate wrappers. The experimental Probe therefore uses only four
  fixed names, exact receiver table pairs, operation-specific code witnesses,
  known scratch names and the consumed one-shot arm file. It never uses an
  edit protocol, sets a value or exposes a caller-controlled lookup selector.
  The fixed host lookup returned all four borrowed binding objects on each
  of Audio 01 and Stereo Out. The observed getter semantics were verified
  separately: linear gain, normalized pan, and Boolean mute/solo bits.
- Live fixture initial values: both channels at 0.00 dB (gain 1.000000),
  center (pan 0.500000), mute false, solo false. Both four-field validity masks
  were 15. The gain reader obtains the host's actual gain (not the fader position).
- After **manual MixConsole UI** changes, Audio 01 at -6.00 dB and L59 with
  mute enabled returned gain 0.501187, normalized pan 0.205128, mute true and
  solo false. Stereo Out remained unchanged. After manually clearing mute,
  enabling Audio 01 solo and setting Stereo Out independently to -3.00 dB,
  Audio 01 returned the same gain/pan, mute false, solo true; Stereo Out
  returned gain 0.707946, centered pan, mute false, solo true. The latter is
  the effective propagated solo state seen in Cubase, not a direct user-only
  toggle on the bus. Cubase remained responsive throughout all three readbacks.
- Calculated dB from the gain matches the UI to 0.01 dB; pan normalized to
  [-100,100] rounds to -59. No fabricated zero, no audio render, no API writes.
  Read-only diagnostic evidence is limited to the tested audio and output-bus
  types on this exact build. CTest 16/16, Steinberg VST3 validator 47/47.
- Next milestone: extract a dedicated, per-operation production mixer reader
  and versioned same-user IPC command (`cubase_get_mixer`). Preserve the v1 track
  wire and unsupported behavior for other kinds/builds. Handle project load,
  absence of mixer channel, unsupported panner modes, faults and effective
  solo semantics explicitly; test independent channel states, unavailable
  project, repeated calls and production Insert before a new public prerelease.
  There is no production mixer command or new public version yet.

## Phase 4: production read-only mixer command (2026-12-27)

- Dedicated `cubase_get_mixer` through the Cubase 15 Insert compatibility
  stdio endpoint. The MIX1 same-owner local section is separate from unchanged
  TRK1; the host traverses into private memory on its UI thread before copying
  the bounded response. Invalid/unknown dependencies, missing channels and
  partial values are explicit. No arbitrary parameter keys or edit operations.
- The current exact-layout dependency witnesses are specific to the tested
  Windows x64 Cubase Pro 15.0.6.139 operation. They are not a global host
  compatibility guarantee; moved/mismatched code must fail closed. Native
  lookup can create internal binding wrappers even though it does not change
  mix parameters; the implementation permits only the four verified fixed keys.
- Production bundle only (no Probe). Two separate disposable copies of the
  nested Unicode fixture were opened. Baseline A and B have identical track
  labels; three consecutive baseline MCP calls returned 0 dB/center/unmuted/
  unsoloed on Audio 01 and Stereo Out. The track enumeration remained complete
  with five project nodes and the original hierarchy.
- Actual MixConsole changes in A: -6 dB/L59/mute on Audio 01, Stereo Out 0 dB
  unchanged. Subsequent Audio 01 solo and independent Stereo Out -3 dB returned
  both effective solo flags true; gain and pan matched UI. Fresh repeated calls
  in B returned both channels at 0 dB/center/no mute or solo. Reactivating A
  returned -6 dB/L59 and -3 dB again, with no stale B values. Closing A while B
  remained inactive returned disconnected and zero channels, never cached A.
- The production read path and transport compile and pass 16/16 CTest and
  47/47 VST3 validator cases. Unknown host and malformed mixer IPC (wrong wire,
  missing fields, invalid indices/masks, non-finite/out-of-range values) fail
  validation. Both copies contain no music. No personal project was opened.
- Scope: read-only project audio tracks and audio buses. Input-only strips,
  other channel types or panner modes, project-load race stress, larger
  projects, other host builds and Cubase 16 are not yet live-verified.
  Gain/volume editing, EQ and plug-in parameters remain future milestones.
