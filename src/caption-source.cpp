#include "caption-source.h"
#include "templates.h"
#include "pop.h"

#include <obs-module.h>
#include <graphics/graphics.h>
#include <util/platform.h>
#include <plugin-support.h>

#include <QFileInfo>
#include <QFontDatabase>
#include <QMap>
#include <algorithm>
#include <cmath>
#include <mutex>
#include <cstdio>
#include <string>
#include <vector>

#define T(s) obs_module_text(s)

namespace {

constexpr uint32_t rgb(uint32_t r, uint32_t g, uint32_t b)
{
	return 0xFF000000u | (b << 16) | (g << 8) | r;
}

QColor toQColor(long long v)
{
	return QColor((int)(v & 0xff), (int)((v >> 8) & 0xff), (int)((v >> 16) & 0xff));
}

uint32_t fromQColor(const QColor &c)
{
	return rgb((uint32_t)c.red(), (uint32_t)c.green(), (uint32_t)c.blue());
}

QMap<QString, QString> g_fileFamily; // 字体ファイル → family 名（登録済み）
std::mutex g_fontMutex;

QString registerFontFile(const QString &path)
{
	std::lock_guard<std::mutex> lk(g_fontMutex);
	auto it = g_fileFamily.find(path);
	if (it != g_fileFamily.end())
		return it.value();
	QString fam;
	int id = QFontDatabase::addApplicationFont(path);
	if (id >= 0) {
		const QStringList l = QFontDatabase::applicationFontFamilies(id);
		if (!l.isEmpty())
			fam = l.first();
	} else {
		obs_log(LOG_WARNING, "font file could not be loaded: %s", path.toUtf8().constData());
	}
	g_fileFamily.insert(path, fam);
	return fam;
}

struct caption_data {
	obs_source_t *source = nullptr;
	std::mutex mtx;
	QImage image;
	bool dirty = false;
	gs_texture_t *tex = nullptr;
	uint32_t w = 1, h = 1;
	std::vector<CharBand> bands;
	CharAtlas atlas;
	gs_texture_t *atlasTex = nullptr;
	bool atlasDirty = false;
	PopParams pop;
	bool popOn = false, popWave = false;
	uint64_t popStart = 0;
	std::string popKey; // 跳ねの設定が変わった時に別々の時計を数え直す
};

const char *src_name(void *)
{
	return T("SourceName");
}

void src_defaults(obs_data_t *d)
{
	obs_data_set_default_string(d, "text", "キャプション");
	obs_data_set_default_string(d, "align", "center");
	obs_data_t *f = obs_data_create();
	obs_data_set_string(f, "face", "HGSoeiKakupoptai");
	obs_data_set_string(f, "style", "Regular");
	obs_data_set_int(f, "size", 96);
	obs_data_set_int(f, "flags", 0);
	obs_data_set_default_obj(d, "font", f);
	obs_data_release(f);
	obs_data_set_default_int(d, "weight", 400);
	obs_data_set_default_bool(d, "italic", false);
	obs_data_set_default_int(d, "spacing", 0);
	obs_data_set_default_string(d, "fillMode", "solid");
	obs_data_set_default_int(d, "c1", rgb(0xff, 0xe8, 0x1a));
	obs_data_set_default_int(d, "c2", rgb(0xff, 0xb3, 0x00));
	obs_data_set_default_int(d, "c3", rgb(0xff, 0x6a, 0x00));
	obs_data_set_default_bool(d, "use3", false);
	obs_data_set_default_int(d, "angle", 0);
	obs_data_set_default_bool(d, "gloss", false);
	obs_data_set_default_int(d, "s1w", 5);
	obs_data_set_default_int(d, "s1c", rgb(0x1e, 0x1e, 0x1e));
	obs_data_set_default_int(d, "s2w", 0);
	obs_data_set_default_int(d, "s2c", rgb(0xff, 0xff, 0xff));
	obs_data_set_default_bool(d, "shOn", false);
	obs_data_set_default_int(d, "shx", 4);
	obs_data_set_default_int(d, "shy", 4);
	obs_data_set_default_int(d, "shBlur", 0);
	obs_data_set_default_int(d, "shColor", rgb(0, 0, 0));
	obs_data_set_default_int(d, "pad", 10);
	obs_data_set_default_bool(d, "popOn", false);
	obs_data_set_default_string(d, "popMode", "sep");
	obs_data_set_default_double(d, "popInterval", 5.0);
	obs_data_set_default_int(d, "popDelay", 0);
	obs_data_set_default_int(d, "popSize", 12);
	obs_data_set_default_int(d, "popDur", 280);
	obs_data_set_default_string(d, "popStyle", "all");
	obs_data_set_default_int(d, "waveGap", 60);
	obs_data_set_default_int(d, "waveJump", 25);
	obs_data_set_default_int(d, "template", 0);
}

bool apply_template_clicked(obs_properties_t *, obs_property_t *, void *priv)
{
	auto *c = static_cast<caption_data *>(priv);
	obs_data_t *st = obs_source_get_settings(c->source);
	Style s = kcap_style_from_settings(st);
	applyTemplate(s, (int)obs_data_get_int(st, "template"));
	obs_data_t *f = obs_data_get_obj(st, "font");
	if (!f)
		f = obs_data_create();
	obs_data_set_string(f, "face", s.font.toUtf8().constData());
	obs_data_set_string(f, "style", "Regular");
	obs_data_set_int(f, "flags", 0);
	obs_data_set_obj(st, "font", f);
	obs_data_release(f);
	obs_data_set_string(st, "fontFile", ""); // 字体名を優先させる
	obs_data_set_int(st, "weight", s.weight);
	obs_data_set_bool(st, "italic", false);
	obs_data_set_string(st, "fillMode", s.grad ? "grad" : "solid");
	obs_data_set_int(st, "c1", fromQColor(s.c1));
	obs_data_set_int(st, "c2", fromQColor(s.c2));
	obs_data_set_int(st, "c3", fromQColor(s.c3));
	obs_data_set_bool(st, "use3", s.use3);
	obs_data_set_int(st, "angle", s.angle);
	obs_data_set_bool(st, "gloss", s.gloss);
	obs_data_set_int(st, "s1w", s.s1w);
	obs_data_set_int(st, "s1c", fromQColor(s.s1c));
	obs_data_set_int(st, "s2w", s.s2w);
	obs_data_set_int(st, "s2c", fromQColor(s.s2c));
	obs_data_set_bool(st, "shOn", s.shOn);
	obs_data_set_int(st, "shx", s.shx);
	obs_data_set_int(st, "shy", s.shy);
	obs_data_set_int(st, "shBlur", s.shBlur);
	obs_data_set_int(st, "shColor", fromQColor(s.shColor));
	obs_source_update(c->source, st);
	obs_data_release(st);
	return true;
}

obs_properties_t *src_properties(void *data)
{
	obs_properties_t *p = obs_properties_create();
	obs_properties_add_text(p, "text", T("Text"), OBS_TEXT_MULTILINE);
	obs_property_t *al = obs_properties_add_list(p, "align", T("Align"), OBS_COMBO_TYPE_LIST,
						     OBS_COMBO_FORMAT_STRING);
	obs_property_list_add_string(al, T("AlignLeft"), "left");
	obs_property_list_add_string(al, T("AlignCenter"), "center");
	obs_property_list_add_string(al, T("AlignRight"), "right");


	obs_properties_add_font(p, "font", T("Font"));
	obs_properties_add_path(p, "fontFile", T("FontFile"), OBS_PATH_FILE, "Font (*.ttf *.otf *.ttc);;*.*", nullptr);
	obs_property_t *w = obs_properties_add_list(p, "weight", T("Weight"), OBS_COMBO_TYPE_LIST, OBS_COMBO_FORMAT_INT);
	obs_property_list_add_int(w, T("WeightNormal"), 400);
	obs_property_list_add_int(w, T("WeightBold"), 700);
	obs_property_list_add_int(w, T("WeightBlack"), 900);
	obs_properties_add_bool(p, "italic", T("Italic"));
	obs_properties_add_int_slider(p, "spacing", T("Spacing"), -20, 40, 1);

	obs_property_t *fm = obs_properties_add_list(p, "fillMode", T("FillMode"), OBS_COMBO_TYPE_LIST,
						     OBS_COMBO_FORMAT_STRING);
	obs_property_list_add_string(fm, T("FillSolid"), "solid");
	obs_property_list_add_string(fm, T("FillGrad"), "grad");
	obs_properties_add_color(p, "c1", T("Color1"));
	obs_properties_add_color(p, "c2", T("Color2"));
	obs_properties_add_color(p, "c3", T("Color3"));
	obs_properties_add_bool(p, "use3", T("Use3"));
	obs_properties_add_int_slider(p, "angle", T("Angle"), 0, 359, 1);
	obs_properties_add_bool(p, "gloss", T("Gloss"));

	obs_properties_add_int_slider(p, "s1w", T("Stroke1Width"), 0, 30, 1);
	obs_properties_add_color(p, "s1c", T("Stroke1Color"));
	obs_properties_add_int_slider(p, "s2w", T("Stroke2Width"), 0, 30, 1);
	obs_properties_add_color(p, "s2c", T("Stroke2Color"));

	obs_properties_add_bool(p, "shOn", T("Shadow"));
	obs_properties_add_int_slider(p, "shx", T("ShadowX"), -60, 60, 1);
	obs_properties_add_int_slider(p, "shy", T("ShadowY"), -60, 60, 1);
	obs_properties_add_int_slider(p, "shBlur", T("ShadowBlur"), 0, 60, 1);
	obs_properties_add_color(p, "shColor", T("ShadowColor"));

	obs_properties_add_int_slider(p, "pad", T("Pad"), 0, 200, 1);

	obs_properties_add_bool(p, "popOn", T("PopOn"));
	obs_property_t *pm = obs_properties_add_list(p, "popMode", T("PopMode"), OBS_COMBO_TYPE_LIST,
						     OBS_COMBO_FORMAT_STRING);
	obs_property_list_add_string(pm, T("PopSep"), "sep");
	obs_property_list_add_string(pm, T("PopSync"), "sync");
	obs_properties_add_float_slider(p, "popInterval", T("PopInterval"), 0.5, 60.0, 0.5);
	obs_properties_add_int_slider(p, "popDelay", T("PopDelay"), 0, 10000, 10);
	obs_properties_add_int_slider(p, "popSize", T("PopSize"), 2, 60, 1);
	obs_properties_add_int_slider(p, "popDur", T("PopDur"), 150, 1500, 10);
	obs_property_t *ps = obs_properties_add_list(p, "popStyle", T("PopStyle"), OBS_COMBO_TYPE_LIST,
						     OBS_COMBO_FORMAT_STRING);
	obs_property_list_add_string(ps, T("PopAll"), "all");
	obs_property_list_add_string(ps, T("PopWave"), "wave");
	obs_properties_add_int_slider(p, "waveGap", T("WaveGap"), 10, 300, 1);
	obs_properties_add_int_slider(p, "waveJump", T("WaveJump"), 0, 80, 1);

	obs_property_t *t = obs_properties_add_list(p, "template", T("Template"), OBS_COMBO_TYPE_LIST,
						    OBS_COMBO_FORMAT_INT);
	for (int i = 0; i < kTemplateCount; i++)
		obs_property_list_add_int(t, kTemplates[i].name, i);
	obs_properties_add_button2(p, "applyTemplate", T("ApplyTemplate"), apply_template_clicked, data);
	return p;
}

void src_update(void *data, obs_data_t *settings)
{
	auto *c = static_cast<caption_data *>(data);
	Style s = kcap_style_from_settings(settings);
	std::vector<CharBand> bands;
	CharAtlas atlas;
	QImage img = renderCaption(s, &bands, s.popWave ? &atlas : nullptr);
	PopParams pp;
	bool on = false, wave = false;
	kcap_pop_from_settings(settings, pp, on, wave);
	char kb[256];
	std::snprintf(kb, sizeof kb, "%d|%d|%g|%g|%g|%g|%d|%g|%g", (int)on, (int)pp.sync, pp.intervalMs, pp.delayMs,
		      pp.durMs, pp.size, (int)wave, pp.gapMs, pp.jump);
	std::lock_guard<std::mutex> lk(c->mtx);
	if (c->popKey != kb) {
		c->popKey = kb;
		c->popStart = os_gettime_ns();
	}
	c->pop = pp;
	c->popOn = on;
	c->popWave = wave;
	c->bands = bands;
	c->atlas = atlas;
	c->atlasDirty = true;
	c->image = img;
	c->w = (uint32_t)std::max(1, img.width());
	c->h = (uint32_t)std::max(1, img.height());
	c->dirty = true;
}

void *src_create(obs_data_t *settings, obs_source_t *source)
{
	auto *c = new caption_data();
	c->source = source;
	src_update(c, settings);
	return c;
}

void src_destroy(void *data)
{
	auto *c = static_cast<caption_data *>(data);
	obs_enter_graphics();
	if (c->tex)
		gs_texture_destroy(c->tex);
	if (c->atlasTex)
		gs_texture_destroy(c->atlasTex);
	obs_leave_graphics();
	delete c;
}

uint32_t src_width(void *data)
{
	auto *c = static_cast<caption_data *>(data);
	std::lock_guard<std::mutex> lk(c->mtx);
	return c->w;
}
uint32_t src_height(void *data)
{
	auto *c = static_cast<caption_data *>(data);
	std::lock_guard<std::mutex> lk(c->mtx);
	return c->h;
}

void src_render(void *data, gs_effect_t *)
{
	auto *c = static_cast<caption_data *>(data);
	uint32_t w, h;
	PopParams pop;
	bool popOn = false, popWave = false;
	uint64_t popStart = 0;
	std::vector<CharBand> bands;
	std::vector<CharCell> cells;
	int layerH = 0;
	gs_texture_t *atex = nullptr;
	{
		std::lock_guard<std::mutex> lk(c->mtx);
		if (c->dirty) {
			if (c->tex) {
				gs_texture_destroy(c->tex);
				c->tex = nullptr;
			}
			const uint8_t *bits = c->image.constBits();
			if (bits && c->image.bytesPerLine() == c->image.width() * 4)
				c->tex = gs_texture_create((uint32_t)c->image.width(), (uint32_t)c->image.height(),
							   GS_RGBA, 1, &bits, 0);
			c->dirty = false;
		}
		if (c->atlasDirty) {
			if (c->atlasTex) {
				gs_texture_destroy(c->atlasTex);
				c->atlasTex = nullptr;
			}
			const QImage &ai = c->atlas.image;
			const uint8_t *abits = ai.constBits();
			if (!ai.isNull() && abits && ai.bytesPerLine() == ai.width() * 4)
				c->atlasTex = gs_texture_create((uint32_t)ai.width(), (uint32_t)ai.height(), GS_RGBA, 1, &abits, 0);
			c->atlasDirty = false;
		}
		w = c->w;
		h = c->h;
		pop = c->pop;
		popOn = c->popOn;
		popWave = c->popWave && !c->bands.empty() && c->atlasTex && c->atlas.cells.size() == c->bands.size();
		popStart = c->popStart;
		if (popWave) {
			bands = c->bands;
			cells = c->atlas.cells;
			layerH = c->atlas.layerH;
			atex = c->atlasTex;
		}
	}
	if (!c->tex)
		return;
	const uint64_t now = os_gettime_ns();

	gs_effect_t *effect = obs_get_base_effect(OBS_EFFECT_DEFAULT);
	gs_eparam_t *param = gs_effect_get_param_by_name(effect, "image");
	const bool prev = gs_framebuffer_srgb_enabled();
	gs_enable_framebuffer_srgb(true);
	gs_blend_state_push();
	gs_blend_function(GS_BLEND_SRCALPHA, GS_BLEND_INVSRCALPHA);
	gs_effect_set_texture_srgb(param, c->tex);
	if (popOn && popWave) {
		// 字ごとに別々に描いた切り出し（アトラス）を、1文字ずつ時間をずらして上へ跳ばし・拡大する。
		// 層ごと（影 → 外の縁 → 内の縁 → 塗り）に全部の字を重ねる（隣の字の縁が前の層の上に来ない）
		const uint32_t atw = gs_texture_get_width(atex);
		(void)atw;
		for (int layer = 0; layer < CharAtlas::kLayers; layer++) {
			for (size_t i = 0; i < bands.size(); i++) {
				const CharBand &b = bands[i];
				const CharCell &cc = cells[i];
				if (cc.w <= 0 || cc.h <= 0)
					continue;
				const double el = popElapsedMs(pop, now, popStart, (double)i * pop.gapMs);
				const float sc = popScale(el, pop);
				const float lift = popLift(el, pop) * (float)(pop.jump / 100.0 * pop.fontPx);
				const float px = (b.x0 + b.x1) / 2.0f, py = (b.y0 + b.y1) / 2.0f;
				gs_matrix_push();
				gs_matrix_translate3f(px, py - lift, 0);
				gs_matrix_scale3f(sc, sc, 1);
				gs_matrix_translate3f(-px, -py, 0);
				gs_matrix_translate3f((float)cc.dx, (float)cc.dy, 0);
				// gs_effect_loop は終わると引数を既定に戻すので、毎回画像を指定し直す
				gs_effect_set_texture_srgb(param, atex);
				while (gs_effect_loop(effect, "Draw"))
					gs_draw_sprite_subregion(atex, 0, (uint32_t)cc.ax, (uint32_t)(cc.ay + layer * layerH),
								 (uint32_t)cc.w, (uint32_t)cc.h);
				gs_matrix_pop();
			}
		}
	} else {
		float sc = 1.0f;
		if (popOn)
			sc = popScale(popElapsedMs(pop, now, popStart), pop);
		gs_matrix_push();
		gs_matrix_translate3f(w / 2.0f, h / 2.0f, 0);
		gs_matrix_scale3f(sc, sc, 1);
		gs_matrix_translate3f(-(float)w / 2.0f, -(float)h / 2.0f, 0);
		while (gs_effect_loop(effect, "Draw"))
			gs_draw_sprite(c->tex, 0, w, h);
		gs_matrix_pop();
	}
	gs_blend_state_pop();
	gs_enable_framebuffer_srgb(prev);
}

} // namespace

