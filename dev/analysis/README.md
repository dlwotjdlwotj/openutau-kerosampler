# dev/analysis

Pitch analysis used while tuning the effect (Python: numpy, librosa, soundfile).

- `render_song.py` renders a short melody note by note through `Resampler/build/kerosampler` (native build) with the Kasane Teto CV bank (`KERO_VB` = its folder).
- `compare.py file.wav ...` tracks pitch (pYIN) and reports step length, transition time and residual wobble per snapped note.
- `wobble_cmp.py`, `intonation.py` compare the held-note wobble and the offset from the target pitch between renders and reference vocals (`<file>.pitch.npy` from `compare.py`).
