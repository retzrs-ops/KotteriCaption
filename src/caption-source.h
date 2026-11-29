#pragma once
#include <obs.h>
#include <QString>
#include "renderer.h"
#include "pop.h"

#define KCAP_SOURCE_ID "kotteri_caption_source"
#define KCAP_DOCK_ID "kotteri_caption_dock"

void kcap_register_source();
// bundled fonts registration (QFontDatabase)
void kcap_register_bundled_fonts();
// build a Style from source settings
Style kcap_style_from_settings(obs_data_t *settings);
// 跳ねの設定を読む（on: 跳ねる、wave: 波）
void kcap_pop_from_settings(obs_data_t *d, PopParams &p, bool &on, bool &wave);
