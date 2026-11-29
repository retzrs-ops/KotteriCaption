// 見た目の確かめ用。キャプションの改行・行揃えを描いて PNG を書き、行が分かれていることを数値で確かめる
#include "../../src/pop.h"
#include "../../src/renderer.h"
#include "../../src/templates.h"

#include <QDir>
#include <QFontDatabase>
#include <QGuiApplication>
#include <QPainter>
#include <algorithm>
#include <cstdio>
#include <cstdlib>

namespace {
int bad = 0;
void check(bool ok, const char *what)
{
	std::printf("%s %s\n", ok ? "OK" : "NG", what);
	if (!ok)
		bad++;
}
// 不透明（alpha>0）な画素がある行の範囲 [top,bottom]
bool rowSpan(const QImage &img, int &top, int &bottom)
{
	const QImage a = img.convertToFormat(QImage::Format_ARGB32);
	top = -1;
	bottom = -1;
	for (int y = 0; y < a.height(); y++)
		for (int x = 0; x < a.width(); x++)
			if (qAlpha(a.pixel(x, y)) > 0) {
				if (top < 0)
					top = y;
				bottom = y;
				break;
			}
	return top >= 0;
}
// y の行で字がある x の範囲
bool colSpan(const QImage &img, int y0, int y1, int &left, int &right)
{
	const QImage a = img.convertToFormat(QImage::Format_ARGB32);
	left = a.width();
	right = -1;
	for (int y = y0; y <= y1; y++)
		for (int x = 0; x < a.width(); x++)
			if (qAlpha(a.pixel(x, y)) > 0) {
				left = std::min(left, x);
				right = std::max(right, x);
			}
	return right >= 0;
}
} // namespace