void kcap_pop_from_settings(obs_data_t *d, PopParams &p, bool &on, bool &wave)
{
	on = obs_data_get_bool(d, "popOn");
	p.sync = std::string(obs_data_get_string(d, "popMode")) == "sync";
	p.intervalMs = std::clamp(obs_data_get_double(d, "popInterval"), 0.5, 60.0) * 1000.0;
	p.delayMs = std::clamp((int)obs_data_get_int(d, "popDelay"), 0, 10000);
	p.size = std::clamp((int)obs_data_get_int(d, "popSize"), 2, 60);
	p.durMs = std::clamp((int)obs_data_get_int(d, "popDur"), 150, 1500);
	wave = std::string(obs_data_get_string(d, "popStyle")) == "wave";
	p.gapMs = std::clamp((int)obs_data_get_int(d, "waveGap"), 10, 300);
	p.jump = std::clamp((int)obs_data_get_int(d, "waveJump"), 0, 80);
	p.fontPx = 96;
	obs_data_t *f = obs_data_get_obj(d, "font");
	if (f) {
		p.fontPx = std::max(1, (int)obs_data_get_int(f, "size"));
		obs_data_release(f);
	}
}

Style kcap_style_from_settings(obs_data_t *d)
{
	Style s;
	s.text = QString::fromUtf8(obs_data_get_string(d, "text"));
	const std::string al = obs_data_get_string(d, "align");
	s.align = al == "left" ? 0 : (al == "right" ? 2 : 1);

	obs_data_t *f = obs_data_get_obj(d, "font");
	if (f) {
		s.font = QString::fromUtf8(obs_data_get_string(f, "face"));
		s.size = std::max(1, (int)obs_data_get_int(f, "size"));
		obs_data_release(f);
	}
	const QString file = QString::fromUtf8(obs_data_get_string(d, "fontFile"));
	if (!file.isEmpty() && QFileInfo::exists(file)) {
		const QString fam = registerFontFile(file);
		if (!fam.isEmpty())
			s.font = fam;
	}
	s.weight = (int)obs_data_get_int(d, "weight");
	s.italic = obs_data_get_bool(d, "italic");
	s.spacing = (int)obs_data_get_int(d, "spacing");
	s.grad = std::string(obs_data_get_string(d, "fillMode")) == "grad";
	s.c1 = toQColor(obs_data_get_int(d, "c1"));
	s.c2 = toQColor(obs_data_get_int(d, "c2"));
	s.c3 = toQColor(obs_data_get_int(d, "c3"));
	s.use3 = obs_data_get_bool(d, "use3");
	s.angle = (int)obs_data_get_int(d, "angle");
	s.gloss = obs_data_get_bool(d, "gloss");
	s.s1w = (int)obs_data_get_int(d, "s1w");
	s.s1c = toQColor(obs_data_get_int(d, "s1c"));
	s.s2w = (int)obs_data_get_int(d, "s2w");
	s.s2c = toQColor(obs_data_get_int(d, "s2c"));
	s.shOn = obs_data_get_bool(d, "shOn");
	s.shx = (int)obs_data_get_int(d, "shx");
	s.shy = (int)obs_data_get_int(d, "shy");
	s.shBlur = (int)obs_data_get_int(d, "shBlur");
	s.shColor = toQColor(obs_data_get_int(d, "shColor"));
	s.pad = (int)obs_data_get_int(d, "pad");
	s.popWave = obs_data_get_bool(d, "popOn") && std::string(obs_data_get_string(d, "popStyle")) == "wave";
	s.waveJump = std::clamp((int)obs_data_get_int(d, "waveJump"), 0, 80);
	return s;
}

