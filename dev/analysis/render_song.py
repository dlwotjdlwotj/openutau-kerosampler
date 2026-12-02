"""Tiny CLASSIC-style renderer: kerosampler per note + crossfades, Kasane Teto CV bank (set KERO_VB)."""
import numpy as np, soundfile as sf, subprocess, os, sys
from enc import enc
VB = os.environ.get("KERO_VB", "重音テト単独音")
EXE = os.path.join(os.path.dirname(os.path.abspath(__file__)), "../../Resampler/build/kerosampler")
OTO = {"あ":(24,56,73,5,20),"い":(32,59,51,8,20),"う":(23,52,37,5,20),"え":(30,59,48,8,20),"お":(23,68,50,8,20),
       "か":(27,81,46,19,-10),"こ":(22,86,98,23,-15),"た":(29,67,91,34,-10),"な":(10,87,59,40,28),"ら":(18,225,24,26,23),
       "ま":(39,106,79,77,40),"の":(19,77,65,29,23)}
NAMES = ["C","C#","D","D#","E","F","F#","G","G#","A","A#","B"]
BEAT = 500.0; TICK = BEAT / 480; STEP = 5 * TICK; FS = 44100

def melody():
    lyr = list("らららあなたのかおまえこたのあいうえお")
    tunes = [(60,1),(62,1),(64,2),(67,1),(65,1),(64,2),(62,1),(60,1),(62,2),(64,4),
             (64,1),(65,1),(67,2),(69,1),(67,1),(65,2),(64,1),(62,1),(60,2),(62,4)]
    notes, t, k = [], 400.0, 0
    for rep in range(3):
        for tone, beats in tunes:
            notes.append(dict(T=t, D=beats*BEAT, tone=tone + (rep == 1)*2, alias=lyr[k % len(lyr)])); k += 1
            t += beats*BEAT
        t += 2*BEAT        # rest between phrases
    return notes

def curve(notes, t):
    """Absolute cents: note steps with OpenUtau's default 80-tick portamento (from 40 ticks before)."""
    cur = None
    for i, n in enumerate(notes):
        if t >= n["T"] - 40*TICK: cur = i
    if cur is None: cur = 0
    n = notes[cur]; c = n["tone"] * 100.0
    if cur > 0 and abs(notes[cur-1]["T"] + notes[cur-1]["D"] - n["T"]) < 1:
        u = np.clip((t - (n["T"] - 40*TICK)) / (80*TICK), 0, 1); s = u*u*(3-2*u)
        c = notes[cur-1]["tone"]*100 + (c - notes[cur-1]["tone"]*100) * s
    return c

def render(flags, out):
    notes = melody(); total = int((notes[-1]["T"] + notes[-1]["D"] + 500) / 1000 * FS)
    mix = np.zeros(total)
    for i, n in enumerate(notes):
        off, cons, cut, pre, ov = OTO[n["alias"]]
        nxt = notes[i+1] if i + 1 < len(notes) and abs(n["T"] + n["D"] - notes[i+1]["T"]) < 1 else None
        S = n["T"] - pre
        E = (nxt["T"] - OTO[nxt["alias"]][3] + max(OTO[nxt["alias"]][4], 0)) if nxt else n["T"] + n["D"]
        dur = E - S
        p = [curve(notes, S + k*STEP) - n["tone"]*100 for k in range(int(dur/STEP) + 3)]
        name = f"{NAMES[n['tone'] % 12]}{n['tone']//12 - 1}"
        tmp = f"/tmp/note_{os.getpid()}.wav"
        r = subprocess.run([EXE, f"{VB}/_{n['alias']}.wav", tmp, name, "100", flags, str(off), f"{dur:.1f}",
                            str(cons), str(-cut if False else cut), "100", "0", "!120", enc(p)], capture_output=True, text=True)
        if r.returncode: sys.exit(r.stderr)
        y, _ = sf.read(tmp)
        env = np.ones(len(y))
        prev_contig = i > 0 and abs(notes[i-1]["T"] + notes[i-1]["D"] - n["T"]) < 1
        fin = int(max(ov, 0) / 1000 * FS) if prev_contig else int(0.005 * FS)
        if fin > 0: env[:fin] *= np.linspace(0, 1, fin)
        fout = int(max(OTO[nxt["alias"]][4], 0) / 1000 * FS) if nxt else int(0.03 * FS)
        if fout > 0: env[-fout:] *= np.linspace(1, 0, fout)
        s = int(S / 1000 * FS); mix[s:s+len(y)] += (y * env)[:max(0, total - s)]
    mix *= 0.9 / max(np.abs(mix).max(), 1e-9)
    sf.write(out, mix.astype(np.float32), FS, subtype="PCM_16")

if __name__ == "__main__":
    render(sys.argv[1], sys.argv[2])