int main(int argc, char **argv)
{
	QGuiApplication app(argc, argv);
	const QString fontDir = argc > 1 ? QString::fromLocal8Bit(argv[1]) : QStringLiteral("fonts");
	const QString outDir = argc > 2 ? QString::fromLocal8Bit(argv[2]) : QStringLiteral("render-test");
	QDir().mkpath(outDir);
	int loaded = 0;
	for (const QString &f : QDir(fontDir).entryList({QStringLiteral("*.ttf")}))
		if (QFontDatabase::addApplicationFont(QDir(fontDir).filePath(f)) >= 0)
			loaded++;
	std::printf("fonts loaded: %d\n", loaded);

	// 8テンプレートで1行
	for (int i = 0; i < kTemplateCount; i++) {
		Style s;
		s.text = QStringLiteral("キャプション");
		applyTemplate(s, i);
		QImage img = renderCaption(s);
		img.save(QDir(outDir).filePath(QStringLiteral("t%1.png").arg(i + 1)));
		int t, b;
		check(img.width() > 1 && rowSpan(img, t, b), "template renders non-empty");
	}

	// 改行：1行 / 2行 / 3行
	Style one;
	one.text = QStringLiteral("あいうえお");
	Style two = one;
	two.text = QStringLiteral("あいうえお\nあいうえお");
	Style three = one;
	three.text = QStringLiteral("あいうえお\nあいうえお\nあいうえお");
	const QImage i1 = renderCaption(one), i2 = renderCaption(two), i3 = renderCaption(three);
	i1.save(QDir(outDir).filePath(QStringLiteral("lines1.png")));
	i2.save(QDir(outDir).filePath(QStringLiteral("lines2.png")));
	i3.save(QDir(outDir).filePath(QStringLiteral("lines3.png")));
	std::printf("height 1 line=%d 2 lines=%d 3 lines=%d (width %d/%d/%d)\n", i1.height(), i2.height(), i3.height(),
		    i1.width(), i2.width(), i3.width());
	check(i2.height() > i1.height(), "2 lines taller than 1 line");
	check(i3.height() > i2.height(), "3 lines taller than 2 lines");
	check(std::abs(i2.width() - i1.width()) <= 2, "same-width lines keep the width");
	// 行間 = 字の高さ×1.15 付近（2行の高さ増分が 96*1.15 に近い）
	const int inc = i2.height() - i1.height();
	std::printf("line pitch increase=%d (expected about %d)\n", inc, (int)(one.size * 1.15));
	check(std::abs(inc - (int)(one.size * 1.15)) <= 6, "line pitch about size*1.15");
	// 行が分かれている：2行目の字の上端の前に、字の無い行（行間の隙間）が無くても、各行の帯に字がある
	{
		int t, b;
		check(rowSpan(i2, t, b) && (b - t) > (int)(one.size * 1.15), "two lines span more than one pitch");
	}

	// 空行も1行として高さに入る
	Style gap = one;
	gap.text = QStringLiteral("あいうえお\n\nあいうえお");
	const QImage ig = renderCaption(gap);
	ig.save(QDir(outDir).filePath(QStringLiteral("gap.png")));
	check(ig.height() > i2.height(), "blank line adds height");

	// 行揃え：短い行を下に置いて、左右位置を比べる
	int lefts[3] = {0, 0, 0}, rights[3] = {0, 0, 0};
	for (int al = 0; al < 3; al++) {
		Style a = one;
		a.text = QStringLiteral("あいうえおかきくけこ\nあい");
		a.align = al;
		const QImage im = renderCaption(a);
		im.save(QDir(outDir).filePath(QStringLiteral("align%1.png").arg(al)));
		int t, b;
		rowSpan(im, t, b);
		const int mid = t + (int)((b - t) * 0.85); // 下の短い行の帯
		int l, r;
		check(colSpan(im, mid, b, l, r), "short line has pixels");
		lefts[al] = l;
		rights[al] = r;
		std::printf("align=%d short line x=[%d,%d] width=%d\n", al, l, r, im.width());
	}
	check(lefts[0] < lefts[1] && lefts[1] < lefts[2], "short line moves right: left < center < right");
	check(rights[0] < rights[1] && rights[1] < rights[2], "short line right edge moves right");


	// 波の帯：文字ごとの範囲が文字数と同じ数・左から順・重ならない
	{
		Style w = one;
		w.popWave = true;
		w.waveJump = 25;
		std::vector<CharBand> b;
		const QImage iw = renderCaption(w, &b);
		check(iw.height() > i1.height() + 20, "wave adds top margin");
		check((int)b.size() == 5, "one band per character (5)");
		bool order = true, overlap = false;
		for (size_t k = 0; k < b.size(); k++) {
			std::printf("band %zu x=[%d,%d) y=[%d,%d)\n", k, b[k].x0, b[k].x1, b[k].y0, b[k].y1);
			if (b[k].x1 <= b[k].x0)
				order = false;
			if (k > 0 && b[k].x0 < b[k - 1].x1)
				overlap = true;
			if (k > 0 && b[k].x0 < b[k - 1].x0)
				order = false;
		}
		check(order, "bands go left to right");
		check(!overlap, "bands do not overlap");
		check(b.front().x0 == 0 && b.back().x1 == iw.width(), "bands cover the image width");
		Style w2 = w;
		w2.text = QStringLiteral("あいう\nえお");
		std::vector<CharBand> b2;
		renderCaption(w2, &b2);
		check((int)b2.size() == 5, "two lines: 5 bands");
		bool sep = b2[2].y1 <= b2[3].y0 && b2[0].line == 0 && b2[3].line == 1;
		check(sep, "line 1 and line 2 bands separated in y");
	}

	// 波のアトラス：止まっている状態に並べ直した画像が、今の1枚の画像と近い。各切り出しの端の1pxは透明
	for (int ti = 0; ti < kTemplateCount; ti++) {
		Style w;
		w.text = QStringLiteral("あいう\nえおか");
		applyTemplate(w, ti);
		w.popWave = true;
		std::vector<CharBand> b;
		CharAtlas at;
		const QImage full = renderCaption(w, &b, &at);
		check(at.cells.size() == b.size() && !at.image.isNull(), "atlas has one cell per character");
		QImage re(full.width(), full.height(), QImage::Format_ARGB32_Premultiplied);
		re.fill(Qt::transparent);
		const QImage atp = at.image.convertToFormat(QImage::Format_ARGB32_Premultiplied);
		const QImage ata = at.image.convertToFormat(QImage::Format_ARGB32);
		bool edgeOk = true, gapOk = true;
		{
			QPainter p(&re);
			for (int layer = 0; layer < CharAtlas::kLayers; layer++)
				for (const CharCell &cc : at.cells) {
					if (cc.w <= 0)
						continue;
					const int ay = cc.ay + layer * at.layerH;
					p.drawImage(cc.dx, cc.dy, atp, cc.ax, ay, cc.w, cc.h);
					for (int x = 0; x < cc.w; x++)
						if (qAlpha(ata.pixel(cc.ax + x, ay)) || qAlpha(ata.pixel(cc.ax + x, ay + cc.h - 1)))
							edgeOk = false;
					for (int y = 0; y < cc.h; y++)
						if (qAlpha(ata.pixel(cc.ax, ay + y)) || qAlpha(ata.pixel(cc.ax + cc.w - 1, ay + y)))
							edgeOk = false;
				}
			p.end();
		}
		// 切り出しの間（隣との境）が透明か：すべての切り出しの外の画素は alpha 0
		{
			QImage mark(ata.width(), ata.height(), QImage::Format_Grayscale8);
			mark.fill(0);
			for (int layer = 0; layer < CharAtlas::kLayers; layer++)
				for (const CharCell &cc : at.cells)
					for (int y = 0; y < cc.h && cc.w > 0; y++)
						for (int x = 0; x < cc.w; x++)
							mark.setPixel(cc.ax + x, cc.ay + layer * at.layerH + y, qRgb(255, 255, 255));
			for (int y = 0; y < ata.height(); y++)
				for (int x = 0; x < ata.width(); x++)
					if (qGray(mark.pixel(x, y)) == 0 && qAlpha(ata.pixel(x, y)) != 0)
						gapOk = false;
		}
		const QImage ref = full.convertToFormat(QImage::Format_ARGB32_Premultiplied);
		long long sum = 0, over = 0, n = (long long)ref.width() * ref.height();
		int mx = 0;
		for (int y = 0; y < ref.height(); y++)
			for (int x = 0; x < ref.width(); x++) {
				const QRgb a = ref.pixel(x, y), c2 = re.pixel(x, y);
				const int d = std::max({std::abs(qRed(a) - qRed(c2)), std::abs(qGreen(a) - qGreen(c2)),
							std::abs(qBlue(a) - qBlue(c2)), std::abs(qAlpha(a) - qAlpha(c2))});
				sum += d;
				mx = std::max(mx, d);
				if (d > 32)
					over++;
			}
		const double mean = (double)sum / (double)n, frac = 100.0 * (double)over / (double)n;
		std::printf("atlas template %d: %dx%d cells=%zu max diff=%d mean diff=%.4f pixels>32: %.3f%%\n", ti + 1,
			    at.image.width(), at.image.height(), at.cells.size(), mx, mean, frac);
		re.convertToFormat(QImage::Format_RGBA8888).save(QDir(outDir).filePath(QStringLiteral("atlas_re%1.png").arg(ti + 1)));
		at.image.save(QDir(outDir).filePath(QStringLiteral("atlas%1.png").arg(ti + 1)));
		check(mean < 1.0 && frac < 1.0, "atlas recomposed is close to the single image");
		check(edgeOk, "atlas cell edges (1px) are transparent");
		check(gapOk, "atlas gaps between cells are transparent");
	}

	// 拍の計算
	{
		PopParams p;
		p.sync = true;
		p.intervalMs = 5000;
		const uint64_t t0 = 123456789ull * 1000000ull; // 同期の時計
		// 同期：開始の違う2つ（startNs 違い）でも同じ時刻に同じ経過
		const double a = popElapsedMs(p, t0, 111, 0), b = popElapsedMs(p, t0, 999999, 0);
		check(a == b, "sync: two sources give the same elapsed at the same time");
		const double beatNow = popElapsedMs(p, (t0 / 5000000000ull + 1) * 5000000000ull, 0);
		check(beatNow == 0.0, "sync: beat starts at multiples of interval");
		// ずらし：delay 300 ms なら、拍から 300 ms 後に経過 0
		PopParams d = p;
		d.delayMs = 300;
		const uint64_t beat = (t0 / 5000000000ull + 1) * 5000000000ull;
		check(popElapsedMs(d, beat + 300000000ull, 0) == 0.0, "sync: delay shifts the beat by 300 ms");
		check(popElapsedMs(d, beat + 100000000ull, 0) > 4000, "sync: before the delayed beat it is not popping");
		check(popScale(popElapsedMs(p, beat + 93333334ull, 0), p) > 1.11f, "sync: scale peaks (about 1.12) a third into the pop");
		check(popScale(popElapsedMs(p, beat + 2000000000ull, 0), p) == 1.0f, "scale is 1 outside the pop");
		// 波：文字 k は gap*k 遅れる
		check(popElapsedMs(p, beat + 180000000ull, 0, 3 * 60.0) == 0.0, "wave: char 3 starts 180 ms after the beat");
		check(popElapsedMs(p, beat + 100000000ull, 0, 3 * 60.0) > 4000, "wave: char 3 has not started yet");
		// 別々：開始から数える（開始前は負）
		PopParams s;
		s.sync = false;
		s.intervalMs = 5000;
		check(popElapsedMs(s, 1000000000ull + 5000000000ull, 1000000000ull) == 0.0, "sep: first beat after one interval from start");
		check(popElapsedMs(s, 1000000000ull + 100000000ull, 1000000000ull) == 100.0, "sep: 100 ms after start");
		s.delayMs = 500;
		check(popElapsedMs(s, 1000000000ull + 100000000ull, 1000000000ull) < 0, "sep: delay holds the first beat");
	}

	std::printf(bad ? "FAILED %d\n" : "ALL OK\n", bad);
	return bad ? 1 : 0;
}
