#include "caption-dock.h"
#include "caption-source.h"

#include <obs-module.h>
#include <obs-frontend-api.h>

#include <QAbstractItemView>
#include <QFontMetrics>
#include <QFrame>
#include <QHBoxLayout>
#include <QKeySequence>
#include <QShortcut>
#include <QVBoxLayout>
#include <algorithm>
#include <string>

#define T(s) QString::fromUtf8(obs_module_text(s))

namespace {
constexpr int kMaxRows = 5;

struct EnumCtx {
	QStringList names;
};
bool enumCb(void *p, obs_source_t *src)
{
	if (std::string(obs_source_get_unversioned_id(src)) == KCAP_SOURCE_ID)
		static_cast<EnumCtx *>(p)->names << QString::fromUtf8(obs_source_get_name(src));
	return true;
}

// 今編集しているシーン（スタジオモードならプレビュー側）。要 release
obs_source_t *currentSceneSource()
{
	if (obs_frontend_preview_program_mode_active())
		return obs_frontend_get_current_preview_scene();
	return obs_frontend_get_current_scene();
}

// 今のシーンにある scene item（無ければ nullptr）。要 obs_sceneitem_release
obs_sceneitem_t *findItem(const QString &name)
{
	obs_source_t *ss = currentSceneSource();
	if (!ss)
		return nullptr;
	obs_scene_t *scene = obs_scene_from_source(ss);
	obs_sceneitem_t *it = scene ? obs_scene_find_source_recursive(scene, name.toUtf8().constData()) : nullptr;
	if (it)
		obs_sceneitem_addref(it);
	obs_source_release(ss);
	return it;
}
} // namespace

CaptionDock::CaptionDock(QWidget *parent) : QWidget(parent)
{
	auto *lay = new QVBoxLayout(this);
	btnAdd_ = new QPushButton(T("DockAdd"), this);
	lay->addWidget(btnAdd_);
	empty_ = new QLabel(T("DockNoSource"), this);
	empty_->setWordWrap(true);
	lay->addWidget(empty_);

	for (int i = 0; i < kMaxRows; i++) {
		Row r;
		auto *frame = new QFrame(this);
		frame->setFrameShape(QFrame::StyledPanel);
		r.box = frame;
		auto *v = new QVBoxLayout(r.box);
		r.name = new QLabel(r.box);
		v->addWidget(r.name);
		r.edit = new QPlainTextEdit(r.box);
		r.edit->setTabChangesFocus(true);
		r.edit->setFixedHeight(QFontMetrics(r.edit->font()).lineSpacing() * 3 + 14);
		v->addWidget(r.edit);
		auto *h = new QHBoxLayout();
		r.visible = new QPushButton(T("DockShow"), r.box);
		r.settings = new QPushButton(T("DockSettings"), r.box);
		r.note = new QLabel(r.box);
		h->addWidget(r.visible);
		h->addWidget(r.settings);
		r.pop = new QComboBox(r.box);
		r.pop->addItem(T("DockPop") + QStringLiteral(" ") + T("DockPopOff"));
		r.pop->addItem(T("DockPop") + QStringLiteral(" ") + T("DockPopSep"));
		r.pop->addItem(T("DockPop") + QStringLiteral(" ") + T("DockPopSync"));
		h->addWidget(r.pop);
		r.style = new QComboBox(r.box);
		r.style->addItem(T("PopAll"));
		r.style->addItem(T("PopWave"));
		h->addWidget(r.style);
		h->addWidget(r.note, 1);
		v->addLayout(h);
		r.debounce = new QTimer(this);
		r.debounce->setSingleShot(true);
		r.debounce->setInterval(300);
		r.box->hide();
		lay->addWidget(r.box);
		rows_.push_back(r);

		connect(r.debounce, &QTimer::timeout, this, [this, i]() { applyText(i); });
		connect(r.edit, &QPlainTextEdit::textChanged, this, [this, i]() { rows_[i].debounce->start(); });
		connect(r.visible, &QPushButton::clicked, this, [this, i]() { toggleVisible(i); });
		connect(r.settings, &QPushButton::clicked, this, [this, i]() { openSettings(i); });
		connect(r.pop, &QComboBox::activated, this, [this, i]() { applyPop(i); });
		connect(r.style, &QComboBox::activated, this, [this, i]() { applyPop(i); });
		for (const QKeySequence &ks :
		     {QKeySequence(Qt::CTRL | Qt::Key_Return), QKeySequence(Qt::CTRL | Qt::Key_Enter)}) {
			auto *sc = new QShortcut(ks, r.edit);
			sc->setContext(Qt::WidgetShortcut);
			connect(sc, &QShortcut::activated, this, [this, i]() {
				rows_[i].debounce->stop();
				applyText(i);
			});
		}
	}
	lay->addStretch(1);
	connect(btnAdd_, &QPushButton::clicked, this, &CaptionDock::onAddCaption);

	auto *timer = new QTimer(this);
	connect(timer, &QTimer::timeout, this, &CaptionDock::refresh);
	timer->start(300);
	refresh();
}

