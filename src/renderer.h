// renderer: Qt だけに依存する（OBS には依存しない）
#pragma once
#include <QColor>
#include <QImage>
#include <QString>
#include <vector>

struct Style {
	QString text = QStringLiteral("キャプション"); // 改行で複数行
	int align = 1;                                 // 0: 左, 1: 中央, 2: 右

	QString font = QStringLiteral("HGSoeiKakupoptai");
	int size = 96;
	int weight = 400;
	bool italic = false;
	int spacing = 0;

	bool grad = false; // false: solid
	QColor c1 = QColor(0xff, 0xe8, 0x1a);
	QColor c2 = QColor(0xff, 0xb3, 0x00);
	QColor c3 = QColor(0xff, 0x6a, 0x00);
	bool use3 = false;
	int angle = 0;
	bool gloss = false;

	int s1w = 5;
	QColor s1c = QColor(0x1e, 0x1e, 0x1e);
	int s2w = 0;
	QColor s2c = QColor(0xff, 0xff, 0xff);

	bool shOn = false;
	int shx = 4, shy = 4, shBlur = 0;
	QColor shColor = QColor(0, 0, 0);

	int pad = 10;

	// 跳ね（描き方に関わるのは波の時の上の余白だけ。時刻の計算は pop.h）
	bool popWave = false; // 波（1文字ずつ）
	int waveJump = 25;    // 跳ぶ高さ（字の高さの %）
};

// 画像を分ける1文字ぶんの帯（画像の画素。x1, y1 は含まない端）。同じ行の帯は左から順で、隣と端を共有し、重ならない
struct CharBand {
	int line = 0;
	int x0 = 0, x1 = 0, y0 = 0, y1 = 0;
};

// 透明な背景に字だけを描く。Format_RGBA8888（premultiplied でない）。改行で行を分ける
// 波用の字ごとの切り出し。アトラスは上から 影・外の縁・内の縁・前の層（塗り＋ツヤ）の4層、1層の高さが layerH。
// 切り出しの間と周りは透明。dx, dy は全体の画像の中での切り出しの左上
struct CharCell {
	int ax = 0, ay = 0, w = 0, h = 0; // アトラスの中の位置と大きさ（w=0 は空白の字）
	int dx = 0, dy = 0;
};
struct CharAtlas {
	QImage image; // Format_RGBA8888
	int layerH = 0;
	static constexpr int kLayers = 4;
	std::vector<CharCell> cells; // 改行を除く文字ごと（bands と同じ順）
};

// bands を渡すと、改行を除く文字ごとの帯（上の行から、左から順）を返す
// atlas を渡すと字ごとの切り出しも返す
QImage renderCaption(const Style &s, std::vector<CharBand> *bands = nullptr, CharAtlas *atlas = nullptr);
