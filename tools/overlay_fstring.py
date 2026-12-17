import subprocess, sys, numpy as np, wave
from PIL import Image, ImageDraw, ImageFont, ImageFilter

W, H, FPS = 1080, 1920, 30
N = 300
SANS_B = "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf"
SANS = "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf"
MONO = "/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf"
MONO_B = "/usr/share/fonts/truetype/dejavu/DejaVuSansMono-Bold.ttf"
fName = ImageFont.truetype(SANS_B, 132)
fSub = ImageFont.truetype(SANS, 46)
fPill = ImageFont.truetype(SANS_B, 30)
fCode = ImageFont.truetype(MONO, 31)
fTab = ImageFont.truetype(MONO, 26)
fBadge = ImageFont.truetype(SANS_B, 44)
fSmall = ImageFont.truetype(SANS, 28)

def ease(t): t = min(max(t, 0), 1); return 1 - (1 - t) ** 3
def clamp(x, a=0, b=1): return min(max(x, a), b)

KW, FN, ST, VAR, TXT, PUN, NUM, CMT = (255,123,114), (210,168,255), (165,214,255), (255,166,87), (230,237,243), (139,148,158), (121,192,255), (110,118,129)
OLD = [[("nome ", VAR), ("= ", PUN), ('"Ana"', ST)],
       [("idade ", VAR), ("= ", PUN), ("20", NUM)],
       [("# jeito iniciante", CMT)],
       [("msg ", VAR), ("= ", PUN), ("nome ", VAR), ("+ ", PUN), ('" tem "', ST), (" + ", PUN), ("str", FN), ("(", PUN), ("idade", VAR), (")", PUN)]]
NEW = [[("# jeito Python", CMT)],
       [("msg ", VAR), ("= ", PUN), ('f"', KW), ("{nome}", VAR), (' tem ', ST), ("{idade}", VAR), ('"', KW)],
       [("print", FN), ("(", PUN), ("msg", VAR), (")", PUN)]]
STRIKE_ROWS = [3]
NEW_ROW = 4
NEWLEN = sum(len(s) for line in NEW for s, _ in line) + len(NEW)
T_STRIKE, T_NEW0, T_NEW1 = 1.9, 3.0, 5.0
T_CMD0, T_CMD1, T_OUT = 5.3, 6.0, 6.4
CMD = "python fstring.py"
OUT = "Ana tem 20"
# Área segura dos Reels (1080x1920): o Instagram cobre ~250 px no topo (header "Reels"),
# ~400 px embaixo (usuário/legenda), ~170 px à direita (botões) e corta ~50 px de cada
# lado em telas altas. Todo texto fica em x 70..910 e y 260..1560.
SAFE_L, SAFE_R, SAFE_T, SAFE_B = 70, 910, 260, 1560
HC = (SAFE_L + SAFE_R) / 2  # centro horizontal da área segura
SHIFT = 190  # desce a cena 3D para o rosto não ficar atrás do gancho
PX, PY, PW, PH = 70, 1000, 840, 520
LH = 48
fHook = ImageFont.truetype(SANS_B, 90)
fHook2 = ImageFont.truetype(SANS_B, 74)

yy = np.linspace(0, 1, H)[:, None]
xx = np.linspace(-1, 1, W)[None, :]
shade = np.clip(1 - 0.6 * np.clip((0.26 - yy) / 0.26, 0, 1), 0, 1) * np.clip(1 - 0.35 * (xx ** 2) * (0.6 + 0.4 * yy), 0, 1)
shade = (shade[..., None] * np.ones(3)).astype(np.float32)

