import numpy as np, scipy.signal as ss
FR = 44100 / 128                       # pitch frames per second
def segments(c, min_ms=400):
    v = ~np.isnan(c); sm = ss.medfilt(np.nan_to_num(c), 31); note = np.where(v, np.round(sm / 100), np.nan)
    out, s = [], None
    for i in range(len(c) + 1):
        end = i == len(c) or not v[i] or (s is not None and note[i] != note[s])
        if end and s is not None:
            if (i - s) / FR * 1000 >= min_ms: out.append((s, i))
            s = None
        if i < len(c) and v[i] and s is None: s = i
    return out
def band_rms(x, lo, hi):
    b, a = ss.butter(2, [max(lo, 0.01) / (FR / 2), hi / (FR / 2)], 'band') if lo > 0 else ss.butter(2, hi / (FR / 2), 'low')
    return np.sqrt(np.mean(ss.filtfilt(b, a, x) ** 2))
def analyse(f):
    c = np.load(f + '.pitch.npy'); R = []
    for s, e in segments(c):
        x = c[s:e]; x = np.interp(np.arange(len(x)), np.where(~np.isnan(x))[0], x[~np.isnan(x)])
        body = x[int(0.15 * FR):]                       # skip the onset for steady-state stats
        if len(body) < FR * 0.25: continue
        d = body - np.mean(body)
        F, P = ss.welch(d, FR, nperseg=min(len(d), 256))
        band = (F >= 3) & (F <= 9)
        vib_f = F[band][np.argmax(P[band])]
        R.append(dict(std=np.std(d), drift=band_rms(d, 0, 2.5), vib=band_rms(d, 3, 9), jit=band_rms(d, 12, 40),
                      vib_hz=vib_f, vib_share=P[band].sum() / P[F > 0.5].sum(),
                      onset=np.mean(x[:int(0.05 * FR)]) - np.mean(body), dur=(e - s) / FR))
    return R
import sys
FILES = [(a, a) for a in sys.argv[1:]] if __name__ == '__main__' else []
for f, name in FILES:
    R = analyse(f); g = lambda k: np.median([r[k] for r in R])
    vibs = [r for r in R if r['vib_share'] > 0.4 and r['dur'] > 0.6]
    print(f"{name}: 노트 {len(R)}개")
    print(f"  전체 흔들림 std {g('std'):5.1f}c | 느린 흔들림(<2.5Hz) {g('drift'):5.1f}c | 비브라토대역(3-9Hz) {g('vib'):5.1f}c | 미세떨림(>12Hz) {g('jit'):4.1f}c")
    print(f"  비브라토 뚜렷한 노트 {len(vibs)}개, 속도 {np.median([r['vib_hz'] for r in vibs]) if vibs else 0:.1f}Hz, 폭 ±{np.median([r['vib']*np.sqrt(2) for r in vibs]) if vibs else 0:.0f}c")
    on = np.array([r['onset'] for r in R]); print(f"  음 시작 50ms 평균 위치: {np.median(on):+.0f}c (아래에서 들어온 비율 {np.mean(on<-10)*100:.0f}%, |편차| 중앙 {np.median(np.abs(on)):.0f}c)")
