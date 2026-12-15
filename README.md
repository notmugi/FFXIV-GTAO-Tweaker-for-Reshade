# FFXIV GTAO Tweaker for Reshade

A standalone 64-bit ReShade add-on for Final Fantasy XIV's **native** D3D11 GTAO. Hijacks the game's existing GTAO effect and enables deeper customization of the effect. works on **both Quality and Standard GTAO options**

## AO comparison

Select an image for a larger view.

| Default | Tweaked | Cranked |
|:---:|:---:|:---:|
| [![Default AO](docs/comparison/default.webp)](docs/comparison/default.webp) | [![Tweaked AO](docs/comparison/tweaked.webp)](docs/comparison/tweaked.webp) | [![Cranked AO](docs/comparison/cranked.webp)](docs/comparison/cranked.webp) |

Some comparison images to show effect. Tweaked is my personal preset with values shown below this. cranked is just all the values pushed to amplify the AO as much as possible.

**Personal preset from the "Tweaked" preview:**
- World strength 1.5
- Character strength 1.3
- min radius 0.9
- max radius 1.5
- coverage linearity 0.85
- falloff dist and min vis default

## Install

Download the ZIP from [Releases](https://github.com/notmugi/FFXIV-GTAO-Tweaker-for-Reshade/releases), extract `XIVGTAO_Tweaker.addon64` next to `ffxiv_dx11.exe` (or into ReShade's configured add-on directory), then restart FFXIV. Enable it in the Reshade Addons tab, and then enable in-game GTAO, Standard or Quality. Controls are under **ReShade → Add-ons → FFXIV GTAO Tweaker for Reshade**. Use **Reset to stock** for a neutral baseline.

Upgrading from an older filename? Remove the previous GTAO `.addon64` so ReShade loads only one copy. Leave the INI in place; the filename change does not affect settings.

If the game updates, I may have to update the addon to support any changes made to the graphics pipeline. please be patient, as i work a full time job. please submit your issues and PRs, i will get around to looking at them asap.

## Performance and settings
(values a bit lower across the board due to me using lossless framegen at the time of testing)

All other factors equal, using NO ambient occlusion, ingame or reshade-based, my game reaches about 106fps standing still in the lavender beds @ 4k on my 7900xtx. Using my XeGTAO reshade implementation, it drops me down to about 79fps. On Quality ingame GTAO with no reshade XeGTAO, I get about 94 fps. using GTAO standard ingame, I get about 100. This means in the best possible scenerio this new setup should only net you a rough -6% as opposed to the rough -27% we were getting with the reshade-based XeGTAO.

| Control | Effect |
|---|---|
| World AO strength | Strengthens overall world AO, Characters exclusive.|
| Character AO strength | Strengthens overall Character AO, World exclusive. Hair and eyes recieve 50% AO strength |
| Min radius | Near-camera multiplier on the native AO radius. Existing radius settings carry over. |
| Max radius | Far-camera multiplier. Stays at Min through camera depth 12, then eases toward Max, reaching it at 44. Equal to Min gives a fixed multiplier. |
| Falloff distance | Control the distance over which the AO fades out. Higher values = closer-to-camera fade start. |
| Minimum visibility | Lower bound filtering. Increase to filter out darker AO areas |
| Coverage linearity | Moves the mid-point so that AO is more consistent across dark & light areas. Higher values = more linear distribution |

## What's in the download?

The add-on, this README, the project license and third-party notices. **THIS REPOSITORY DOES NOT CONTAIN GAME SHADER CODE OR ASSETS. RIGHTS TO FFXIV REMAIN WITH SQUARE ENIX. this is simply a reshade addon to tweak the ingame AO.** The source includes matching metadata (stage, sizes, hashes, resource slots, instruction offsets), short checks of instruction shapes and our own patch instructions. When the game creates a matching shader, the add-on retains its bytes in memory and builds a private variant on demand. It substitutes the variant for the matching draw or dispatch, restores the original, and never writes either shader to disk or edits the game installation. Settings are stored in `XIVGTAO_Tweaker.ini` next to `ffxiv_dx11.exe`. On upgrade, the add-on renames the previous INI without overwriting an existing `XIVGTAO_Tweaker.ini`. If no INI exists it imports existing AO values from ReShade or uses stock defaults. Slider edits and Reset write only the dedicated INI.

## Build

On Linux, install `clang-cl`, `lld-link` and supply a licensed x64 MSVC/Windows SDK xwin splat (`crt/` and `sdk/`). Run `XWIN_ROOT=/path/to/splat ./build.sh`. Output: `dist/XIVGTAO_Tweaker.addon64`. Run `python3 package.py` to verify and build the release ZIP. No game files are needed for either step.

## License

Copyright © 2026 mugi1 / notmugi. The project's original code, build scripts and documentation are licensed under the [GNU General Public License, version 3 only](LICENSE) (GPL-3.0-only), with the narrow linking permission below. If you distribute a modified version of this add-on, recipients must get the GPL rights, including access to the corresponding source. You do not need to publish private edits or submit changes upstream. Earlier 0BSD grants are unaffected.

**Additional permission under GPLv3 section 7:** The copyright holder permits linking this add-on with ReShade, the FFXIV host and the Microsoft Windows SDK and Visual C++ runtime libraries used by its build, and conveying the resulting add-on without providing source for those named external components. This permission does not extend to modifications of the add-on itself or grant redistribution rights to anyone else's code or assets.

The corresponding source and build scripts for each GPL binary release are available as the source archive on the same release page.

Third-party headers and compiled runtime components retain their own terms. When redistributing the bundled add-on, keep the [third-party notices](notices/Components.txt) and accompanying license texts. This license grants no rights to FFXIV game code, assets or trademarks.

Unofficial; not affiliated with Square Enix or ReShade.
**VIBE CODING NOTICE: this reshade addon is vibe coded dude, if that bothers you please go away instead of attacking me. i'm not a programmer and i just wanted to make something that could help improve performance when using reshade on FFXIV, as the ingame AO is significantly cheaper than any reshade effect i have tried, while looking fantastic.**
