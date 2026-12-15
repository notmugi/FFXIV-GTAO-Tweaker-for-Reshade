# Mugi Native GTAO

A standalone 64-bit ReShade add-on for Final Fantasy XIV's **native** D3D11 GTAO. Uses the game's existing AO pass, not a second screen-space effect. No Dalamud, plugin IPC, Mugishade, preset or `.fx` file required.

## Install

Download the ZIP from [Releases](https://github.com/notmugi/MugiNativeGTAO/releases), extract `MugiNativeGTAO.addon64` next to `ffxiv_dx11.exe` (or into ReShade's configured add-on directory), then restart FFXIV. Requires an add-on-enabled ReShade with the compatible overlay API (built with 6.7.3). Enable in-game GTAO, Standard or Quality. Controls are under **ReShade → Add-ons → Mugi Native GTAO**. No settings are written until you change them. Legacy Mugishade native AO values are read as defaults if present. Use **Reset to stock** for a neutral baseline.

**Don't enable two native AO implementations together.** If your Mugishade build still shows native AO sliders, use its reset-to-stock button or switch to a build without bundled AO. Other add-ons that intercept or replay these same draws may conflict. The standalone yields to the active MugiXeGTAO technique.

| Control | What it changes |
|---|---|
| World AO strength | Supported background lighting only. 0 removes the sampled red AO term, 1 is stock, up to 12 deepens it. |
| Character AO strength | Independent of world. Skin and clothing keep a smooth contact gradient; eyes and hair receive half the **above-stock** adjustment. |
| Radius multiplier | Scales the native search radius (1 = stock). |
| Falloff distance | Fraction of that radius over which AO fades; 0 uses the game value. |
| Minimum visibility | Native lower bound before filtering (stock 0.03). |
| Coverage linearity | Moves the ambient factor toward the sampled visibility on supported lighting shaders. 0 = stock. |

## What's in the download?

The add-on, this README and third-party notices. **No extracted FFXIV shaders, disassembly, game archives or prepatched replacement shaders.** The source includes matching metadata (stage, sizes, hashes, resource slots, instruction offsets), short checks of instruction shapes and our own patch instructions. When the game creates a matching shader, the add-on retains its bytes in memory and builds a private variant on demand. It substitutes the variant for the matching draw or dispatch, restores the original, and never writes either shader to disk or edits the game installation. ReShade may persist slider values in its own config.

Pinned to FFXIV shader identities checked against `2026.11.25.0000.0000`. Unknown shader versions and unverified bindings are left alone. A game update may require new fingerprints. The character table covers 1,205 exact opaque material shaders, not every possible modded material. GTAO Off is a no-op.

## Build and check

On Linux, install `clang-cl`, `lld-link` and supply a licensed x64 MSVC/Windows SDK xwin splat (`crt/` and `sdk/`). Run `XWIN_ROOT=/path/to/splat ./build.sh`. Output: `dist/MugiNativeGTAO.addon64`. Run `python3 package.py` to verify and build the release ZIP. No game files are needed for either step.

The optional `tests/native_gtao.cpp` regression checks instruction changes, stock bypass, independent strengths and untouched tokens against locally held fixtures. Compile with `c++ -std=c++17 tests/native_gtao.cpp -o build/test` and run `build/test /path/to/local/fixtures` (file names are listed in the test). No fixtures are redistributed.

Third-party attribution is in `notices/`. Unofficial; not affiliated with Square Enix or ReShade.
