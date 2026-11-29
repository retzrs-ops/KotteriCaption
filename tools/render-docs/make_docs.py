# 説明ページの絵（見本の比べ・動く絵）を作る。使い方:
#   python tools/render-docs/make_docs.py <render-docs.exe> <fonts のフォルダ> <出力 docs/images>
# render-docs.exe（CMake の render-docs）が描いた素材を、Pillow で並べて文字を入れ、PNG と animated WebP にする
import os, subprocess, sys, tempfile
from PIL import Image, ImageDraw, ImageFont

exe, fonts, out = sys.argv[1:4]
os.makedirs(out, exist_ok=True)
tmp = tempfile.mkdtemp()
subprocess.run([exe, fonts, tmp], check=True, stdout=subprocess.DEVNULL)
BG = (0x2b, 0x2b, 0x2b)
FONT = "C:/Windows/Fonts/YuGothB.ttc"


def font(n):
    return ImageFont.truetype(FONT, n)


def sheet(name, prefix, labels, bgcol=BG):
    ims = [Image.open(f"{tmp}/{prefix}{i}.png").convert("RGBA") for i in range(len(labels))]
    cw, top = 400, 20
    scale = min(1.0, (cw - 30) / max(i.width for i in ims))
    ims = [i.resize((int(i.width * scale), int(i.height * scale)), Image.LANCZOS) for i in ims]
    ch = max(i.height for i in ims)
    H = top + ch + 56
    img = Image.new("RGB", (cw * len(ims), H), bgcol)
    d = ImageDraw.Draw(img)
    for k, (im, lb) in enumerate(zip(ims, labels)):
        x = k * cw + (cw - im.width) // 2
        img.paste(im, (x, top + (ch - im.height) // 2), im)
        d.text((k * cw + cw // 2, top + ch + 28), lb, font=font(24), fill=(235, 235, 235), anchor="mm")
        if k:
            d.line([(k * cw, 12), (k * cw, H - 12)], fill=(70, 70, 70), width=2)
    img.save(f"{out}/{name}", optimize=True)


sheet("sample-stroke.png", "s_stroke", ["縁なし", "内側だけ", "2重の縁"])
sheet("sample-shadow.png", "s_shadow", ["影なし", "くっきり影", "ぼかし影"])
sheet("sample-fill.png", "s_fill", ["1色", "グラデーション", "グラデーション＋ツヤ"])
sheet("sample-align.png", "s_align", ["左", "中央", "右"])


def anim(name, prefix, scale, labels=None):
    frames = sorted(f for f in os.listdir(tmp) if f.startswith(prefix))
    ims = []
    for f in frames:
        im = Image.open(f"{tmp}/{f}").convert("RGB")
        if labels:
            d = ImageDraw.Draw(im)
            rowH = 158
            for r, lb in enumerate(labels):
                d.text((200, 10 + r * rowH + 10 + 79), lb, font=font(32), fill=(235, 235, 235), anchor="rm")
        ims.append(im.resize((int(im.width * scale), int(im.height * scale)), Image.LANCZOS))
    ims[0].save(f"{out}/{name}", save_all=True, append_images=ims[1:], duration=40, loop=0, quality=80, method=4)
    print(name, len(ims), "frames", os.path.getsize(f"{out}/{name}"), "bytes")


anim("anim-all.webp", "a_all_", 0.8)
anim("anim-wave.webp", "a_wave_", 0.8)
anim("anim-sync.webp", "a_sync_", 0.7, [f"ずらし {d}" for d in (0, 150, 300, 450, 600)])
