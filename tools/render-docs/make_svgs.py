# 説明ページの図（SVG）を作る。使い方: python tools/render-docs/make_svgs.py <docs/images>
# 並び順・文言は src/caption-dock.cpp / src/caption-source.cpp と data/locale/ja-JP.ini のとおり
import math
import os
import sys
from xml.sax.saxutils import escape

out = sys.argv[1]
BG, PANEL, FIELD, BTN, BTN_D = "#1f2226", "#2d3237", "#16181b", "#4a5159", "#33383d"
TX, MUTE, LINE, ACC, NUM = "#e8eaec", "#9aa5b0", "#434a52", "#5aa2ff", "#e8a33d"
FF = "Yu Gothic UI, Meiryo UI, Hiragino Sans, sans-serif"
EDGE = "#4a5159"
DARKTX = "#0b1522"


class S:
    def __init__(s, w, h):
        s.w, s.h, s.p = w, h, []

    def add(s, x):
        s.p.append(x)

    def rect(s, x, y, w, h, fill=PANEL, stroke=None, r=4, dash=None, sw=1):
        st = f' stroke="{stroke}" stroke-width="{sw}"' if stroke else ""
        if dash:
            st += f' stroke-dasharray="{dash}"'
        s.add(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="{r}" fill="{fill}"{st}/>')

    def text(s, x, y, t, size=14, fill=TX, anchor="start", weight="normal"):
        s.add(f'<text x="{x}" y="{y}" font-size="{size}" fill="{fill}" text-anchor="{anchor}" font-weight="{weight}">{escape(t)}</text>')

    def line(s, x1, y1, x2, y2, c=LINE, w=1):
        s.add(f'<line x1="{x1}" y1="{y1}" x2="{x2}" y2="{y2}" stroke="{c}" stroke-width="{w}"/>')

    def num(s, x, y, n):
        s.add(f'<circle cx="{x}" cy="{y}" r="11" fill="{NUM}"/>')
        s.text(x, y + 5, str(n), 14, "#1a1204", "middle", "bold")

    def button(s, x, y, w, h, t, enabled=True, size=14):
        s.rect(x, y, w, h, BTN if enabled else BTN_D, "#5d656e" if enabled else "#3a4046")
        s.text(x + w / 2, y + h / 2 + 5, t, size, TX if enabled else "#6d757d", "middle")

    def combo(s, x, y, w, h, t, size=14):
        s.rect(x, y, w, h, BTN, "#5d656e")
        s.text(x + 8, y + h / 2 + 5, t, size)
        s.add(f'<path d="M{x+w-16} {y+h/2-3} l5 6 l5 -6 z" fill="{TX}"/>')

    def arrow(s, x1, y1, x2, y2, c=ACC):
        s.add(f'<path d="M{x1} {y1} L{x2} {y2}" stroke="{c}" stroke-width="3" fill="none"/>')
        a = math.atan2(y2 - y1, x2 - x1)
        p = [(x2, y2), (x2 - 12 * math.cos(a - .45), y2 - 12 * math.sin(a - .45)), (x2 - 12 * math.cos(a + .45), y2 - 12 * math.sin(a + .45))]
        pts = " ".join(f"{u:.1f},{v:.1f}" for u, v in p)
        s.add(f'<polygon points="{pts}" fill="{c}"/>')

    def save(s, name, title):
        body = "\n".join(s.p)
        with open(os.path.join(out, name), "w", encoding="utf-8") as f:
            f.write(f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {s.w} {s.h}" width="{s.w}" height="{s.h}" '
                    f'font-family="{FF}" role="img" aria-label="{escape(title)}">\n<rect width="{s.w}" height="{s.h}" fill="{BG}"/>\n{body}\n</svg>\n')


# ---- 1. ドックの図（コードの並び：追加ボタン / 名前 / 文字欄 / ［表示］［設定］跳ね まとめて 注記）
s = S(780, 350)
s.rect(10, 10, 760, 330, "#262a2e", "#3a4046", 6)
s.text(24, 36, "こってりキャプション", 13, MUTE)
s.button(24, 48, 190, 30, "＋ キャプションを追加")
fx, fy, fw = 24, 100, 600
s.rect(fx, fy, fw, 150, PANEL, EDGE, 3)
s.text(fx + 12, fy + 24, "キャプション 1", 14)
s.rect(fx + 10, fy + 34, fw - 20, 62, FIELD, EDGE, 2)
s.text(fx + 18, fy + 56, "こんにちは", 14)
by = fy + 108
s.button(fx + 10, by, 62, 28, "非表示")
s.button(fx + 80, by, 54, 28, "設定")
s.combo(fx + 142, by, 108, 28, "跳ね 止め")
s.combo(fx + 258, by, 98, 28, "まとめて", 13)
s.text(fx + 366, by + 19, "（注記）", 13, MUTE)
s.num(fx + 640, fy + 20, 1); s.line(fx + 600, fy + 20, fx + 628, fy + 20, NUM)
s.num(fx + 640, fy + 65, 2); s.line(fx + 600, fy + 65, fx + 628, fy + 65, NUM)
pts = {3: fx + 41, 4: fx + 107, 5: fx + 196, 6: fx + 307, 7: fx + 400}
ys = {3: 272, 4: 296, 5: 272, 6: 296, 7: 272}
for k, x in pts.items():
    s.line(x, by + 28, x, ys[k] - 11, NUM)
    s.num(x, ys[k], k)
s.text(fx + 660 - 24, fy + 8, "", 1)
s.text(24, 334, "①名前　②文字欄　③［表示］／［非表示］　④［設定］　⑤跳ね　⑥まとめて／波　⑦注記（「このシーンに無い」など）", 12, MUTE)
s.save("dock-layout.svg", "ドックの1つの枠の並び。上に［＋ キャプションを追加］、その下に名前、文字欄、［表示］［設定］、跳ねと跳ね方の選び方、注記が並ぶ。")

# ---- 2. ドックの状態
s = S(820, 640)
cells = [
    ("出ている時：［非表示］と書かれる", dict(show="非表示")),
    ("隠れている時：［表示］と書かれる", dict(show="表示")),
    ("今のシーンに無い時：［表示］は押せない", dict(show="表示", note=True, en=False)),
]
for i, (t, kw) in enumerate(cells):
    x, y = 14 + (i % 2) * 400, 14 + (i // 2) * 200
    s.text(x, y + 14, t, 13, TX)
    s.rect(x, y + 22, 380, 130, PANEL, EDGE, 3)
    s.text(x + 10, y + 44, "キャプション 1", 13)
    s.rect(x + 8, y + 52, 364, 28, FIELD, EDGE, 2)
    by = y + 90
    s.button(x + 8, by, 52, 26, kw["show"], kw.get("en", True), 13)
    s.button(x + 66, by, 46, 26, "設定", True, 13)
    s.combo(x + 118, by, 92, 26, "跳ね 止め", 12)
    s.combo(x + 216, by, 80, 26, "まとめて", 12)
    if kw.get("note"):
        s.text(x + 302, by + 12, "このシーンに", 11, MUTE)
        s.text(x + 302, by + 25, "無い", 11, MUTE)
x, y = 414, 214
s.text(x, y + 14, "5つになった時：［＋ キャプションを追加］が押せない", 13)
s.rect(x, y + 22, 380, 150, PANEL, EDGE, 3)
s.button(x + 10, y + 32, 170, 26, "＋ キャプションを追加", False, 13)
for k in range(5):
    s.rect(x + 10 + k * 72, y + 70, 66, 90, FIELD, EDGE, 3)
    s.text(x + 43 + k * 72, y + 120, f"枠 {k+1}", 13, MUTE, "middle")
y = 394
s.text(14, y + 14, "跳ねを選ぶ：［跳ね］は 止め／別々／同期、その右は まとめて／波", 13)
s.rect(14, y + 22, 380, 210, PANEL, EDGE, 3)
s.combo(24, y + 32, 120, 26, "跳ね 同期", 13)
s.combo(156, y + 32, 140, 26, "波（1文字ずつ）", 13)
for i, t in enumerate(["跳ね 止め", "跳ね 別々", "跳ね 同期"]):
    s.rect(24, y + 62 + i * 26, 120, 26, ACC if i == 2 else BTN, "#5d656e", 0)
    s.text(32, y + 80 + i * 26, t, 13, DARKTX if i == 2 else TX)
for i, t in enumerate(["まとめて", "波（1文字ずつ）"]):
    s.rect(156, y + 62 + i * 26, 140, 26, ACC if i == 1 else BTN, "#5d656e", 0)
    s.text(164, y + 80 + i * 26, t, 13, DARKTX if i == 1 else TX)
s.text(24, y + 190, "「止め」を選ぶと跳ねません。", 12, MUTE)
s.text(24, y + 208, "別々／同期の違いは「跳ねの使い方」へ。", 12, MUTE)
s.text(414, y + 100, "選ぶとすぐに、そのキャプションの", 13, MUTE)
s.text(414, y + 122, "跳ねの設定（定期的に跳ねる・跳ねの時計・", 13, MUTE)
s.text(414, y + 144, "跳ね方）が書き換わります。", 13, MUTE)
s.save("dock-states.svg", "ドックの状態の違い。［非表示］と［表示］の表記、「このシーンに無い」、5つで追加が押せない時、跳ねの選び方。")

# ---- 3. 設定の窓（obs_properties の並び順）
groups = [
    ("文字と行揃え", "表示する文字（改行できます）と、複数行の時の行揃え。", [("文字", "multi", "こんにちは"), ("行揃え", "combo", "中央")]),
    ("字体", "字体・太さ・斜体・字の間隔。字体ファイルを指定すると、そちらが優先されます。", [("字体", "font", "字体を選択…"), ("字体ファイル（省略可）", "path", "（空）"), ("太さ", "combo", "標準（400）"), ("斜体", "check", ""), ("字の間隔", "slider", "0")]),
    ("塗り", "文字の色。「グラデーション」なら向きを決め、ツヤで光り方を足せます。", [("塗り", "combo", "1色"), ("色1", "color", "#ffe81a"), ("色2", "color", "#ffb300"), ("色3", "color", "#ff6a00"), ("3色にする", "check", ""), ("グラデーションの向き", "slider", "0"), ("ツヤ", "check", "")]),
    ("縁（2重）", "内側と外側の縁。太さ 0 でその縁はなしです。", [("内側の縁の太さ", "slider", "5"), ("内側の縁の色", "color", "#1e1e1e"), ("外側の縁の太さ", "slider", "0"), ("外側の縁の色", "color", "#ffffff")]),
    ("影", "「影」をオンにすると、位置・ぼかし・色が効きます。", [("影", "check", ""), ("影の横位置", "slider", "4"), ("影の縦位置", "slider", "4"), ("影のぼかし", "slider", "0"), ("影の色", "color", "#000000")]),
    ("余白", "文字のまわりのあき。縁・影・跳ねで切れる時は増やします。", [("余白", "slider", "10")]),
    ("跳ね", "「定期的に跳ねる」をオンにすると、下の項目が効きます。波の時だけ、最後の2つが効きます。", [("定期的に跳ねる", "check", ""), ("跳ねの時計", "combo", "別々"), ("跳ねる間隔（秒）", "slider", "5"), ("拍からのずらし（ミリ秒）", "slider", "0"), ("跳ねの大きさ（％）", "slider", "12"), ("跳ねの長さ（ミリ秒）", "slider", "280"), ("跳ね方", "combo", "まとめて"), ("1文字ごとのずれ（ミリ秒）", "slider", "60"), ("波で跳ぶ高さ（字の高さの％）", "slider", "25")]),
    ("テンプレート", "一覧から選んで［テンプレートを当てる］を押すと、見た目がまとめて変わります。一番下にあります。", [("テンプレート", "combo", "こってり標準（今の再現）"), ("", "button", "テンプレートを当てる")]),
]
RH, GAP, X0, WW = 26, 14, 24, 470
def wrap(desc, n=22):
    lines, cur = [], ""
    for ch in desc:
        cur += ch
        if len(cur) >= n:
            lines.append(cur)
            cur = ""
    if cur:
        lines.append(cur)
    return lines


def gheight(g):
    return max(len(g[2]) * RH + 8, 50 + len(wrap(g[1])) * 20)


H = 46 + sum(gheight(g) + GAP for g in groups) + 10
s = S(830, H)
s.rect(X0, 10, WW, H - 20, PANEL, EDGE, 6)
s.text(X0 + 14, 34, "設定の窓（上から順に並ぶ）", 13, MUTE)
y = 46
for gi, (gn, desc, items) in enumerate(groups, 1):
    gh = gheight(groups[gi - 1])
    s.rect(X0 + 8, y, WW - 16, gh, "none", NUM, 4, "5 3", 1.5)
    s.num(X0 - 4, y + 12, gi)
    for k, (lab, kind, val) in enumerate(items):
        ry = y + 4 + k * RH
        cx = X0 + 220
        if kind != "button":
            s.text(X0 + 18, ry + 18, lab, 13)
        if kind == "multi":
            s.rect(cx, ry + 2, 220, 22, FIELD, EDGE, 2)
            s.text(cx + 6, ry + 18, val, 12)
        elif kind in ("combo", "font", "path"):
            s.rect(cx, ry + 2, 220, 22, BTN if kind != "path" else FIELD, "#5d656e", 2)
            s.text(cx + 6, ry + 18, val, 12, TX if kind != "path" else MUTE)
            if kind == "combo":
                s.add(f'<path d="M{cx+204} {ry+11} l5 6 l5 -6 z" fill="{TX}"/>')
        elif kind == "check":
            s.rect(cx, ry + 5, 16, 16, FIELD, "#8a949e", 2)
        elif kind == "color":
            s.rect(cx, ry + 4, 44, 18, val, "#8a949e", 2)
        elif kind == "slider":
            s.line(cx, ry + 13, cx + 170, ry + 13, "#6d757d", 3)
            s.add(f'<circle cx="{cx+34}" cy="{ry+13}" r="6" fill="{ACC}"/>')
            s.text(cx + 214, ry + 18, val, 12, MUTE, "end")
        elif kind == "button":
            s.button(cx, ry + 2, 220, 22, val, True, 12)
    s.text(X0 + WW + 24, y + 20, f"{gi}　{gn}", 15, NUM, weight="bold")
    for li, ln in enumerate(wrap(desc)):
        s.text(X0 + WW + 24, y + 42 + li * 20, ln, 13, TX)
    y += gh + GAP
s.save("settings-window.svg", "設定の窓の項目の並び。上から、文字と行揃え、字体、塗り、縁、影、余白、跳ね、テンプレートの8つのまとまりに、番号と説明を付けた図。")

# ---- 4. OBS のどこを押すか
s = S(860, 340)
s.text(14, 24, "A　上のメニューから", 14, TX, weight="bold")
s.rect(14, 34, 400, 28, PANEL, EDGE, 0)
for t, x in [("ファイル", 22), ("編集", 92), ("表示", 140), ("ドック", 194), ("プロファイル", 258), ("ツール", 348)]:
    if t == "ドック":
        s.rect(x - 6, 36, 54, 24, ACC, None, 2)
    s.text(x, 53, t, 13, DARKTX if t == "ドック" else TX)
s.rect(188, 62, 232, 116, PANEL, EDGE, 0)
for i, t in enumerate(["シーン", "ソース", "音声ミキサー", "こってりキャプション"]):
    hot = t.startswith("こって")
    if hot:
        s.rect(190, 66 + i * 28, 228, 26, ACC, None, 2)
    s.text(202, 84 + i * 28, t, 13, DARKTX if hot else TX)
s.num(140, 24, 1)
s.num(436, 152, 2)
s.text(14, 214, "① 「ドック」を押す　② 「こってりキャプション」を押す", 13, TX)
s.text(14, 236, "→ ドックが開き、［＋ キャプションを追加］が出ます。", 13, MUTE)
s.text(14, 258, "（ドックを一度閉じた時も、同じ所から出せます）", 13, MUTE)
s.text(450, 24, "B　ソースの「＋」から", 14, TX, weight="bold")
s.rect(450, 34, 396, 250, PANEL, EDGE, 0)
s.text(462, 56, "ソース", 13, MUTE)
s.rect(458, 64, 380, 26, "#383e44", None, 2)
s.text(468, 82, "ゲームキャプチャ", 13)
s.rect(458, 94, 380, 26, "#383e44", None, 2)
s.text(468, 112, "キャプション 1", 13)
s.rect(458, 244, 380, 32, BG, None, 2)
for i, t in enumerate(["＋", "－", "⚙", "▲", "▼"]):
    s.rect(466 + i * 36, 248, 30, 24, ACC if i == 0 else BTN, None, 2)
    s.text(481 + i * 36, 266, t, 14, DARKTX if i == 0 else TX, "middle")
s.rect(466, 150, 220, 88, "#383e44", "#5d656e", 0)
for i, t in enumerate(["ウィンドウキャプチャ", "画像", "こってりキャプション"]):
    if i == 2:
        s.rect(468, 152 + i * 28, 216, 26, ACC, None, 2)
    s.text(476, 170 + i * 28, t, 13, DARKTX if i == 2 else TX)
s.num(700, 262, 1)
s.num(700, 218, 2)
s.text(450, 306, "① ソースの「＋」を押す　② 「こってりキャプション」を押す", 13, TX)
s.text(450, 328, "→ 今のシーンに足され、ドックにも枠が出ます。", 13, MUTE)
s.save("obs-where.svg", "OBSで押す場所。上のメニューの「ドック」から「こってりキャプション」、またはソースの「＋」から「こってりキャプション」を選ぶ。")

# ---- 5. 最初の1つまでの流れ（4コマ）
s = S(1000, 250)
panels = ["① ドックを出す", "② 追加を押す", "③ 文字を打つ", "④ プレビューで動かす"]
for i, t in enumerate(panels):
    x = 10 + i * 248
    s.rect(x, 10, 232, 230, PANEL, EDGE, 8)
    s.text(x + 116, 36, t, 15, TX, "middle", "bold")
    if i == 0:
        s.rect(x + 20, 56, 192, 26, BG, EDGE, 0)
        s.rect(x + 100, 58, 48, 22, ACC, None, 2)
        s.text(x + 124, 74, "ドック", 12, DARKTX, "middle")
        s.rect(x + 92, 84, 120, 56, BG, EDGE, 0)
        s.rect(x + 94, 112, 116, 24, ACC, None, 2)
        s.text(x + 100, 129, "こってりキャプション", 11, DARKTX)
        s.text(x + 116, 176, "上のメニュー「ドック」から", 12, MUTE, "middle")
        s.text(x + 116, 196, "「こってりキャプション」", 12, MUTE, "middle")
    elif i == 1:
        s.button(x + 26, 70, 180, 32, "＋ キャプションを追加", True, 13)
        s.rect(x + 26, 120, 180, 50, BG, EDGE, 3)
        s.text(x + 38, 142, "キャプション 1", 12)
        s.text(x + 116, 198, "「キャプション 1」が", 12, MUTE, "middle")
        s.text(x + 116, 218, "今のシーンに入る", 12, MUTE, "middle")
    elif i == 2:
        s.rect(x + 20, 60, 192, 70, FIELD, ACC, 2, None, 2)
        s.text(x + 30, 86, "こんにちは", 14)
        s.rect(x + 102, 72, 2, 18, TX)
        s.text(x + 116, 160, "少し待つと反映。すぐなら", 12, MUTE, "middle")
        s.text(x + 116, 180, "Ctrl + Enter", 12, MUTE, "middle")
    else:
        s.rect(x + 20, 56, 192, 110, "#101214", EDGE, 0)
        s.rect(x + 56, 90, 120, 38, "none", ACC, 0, "4 3", 1.5)
        s.text(x + 116, 117, "こんにちは", 18, "#ffe81a", "middle", "bold")
        for cx_, cy_ in [(56, 90), (176, 90), (56, 128), (176, 128)]:
            s.rect(x + cx_ - 4, cy_ - 4, 8, 8, ACC, None, 1)
        s.text(x + 116, 190, "ドラッグで位置、角で大きさ", 12, MUTE, "middle")
    if i < 3:
        s.arrow(x + 233, 125, x + 247, 125)
s.save("flow-first.svg", "最初の1つを出すまでの流れ。ドックを出す、追加を押す、文字を打つ、プレビューで動かす。")
print("ok")
