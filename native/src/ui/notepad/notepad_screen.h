#pragma once

#include <godot_cpp/classes/control.hpp>
#include <godot_cpp/classes/input_event.hpp>
#include <godot_cpp/classes/input_event_key.hpp>
#include <godot_cpp/classes/input_event_mouse_button.hpp>
#include <godot_cpp/classes/ref.hpp>
#include <godot_cpp/variant/typed_array.hpp>

#include "ui/core/xp_caption.h"
#include "ui/core/xp_menu.h"
#include "ui/core/xp_menu_bar.h"
#include "ui/core/xp_menu_item.h"
#include "ui/core/xp_menu_popup.h"
#include "ui/core/xp_status_bar.h"
#include "ui/notepad/dialogs/dialog_host.h"
#include "ui/notepad/dialogs/find_dialog.h"
#include "ui/notepad/notepad_view_model.h"
#include "ui/notepad/xp_editor.h"

namespace godot {

// The Notepad window: caption, menu bar, editor and status bar, with the menus and dialogs
// layered on top. It renders the view model and passes input to it.
class NotepadScreen : public Control {
	GDCLASS(NotepadScreen, Control)

public:
	static constexpr int NO_MENU = NotepadViewModel::NO_MENU;
	static constexpr int SYSTEM_MENU = NotepadViewModel::SYSTEM_MENU;
	static constexpr int CONTEXT_MENU = NotepadViewModel::CONTEXT_MENU;

	// GDScript: NotepadScreen.create(vm) (was NotepadScreen.new(vm)).
	static NotepadScreen *create(const Ref<NotepadViewModel> &p_view_model);

	Ref<NotepadViewModel> get_vm() const { return vm; }
	void set_vm(const Ref<NotepadViewModel> &p_value) { vm = p_value; }
	XpCaption *get_caption() const { return caption; }
	void set_caption(XpCaption *p_value) { caption = p_value; }
	XpMenuBar *get_menu_bar() const { return menu_bar; }
	void set_menu_bar(XpMenuBar *p_value) { menu_bar = p_value; }
	XpEditor *get_editor() const { return editor; }
	void set_editor(XpEditor *p_value) { editor = p_value; }
	XpStatusBar *get_status_bar() const { return status_bar; }
	void set_status_bar(XpStatusBar *p_value) { status_bar = p_value; }
	XpMenuPopup *get_popup() const { return popup; }
	void set_popup(XpMenuPopup *p_value) { popup = p_value; }
	FindDialog *get_find_dialog() const { return find_dialog; }
	void set_find_dialog(FindDialog *p_value) { find_dialog = p_value; }
	ModalDialogHost *get_modal_host() const { return modal_host; }
	void set_modal_host(ModalDialogHost *p_value) { modal_host = p_value; }

	TypedArray<XpMenu> menus() const;
	// The items of menu p_index: one of the menu bar, the window menu, or the context menu.
	TypedArray<XpMenuItem> items_of(int p_index) const;
	// Opens the editor's right-click context menu at p_pos, clamped inside the window.
	void open_context_menu(const Vector2 &p_pos, bool p_by_click);
	// True while the document or the window itself has focus, rather than a text box in a
	// dialog. Editing keys are left to that text box.
	bool document_has_focus() const;

	void _ready() override;
	void _exit_tree() override;
	void _draw() override;
	void _input(const Ref<InputEvent> &p_event) override;
	void _shortcut_input(const Ref<InputEvent> &p_event) override;
	void _unhandled_key_input(const Ref<InputEvent> &p_event) override;

protected:
	static void _bind_methods();

private:
	// Where the title bar's icon, which opens the window menu, ends.
	static constexpr double _ICON_RIGHT = 28.0;
	static double _bar_top();
	static double _popup_top();

	Ref<NotepadViewModel> vm;
	XpCaption *caption = nullptr;
	XpMenuBar *menu_bar = nullptr;
	XpEditor *editor = nullptr;
	XpStatusBar *status_bar = nullptr;
	XpMenuPopup *popup = nullptr;
	FindDialog *find_dialog = nullptr;
	ModalDialogHost *modal_host = nullptr;

	int _highlight = -1;
	bool _alt_held = false;
	bool _alt_used = false;
	int _menu_was = NO_MENU;
	bool _modal_was = false;
	bool _find_was = false;
	bool _dark_was = false;
	Vector2 _context_menu_pos;
	TypedArray<Control> _edges;

	void _on_caption_close_requested();
	void _on_caption_window_menu_requested();
	void _on_status_bar_resize_requested();
	void _on_edge_input(const Ref<InputEvent> &p_event, Control *p_edge, int64_t p_direction);

	void _on_resized();
	void _layout();
	void _add_resize_edges();
	void _on_view_model_changed();
	void _refresh();
	void _arrange_layers();
	void _sync_find_dialog();
	void _sync_modal_host();
	void _keep_focus_where_xp_puts_it();
	void _restore_focus();
	void _grab_editor_focus();

	int _first_enabled(const TypedArray<XpMenuItem> &p_items) const;
	void _open_menu_from_keyboard(int p_index);
	void _toggle_window_menu(bool p_by_click);
	void _close_menu();
	void _activate(const Ref<XpMenuItem> &p_item);
	void _move_highlight(const TypedArray<XpMenuItem> &p_items, int p_step);
	void _on_menu_pressed(int64_t p_index);
	void _on_menu_hovered(int64_t p_index);
	double _menu_left(int p_index) const;
	double _menu_top(int p_index) const;
	void _sync_popup();
	void _on_popup_highlighted(int64_t p_item);
	void _on_popup_activated(int64_t p_item);
	void _layout_popup();

	void _find_again();
	bool _focus_in(Node *p_node) const;
	static String _letter_of(const Ref<InputEventKey> &p_key);
	int _menu_index_for(const String &p_letter) const;
	void _handle_menu_key(const Ref<InputEventKey> &p_key, int p_open_index);
	void _on_pointer_down(const Ref<InputEventMouseButton> &p_event);
	bool _is_in_editor_text(const Vector2 &p_pos) const;
};

} // namespace godot
