#include "renderer.h"

#include <QFont>
#include <QGlyphRun>
#include <QRawFont>
#include <QTextLayout>
#include <QTextLine>
#include <QFontMetricsF>
#include <QLinearGradient>
#include <QPainter>
#include <QPainterPath>
#include <QPainterPathStroker>
#include <QPen>
#include <QStringList>
#include <algorithm>
#include <cmath>
#include <vector>

namespace {

QFont makeFont(const Style &s)
{
	QFont f;
	QStringList fam;
	fam << s.font << QStringLiteral("HGSoeiKakupoptai") << QStringLiteral("Yu Gothic") << QStringLiteral("Meiryo");
	f.setFamilies(fam);
	f.setPixelSize(std::max(1, s.size));
	f.setWeight(static_cast<QFont::Weight>(std::clamp(s.weight, 1, 1000)));
	f.setItalic(s.italic);
	f.setHintingPreference(QFont::PreferNoHinting);
	f.setLetterSpacing(QFont::AbsoluteSpacing, s.spacing);
	return f;
}

// 箱ぼかしを3回（ガウスぼかしに近づく）。Alpha8 の画像を直接書き換える
void boxBlurAlpha(QImage &img, int radius)
{
	if (radius < 1)
		return;
	const int w = img.width(), h = img.height();
	std::vector<float> a((size_t)w * h), b((size_t)w * h);
	for (int y = 0; y < h; y++) {
		const uchar *p = img.constScanLine(y);
		for (int x = 0; x < w; x++)
			a[(size_t)y * w + x] = p[x];
	}
	const float inv = 1.0f / (2 * radius + 1);
	for (int pass = 0; pass < 3; pass++) {
		for (int y = 0; y < h; y++) { // 横
			float sum = 0;
			for (int x = -radius; x <= radius; x++)
				if (x >= 0 && x < w)
					sum += a[(size_t)y * w + x];
			for (int x = 0; x < w; x++) {
				b[(size_t)y * w + x] = sum * inv;
				int out = x - radius, in = x + radius + 1;
				if (out >= 0)
					sum -= a[(size_t)y * w + out];
				if (in < w)
					sum += a[(size_t)y * w + in];
			}
		}
		for (int x = 0; x < w; x++) { // 縦
			float sum = 0;
			for (int y = -radius; y <= radius; y++)
				if (y >= 0 && y < h)
					sum += b[(size_t)y * w + x];
			for (int y = 0; y < h; y++) {
				a[(size_t)y * w + x] = sum * inv;
				int out = y - radius, in = y + radius + 1;
				if (out >= 0)
					sum -= b[(size_t)out * w + x];
				if (in < h)
					sum += b[(size_t)in * w + x];
			}
		}
	}
	for (int y = 0; y < h; y++) {
		uchar *p = img.scanLine(y);
		for (int x = 0; x < w; x++)
			p[x] = (uchar)std::clamp((int)std::lround(a[(size_t)y * w + x]), 0, 255);
	}
}

QPainterPath outline(const QPainterPath &path, double width)
{
	QPainterPathStroker st;
	st.setWidth(width);
	st.setJoinStyle(Qt::RoundJoin);
	st.setCapStyle(Qt::RoundCap);
	return st.createStroke(path).united(path);
}

} // namespace

