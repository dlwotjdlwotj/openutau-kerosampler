import numpy as np, sys
sys.path.insert(0, '.')
from wobble_cmp import segments, FR
for f, name in [(a, a) for a in sys.argv[1:]]:
    c = np.load(f + '.pitch.npy')
    v = c[~np.isnan(c)]
    tune = np.angle(np.mean(np.exp(2j * np.pi * v / 100))) / (2 * np.pi) * 100   # global reference offset
    means, frames = [], []
    for s, e in segments(c):
        x = c[s:e][int(0.15 * FR):]; x = x[~np.isnan(x)]
        if len(x) < FR * 0.25: continue
        m = np.mean(x); tgt = np.round(m / 100) * 100
        means.append(m - tgt); frames.append(x - tgt)
    means = np.array(means); fr = np.concatenate(frames)
    print(f"{name}: 노트 {len(means)}개, 전체 기준음 어긋남 {tune:+.1f}c")
    print(f"  노트 평균 음정 - 목표: 평균 {means.mean():+.1f}c, 중앙 {np.median(means):+.1f}c, 퍼짐(std) {means.std():.1f}c, 범위 {means.min():+.0f}~{means.max():+.0f}c")
    print(f"  노트 비율: 낮음(<-10c) {np.mean(means<-10)*100:.0f}% / 맞음 {np.mean(np.abs(means)<=10)*100:.0f}% / 높음(>+10c) {np.mean(means>10)*100:.0f}%")
    print(f"  시간 비율: 목표보다 낮은 시간 {np.mean(fr<-5)*100:.0f}% / ±5c 안 {np.mean(np.abs(fr)<=5)*100:.0f}% / 높은 시간 {np.mean(fr>5)*100:.0f}%,  |편차| 중앙 {np.median(np.abs(fr)):.1f}c, 95% {np.percentile(np.abs(fr),95):.0f}c")
