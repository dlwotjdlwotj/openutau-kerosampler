# kerosampler

[![Download](https://img.shields.io/badge/download-windows%20installer-4ea6ea?style=for-the-badge&logo=github&labelColor=FF347C)](https://github.com/dlwotjdlwotj/openutau-kerosampler/releases/latest/download/kerosampler-setup.exe)

![OpenUtau](https://img.shields.io/badge/OpenUtau-0.1.576-FF347C?style=flat-square)
![Platform](https://img.shields.io/badge/platform-Windows-4ea6ea?style=flat-square)
![License](https://img.shields.io/badge/license-MIT-green?style=flat-square)

A hard-tune resampler for OpenUtau. It puts the Auto-Tune-style "kerokero" vocal effect (ケロケロボイス) on every note of a track: pitch correction that snaps each note to the scale, with the robotic steps between notes. A plugin adds per-part settings to the piano roll.

OpenUtau용 오토튠(하드튠) 효과 리샘플러 · OpenUtau用オートチューン(ケロケロボイス)リサンプラー

## Features

- **Hard tune on every note**: notes snap to the scale; pitch moves become steps with the characteristic texture (TD-PSOLA).
- **Same voice as OpenUtau**: notes are rendered by OpenUtau's own worldline engine first, so only the tuning changes.
- **Per-part settings**: key, scale or hand-picked notes on a piano keyboard, amount and retune speed, set from **Batch Edits → External → Kero settings...**. Key and scale can be detected from the part's notes.
- **No setup to try it**: chromatic scale and full hard tune by default; choose the resampler and press play.

## Install

1. Download **[kerosampler-setup.exe](https://github.com/dlwotjdlwotj/openutau-kerosampler/releases/latest/download/kerosampler-setup.exe)** from the [latest release](https://github.com/dlwotjdlwotj/openutau-kerosampler/releases/latest). The "Source code" archives on the release page are for developers.
2. Close OpenUtau and run the installer. An installed OpenUtau is found automatically; for the portable version, select the folder that contains OpenUtau.exe.
3. Start OpenUtau.

The installer and exe are not code-signed, so Windows SmartScreen may warn on first run: choose **More info → Run anyway**. Uninstall from Windows Settings → Apps.

<details>
<summary>Manual install</summary>

Put `kerosampler.exe` and `kerosampler.yaml` in a folder under `Resamplers`, and `OpenUtauKero.dll` in `Plugins` (portable OpenUtau: inside the OpenUtau folder; installed OpenUtau: inside Documents\OpenUtau). Keep no other exe files in that resampler folder, since OpenUtau lists every exe there as a resampler. Restart OpenUtau.
</details>

<details>
<summary>Upgrading from "OpenUtau autotune"</summary>

kerosampler was called "OpenUtau autotune" before. The installer removes the old `Resamplers\autotune` folder and `OpenUtauAutotune.dll`. Tracks that used the old resampler need **kerosampler** selected again; their settings carry over the next time you press Apply in Kero Settings.
</details>

## Usage

1. In the track header, click the renderer name (WORLDLINE-R by default) and choose **CLASSIC**.
2. Open the track settings (gear icon) and choose **Resampler: kerosampler\kerosampler.exe**. **Set As Default** makes it the default for new CLASSIC tracks.

   ![Track Settings with kerosampler selected](docs/track-settings.png)

3. Press play. The whole track is hard-tuned.

### Kero Settings

1. Open a part in the piano roll and choose **Batch Edits → External → Kero settings...**.

   ![Batch Edits → External → Kero settings...](docs/batch-menu.png)

2. Set the values. **Auto** fills in Key and Scale from the part's notes.

   ![Kero Settings window](docs/kero-settings.png)

   | Setting | What it does |
   |---|---|
   | Amount | 0 = off to 100 = fully locked. Keep it at 100 and raise Retune Speed for softer correction. |
   | Key / Scale | Major, minor (natural), chromatic (any key) or custom. **Auto** detects the key and scale from the part's notes. |
   | Notes | One-octave piano showing the notes the pitch can snap to (the dot marks the key). Click a key to add or remove it; the scale becomes "Custom". |
   | Retune Speed | ms. 0 = instant (hard tune); higher = smoother. |

3. Press **Apply to part**. Every note in the part gets these values; other parts, even on the same track, can have their own.

- Notes added to the part later (drawn, pasted or split) and notes whose lyrics change get the same values automatically.
- Changing a value on one note in the note properties panel changes the whole part. One Ctrl+Z undoes it.
- Values are stored in the notes and saved with the project.
- With major or minor, a note's own pitch is always allowed, so off-scale notes you wrote on purpose stay where they are.
- For more pronounced steps, draw the pitch curve in the piano roll (slides between notes, falls at phrase ends). kerosampler adds no pitch wobble of its own.

## Flags

Kero Settings writes these as expressions; you can also edit them in the note properties panel or the Expressions dialog.

- **Ta** (kero amount): correction strength
  - 0 to 100, default 100
- **Tk** (kero key): key root, 0 = C … 11 = B
  - default 0; only used with Ts 0 or 1
- **Ts** (kero scale): 0 = major, 1 = minor (natural), 2 = chromatic
  - default 2
- **Tr** (kero retune speed): how fast the pitch reaches the target, in ms
  - 0 to 200, default 0 (instant)
- **Tm** (kero notes): allowed notes as a 12-bit mask, bit 0 = C … bit 11 = B; overrides Tk and Ts
  - 0 to 4095, default 0 (use Tk and Ts)

OpenUtau's worldline flags work as usual: **g** (gender), **Mt** (tension), **Mb** (breathiness), **Mv** (voicing) and **P** (normalize).

## Notes

- CLASSIC renderer only. WORLDLINE-R, the default for classic voicebanks, cannot use external resamplers, and switching to CLASSIC can make note transitions sound slightly different.
- Snapping follows the pitch curve OpenUtau passes in, so overlapping notes pick the same pitch.
- The same note always renders the same way, so OpenUtau's render cache works. After replacing kerosampler.exe itself, clear the cache once (**Tools → Clear cache**).

## Building from source

- `Resampler`: `./build.sh windows` (MinGW-w64 cross build) or `./build.sh` (Linux/macOS). `fetch_deps.sh` fetches the dependencies at the commits OpenUtau uses.
- `Plugin`: `dotnet build -c Release -p:OpenUtauDir=<OpenUtau folder>`
- `Installer`: `OPENUTAU_DIR=<OpenUtau folder> ./build.sh` builds both and writes `dist/kerosampler-setup.exe`.
- `dev`: headless plugin migration test and pitch analysis scripts.

**Versioning**: `<OpenUtau version>-<release>`, e.g. `0.1.576-1` = built for OpenUtau 0.1.576, release 1. The release number changes only when a build is published. To release, set `VERSION`, build the installer and tag the commit with the same version.

## Acknowledgments

- [OpenUtau](https://github.com/openutau/OpenUtau) by StAkira and contributors: the worldline engine and resampler code that renders each note
- [WORLD](https://github.com/mmorise/World) by Masanori Morise: vocoder
- [libpyin](https://github.com/Sleepwalking/libpyin) and [libgvps](https://github.com/Sleepwalking/libgvps) by Kanru Hua: pitch tracking
- [libnpy](https://github.com/llohse/libnpy) by Leon Merten Lohse

## License

MIT (see [LICENSE](LICENSE)). Third-party code keeps its own permissive license; see [THIRD_PARTY_NOTICES.txt](THIRD_PARTY_NOTICES.txt).

Auto-Tune is a registered trademark of Antares Audio Technologies. kerosampler is not affiliated with or endorsed by Antares.
