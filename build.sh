#!/usr/bin/env bash
set -euo pipefail
cd -- "$(dirname -- "$0")"
sys=$(realpath -- "${XWIN_ROOT:?path to x64 xwin splat}"); mkdir -p build dist
export TMPDIR="$PWD/build" TMP="$PWD/build" TEMP="$PWD/build"
clang-cl --target=x86_64-pc-windows-msvc /nologo /std:c++17 /c /EHsc /O2 /MT /DNOMINMAX /Brepro /Ithird_party/imgui /Ithird_party/reshade "/imsvc$sys/crt/include" "/imsvc$sys/sdk/include/ucrt" "/imsvc$sys/sdk/include/um" "/imsvc$sys/sdk/include/shared" "/imsvc$sys/sdk/include/winrt" /Fobuild/addon.obj src/addon.cpp
lld-link /dll /Brepro /opt:ref /opt:icf "/libpath:$sys/crt/lib/x86_64" "/libpath:$sys/sdk/lib/um/x86_64" "/libpath:$sys/sdk/lib/ucrt/x86_64" "/out:dist/FFXIV GTAO Tweaker for Reshade.addon64" /implib:build/addon.lib build/addon.obj kernel32.lib
