#include <godot_cpp/core/class_db.hpp>

#include "ui/theme/xp_colors.h"
#include "ui/theme/xp_fonts.h"
#include "ui/theme/xp_gradients.h"
#include "ui/theme/xp_images.h"
#include "ui/theme/xp_metrics.h"
#include "ui/theme/xp_theme.h"

using namespace godot;

void register_theme_types() {
	GDREGISTER_CLASS(XpColors);
	GDREGISTER_CLASS(XpMetrics);
	GDREGISTER_CLASS(XpGradients);
	GDREGISTER_CLASS(XpImages);
	GDREGISTER_CLASS(XpFonts);
	GDREGISTER_CLASS(XpTheme);
}

// Releases the fonts and the Theme the layer keeps, before the engine checks for resources
// still in use at exit.
void unregister_theme_types() {
	XpTheme::release_statics();
	XpFonts::release_statics();
}
