import numpy as np, librosa, json, sys
HOP = 128
def track(f):
    y, sr = librosa.load(f, sr=None)
    f0, v, _ = librosa.pyin(y, sr=sr, fmin=120, fmax=1000, frame_length=2048, hop_length=HOP)
    return np.where(v, librosa.hz_to_midi(f0) * 100, np.nan), HOP / sr * 1000
def metrics(c, dt):
    v = ~np.isnan(c); note = np.where(v, np.round(c / 100), np.nan)
    # segments of constant snapped note within voiced runs
    segs = []; s = None
    for i in range(len(c)):
        if not v[i] or (s is not None and note[i] != note[s]):
            if s is not None: segs.append((s, i))
            s = i if v[i] else None
        elif s is None: s = i
    if s is not None: segs.append((s, len(c)))
    lens = np.array([(b - a) * dt for a, b in segs])
    steady = [c[a + 4:b - 4] - note[a] * 100 for a, b in segs if (b - a) * dt > 150]
    resid = np.concatenate(steady)
    wob = np.mean([np.std(x) for x in steady])
    # transition sharpness: time to cross between adjacent long segments (gap frames)
    tr = []
    for (a1, b1), (a2, b2) in zip(segs, segs[1:]):
        if a2 == b1 and (b1 - a1) * dt > 80 and (b2 - a2) * dt > 80:
            lo, hi = note[a1] * 100, note[a2] * 100
            w = c[max(a1, b1 - 40):min(b2, a2 + 40)]
            u = (w - lo) / (hi - lo)
            i20 = np.argmax(u > 0.2); i80 = np.argmax(u > 0.8)
            if i80 > i20: tr.append((i80 - i20) * dt)
    blips = np.sum(lens < 50); total_s = np.sum(v) * dt / 1000
    return dict(resid_mean=float(np.mean(np.abs(resid))), within_note_std=float(wob),
                transition_ms=float(np.median(tr)) if tr else None, blips_per_10s=float(blips / total_s * 10))
res = {}
for f in sys.argv[1:]:
    c, dt = track(f); res[f] = metrics(c, dt); np.save(f + '.pitch.npy', c)
    m = res[f]; print(f"{f:24s} 음정오차 {m['resid_mean']:5.1f}c  노트안흔들림 {m['within_note_std']:5.1f}c  전환 {m['transition_ms'] or 0:5.1f}ms  짧은튐 {m['blips_per_10s']:5.1f}/10s")
