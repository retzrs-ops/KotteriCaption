// テンプレート16個（Web 版 index.html の BUILTIN と同じ。炎・ネオンピンクはくっきり影版）
// 当てるのは見た目だけ。prefix/suffix/digits/step/count/pad/bounce/size/spacing は変えない
#pragma once
#include "renderer.h"
#include <QColor>

struct TemplateDef {
	const char *name;
	const char *font;
	int weight;
	bool grad;
	const char *c1, *c2, *c3;
	bool use3;
	int angle;
	bool gloss;
	int s1w;
	const char *s1c;
	int s2w;
	const char *s2c;
	bool shOn;
	int shx, shy, shBlur;
	const char *shColor;
};

static const TemplateDef kTemplates[] = {
	{"こってり標準（今の再現）", "HGSoeiKakupoptai", 400, false, "#ffe81a", "#ffb300", "#ff6a00", false, 0, false, 5, "#1e1e1e", 0, "#ffffff", false, 4, 4, 0, "#000000"},
	{"ゴールド", "Dela Gothic One", 400, true, "#fff7b8", "#ffc400", "#a86b00", true, 0, true, 5, "#4a2c00", 5, "#ffffff", true, 5, 6, 0, "#000000"},
	{"炎", "Reggae One", 400, true, "#fff200", "#ff7a00", "#d40000", true, 0, false, 6, "#3a0000", 4, "#ffd84a", true, 6, 6, 0, "#3a0000"},
	{"ネオンピンク", "Rampart One", 400, false, "#ffffff", "#ffb300", "#ff6a00", false, 0, false, 5, "#ff2fa0", 5, "#ffd6ee", true, 5, 5, 0, "#7a0045"},
	{"氷", "M PLUS Rounded 1c", 900, true, "#ffffff", "#8fe3ff", "#2a6bff", true, 0, true, 5, "#0b2a6b", 5, "#ffffff", true, 4, 5, 0, "#0b2a6b"},
	{"ポップ二重縁", "Mochiy Pop One", 400, true, "#ff8ac4", "#ff2f7d", "#ff6a00", false, 0, true, 6, "#ffffff", 6, "#3a1450", true, 7, 7, 0, "#3a1450"},
	{"レトロ看板", "Train One", 400, true, "#ffe9a8", "#ff9f1c", "#ff6a00", false, 90, false, 4, "#7a1f00", 6, "#1b1b3a", true, 8, 8, 0, "#1b1b3a"},
	{"ドット（ゲーム風）", "DotGothic16", 400, false, "#ffffff", "#ffb300", "#ff6a00", false, 0, false, 5, "#1a1aff", 4, "#000000", true, 6, 6, 0, "#000000"},
	{"銀メタル", "Dela Gothic One", 400, true, "#ffffff", "#c4ccd6", "#5d6675", true, 0, true, 5, "#222a38", 5, "#f2f6fa", true, 5, 6, 0, "#000000"},
	{"ネオン青", "Rampart One", 400, false, "#ffffff", "#ffb300", "#ff6a00", false, 0, false, 5, "#00a8ff", 5, "#c4f1ff", true, 0, 0, 14, "#0078ff"},
	{"ネオン緑", "M PLUS Rounded 1c", 900, false, "#f0fff0", "#ffb300", "#ff6a00", false, 0, false, 5, "#00e676", 4, "#baffd6", true, 0, 0, 14, "#00c853"},
	{"和風・朱", "Reggae One", 400, true, "#ff7a55", "#d81e0c", "#8a0000", true, 0, false, 5, "#2a0000", 5, "#f4e6c6", true, 5, 5, 0, "#2a0000"},
	{"アメコミ", "Dela Gothic One", 400, false, "#ffe600", "#ffb300", "#ff6a00", false, 0, false, 6, "#000000", 5, "#ff2a2a", true, 8, 8, 0, "#000000"},
	{"キャンディ", "Mochiy Pop One", 400, true, "#fff2fa", "#ffb5da", "#a6e8ff", true, 90, true, 5, "#ff7ab8", 6, "#ffffff", true, 5, 6, 0, "#b57ad6"},
	{"ホラー", "Train One", 400, true, "#ff5050", "#d00000", "#780000", true, 90, false, 3, "#1a0000", 3, "#c01010", true, 0, 6, 10, "#000000"},
	{"サイバー", "Train One", 400, true, "#00fff0", "#7a7aff", "#ff00e5", true, 90, false, 3, "#14002e", 3, "#00fff0", true, 0, 0, 10, "#ff00e5"},
};
static const int kTemplateCount = (int)(sizeof(kTemplates) / sizeof(kTemplates[0]));

inline void applyTemplate(Style &s, int i)
{
	if (i < 0 || i >= kTemplateCount)
		return;
	const TemplateDef &t = kTemplates[i];
	s.font = QString::fromUtf8(t.font);
	s.weight = t.weight;
	s.grad = t.grad;
	s.c1 = QColor(QLatin1String(t.c1));
	s.c2 = QColor(QLatin1String(t.c2));
	s.c3 = QColor(QLatin1String(t.c3));
	s.use3 = t.use3;
	s.angle = t.angle;
	s.gloss = t.gloss;
	s.s1w = t.s1w;
	s.s1c = QColor(QLatin1String(t.s1c));
	s.s2w = t.s2w;
	s.s2c = QColor(QLatin1String(t.s2c));
	s.shOn = t.shOn;
	s.shx = t.shx;
	s.shy = t.shy;
	s.shBlur = t.shBlur;
	s.shColor = QColor(QLatin1String(t.shColor));
}
