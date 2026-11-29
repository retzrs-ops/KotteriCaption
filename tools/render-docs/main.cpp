// 説明ページの絵の素材を描く。プラグインと同じ renderer と pop.h を使い、見本の PNG と跳ねのコマ PNG を書く
// 使い方: render-docs <fonts のフォルダ> <出力フォルダ>   （まとめるのは tools/render-docs/make_docs.py）
#include "../../src/pop.h"
#include "../../src/renderer.h"

#include <QDir>
#include <QFontDatabase>
#include <QGuiApplication>
#include <QPainter>
#include <vector>
#include <cstdio>

namespace {
Style base()
{
	Style s;
	s.text = QStringLiteral("キャプション");
	s.font = QStringLiteral("Mochiy Pop One");
	s.weight = 400;
	s.c1 = QColor("#ffe81a");
	s.s1w = 6;
	s.s1c = QColor("#3a1450");
	s.s2w = 0;
	s.s2c = QColor("#ffffff");
	return s;
}
void save(const QImage &img, const QString &dir, const QString &name)
{
	img.save(QDir(dir).filePath(name));
}
const QColor kBg(0x2b, 0x2b, 0x2b);
const uint64_t kBeat = 1000000000ull * 100; // 同期の時計の適当な原点（間隔の倍数）
} // namespace

int main(int argc, char **argv)
{
	QGuiApplication app(argc, argv);
	const QString fontDir = argc > 1 ? QString::fromLocal8Bit(argv[1]) : QStringLiteral("fonts");
	const QString out = argc > 2 ? QString::fromLocal8Bit(argv[2]) : QStringLiteral("docs-out");
	QDir().mkpath(out);
	for (const QString &f : QDir(fontDir).entryList({QStringLiteral("*.ttf")}))
		QFontDatabase::addApplicationFont(QDir(fontDir).filePath(f));

	// 見本（透明の背景に字だけ）
	{
		Style a = base();
		a.s1w = 0;
		a.shOn = false;
		save(renderCaption(a), out, "s_stroke0.png");
		a.s1w = 7;
		save(renderCaption(a), out, "s_stroke1.png");
		a.s2w = 7;
		a.s2c = QColor("#ffffff");
		save(renderCaption(a), out, "s_stroke2.png");

		Style b = base();
		b.shOn = false;
		save(renderCaption(b), out, "s_shadow0.png");
		b.shOn = true;
		b.shx = 6;
		b.shy = 6;
		b.shBlur = 0;
		b.shColor = QColor("#000000");
		save(renderCaption(b), out, "s_shadow1.png");
		b.shx = 4;
		b.shy = 6;
		b.shBlur = 16;
		save(renderCaption(b), out, "s_shadow2.png");

		Style c = base();
		save(renderCaption(c), out, "s_fill0.png");
		c.grad = true;
		c.c1 = QColor("#fff7b8");
		c.c2 = QColor("#ffc400");
		c.c3 = QColor("#a86b00");
		c.use3 = true;
		c.angle = 0;
		c.gloss = false;
		save(renderCaption(c), out, "s_fill1.png");
		c.gloss = true;
		save(renderCaption(c), out, "s_fill2.png");

		for (int al = 0; al < 3; al++) {
			Style d = base();
			d.text = QStringLiteral("こってり\nキャプション");
			d.align = al;
			d.shOn = false;
			save(renderCaption(d), out, QStringLiteral("s_align%1.png").arg(al));
		}
	}

	// 動く絵のコマ。実際と同じ popElapsedMs / popScale / popLift と、同じ描き方（字ごとに中心を軸に拡大して持ち上げる）
	const int stepMs = 40;
	struct Anim {
		const char *name;
		bool wave;
		int rows;
		double interval, dur, gap, jump, size;
	};
	const Anim anims[] = {
		{"all", false, 1, 1200, 280, 60, 25, 12},
		{"wave", true, 1, 1400, 500, 120, 40, 12},
		{"sync", false, 5, 1200, 280, 60, 25, 12},
	};
	for (const Anim &an : anims) {
		Style st = base();
		st.text = QStringLiteral("キャプション");
		st.shOn = true;
		st.shx = 5;
		st.shy = 5;
		st.shBlur = 0;
		st.shColor = QColor("#000000");
		st.popWave = an.wave;
		st.waveJump = (int)an.jump;
		std::vector<CharBand> bands;
		CharAtlas atlas;
		const QImage img = renderCaption(st, &bands, an.wave ? &atlas : nullptr);
		const int rowH = img.height() + 20, margin = 220;
		const int W = img.width() + margin * (an.rows > 1 ? 1 : 0) + 40, H = rowH * an.rows + 10;
		const int nFrames = (int)(an.interval / stepMs);
		for (int f = 0; f < nFrames; f++) {
			QImage canvas(W, H, QImage::Format_ARGB32_Premultiplied);
			canvas.fill(kBg);
			QPainter p(&canvas);
			p.setRenderHint(QPainter::SmoothPixmapTransform);
			p.setRenderHint(QPainter::Antialiasing);
			for (int r = 0; r < an.rows; r++) {
				PopParams pp;
				pp.sync = true;
				pp.intervalMs = an.interval;
				pp.delayMs = an.rows > 1 ? r * 150 : 0;
				pp.durMs = an.dur;
				pp.size = an.size;
				pp.gapMs = an.gap;
				pp.jump = an.jump;
				pp.fontPx = st.size;
				const uint64_t now = kBeat + (uint64_t)f * stepMs * 1000000ull;
				const int ox = (an.rows > 1 ? margin : 20), oy = 10 + r * rowH + 10;
				if (an.wave) {
					const QImage ap = atlas.image.convertToFormat(QImage::Format_ARGB32_Premultiplied);
					for (int layer = 0; layer < CharAtlas::kLayers; layer++)
						for (size_t i = 0; i < bands.size(); i++) {
							const CharBand &b = bands[i];
							const CharCell &cc = atlas.cells[i];
							if (cc.w <= 0 || cc.h <= 0)
								continue;
							const double el = popElapsedMs(pp, now, 0, (double)i * pp.gapMs);
							const float sc = popScale(el, pp);
							const float lift = popLift(el, pp) * (float)(pp.jump / 100.0 * pp.fontPx);
							const float px = (b.x0 + b.x1) / 2.0f, py = (b.y0 + b.y1) / 2.0f;
							p.save();
							p.translate(ox, oy);
							p.translate(px, py - lift);
							p.scale(sc, sc);
							p.translate(-px, -py);
							p.translate(cc.dx, cc.dy);
							p.drawImage(0, 0, ap, cc.ax, cc.ay + layer * atlas.layerH, cc.w, cc.h);
							p.restore();
						}
				} else {
					const float sc = popScale(popElapsedMs(pp, now, 0), pp);
					p.save();
					p.translate(ox + img.width() / 2.0, oy + img.height() / 2.0);
					p.scale(sc, sc);
					p.translate(-img.width() / 2.0, -img.height() / 2.0);
					p.drawImage(0, 0, img);
					p.restore();
				}
			}
			p.end();
			save(canvas.convertToFormat(QImage::Format_RGB32), out, QStringLiteral("a_%1_%2.png").arg(an.name).arg(f, 2, 10, QChar('0')));
		}
		std::printf("anim %s frames=%d size=%dx%d rowH=%d margin=%d\n", an.name, nFrames, W, H, rowH, margin);
	}
	return 0;
}