QImage renderCaption(const Style &s, std::vector<CharBand> *bands, CharAtlas *atlas)
{
	if (bands)
		bands->clear();
	if (atlas)
		*atlas = CharAtlas();
	const QFont font = makeFont(s);
	QPainterPath path;
	std::vector<double> lineTx;
	std::vector<std::vector<double>> lineAdv;
	int lineCount = 0;
	QStringList lineText;
	double lineAscent = 0, lineDescent = 0, linePitch = 0;
	{
		// 行ごとに addText。行の間は字の高さ×1.15、行揃えは最も幅の広い行に合わせる
		QString norm = s.text;
		norm.replace(QStringLiteral("\r\n"), QStringLiteral("\n")).replace(QLatin1Char('\r'), QLatin1Char('\n'));
		const QStringList lines = norm.split(QLatin1Char('\n'));
		const double lineH = std::max(1, s.size) * 1.15;
		std::vector<QPainterPath> lp(lines.size());
		std::vector<QRectF> br(lines.size());
		const QFontMetricsF fm(font);
		lineText = lines;
		lineTx.assign(lines.size(), 0.0);
		lineAdv.assign(lines.size(), {});
		lineCount = (int)lines.size();
		lineAscent = fm.ascent();
		lineDescent = fm.descent();
		linePitch = lineH;
		double maxW = 0;
		for (int i = 0; i < lines.size(); i++) {
			lp[i].addText(0, 0, font, lines[i]);
			for (int k = 0; k <= lines[i].size(); k++)
				lineAdv[i].push_back(fm.horizontalAdvance(lines[i].left(k)));
			br[i] = lp[i].boundingRect();
			if (!br[i].isEmpty())
				maxW = std::max(maxW, br[i].width());
		}
		for (int i = 0; i < lines.size(); i++) {
			if (br[i].isEmpty())
				continue;
			double x = 0;
			if (s.align == 1)
				x = (maxW - br[i].width()) / 2;
			else if (s.align == 2)
				x = maxW - br[i].width();
			lineTx[i] = x - br[i].left();
			lp[i].translate(x - br[i].left(), i * lineH);
			path.addPath(lp[i]);
		}
	}
	const QRectF tb = path.boundingRect();

	const int s1w = std::max(0, s.s1w), s2w = std::max(0, s.s2w);
	const int out = s1w + s2w;
	const int shExt = s.shOn ? std::max(std::abs(s.shx), std::abs(s.shy)) : 0;
	const int blurExt = (s.shOn && s.shBlur > 0) ? (int)std::ceil(s.shBlur * 1.5) : 0;
	const int mg = out + shExt + blurExt + 4;
	const int pad = std::max(0, s.pad);
	const double tw = tb.isEmpty() ? 0 : tb.width();
	const double th = tb.isEmpty() ? 0 : tb.height();
	const int W = std::max(1, (int)std::ceil(tw + 2 * (mg + pad)));
	const int waveTop = s.popWave ? (int)std::ceil(std::max(1, s.size) * std::clamp(s.waveJump, 0, 80) / 100.0) : 0;
	const int H = std::max(1, (int)std::ceil(th + 2 * (mg + pad)) + waveTop);

	if (tb.isEmpty()) {
		QImage e(W, H, QImage::Format_RGBA8888);
		e.fill(Qt::transparent);
		return e;
	}

	// 字の左上が (mg+pad, mg+pad) に来るよう動かす
	const QPointF off(mg + pad - tb.left(), mg + pad - tb.top() + waveTop);
	path.translate(off);
	const QRectF box(mg + pad, mg + pad + waveTop, tw, th);

	if (bands) {
		std::vector<int> rowB(lineCount + 1, 0);
		rowB[lineCount] = H;
		for (int i = 0; i + 1 < lineCount; i++) {
			const double bottom = off.y() + i * linePitch + lineDescent;
			const double top = off.y() + (i + 1) * linePitch - lineAscent;
			rowB[i + 1] = std::clamp((int)std::lround((bottom + top) / 2), rowB[i], H);
		}
		for (int i = 0; i < lineCount; i++) {
			const int n = (int)lineAdv[i].size() - 1;
			int prev = 0;
			for (int k = 0; k < n; k++) {
				int x1 = (k == n - 1) ? W : (int)std::lround(off.x() + lineTx[i] + lineAdv[i][k + 1]);
				x1 = std::clamp(x1, prev, W);
				bands->push_back({i, prev, x1, rowB[i], rowB[i + 1]});
				prev = x1;
			}
		}
	}

	// ---- 層の描き方（全体の画像と、字ごとの切り出しで共通）----
	// 後ろの層：影＋外の縁＋内の縁。pth は画像（切り出し）の座標に直した形
	// layer 0: 影、1: 外の縁、2: 内の縁（隣の字の縁が前の字の内の縁の上に来ないよう、縁は層ごとに全字を重ねる）
	auto drawBack = [&](QPainter &p, int Wc, int Hc, const QPainterPath &pth, int layer) {
		if (layer == 0 && s.shOn) {
			QPainterPath shape = pth;
			if (out > 0)
				shape = outline(pth, 2.0 * out);
			else if (s1w > 0)
				shape = outline(pth, 2.0 * s1w);
			shape.translate(s.shx, s.shy);
			if (s.shBlur > 0) {
				QImage mask(Wc, Hc, QImage::Format_Alpha8);
				mask.fill(0);
				{
					QPainter mp(&mask);
					mp.setRenderHint(QPainter::Antialiasing, true);
					mp.fillPath(shape, Qt::black);
				}
				boxBlurAlpha(mask, std::max(1, (int)std::lround(s.shBlur / 2.0 * 0.9)));
				QImage sh(Wc, Hc, QImage::Format_ARGB32_Premultiplied);
				sh.fill(Qt::transparent);
				const QColor c = s.shColor;
				for (int y = 0; y < Hc; y++) {
					const uchar *m = mask.constScanLine(y);
					QRgb *d = reinterpret_cast<QRgb *>(sh.scanLine(y));
					for (int x = 0; x < Wc; x++) {
						const int a = m[x];
						d[x] = qRgba(c.red() * a / 255, c.green() * a / 255, c.blue() * a / 255, a);
					}
				}
				p.drawImage(0, 0, sh);
			} else {
				p.fillPath(shape, s.shColor);
			}
		}
		if (layer == 1 && s2w > 0)
			p.fillPath(outline(pth, 2.0 * out), s.s2c);
		if (layer == 2 && s1w > 0)
			p.fillPath(outline(pth, 2.0 * s1w), s.s1c);
	};
	// 前の層：中の塗り＋ツヤ。グラデーションは文字列全体の座標で決め、origin ぶん引いて切り出しに合わせる
	auto drawFront = [&](QPainter &p, int Wc, int Hc, const QPainterPath &pth, const QPointF &origin) {
		QBrush brush(s.c1);
		if (s.grad) {
			const double a = s.angle * M_PI / 180.0, dx = std::sin(a), dy = std::cos(a);
			const double L = (std::abs(tw * dx) + std::abs(th * dy)) / 2;
			const QPointF c = box.center() - origin;
			QLinearGradient g(c.x() - dx * L, c.y() - dy * L, c.x() + dx * L, c.y() + dy * L);
			g.setColorAt(0, s.c1);
			if (s.use3) {
				g.setColorAt(0.5, s.c2);
				g.setColorAt(1, s.c3);
			} else {
				g.setColorAt(1, s.c2);
			}
			brush = QBrush(g);
		}
		p.fillPath(pth, brush);
		if (s.gloss) {
			QImage gl(Wc, Hc, QImage::Format_ARGB32_Premultiplied);
			gl.fill(Qt::transparent);
			QPainter gp(&gl);
			gp.setRenderHint(QPainter::Antialiasing, true);
			gp.fillPath(pth, Qt::black);
			gp.setCompositionMode(QPainter::CompositionMode_SourceIn);
			const double top = box.top() - origin.y();
			QLinearGradient g(0, top, 0, top + th * 0.55);
			g.setColorAt(0, QColor(255, 255, 255, 191));
			g.setColorAt(1, QColor(255, 255, 255, 0));
			gp.fillRect(QRectF(0, 0, Wc, Hc), g);
			gp.end();
			p.drawImage(0, 0, gl);
		}
	};

	// ---- 全体の1枚の画像 ----
	QImage img(W, H, QImage::Format_ARGB32_Premultiplied);
	img.fill(Qt::transparent);
	{
		QPainter p(&img);
		p.setRenderHint(QPainter::Antialiasing, true);
		p.setRenderHint(QPainter::SmoothPixmapTransform, true);
		for (int l = 0; l < 3; l++)
			drawBack(p, W, H, path, l);
		drawFront(p, W, H, path, QPointF(0, 0));
		p.end();
	}

	// ---- 波用：字ごとの切り出し（後ろの層と前の層）を1枚のアトラスへ。間に透明の余白を置く ----
	if (atlas) {
		const int margin = mg + 3; // 切り出しの端の1pxが必ず透明になる余白
		struct Item {
			QPainterPath pth;
			QRect rc;
		};
		std::vector<Item> items;
		for (int i = 0; i < lineCount; i++) {
			const int n = (int)lineAdv[i].size() - 1;
			// 行の組版（QTextLayout）から字ごとの位置を取り、全体の1枚と同じ位置・同じ形にする。字と字形が1対1でない時は送りの足し算に戻す
			std::vector<QPainterPath> glyphPaths;
			{
				QTextLayout lay(lineText[i], font);
				lay.beginLayout();
				QTextLine tl = lay.createLine();
				tl.setLineWidth(1e7);
				lay.endLayout();
				const double asc = tl.ascent();
				const QPointF base(off.x() + lineTx[i], off.y() + i * linePitch);
				for (const QGlyphRun &gr : lay.glyphRuns()) {
					const QRawFont rf = gr.rawFont();
					const QList<quint32> idx = gr.glyphIndexes();
					const QList<QPointF> pos = gr.positions();
					for (int g = 0; g < idx.size(); g++) {
						QPainterPath gp = rf.pathForGlyph(idx[g]);
						gp.translate(base + QPointF(pos[g].x(), pos[g].y() - asc));
						glyphPaths.push_back(gp);
					}
				}
			}
			const bool oneToOne = (int)glyphPaths.size() == n;
			for (int k = 0; k < n; k++) {
				Item it;
				const QString ch = lineText[i].mid(k, 1);
				if (!ch.trimmed().isEmpty()) {
					if (oneToOne)
						it.pth = glyphPaths[k];
					else
						it.pth.addText(QPointF(off.x() + lineTx[i] + lineAdv[i][k], off.y() + i * linePitch), font, ch);
				}
				if (!it.pth.isEmpty()) {
					const QRectF r = it.pth.boundingRect().adjusted(-margin, -margin, margin, margin);
					it.rc = QRect(QPoint((int)std::floor(r.left()), (int)std::floor(r.top())),
						      QPoint((int)std::ceil(r.right()), (int)std::ceil(r.bottom())));
				}
				items.push_back(it);
			}
		}
		// 棚詰め（幅 2048 まで、間は 4px）
		const int gap = 4, maxRow = 2048;
		int x = gap, y = gap, rowH = 0, aw = 0;
		atlas->cells.clear();
		for (const Item &it : items) {
			CharCell cc;
			if (!it.pth.isEmpty()) {
				if (x + it.rc.width() + gap > maxRow && x > gap) {
					x = gap;
					y += rowH + gap;
					rowH = 0;
				}
				cc.ax = x;
				cc.ay = y;
				cc.w = it.rc.width();
				cc.h = it.rc.height();
				cc.dx = it.rc.left();
				cc.dy = it.rc.top();
				x += cc.w + gap;
				rowH = std::max(rowH, cc.h);
				aw = std::max(aw, x);
			}
			atlas->cells.push_back(cc);
		}
		const int half = y + rowH + gap; // 1層の高さ。層は上から 影・外の縁・内の縁・塗り
		atlas->layerH = half;
		QImage at(std::max(1, aw), std::max(1, half * 4), QImage::Format_ARGB32_Premultiplied);
		at.fill(Qt::transparent);
		for (size_t j = 0; j < items.size(); j++) {
			const CharCell &cc = atlas->cells[j];
			if (cc.w <= 0)
				continue;
			const QPointF origin(cc.dx, cc.dy);
			QPainterPath local = items[j].pth.translated(-origin);
			for (int layer = 0; layer < 4; layer++) {
				QImage cell(cc.w, cc.h, QImage::Format_ARGB32_Premultiplied);
				cell.fill(Qt::transparent);
				QPainter cp(&cell);
				cp.setRenderHint(QPainter::Antialiasing, true);
				if (layer < 3)
					drawBack(cp, cc.w, cc.h, local, layer);
				else
					drawFront(cp, cc.w, cc.h, local, origin);
				cp.end();
				QPainter ap(&at);
				ap.drawImage(cc.ax, cc.ay + layer * half, cell);
			}
		}
		atlas->image = at.convertToFormat(QImage::Format_RGBA8888);
	}
	return img.convertToFormat(QImage::Format_RGBA8888);
}
