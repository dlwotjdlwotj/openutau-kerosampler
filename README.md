# kerosampler — hard-tune resampler for OpenUtau

A UTAU-compatible resampler that puts the hard-tuned "kerokero" vocal effect (ケロケロボイス) on every note of a track, plus a plugin for per-part settings.
It gives OpenUtau voices the Auto-Tune-style hard-tune sound: pitch correction that snaps every note to the scale, with the robotic steps between notes.

OpenUtau용 오토튠(하드튠) 효과 리샘플러 · OpenUtau用オートチューン(ケロケロボイス)リサンプラー

**Version** `OpenUtau version-release`, e.g. `0.1.576-1` = built for OpenUtau 0.1.576, release 1. The release number goes up only when a new build is published. The current value is in `VERSION`.

What it does for each note:
1. Render — the same way as OpenUtau's built-in worldline resampler (engine included)
2. Hard tune — snaps the pitch curve to the scale and shifts the audio with TD-PSOLA where the pitch moves (the characteristic steps and texture)

No pitch wobble is added. For more pronounced steps, draw the pitch curve in the piano roll (slides between notes, falls at phrase ends, and so on).

## Install

**Installer (recommended)**: close OpenUtau, run `kerosampler-<version>-setup.exe`, confirm the OpenUtau folder (an installed OpenUtau is found automatically; for the portable version select the folder with OpenUtau.exe), then install.
The resampler goes to `Resamplers\kerosampler` and the plugin to `Plugins\OpenUtauKero.dll`. Uninstall it from Windows Settings → Apps.
An earlier install under the old name ("OpenUtau autotune": `Resamplers\autotune`, `OpenUtauAutotune.dll`) is removed; tracks that used it need kerosampler selected again.

**Manual**: put `kerosampler.exe` and `kerosampler.yaml` in a folder under `Resamplers`, and `OpenUtauKero.dll` in `Plugins` (portable: inside the OpenUtau folder; installed: inside Documents\OpenUtau). Keep no other exe files in the resampler folder, since OpenUtau lists every exe there as a resampler.

Restart OpenUtau after installing.

## Use

1. Set the track's renderer to **CLASSIC** and its resampler to **kerosampler**
2. Play: the whole track is hard-tuned

Defaults: amount 100, chromatic scale (no key needed), hard tune.

### Per-part settings: Batch Edits → Others → Kero settings...

Open a part in the piano roll and choose **Batch Edits → Others → Kero settings...**.

| Setting | Value |
|---|---|
| Amount | 0 = off to 100 = fully locked. Keep it at 100 and use retune speed for softer correction |
| Key / Scale | Major, minor (natural), chromatic (any key), custom. "Auto" detects the key from the part's notes |
| Notes | One-octave piano showing the notes the pitch can snap to (the dot marks the key). Click a key to add or remove it; the scale then becomes "Custom" |
| Retune Speed | ms; 0 = instant (hard tune), higher = smoother |

- **Apply to part** gives every note in the part the same values. Other parts, even on the same track, can have their own.
- Notes added to the part afterwards (drawn, pasted or split) and notes whose lyrics change get the same values automatically.
- Changing a value on one note in the note properties panel changes the whole part (no exceptions). One Ctrl+Z undoes it all.
- In the note properties panel the values are numbers: **kero amount** 0–100, **kero key** 0 = C … 11 = B, **kero scale** 0 = major, 1 = minor, 2 = chromatic, **kero retune speed** in ms, **kero notes** a 12-bit mask of allowed notes (bit 0 = C; 0 = use key and scale).
- Values are stored in the notes, so they survive reopening the project.
- No cache clearing is needed when you change settings; only changed notes are re-rendered. After replacing kerosampler.exe itself, clear the cache once (Tools → Clear cache).
- With major or minor, a note's own pitch is always allowed, so off-scale notes you wrote on purpose are not pulled away.

## Notes

- CLASSIC renderer only. WORLDLINE-R, the default for classic voicebanks, cannot use external resamplers, and switching to CLASSIC can make note transitions sound slightly different.
- Snapping is decided from the shared pitch curve that OpenUtau passes in, so overlapping notes pick the same pitch.
- The same note always renders the same way (cache compatible).
- The installer and exe are not code-signed, so SmartScreen may warn on first run ("More info → Run anyway").

## Source and build

- `Plugin`: `dotnet build -c Release -p:OpenUtauDir=<OpenUtau folder>`
- `Resampler`: `./build.sh windows` (MinGW cross build) or `./build.sh` (Linux/macOS). `fetch_deps.sh` fetches the dependencies at the same commits OpenUtau uses.
- `Installer`: `OPENUTAU_DIR=<OpenUtau folder> ./build.sh` builds both and writes `dist/kerosampler-<version>-setup.exe`.
- `dev`: test and analysis tools (headless plugin migration test, pitch analysis scripts).

Releasing: set `VERSION` (OpenUtau version it was built against, then the release number), build the installer, tag the commit with the same version.

License: MIT (`LICENSE`). The resampler links third-party code under MIT, BSD and similar permissive licenses; see `THIRD_PARTY_NOTICES.txt`.

Auto-Tune is a registered trademark of Antares Audio Technologies. kerosampler is not affiliated with or endorsed by Antares.