void CaptionDock::applyText(int i)
{
	Row &r = rows_[i];
	if (r.source.isEmpty())
		return;
	obs_source_t *src = obs_get_source_by_name(r.source.toUtf8().constData());
	if (!src)
		return;
	obs_data_t *st = obs_source_get_settings(src);
	const QByteArray t = r.edit->toPlainText().toUtf8();
	if (t != QByteArray(obs_data_get_string(st, "text"))) {
		obs_data_set_string(st, "text", t.constData());
		obs_source_update(src, st);
	}
	obs_data_release(st);
	obs_source_release(src);
}

void CaptionDock::applyPop(int i)
{
	Row &r = rows_[i];
	obs_source_t *src = obs_get_source_by_name(r.source.toUtf8().constData());
	if (!src)
		return;
	const int idx = r.pop->currentIndex();
	obs_data_t *st = obs_source_get_settings(src);
	obs_data_set_bool(st, "popOn", idx != 0);
	if (idx != 0)
		obs_data_set_string(st, "popMode", idx == 2 ? "sync" : "sep");
	obs_data_set_string(st, "popStyle", r.style->currentIndex() == 1 ? "wave" : "all");
	obs_source_update(src, st);
	obs_data_release(st);
	obs_source_release(src);
}

void CaptionDock::toggleVisible(int i)
{
	obs_sceneitem_t *it = findItem(rows_[i].source);
	if (!it)
		return;
	obs_sceneitem_set_visible(it, !obs_sceneitem_visible(it));
	obs_sceneitem_release(it);
	refresh();
}

void CaptionDock::openSettings(int i)
{
	obs_source_t *src = obs_get_source_by_name(rows_[i].source.toUtf8().constData());
	if (src) {
		obs_frontend_open_source_properties(src);
		obs_source_release(src);
	}
}

void CaptionDock::onAddCaption()
{
	if (total_ >= kMaxRows)
		return;
	obs_source_t *ss = currentSceneSource();
	if (!ss)
		return;
	obs_scene_t *scene = obs_scene_from_source(ss);
	if (scene) {
		QString name;
		for (int n = 1;; n++) {
			name = T("DefaultName").arg(n);
			obs_source_t *ex = obs_get_source_by_name(name.toUtf8().constData());
			if (!ex)
				break;
			obs_source_release(ex);
		}
		obs_source_t *src = obs_source_create(KCAP_SOURCE_ID, name.toUtf8().constData(), nullptr, nullptr);
		if (src) {
			obs_scene_add(scene, src);
			obs_source_release(src);
		}
	}
	obs_source_release(ss);
	refresh();
}

void CaptionDock::refresh()
{
	EnumCtx ctx;
	obs_enum_sources(enumCb, &ctx);
	// libobs は新しい物を先頭に入れるので、作られた順へ戻す
	std::reverse(ctx.names.begin(), ctx.names.end());
	total_ = (int)ctx.names.size();
	btnAdd_->setEnabled(total_ < kMaxRows);
	empty_->setVisible(total_ == 0);

	for (int i = 0; i < kMaxRows; i++) {
		Row &r = rows_[i];
		if (i >= total_) {
			r.source.clear();
			r.box->hide();
			continue;
		}
		r.source = ctx.names[i];
		r.box->show();
		r.name->setText(r.source);

		// 文字欄：打っている最中（フォーカスあり・反映待ち）は上書きしない
		obs_source_t *src = obs_get_source_by_name(r.source.toUtf8().constData());
		if (src) {
			obs_data_t *st = obs_source_get_settings(src);
			const QString t = QString::fromUtf8(obs_data_get_string(st, "text"));
			const bool popOn = obs_data_get_bool(st, "popOn");
			const int popIdx = !popOn ? 0 : (std::string(obs_data_get_string(st, "popMode")) == "sync" ? 2 : 1);
			const int styleIdx = std::string(obs_data_get_string(st, "popStyle")) == "wave" ? 1 : 0;
			obs_data_release(st);
			obs_source_release(src);
			if (!r.style->view()->isVisible() && r.style->currentIndex() != styleIdx) {
				r.style->blockSignals(true);
				r.style->setCurrentIndex(styleIdx);
				r.style->blockSignals(false);
			}
			if (!r.pop->view()->isVisible() && r.pop->currentIndex() != popIdx) {
				r.pop->blockSignals(true);
				r.pop->setCurrentIndex(popIdx);
				r.pop->blockSignals(false);
			}
			if (!r.edit->hasFocus() && !r.debounce->isActive() && r.edit->toPlainText() != t) {
				r.edit->blockSignals(true);
				r.edit->setPlainText(t);
				r.edit->blockSignals(false);
			}
		}

		obs_sceneitem_t *it = findItem(r.source);
		if (it) {
			const bool vis = obs_sceneitem_visible(it);
			r.visible->setEnabled(true);
			r.visible->setText(vis ? T("DockHide") : T("DockShow"));
			r.note->setText(QString());
			obs_sceneitem_release(it);
		} else {
			r.visible->setEnabled(false);
			r.visible->setText(T("DockShow"));
			r.note->setText(T("DockNotInScene"));
		}
	}
}

void kcap_add_dock()
{
	auto *w = new CaptionDock();
	obs_frontend_add_dock_by_id(KCAP_DOCK_ID, obs_module_text("DockTitle"), w);
}
