#include <godot_cpp/core/class_db.hpp>

#include "ui/core/menu_label.h"
#include "ui/core/ui.h"
#include "ui/core/xp_accessibility.h"
#include "ui/core/xp_draw.h"
#include "ui/core/xp_icons.h"
#include "ui/core/xp_label.h"
#include "ui/core/xp_menu.h"
#include "ui/core/xp_menu_item.h"
#include "ui/core/xp_menu_layout.h"
#include "ui/core/xp_plain_control.h"
#include "ui/core/xp_window_frame.h"
#include "ui/core/xp_button.h"
#include "ui/core/xp_caption.h"
#include "ui/core/xp_caption_button.h"
#include "ui/core/xp_check_box.h"
#include "ui/core/xp_combo_box.h"
#include "ui/core/xp_dialog_window.h"
#include "ui/core/xp_group_box.h"
#include "ui/core/xp_list_box.h"
#include "ui/core/xp_menu_bar.h"
#include "ui/core/xp_menu_popup.h"
#include "ui/core/xp_radio_button.h"
#include "ui/core/xp_status_bar.h"
#include "ui/core/xp_text_box.h"

using namespace godot;

void register_ui_core_types() {
	GDREGISTER_CLASS(XpAccessibility);
	GDREGISTER_CLASS(XpDraw);
	GDREGISTER_CLASS(MenuLabel);
	GDREGISTER_CLASS(XpIcons);
	GDREGISTER_CLASS(XpWindowFrame);
	GDREGISTER_CLASS(XpMenuItem);
	GDREGISTER_CLASS(XpMenu);
	GDREGISTER_CLASS(XpMenuLayout);
	GDREGISTER_CLASS(XpLabel);
	GDREGISTER_CLASS(Ui);
	GDREGISTER_CLASS(XpPlainControl);
	GDREGISTER_CLASS(XpButton);
	GDREGISTER_CLASS(XpCaptionButton);
	GDREGISTER_CLASS(XpCaption);
	GDREGISTER_CLASS(XpCheckBox);
	GDREGISTER_CLASS(XpRadioButton);
	GDREGISTER_CLASS(XpGroupBox);
	GDREGISTER_CLASS(XpStatusBar);
	GDREGISTER_CLASS(XpTextBox);
	GDREGISTER_CLASS(XpComboBox);
	GDREGISTER_CLASS(XpComboPopup);
	GDREGISTER_CLASS(XpListBox);
	GDREGISTER_CLASS(XpDialogWindow);
	GDREGISTER_CLASS(XpMenuBar);
	GDREGISTER_CLASS(XpMenuPopup);
}

// Releases the textures the layer keeps, before the engine checks for resources still in use
// at exit.
void unregister_ui_core_types() {
	XpDraw::release_statics();
	XpIcons::release_statics();
}
