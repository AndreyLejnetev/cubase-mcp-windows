# Windows / Cubase 15 alpha quick start

This independent, experimental Windows port is derived from Johann-Peter Hartmann's
Cubase MCP. It is not an official Steinberg or upstream release. The fork alpha
version is separate from the inherited upstream version in CMake and MCP serverInfo.

## Compatibility

- **Windows x64, Cubase Pro 15.0.6.139:** the exact host used for development.
- Other Cubase 15 builds/editions and Windows on Arm: unverified. Dependency checks
  fail closed rather than use guessed layouts. Cubase 16 and macOS retain the
  inherited upstream code but have not been live regression-tested by this fork.
- `cubase_status`, `cubase_list_tracks` and `cubase_get_mixer` are supported by this
  alpha path. Mixer inspection is read-only; gain, pan, mute and solo cannot be
  changed through MCP. Playback, export and recording are not implemented here.
- Mixer inspection covers recognized audio track and audio bus project nodes only.
  MIDI, folder and other channel kinds and input-only MixConsole strips are not
  enumerated by the mixer reader. Extra panner modes and large sessions remain
  unverified. Inspect a disposable project first.
- Track names are the project-node names, not necessarily device aliases. Audio,
  MIDI, folder and audio bus are recognized. Other object classes can yield a
  partial snapshot; limits are 256 objects, 8 levels and 256 UTF-16 units per name.
  Snapshot-local indices are not stable editing identifiers.

## Build from source

On Windows x64, install Visual Studio 2022 Build Tools with Desktop development
with C++, Windows SDK, Git, and CMake 3.25 or newer. Clone this fork including its
VST3 SDK submodule (`git clone --recurse-submodules <fork-url>`). From the root
of the clone, use an x64 Developer PowerShell:

```powershell
cmake -S . -B build/vs -G "Visual Studio 17 2022" -A x64
cmake --build build/vs --config Release --parallel 2
ctest --test-dir build/vs -C Release --output-on-failure
.\build\vs\bin\Release\validator.exe .\build\vs\VST3\Release\CubaseMCP.vst3
```

This alpha is source-only; it does not distribute an installer, signed plugin,
Steinberg executables, private project files, or the upstream signing identity.
Do not confuse it with the original project's official signed installers.

## Install and smoke test locally

1. Close Cubase. Copy the complete `build\vs\VST3\Release\CubaseMCP.vst3`
   **bundle directory** into `%LOCALAPPDATA%\Programs\Common\VST3`. Do not
   overwrite an existing plugin installation; use a backup or separate environment.
2. Start Cubase 15 and open a disposable empty project. Open MixConsole (`F3`),
   choose Stereo Out, then an empty insert slot: **Tools > Cubase MCP Insert**.
   Do not use the diagnostic Probe or the Cubase 16 Project Plug-ins workflow.
3. Run this from the source directory with Cubase still open:

```powershell
@(
  '{"jsonrpc":"2.0","id":1,"method":"tools/call","params":{"name":"cubase_status","arguments":{}}}'
  '{"jsonrpc":"2.0","id":2,"method":"tools/call","params":{"name":"cubase_list_tracks","arguments":{}}}'
  '{"jsonrpc":"2.0","id":3,"method":"tools/call","params":{"name":"cubase_get_mixer","arguments":{}}}'
) | & .\build\vs\bin\Release\cubase-mcp-stdio.exe --cubase 15
```

The first result should report `connected: true`, major 15, and entry `insert`.
The second reports a `state` and `tracks`. Do not assume a partial snapshot is
complete. A disconnected or unsupported result is a safe failure, not an empty
project. If there are multiple Cubase instances, close unrelated test instances.

The third reports `channels` and `state`, with `gain_linear`, `gain_db`,
`gain_is_negative_infinity`, `pan_normalized` (0 to 1),
`pan_percent` (-100 to 100), `mute` and `solo_effective`. The solo value is
the effective host state, including propagated solo on the output bus.
Unavailable fields are null; `gain_db` is also null when true zero gain is
represented by `gain_is_negative_infinity: true`. The index and parent_index
refer to the project-node enumeration, not positions in the returned channels.
`unsupported_track_count` excludes folders but counts skipped non-audio tracks.
A complete result applies to supported channels, not all MixConsole strips.
The query accepts no arguments and captures the active project for every call.

For an MCP-capable desktop client, configure a local stdio server with the full
path to `cubase-mcp-stdio.exe` and arguments `--cubase`, `15`. No network endpoint
or proxy is required by this compatibility path. For example, a generic JSON
MCP configuration entry is:

```json
{
  "mcpServers": {
    "cubase-mcp-15-alpha": {
      "command": "C:\\path\\to\\build\\vs\\bin\\Release\\cubase-mcp-stdio.exe",
      "args": ["--cubase", "15"]
    }
  }
}
```

Use the client's own configuration format where it differs. These tools expose
track names locally to the client; consider the client's privacy settings before
connecting a project containing private names. The alpha does not edit the project.
To uninstall, close Cubase and remove only the bundle you installed, not any
original upstream installation. Remove the matching assistant configuration.

See [development notes](windows-cubase15-port.md) for precise host evidence,
test limitations and the roadmap. Please report the exact OS, Cubase build,
architecture and steps with any problem; omit private track names and project files.