void kcap_register_bundled_fonts()
{
	static const char *files[] = {"DelaGothicOne-Regular.ttf", "RampartOne-Regular.ttf",
				      "ReggaeOne-Regular.ttf",     "MochiyPopOne-Regular.ttf",
				      "TrainOne-Regular.ttf",      "DotGothic16-Regular.ttf",
				      "MPLUSRounded1c-Black.ttf"};
	for (const char *f : files) {
		const std::string rel = std::string("fonts/") + f;
		char *path = obs_module_file(rel.c_str());
		if (!path) {
			obs_log(LOG_WARNING, "bundled font not found: %s", f);
			continue;
		}
		if (QFontDatabase::addApplicationFont(QString::fromUtf8(path)) < 0)
			obs_log(LOG_WARNING, "bundled font failed to load: %s", f);
		bfree(path);
	}
}

void kcap_register_source()
{
	static obs_source_info info = {};
	info.id = KCAP_SOURCE_ID;
	info.type = OBS_SOURCE_TYPE_INPUT;
	// 自前で effect を回して描くので CUSTOM_DRAW が要る（無いと OBS が Draw を始めた中で二重に始めて何も出ない）
	info.output_flags = OBS_SOURCE_VIDEO | OBS_SOURCE_CUSTOM_DRAW | OBS_SOURCE_SRGB;
	info.get_name = src_name;
	info.create = src_create;
	info.destroy = src_destroy;
	info.update = src_update;
	info.get_defaults = src_defaults;
	info.get_properties = src_properties;
	info.get_width = src_width;
	info.get_height = src_height;
	info.video_render = src_render;
	info.icon_type = OBS_ICON_TYPE_TEXT;
	obs_register_source(&info);
}
