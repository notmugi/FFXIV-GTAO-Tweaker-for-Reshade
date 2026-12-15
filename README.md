# FFXIV GTAO Tweaker for Reshade

A standalone 64-bit ReShade add-on for Final Fantasy XIV's **native** D3D11 GTAO. Hijacks the game's existing GTAO effect and enables deeper customization of the effect. works on **both Quality and Standard GTAO options**

## Install

Download the ZIP from [Releases](https://github.com/notmugi/FFXIV-GTAO-Tweaker-for-Reshade/releases), extract `FFXIV GTAO Tweaker for Reshade.addon64` next to `ffxiv_dx11.exe` (or into ReShade's configured add-on directory), then restart FFXIV. Enable it in the Reshade Addons tab, and then enable in-game GTAO, Standard or Quality. Controls are under **ReShade → Add-ons → FFXIV GTAO Tweaker for Reshade**. Use **Reset to stock** for a neutral baseline.

Upgrading from a release before v0.2.2? Remove the previous `.addon64` so ReShade loads only one copy. Leave the previous INI in place; your settings are imported on first launch.

If the game updates, I may have to update the addon to support any changes made to the graphics pipeline. please be patient, as i work a full time job. please submit your issues and PRs, i will get around to looking at them asap.

| Control | Effect |
|---|---|
| World AO strength | Strengthens overall world AO, Characters exclusive.|
| Character AO strength | Strengthens overall Character AO, World exclusive. Hair and eyes recieve 50% AO strength |
| Min radius | Near-camera multiplier on the native AO radius. Existing radius settings carry over. |
| Max radius | Far-camera multiplier. Equal to Min gives the old fixed multiplier. |
| Radius falloff distance | Linear camera-depth span for the transition. The first unit uses Min; at one unit plus this distance, the multiplier reaches Max and stays there. |
| Contact falloff | Softens the outer portion of each local AO search, independently of camera depth. 0 uses the game setting. |
| Minimum visibility | Lower bound filtering. Increase to filter out darker AO areas |
| Coverage linearity | Moves the mid-point so that AO is more consistent across dark & light areas. Higher values = more linear distribution |

## What's in the download?

The add-on, this README and third-party notices. **THIS REPOSITORY DOES NOT CONTAIN GAME SHADER CODE OR ASSETS. ALL RIGHTS BELONG TO SQUARE ENIX. this is simply a reshade addon to tweak the ingame AO.** The source includes matching metadata (stage, sizes, hashes, resource slots, instruction offsets), short checks of instruction shapes and our own patch instructions. When the game creates a matching shader, the add-on retains its bytes in memory and builds a private variant on demand. It substitutes the variant for the matching draw or dispatch, restores the original, and never writes either shader to disk or edits the game installation. Settings are stored in `FFXIV GTAO Tweaker for Reshade.ini` next to `ffxiv_dx11.exe`. On first launch, the add-on imports existing AO values from ReShade if available, otherwise it uses stock defaults. Slider edits and Reset write only the dedicated INI.

## Build

On Linux, install `clang-cl`, `lld-link` and supply a licensed x64 MSVC/Windows SDK xwin splat (`crt/` and `sdk/`). Run `XWIN_ROOT=/path/to/splat ./build.sh`. Output: `dist/FFXIV GTAO Tweaker for Reshade.addon64`. Run `python3 package.py` to verify and build the release ZIP. No game files are needed for either step.

Third-party attribution is in `notices/`. Unofficial; not affiliated with Square Enix or ReShade.
**VIBE CODING NOTICE: this reshade addon is vibe coded dude, if that bothers you please go away instead of attacking me. i'm not a programmer and i just wanted to make something that could help improve performance when using reshade on FFXIV, as the ingame AO is significantly cheaper than any reshade effect i have tried, while looking fantastic.**
