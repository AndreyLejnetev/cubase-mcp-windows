# SPDX-License-Identifier: Apache-2.0
cmake_minimum_required(VERSION 3.25)
set(input "${CMAKE_CURRENT_BINARY_DIR}/stdio-${MAJOR}.jsonl")
file(WRITE "${input}" [=[
{"jsonrpc":"2.0","id":1,"method":"initialize","params":{"protocolVersion":"2025-11-25","capabilities":{},"clientInfo":{"name":"test","version":"1"}}}
{"jsonrpc":"2.0","method":"notifications/initialized"}
{"jsonrpc":"2.0","id":2,"method":"tools/list"}
{"jsonrpc":"2.0","id":3,"method":"tools/call","params":{"name":"cubase_status","arguments":{}}}
{"jsonrpc":"2.0","id":4,"method":"tools/call","params":{"name":"unsupported"}}
{"jsonrpc":"2.0","id":5,"method":"tools/call","params":{"name":"cubase_get_mixer","arguments":{}}}
{"jsonrpc":"2.0","id":6,"method":"tools/call","params":{"name":"cubase_get_mixer","arguments":{"channel":0}}}
]=])
execute_process(COMMAND "${BRIDGE}" --status --cubase "${MAJOR}" INPUT_FILE "${input}"
                OUTPUT_VARIABLE output COMMAND_ERROR_IS_FATAL ANY TIMEOUT 10)
string(STRIP "${output}" output)
string(REPLACE "\n" "," output "${output}")
set(replies "[${output}]")
string(JSON n LENGTH "${replies}")
string(JSON version GET "${replies}" 0 result protocolVersion)
string(JSON tool GET "${replies}" 1 result tools 0 name)
string(JSON tool_count LENGTH "${replies}" 1 result tools)
if(MAJOR EQUAL 15)
    string(JSON tracks_tool GET "${replies}" 1 result tools 1 name)
    string(JSON mixer_tool GET "${replies}" 1 result tools 2 name)
    string(JSON mixer_count TYPE "${replies}" 4 result structuredContent count)
    if(NOT tool_count EQUAL 3 OR NOT tracks_tool STREQUAL "cubase_list_tracks" OR NOT mixer_tool STREQUAL "cubase_get_mixer" OR NOT mixer_count STREQUAL "NUMBER")
        message(FATAL_ERROR "Cubase 15 did not advertise the track-list and mixer tools")
    endif()
else()
    string(JSON unsupported_mixer GET "${replies}" 4 error code)
    if(NOT tool_count EQUAL 1 OR NOT unsupported_mixer EQUAL -32602)
        message(FATAL_ERROR "Unexpected capability on unsupported host selector")
    endif()
endif()
string(JSON connected TYPE "${replies}" 2 result structuredContent connected)
string(JSON error GET "${replies}" 3 error code)
string(JSON bad_args GET "${replies}" 5 error code)
if(NOT n EQUAL 6 OR NOT bad_args EQUAL -32602 OR NOT version STREQUAL "2025-11-25" OR NOT tool STREQUAL "cubase_status"
   OR NOT connected STREQUAL "BOOLEAN" OR NOT error EQUAL -32602)
    message(FATAL_ERROR "Unexpected stdio responses ${replies}")
endif()
