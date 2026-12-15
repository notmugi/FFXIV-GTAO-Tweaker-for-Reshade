# Mugi Native GTAO

A standalone 64-bit ReShade add-on for Final Fantasy XIV's **native** D3D11 GTAO. Hijacks the game's existing GTAO effect and enables deeper customization of the effect. works on **both Quality and Standard GTAO options**

## Install

Download the ZIP from [Releases](https://github.com/notmugi/MugiNativeGTAO/releases), extract `MugiNativeGTAO.addon64` next to `ffxiv_dx11.exe` (or into ReShade's configured add-on directory), then restart FFXIV. Enable it in the Reshade Addons tab, and then enable in-game GTAO, Standard or Quality. Controls are under **ReShade → Add-ons → Mugi Native GTAO**. Use **Reset to stock** for a neutral baseline.

If the game updates, I may have to update the addon to support any changes made to the graphics pipeline. please be patient, as i work a full time job. please submit your issues and PRs, i will get around to looking at them asap.

| Control | Effect |
|---|---|
| World AO strength | Strengthens overall world AO, Characters exclusive.|
| Character AO strength | Strengthens overall Character AO, World exclusive. Hair and eyes recieve 50% AO strength |
| Radius multiplier | Increase or decrease AO radius. Self explanatory. |
| Falloff distance | Control the distance over which the AO fades out. Higher values = closer-to-camera fade start. |
| Minimum visibility | Lower bound filtering. Increase to filter out darker AO areas |
| Coverage linearity | Moves the mid-point so that AO is more consistent across dark & light areas. Higher values = more linear distribution |

## What's in the download?

The add-on, this README and third-party notices. **THIS REPOSITORY DOES NOT CONTAIN GAME SHADER CODE OR ASSETS. ALL RIGHTS BELONG TO SQUARE ENIX. this is simply a reshade addon to tweak the ingame AO.** The source includes matching metadata (stage, sizes, hashes, resource slots, instruction offsets), short checks of instruction shapes and our own patch instructions. When the game creates a matching shader, the add-on retains its bytes in memory and builds a private variant on demand. It substitutes the variant for the matching draw or dispatch, restores the original, and never writes either shader to disk or edits the game installation. ReShade may persist slider values in its own config.

## Build and check

On Linux, install `clang-cl`, `lld-link` and supply a licensed x64 MSVC/Windows SDK xwin splat (`crt/` and `sdk/`). Run `XWIN_ROOT=/path/to/splat ./build.sh`. Output: `dist/MugiNativeGTAO.addon64`. Run `python3 package.py` to verify and build the release ZIP. No game files are needed for either step.

The optional `tests/native_gtao.cpp` regression checks instruction changes, stock bypass, independent strengths and untouched tokens against locally held fixtures. Compile with `c++ -std=c++17 tests/native_gtao.cpp -o build/test` and run `build/test /path/to/local/fixtures` (file names are listed in the test). No fixtures are redistributed.

Third-party attribution is in `notices/`. Unofficial; not affiliated with Square Enix or ReShade.
**VIBE CODING NOTICE: this reshade addon is vibe coded dude, if that bothers you please go away instead of attacking me. i'm not a programmer and i just wanted to make something that could help improve performance when using reshade on FFXIV, as the ingame AO is significantly cheaper than any reshade effect i have tried, while looking fantastic.**
