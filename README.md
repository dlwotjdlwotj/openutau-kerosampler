# kerosampler

A hard-tune resampler for OpenUtau: Auto-Tune-style pitch correction that gives every note the robotic "kerokero" vocal effect (ケロケロボイス).

Auto-Tune (hard-tune) resampler for OpenUtau · OpenUtau용 오토튠(하드튠) 효과 리샘플러 · OpenUtau用オートチューン(ケロケロボイス)リサンプラー

## Sample

<div align="center">

https://github.com/user-attachments/assets/2df847bf-a5ff-4d99-b871-04a5e703b81d

</div>

## Features

- **Same voice as OpenUtau**: notes are rendered by OpenUtau's own worldline engine first, so only the tuning changes.
- **Per-part settings**: key and scale (detected automatically, or picked on a piano keyboard), amount and retune speed.

## Install

Built for OpenUtau 0.1.576.

1. Download the installer:

   <p align="center"><a href="https://github.com/dlwotjdlwotj/openutau-kerosampler/releases/latest/download/kerosampler-setup.exe"><img src="https://img.shields.io/badge/download-kerosampler--setup.exe-4ea6ea?style=for-the-badge&amp;logo=github&amp;labelColor=FF347C" alt="Download kerosampler-setup.exe"></a></p>

2. Close OpenUtau and run the installer. An installed OpenUtau is found automatically; for the portable version, select the folder that contains OpenUtau.exe.

The installer and exe are not code-signed, so Windows SmartScreen may warn on first run: choose **More info → Run anyway**. Uninstall from Windows Settings → Apps.

## Usage

1. In the track header, click the renderer name and choose **CLASSIC**.
2. Click the gear icon and set **Resampler** to **kerosampler\kerosampler.exe**.

   <p align="center"><img src="docs/track-settings.png" alt="Track Settings"></p>

### Per-part settings

1. In the piano roll, choose **Batch Edits → External → Kero settings...**.

   <p align="center"><img src="docs/batch-menu.png" alt="Batch Edits menu"></p>

2. Pick the key and scale (**Auto** detects them), then press **Apply to part**.

   <p align="center"><img src="docs/kero-settings.png" alt="Kero Settings"></p>

| Setting | |
|---|---|
| Amount | Correction strength, 0–100 |
| Key / Scale | Notes to snap to: major, minor, chromatic, or click piano keys for a custom set |
| Retune Speed | 0 ms = instant hard tune; higher = smoother |

## Notes

- CLASSIC renderer only. WORLDLINE-R, the default for classic voicebanks, cannot use external resamplers, and switching to CLASSIC can make note transitions sound slightly different.
- After updating kerosampler, clear the render cache once (**Tools → Clear cache**); otherwise notes rendered by the old version are reused.

## Acknowledgments

- [OpenUtau](https://github.com/openutau/OpenUtau) by StAkira and contributors: the worldline engine and resampler code that renders each note
- [WORLD](https://github.com/mmorise/World) by Masanori Morise: vocoder
- [libpyin](https://github.com/Sleepwalking/libpyin) and [libgvps](https://github.com/Sleepwalking/libgvps) by Kanru Hua: pitch tracking
- [libnpy](https://github.com/llohse/libnpy) by Leon Merten Lohse

## License

MIT (see [LICENSE](LICENSE)). Third-party code keeps its own permissive license; see [THIRD_PARTY_NOTICES.txt](THIRD_PARTY_NOTICES.txt). Building from source: [BUILDING.md](BUILDING.md).

Auto-Tune is a registered trademark of Antares Audio Technologies. kerosampler is not affiliated with or endorsed by Antares.
