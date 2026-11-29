#include <obs-module.h>
#include <plugin-support.h>

#include "caption-dock.h"
#include "caption-source.h"

OBS_DECLARE_MODULE()
OBS_MODULE_USE_DEFAULT_LOCALE(PLUGIN_NAME, "en-US")

bool obs_module_load(void)
{
	kcap_register_bundled_fonts();
	kcap_register_source();
	obs_log(LOG_INFO, "plugin loaded successfully (version %s)", PLUGIN_VERSION);
	return true;
}

void obs_module_post_load(void)
{
	kcap_add_dock();
}

void obs_module_unload(void)
{
	obs_log(LOG_INFO, "plugin unloaded");
}