panel = Image.new("RGBA", (PW + 80, PH + 80), (0, 0, 0, 0))
sh = Image.new("RGBA", panel.size, (0, 0, 0, 0))
ImageDraw.Draw(sh).rounded_rectangle((40, 50, 40 + PW, 50 + PH), 34, fill=(0, 0, 0, 150))
sh = sh.filter(ImageFilter.GaussianBlur(18))
panel = Image.alpha_composite(panel, sh)
pd = ImageDraw.Draw(panel)
pd.rounded_rectangle((40, 40, 40 + PW, 40 + PH), 30, fill=(13, 17, 23, 238), outline=(60, 70, 90, 255), width=2)
pd.rounded_rectangle((40, 40, 40 + PW, 40 + 70), 30, fill=(22, 27, 34, 255))
pd.rectangle((40, 80, 40 + PW, 110), fill=(22, 27, 34, 255))
for i, c in enumerate([(255, 95, 86), (255, 189, 46), (39, 201, 63)]):
    pd.ellipse((40 + 30 + i * 36, 62, 40 + 52 + i * 36, 84), fill=c)
pd.rounded_rectangle((40 + 150, 52, 40 + 390, 110), 12, fill=(13, 17, 23, 255))
pd.text((40 + 178, 64), "fstring.py", font=fTab, fill=(230, 237, 243))
pd.ellipse((40 + 160, 75, 40 + 170, 85), fill=(255, 212, 59))

def pop(t, t0, d=0.25):
    if t < t0: return 0.0
    x = clamp((t - t0) / d)
    return 1 + 0.12 * np.sin(x * np.pi) if x < 1 else 1.0

def draw_frame(t):
    ov = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    d = ImageDraw.Draw(ov)
    # ---- hook (visible from frame 0) ----
    hook_new = t >= T_NEW0
    l1, l2 = ("PARE de juntar", "texto com +") if not hook_new else ("Use f-string", 'f"{nome}"')
    col2 = (255, 95, 86) if not hook_new else (126, 231, 135)
    s = pop(t, 0 if not hook_new else T_NEW0, 0.3) or 1.0
    for txt, y, f, c in [(l1, 390, fHook, (255, 255, 255)), (l2, 490, fHook, col2)]:
        sz = f.size
        while d.textlength(txt, font=ImageFont.truetype(SANS_B, sz)) > (SAFE_R - SAFE_L - 30): sz -= 2
        fs = ImageFont.truetype(SANS_B, int(sz * s))
        g = Image.new("RGBA", (W, 200), (0, 0, 0, 0))
        ImageDraw.Draw(g).text((HC, 100), txt, font=fs, fill=(0, 0, 0, 200), anchor="mm")
        g = g.filter(ImageFilter.GaussianBlur(10))
        ov.alpha_composite(g, (0, y - 100 + 6))
        d.text((HC, y), txt, font=fs, fill=c, anchor="mm")
    pill = "PYTHON  •  DICA RÁPIDA"
    bw = d.textlength(pill, font=fPill) + 56
    d.rounded_rectangle((HC - bw / 2, 274, HC + bw / 2, 326), 26, fill=(255, 212, 59, 235))
    d.text((HC, 300), pill, font=fPill, fill=(25, 25, 40), anchor="mm")

    # ---- code panel ----
    p = panel.copy()
    pdd = ImageDraw.Draw(p)
    x0, y0 = 40 + 34, 40 + 70 + 22
    old_a = 1.0 - 0.6 * clamp((t - T_NEW0) / 0.3)
    for li, line in enumerate(OLD):
        x = x0 + 44; ly = y0 + li * LH
        pdd.text((x0 - 4, ly), f"{li + 1}", font=fCode, fill=(72, 80, 92, int(255 * old_a)))
        for s_, col in line:
            pdd.text((x, ly), s_, font=fCode, fill=col + (int(255 * old_a),))
            x += pdd.textlength(s_, font=fCode)
    if t > T_STRIKE:
        k = clamp((t - T_STRIKE) / 0.35)
        maxw = 0
        for li in STRIKE_ROWS:
            ly = y0 + li * LH + 22
            txt = "".join(s_ for s_, _ in OLD[li]); lead = len(txt) - len(txt.lstrip())
            xs = x0 + 44 + pdd.textlength(" " * lead, font=fCode) - 4
            w = pdd.textlength(txt.strip(), font=fCode) + 8
            maxw = max(maxw, xs + w)
            pdd.line((xs, ly, xs + w * k, ly), fill=(255, 95, 86, int(255 * old_a)), width=5)
        if k >= 1:
            pdd.text((maxw + 30, y0 + 3 * LH - 8), "✗", font=ImageFont.truetype(SANS_B, 64), fill=(255, 95, 86, int(255 * old_a)), anchor="lt")
    if t > T_NEW0 - 0.2:
        n = int(NEWLEN * clamp((t - T_NEW0) / (T_NEW1 - T_NEW0)))
        left = n; cx, cy = x0 + 44, y0 + NEW_ROW * LH
        for li, line in enumerate(NEW):
            ly = y0 + (NEW_ROW + li) * LH
            if left <= 0 and li > 0: break
            pdd.text((x0 - 4, ly), f"{NEW_ROW + li + 1}", font=fCode, fill=(72, 80, 92))
            x = x0 + 44
            for s_, col in line:
                if left <= 0: break
                part = s_[:left]; left -= len(part)
                pdd.text((x, ly), part, font=ImageFont.truetype(MONO_B, 31) if li >= 1 else fCode, fill=col)
                x += pdd.textlength(part, font=fCode)
            cx, cy = x, ly; left -= 1
        if t < T_CMD0 and int(t * 4) % 2 == 0 or T_NEW0 < t < T_NEW1:
            pdd.rectangle((cx + 2, cy + 4, cx + 5, cy + 40), fill=(255, 212, 59))
        if t > T_NEW1:
            ew = x0 + 44 + pdd.textlength("".join(s_ for s_, _ in NEW[1]), font=ImageFont.truetype(MONO_B, 31))
            pdd.text((ew + 24, y0 + (NEW_ROW + 1) * LH - 6), "✔", font=ImageFont.truetype(SANS_B, 52), fill=(39, 201, 63))
    if t > T_CMD0 - 0.2:
        ty = y0 + 7 * LH + 26
        pdd.line((40 + 24, ty - 14, 40 + PW - 24, ty - 14), fill=(48, 54, 61), width=2)
        pdd.text((x0, ty), "$", font=fCode, fill=(39, 201, 63))
        k = int(len(CMD) * clamp((t - T_CMD0) / (T_CMD1 - T_CMD0)))
        pdd.text((x0 + 40, ty), CMD[:k], font=fCode, fill=(230, 237, 243))
        if t > T_OUT:
            pdd.text((x0 + 40 + pdd.textlength(CMD, font=fCode) + 30, ty), "→  " + OUT, font=ImageFont.truetype(MONO_B, 31), fill=(126, 231, 135))
    ov.alpha_composite(p, (PX - 40, PY - 40))

    ba = ease((t - 7.0) / 0.4)
    if ba > 0:
        txt = "Salva pra não esquecer!"
        bw = d.textlength(txt, font=fBadge) + 70
        s2 = 0.85 + 0.15 * ba; cyb = 925
        hw, hh = bw / 2 * s2, 42 * s2
        d.rounded_rectangle((HC - hw, cyb - hh, HC + hw, cyb + hh), int(hh), fill=(39, 201, 63, int(240 * ba)))
        d.text((HC, cyb), txt, font=fBadge, fill=(255, 255, 255, int(255 * ba)), anchor="mm")
    ea = ease((t - 7.6) / 0.5)
    if ea > 0:
        cta = "Siga @leonydassousa para mais dicas de Python"
        fc = ImageFont.truetype(SANS_B, 30)
        cx_ = (SAFE_L + SAFE_R) / 2; cw = d.textlength(cta, font=fc) / 2 + 22
        d.rounded_rectangle((cx_ - cw, 1528, cx_ + cw, 1580), 26, fill=(13, 17, 23, int(215 * ea)))
        d.text((cx_, 1554), cta, font=fc, fill=(255, 255, 255, int(245 * ea)), anchor="mm")
    return ov

def main():
    dec = subprocess.Popen(["ffmpeg", "-loglevel", "error", "-f", "concat", "-safe", "0", "-i", "list.txt", "-ss", "4.5", "-t", "10",
                            "-f", "rawvideo", "-pix_fmt", "rgb24", "-"], stdout=subprocess.PIPE)
    enc = subprocess.Popen(["ffmpeg", "-loglevel", "error", "-y", "-f", "rawvideo", "-pix_fmt", "rgb24", "-s", f"{W}x{H}",
                            "-r", str(FPS), "-i", "-", "-i", "audio.wav", "-c:v", "libx264", "-crf", "18", "-preset", "veryfast",
                            "-pix_fmt", "yuv420p", "-c:a", "aac", "-b:a", "160k", "-shortest", "-movflags", "+faststart", "fstring.tmp.mp4"],
                           stdin=subprocess.PIPE)
    only = [int(x) for x in sys.argv[1:]]
    for f in range(N):
        raw = dec.stdout.read(W * H * 3)
        if len(raw) < W * H * 3: break
        if only and f not in only: continue
        fr0 = np.frombuffer(raw, np.uint8).reshape(H, W, 3)
        fr = np.empty_like(fr0); fr[SHIFT:] = fr0[:-SHIFT]; fr[:SHIFT] = fr0[:1]
        fr = fr.astype(np.float32) * shade
        base = Image.fromarray(np.clip(fr, 0, 255).astype(np.uint8)).convert("RGBA")
        base.alpha_composite(draw_frame(f / FPS))
        out = base.convert("RGB")
        if only:
            out.save(f"ov{f}.png")
        else:
            enc.stdin.write(out.tobytes())
    enc.stdin.close(); enc.wait()

# ---- audio ----
def make_audio():
    sr = 44100; dur = N / FPS
    tt = np.arange(int(sr * dur)) / sr
    a = np.zeros_like(tt)
    chords = [[261.6, 329.6, 392.0], [220, 261.6, 329.6], [174.6, 220, 261.6], [196, 246.9, 293.7]]
    for i, ch in enumerate(chords * 2):
        t0 = i * 1.6; m = (tt >= t0) & (tt < t0 + 1.8)
        env = np.sin(np.clip((tt[m] - t0) / 1.8, 0, 1) * np.pi) ** 0.8
        for fq in ch:
            a[m] += 0.05 * env * (np.sin(2 * np.pi * fq * tt[m]) + 0.3 * np.sin(2 * np.pi * fq * 2 * tt[m]))
    for k in np.arange(0.0, 10, 0.4):
        m = (tt >= k) & (tt < k + 0.15); x = tt[m] - k
        a[m] += 0.2 * np.sin(2 * np.pi * (55 + 90 * np.exp(-x * 30)) * x) * np.exp(-x * 22)
    rng = np.random.default_rng(1)
    def click(t0, vol=0.12):
        n = int(0.025 * sr); i0 = int(t0 * sr)
        if i0 + n >= len(a): return
        e = np.exp(-np.arange(n) / (0.004 * sr))
        a[i0:i0 + n] += vol * rng.uniform(-1, 1, n) * e
    # buzz on strike
    m = (tt >= T_STRIKE) & (tt < T_STRIKE + 0.35); x = tt[m] - T_STRIKE
    a[m] += 0.15 * np.sign(np.sin(2 * np.pi * 110 * x)) * np.exp(-x * 6)
    for c in range(NEWLEN):
        click(T_NEW0 + (c + 0.5) * (T_NEW1 - T_NEW0) / NEWLEN, 0.12)
    for c in range(len(CMD)):
        click(T_CMD0 + (c + 0.5) * (T_CMD1 - T_CMD0) / len(CMD), 0.1)
    for j, fq in enumerate([523.3, 659.3, 784.0, 1046.5]):
        t0 = T_OUT + j * 0.09; m = tt >= t0; x = tt[m] - t0
        a[m] += 0.12 * np.sin(2 * np.pi * fq * x) * np.exp(-x * 3.0)
    fade = np.clip((dur - tt) / 0.8, 0, 1)
    a = a * fade
    a = a / max(1e-6, np.abs(a).max()) * 0.8
    pcm = (a * 32767).astype(np.int16)
    with wave.open("audio.wav", "wb") as w:
        w.setnchannels(1); w.setsampwidth(2); w.setframerate(sr); w.writeframes(pcm.tobytes())

if __name__ == "__main__":
    make_audio()
    main()
