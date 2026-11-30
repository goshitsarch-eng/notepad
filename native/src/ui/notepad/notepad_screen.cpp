#include "ui/notepad/notepad_screen.h"

#include <godot_cpp/classes/h_scroll_bar.hpp>
#include <godot_cpp/classes/scene_tree.hpp>
#include <godot_cpp/classes/v_scroll_bar.hpp>
#include <godot_cpp/classes/viewport.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/core/math.hpp>

#include "data/window_service.h"
#include "ui/core/menu_label.h"
#include "ui/core/ui.h"
#include "ui/core/xp_draw.h"
#include "ui/core/xp_menu_layout.h"
#include "ui/core/xp_window_frame.h"
#include "ui/notepad/dialogs/help_dialog.h"
#include "ui/notepad/notepad_menus.h"
#include "ui/theme/xp_colors.h"
#include "ui/theme/xp_metrics.h"

namespace godot {

double NotepadScreen::_bar_top() {
	return XpMetrics::caption_height();
}

double NotepadScreen::_popup_top() {
	return XpMetrics::caption_height() + XpMetrics::menu_bar_height();
}

NotepadScreen *NotepadScreen::create(const Ref<NotepadViewModel> &p_view_model) {
	NotepadScreen *screen = memnew(NotepadScreen);
	screen->vm = p_view_model;
	NotepadViewModel *vm = p_view_model.ptr();
	screen->set_name("NotepadScreen");
	screen->set_mouse_filter(Control::MOUSE_FILTER_PASS);
	screen->set_focus_mode(Control::FOCUS_NONE);
	screen->set_anchors_and_offsets_preset(Control::PRESET_FULL_RECT);

	XpCaption *caption = memnew(XpCaption);
	screen->caption = caption;
	caption->connect("drag_started", callable_mp(vm, &NotepadViewModel::start_dragging));
	caption->connect("toggle_maximize_requested", callable_mp(vm, &NotepadViewModel::toggle_maximize));
	caption->connect("minimize_requested", callable_mp(vm, &NotepadViewModel::minimize));
	caption->connect("close_requested", callable_mp(screen, &NotepadScreen::_on_caption_close_requested));
	caption->connect("window_menu_requested", callable_mp(screen, &NotepadScreen::_on_caption_window_menu_requested));
	Ui::anchor(caption, Vector4(0, 0, 1, 0), Vector4(0, 0, 0, XpMetrics::caption_height()));
	screen->add_child(caption);

	XpMenuBar *menu_bar = memnew(XpMenuBar);
	screen->menu_bar = menu_bar;
	menu_bar->connect("pressed", callable_mp(screen, &NotepadScreen::_on_menu_pressed));
	menu_bar->connect("hovered", callable_mp(screen, &NotepadScreen::_on_menu_hovered));
	Ui::anchor(menu_bar, Vector4(0, 0, 1, 0), Vector4(
			XpMetrics::frame(), _bar_top(), -XpMetrics::frame(), _popup_top()));
	screen->add_child(menu_bar);

	XpEditor *editor = XpEditor::create(vm->get_text());
	screen->editor = editor;
	// A single row of paper colour lies between the menu bar and the edit control.
	Ui::anchor(editor, Vector4(0, 0, 1, 1), Vector4(
			XpMetrics::frame(), _popup_top() + 1.0, -XpMetrics::frame(), -XpMetrics::frame()));
	screen->add_child(editor);

	XpStatusBar *status_bar = memnew(XpStatusBar);
	screen->status_bar = status_bar;
	status_bar->connect("resize_requested", callable_mp(screen, &NotepadScreen::_on_status_bar_resize_requested));
	Ui::anchor(status_bar, Vector4(0, 1, 1, 1), Vector4(
			XpMetrics::frame(), -XpMetrics::frame() - XpMetrics::status_bar_height(), -XpMetrics::frame(), -XpMetrics::frame()));
	screen->add_child(status_bar);

	screen->_add_resize_edges();
	vm->connect("changed", callable_mp(screen, &NotepadScreen::_on_view_model_changed));
	screen->_dark_was = XpColors::get_dark();
	screen->_refresh();
	return screen;
}

void NotepadScreen::_on_caption_close_requested() {
	if (vm->modal().get_type() != Variant::NIL) {
		return;
	}
	vm->request_exit();
}

void NotepadScreen::_on_caption_window_menu_requested() {
	if (vm->modal().get_type() != Variant::NIL) {
		return;
	}
	_toggle_window_menu(true);
}

void NotepadScreen::_on_status_bar_resize_requested() {
	vm->start_resizing(WindowService::BOTTOM_RIGHT);
}

void NotepadScreen::_ready() {
	connect("resized", callable_mp(this, &NotepadScreen::_on_resized));
	_layout();
	if (vm->modal().get_type() == Variant::NIL) {
		vm->get_text()->grab_focus();
	}
}

void NotepadScreen::_exit_tree() {
	const Callable changed = callable_mp(this, &NotepadScreen::_on_view_model_changed);
	if (vm.is_valid() && vm->is_connected("changed", changed)) {
		vm->disconnect("changed", changed);
	}
}

TypedArray<XpMenu> NotepadScreen::menus() const {
	return NotepadMenus::build(vm.ptr());
}

TypedArray<XpMenuItem> NotepadScreen::items_of(int p_index) const {
	if (p_index == SYSTEM_MENU) {
		return NotepadMenus::build_system_menu(vm.ptr());
	}
	if (p_index == CONTEXT_MENU) {
		return NotepadMenus::build_context_menu(vm.ptr());
	}
	const Ref<XpMenu> menu = menus()[p_index];
	return menu->items;
}

// ---- Layout ----
// Most of the layout is anchors, which the engine keeps right. What follows is the part that
// depends on the view model: the status bar, which takes room from the editor, and the layers
// that are placed by hand.

void NotepadScreen::_on_resized() {
	if (find_dialog != nullptr) {
		find_dialog->place(get_size());
	}
}

void NotepadScreen::_layout() {
	const bool status_visible = vm->status_bar_visible();
	status_bar->set_visible(status_visible);
	const double status_height = status_visible ? XpMetrics::status_bar_height() : 0.0;
	editor->set_offset(SIDE_BOTTOM, -XpMetrics::frame() - status_height);
	_layout_popup();
	if (find_dialog != nullptr) {
		find_dialog->place(get_size());
	}
}

void NotepadScreen::_draw() {
	const Vector2 size = get_size();
	XpWindowFrame::draw(this, size, vm->is_active());
	// The paper under the editor, including the row above it.
	draw_rect(Rect2(XpMetrics::frame(), _popup_top(), size.x - 2.0 * XpMetrics::frame(), 1.0), XpColors::paper());
}

void NotepadScreen::_add_resize_edges() {
	// The frame bands and corners resize the window from every side, as XP's frame does. The
	// corners come last so they take the hits they overlap.
	struct Spec {
		WindowService::Direction direction;
		Control::CursorShape cursor;
	};
	const Spec specs[] = {
		{ WindowService::LEFT, Control::CURSOR_HSIZE },
		{ WindowService::RIGHT, Control::CURSOR_HSIZE },
		{ WindowService::TOP, Control::CURSOR_VSIZE },
		{ WindowService::BOTTOM, Control::CURSOR_VSIZE },
		{ WindowService::TOP_LEFT, Control::CURSOR_FDIAGSIZE },
		{ WindowService::TOP_RIGHT, Control::CURSOR_BDIAGSIZE },
		{ WindowService::BOTTOM_LEFT, Control::CURSOR_BDIAGSIZE },
		{ WindowService::BOTTOM_RIGHT, Control::CURSOR_FDIAGSIZE },
	};
	const double frame = XpMetrics::frame();
	const double top = XpMetrics::caption_height();
	const Vector4 placements[][2] = {
		{ Vector4(0, 0, 0, 1), Vector4(0, top, frame, -frame) },
		{ Vector4(1, 0, 1, 1), Vector4(-frame, top, 0, -frame) },
		{ Vector4(0, 0, 1, 0), Vector4(0, 0, 0, frame) },
		{ Vector4(0, 1, 1, 1), Vector4(0, -frame, 0, 0) },
		{ Vector4(0, 0, 0, 0), Vector4(0, 0, frame, frame) },
		{ Vector4(1, 0, 1, 0), Vector4(-frame, 0, 0, frame) },
		{ Vector4(0, 1, 0, 1), Vector4(0, -frame, frame, 0) },
		{ Vector4(1, 1, 1, 1), Vector4(-frame, -frame, 0, 0) },
	};
	for (int index = 0; index < 8; index++) {
		const Spec &spec = specs[index];
		Control *edge = memnew(Control);
		Ui::anchor(edge, placements[index][0], placements[index][1]);
		edge->set_default_cursor_shape(spec.cursor);
		edge->set_mouse_filter(Control::MOUSE_FILTER_STOP);
		edge->set_meta("direction", (int64_t)spec.direction);
		edge->connect("gui_input", callable_mp(this, &NotepadScreen::_on_edge_input).bind(edge, (int64_t)spec.direction));
		add_child(edge);
		_edges.append(edge);
	}
}

void NotepadScreen::_on_edge_input(const Ref<InputEvent> &p_event, Control *p_edge, int64_t p_direction) {
	const Ref<InputEventMouseButton> button = p_event;
	if (button.is_valid() && button->get_button_index() == MOUSE_BUTTON_LEFT && button->is_pressed()) {
		vm->start_resizing(p_direction);
		p_edge->accept_event();
	}
}

// ---- Following the view model ----

void NotepadScreen::_on_view_model_changed() {
	_refresh();
	_keep_focus_where_xp_puts_it();
}

void NotepadScreen::_refresh() {
	if (XpColors::get_dark() != _dark_was) {
		_dark_was = XpColors::get_dark();
		propagate_call("xp_theme_changed");
		queue_redraw();
	}
	caption->set_title(vm->window_title());
	caption->set_active(vm->is_active());
	caption->set_maximized(vm->is_maximized());
	menu_bar->set_menus(menus());
	menu_bar->set_open_index(vm->open_menu() >= 0 ? vm->open_menu() : -1);
	menu_bar->set_show_mnemonics(vm->menu_cue());
	status_bar->set_text(vm->status_text());
	_sync_find_dialog();
	_sync_modal_host();
	_layout();
	_sync_popup();
	_arrange_layers();
	queue_redraw();
}

// Menus lie over the text, the Find box over the menus, and a dialog over everything.
void NotepadScreen::_arrange_layers() {
	Control *layers[] = { popup, find_dialog, modal_host };
	for (Control *layer : layers) {
		if (layer != nullptr) {
			move_child(layer, get_child_count() - 1);
		}
	}
}

void NotepadScreen::_sync_find_dialog() {
	const Variant state_value = vm->find_state();
	if (state_value.get_type() == Variant::NIL) {
		if (find_dialog != nullptr) {
			find_dialog->queue_free();
			find_dialog = nullptr;
		}
		return;
	}
	const Ref<FindState> state = state_value;
	// A different kind of dialog, Find or Replace, is a new one.
	if (find_dialog != nullptr && find_dialog->get_replace_mode() != state->replace) {
		find_dialog->queue_free();
		find_dialog = nullptr;
	}
	if (find_dialog == nullptr) {
		find_dialog = FindDialog::create(vm, state->replace);
		add_child(find_dialog);
		move_child(find_dialog, get_child_count() - 1);
		find_dialog->place(get_size());
		find_dialog->focus_target()->call_deferred("grab_focus");
	}
}

void NotepadScreen::_sync_modal_host() {
	const Variant request_value = vm->modal();
	if (request_value.get_type() == Variant::NIL) {
		if (modal_host != nullptr) {
			modal_host->queue_free();
			modal_host = nullptr;
		}
		return;
	}
	const Ref<DialogRequest> request = request_value;
	if (modal_host != nullptr && modal_host->get_request() == request) {
		return;
	}
	if (modal_host != nullptr) {
		modal_host->queue_free();
	}
	modal_host = ModalDialogHost::create(request, vm.ptr());
	add_child(modal_host);
}

// Keeps keyboard focus where XP puts it: on the menu while one is open, on a dialog while one
// is open, and back in the text when either closes.
void NotepadScreen::_keep_focus_where_xp_puts_it() {
	const int menu = vm->open_menu();
	if (menu != _menu_was) {
		_menu_was = menu;
		if (menu == NO_MENU && vm->modal().get_type() == Variant::NIL) {
			_restore_focus();
		}
	}
	const bool modal = vm->modal().get_type() != Variant::NIL;
	const bool find = vm->find_state().get_type() != Variant::NIL;
	const bool closed = (_modal_was && !modal) || (_find_was && !find);
	// The text cannot take focus while a dialog is over it.
	XpTextEdit *text = vm->get_text();
	text->set_focus_mode(modal ? Control::FOCUS_NONE : Control::FOCUS_ALL);
	if (modal && !_modal_was && text->has_focus()) {
		text->release_focus();
	}
	if (closed && !modal && menu == NO_MENU) {
		_restore_focus();
	}
	_modal_was = modal;
	_find_was = find;
}

// Focus goes back to the Find box while Find is open, and to the editor otherwise. While Find
// is open, typing must not fall through to the document.
void NotepadScreen::_restore_focus() {
	if (vm->find_state().get_type() != Variant::NIL) {
		vm->focus_find();
	} else {
		callable_mp(this, &NotepadScreen::_grab_editor_focus).call_deferred();
	}
}

// Gives the text focus, unless a dialog has opened in the meantime: the text cannot take
// focus while one is over it.
void NotepadScreen::_grab_editor_focus() {
	if (vm->modal().get_type() == Variant::NIL && vm->get_text() != nullptr) {
		vm->get_text()->grab_focus();
	}
}

// ---- Menus ----

int NotepadScreen::_first_enabled(const TypedArray<XpMenuItem> &p_items) const {
	for (int64_t index = 0; index < p_items.size(); index++) {
		const Ref<XpMenuItem> item = p_items[index];
		if (!item->is_separator && item->enabled) {
			return (int)index;
		}
	}
	return -1;
}

void NotepadScreen::_open_menu_from_keyboard(int p_index) {
	_highlight = _first_enabled(items_of(p_index));
	vm->open_menu_at(p_index);
	vm->refresh_clipboard();
}

// Opens the window menu, or closes it when it is open already.
void NotepadScreen::_toggle_window_menu(bool p_by_click) {
	if (vm->open_menu() == SYSTEM_MENU) {
		_close_menu();
		return;
	}
	if (p_by_click) {
		_highlight = -1;
		vm->open_menu_at(SYSTEM_MENU, true);
	} else {
		_open_menu_from_keyboard(SYSTEM_MENU);
	}
}

void NotepadScreen::open_context_menu(const Vector2 &p_pos, bool p_by_click) {
	vm->refresh_clipboard();
	const TypedArray<XpMenuItem> items = NotepadMenus::build_context_menu(vm.ptr());
	const double popup_w = XpMenuLayout::popup_width(items);
	const double popup_h = XpMenuLayout::popup_height(items);
	const Vector2 size = get_size();
	const double max_x = Math::max(XpMetrics::frame(), (double)size.x - XpMetrics::frame() - popup_w);
	const double max_y = Math::max(_popup_top(), (double)size.y - XpMetrics::frame() - popup_h);
	_context_menu_pos = Vector2(Math::clamp((double)p_pos.x, XpMetrics::frame(), max_x),
			Math::clamp((double)p_pos.y, _popup_top(), max_y));
	if (p_by_click) {
		_highlight = -1;
		vm->open_menu_at(CONTEXT_MENU, true);
	} else {
		_open_menu_from_keyboard(CONTEXT_MENU);
	}
}

void NotepadScreen::_close_menu() {
	_highlight = -1;
	vm->close_menu();
}

void NotepadScreen::_activate(const Ref<XpMenuItem> &p_item) {
	_close_menu();
	if (p_item->enabled && p_item->on_selected.is_valid()) {
		p_item->on_selected.call();
	}
}

void NotepadScreen::_move_highlight(const TypedArray<XpMenuItem> &p_items, int p_step) {
	if (p_items.is_empty()) {
		return;
	}
	const int count = (int)p_items.size();
	int index = _highlight >= 0 ? _highlight : (p_step > 0 ? -1 : count);
	for (int attempt = 0; attempt < count; attempt++) {
		index = (index + p_step + count) % count;
		const Ref<XpMenuItem> item = p_items[index];
		if (!item->is_separator && item->enabled) {
			_highlight = index;
			_sync_popup();
			return;
		}
	}
}

void NotepadScreen::_on_menu_pressed(int64_t p_index) {
	if (vm->open_menu() == p_index && vm->menu_opened_by_click()) {
		_close_menu();
		return;
	}
	_highlight = -1;
	vm->open_menu_at((int)p_index, true);
	vm->refresh_clipboard();
}

void NotepadScreen::_on_menu_hovered(int64_t p_index) {
	const int open = vm->open_menu();
	if (open == NO_MENU || open == p_index) {
		return;
	}
	_highlight = -1;
	vm->open_menu_at((int)p_index);
	vm->refresh_clipboard();
}

// The left edge of the popup under menu p_index, in window coordinates.
double NotepadScreen::_menu_left(int p_index) const {
	if (p_index == CONTEXT_MENU) {
		return _context_menu_pos.x;
	}
	double left = XpMetrics::frame();
	if (p_index == SYSTEM_MENU) {
		return left;
	}
	const TypedArray<XpMenu> all = menus();
	for (int position = 0; position < p_index; position++) {
		const Ref<XpMenu> menu = all[position];
		left += XpMenuLayout::bar_label_width(menu->label);
	}
	return left;
}

double NotepadScreen::_menu_top(int p_index) const {
	if (p_index == CONTEXT_MENU) {
		return _context_menu_pos.y;
	}
	return p_index == SYSTEM_MENU ? _bar_top() : _popup_top();
}

void NotepadScreen::_sync_popup() {
	const int index = vm->open_menu();
	if (index == NO_MENU) {
		if (popup != nullptr) {
			popup->queue_free();
			popup = nullptr;
		}
		return;
	}
	const TypedArray<XpMenuItem> items = items_of(index);
	if (popup == nullptr) {
		popup = XpMenuPopup::create(items);
		popup->connect("highlighted", callable_mp(this, &NotepadScreen::_on_popup_highlighted));
		popup->connect("activated", callable_mp(this, &NotepadScreen::_on_popup_activated));
		add_child(popup);
	} else {
		popup->set_items(items);
	}
	popup->set_highlight(_highlight);
	popup->set_show_mnemonics(vm->menu_cue());
	_layout_popup();
}

void NotepadScreen::_on_popup_highlighted(int64_t p_item) {
	_highlight = (int)p_item;
	popup->set_highlight((int)p_item);
}

void NotepadScreen::_on_popup_activated(int64_t p_item) {
	const Ref<XpMenuItem> item = items_of(vm->open_menu())[p_item];
	_activate(item);
}

void NotepadScreen::_layout_popup() {
	if (popup == nullptr || vm->open_menu() == NO_MENU) {
		return;
	}
	popup->set_position(Vector2(_menu_left(vm->open_menu()), _menu_top(vm->open_menu())));
}

// ---- Keyboard ----

bool NotepadScreen::document_has_focus() const {
	const Control *owner = get_viewport()->gui_get_focus_owner();
	return owner == nullptr || owner == vm->get_text();
}

void NotepadScreen::_find_again() {
	if (vm->last_search()->query.is_empty()) {
		vm->show_find(false);
	} else {
		vm->repeat_find();
	}
}

// Keys while a menu is open go to the menu. Alt and letters open menus as in XP. Escape
// cancels a dialog. Runs before the controls see the key.
void NotepadScreen::_input(const Ref<InputEvent> &p_event) {
	const Ref<InputEventMouseButton> mouse = p_event;
	if (mouse.is_valid() && mouse->is_pressed()) {
		_on_pointer_down(mouse);
		return;
	}
	const Ref<InputEventKey> key = p_event;
	if (key.is_null()) {
		return;
	}
	XpDraw::set_keyboard_active(true);
	Viewport *viewport = get_viewport();
	if (vm->modal().get_type() != Variant::NIL) {
		if (key->is_pressed() && key->get_keycode() == KEY_ESCAPE && modal_host != nullptr &&
				get_tree()->get_first_node_in_group("xp_open_list") == nullptr) {
			modal_host->cancel();
			viewport->set_input_as_handled();
		} else if (key->is_pressed() && modal_host != nullptr && Object::cast_to<HelpDialog>(modal_host->get_dialog()) != nullptr) {
			if (Object::cast_to<HelpDialog>(modal_host->get_dialog())->get_table()->scroll_by_key(key->get_keycode())) {
				viewport->set_input_as_handled();
			}
		}
		return;
	}
	if (key->get_keycode() == KEY_ALT) {
		if (key->is_pressed() && !key->is_echo()) {
			_alt_held = true;
			// Ctrl with Alt is AltGr, whose key-up must not light up the menu underlines.
			_alt_used = key->is_ctrl_pressed();
		} else if (!key->is_pressed()) {
			_alt_held = false;
			if (!_alt_used) {
				vm->set_menu_cue(true);
			}
		}
		return;
	}
	if (!key->is_pressed()) {
		return;
	}
	// The Alt key-up never arrives when focus leaves the window while Alt is down, such as
	// Alt+Tab. The keyboard's own state is the truth, so a stale flag is dropped here rather
	// than turning later plain letters into menu accelerators.
	if (_alt_held && !key->is_alt_pressed()) {
		_alt_held = false;
	}
	if (_alt_held) {
		_alt_used = true;
	}

	// Alt+F4 exits the application, as listed in the window menu.
	if (key->is_alt_pressed() && key->get_keycode() == KEY_F4 && !key->is_ctrl_pressed() && !key->is_shift_pressed()) {
		_close_menu();
		vm->request_exit();
		viewport->set_input_as_handled();
		return;
	}

	// Alt+Space is the window menu, from the text or from a menu that is open.
	if (_alt_held && key->get_keycode() == KEY_SPACE && !key->is_ctrl_pressed()) {
		vm->set_menu_cue(true);
		_toggle_window_menu(false);
		viewport->set_input_as_handled();
		return;
	}

	// F10 toggles the menu bar keyboard cue (or closes an open menu); Shift+F10 or Menu opens
	// the editor context menu.
	if (key->get_keycode() == KEY_F10 && !key->is_ctrl_pressed() && !key->is_alt_pressed()) {
		if (key->is_shift_pressed()) {
			if (document_has_focus()) {
				vm->set_menu_cue(true);
				open_context_menu(editor->get_position() + Vector2(16, 16), false);
				viewport->set_input_as_handled();
			}
			return;
		}
		if (vm->open_menu() != NO_MENU) {
			_close_menu();
			vm->set_menu_cue(false);
		} else {
			vm->set_menu_cue(!vm->menu_cue());
		}
		viewport->set_input_as_handled();
		return;
	}

	if (key->get_keycode() == KEY_MENU && !key->is_ctrl_pressed() && !key->is_alt_pressed() && !key->is_shift_pressed()) {
		if (document_has_focus()) {
			vm->set_menu_cue(true);
			open_context_menu(editor->get_position() + Vector2(16, 16), false);
			viewport->set_input_as_handled();
		}
		return;
	}

	const int open_index = vm->open_menu();
	if (open_index != NO_MENU) {
		_handle_menu_key(key, open_index);
		viewport->set_input_as_handled();
		return;
	}

	// Escape closes the Find dialog while focus is inside it.
	if (key->get_keycode() == KEY_ESCAPE && find_dialog != nullptr && _focus_in(find_dialog)) {
		vm->close_find();
		viewport->set_input_as_handled();
		return;
	}

	// Ctrl+Alt is how Windows reports AltGr, which types characters on many keyboard layouts.
	// It must reach the text instead of opening a menu.
	if (_alt_held && !key->is_ctrl_pressed()) {
		const String letter = _letter_of(key);
		const int index = _menu_index_for(letter);
		if (index >= 0) {
			vm->set_menu_cue(true);
			_open_menu_from_keyboard(index);
			viewport->set_input_as_handled();
		}
	}
}

bool NotepadScreen::_focus_in(Node *p_node) const {
	Control *owner = get_viewport()->gui_get_focus_owner();
	return owner != nullptr && p_node->is_ancestor_of(owner);
}

// Shortcuts that no control took for itself. They do nothing while a dialog is open.
void NotepadScreen::_shortcut_input(const Ref<InputEvent> &p_event) {
	const Ref<InputEventKey> key = p_event;
	if (key.is_null() || !key->is_pressed() || key->is_echo()) {
		return;
	}
	if (vm->modal().get_type() != Variant::NIL) {
		return;
	}
	const bool control = key->is_ctrl_pressed() || key->is_meta_pressed();
	bool handled = true;
	if (control && !key->is_alt_pressed() && !key->is_shift_pressed()) {
		switch (key->get_keycode()) {
			case KEY_N:
				vm->new_document();
				break;
			case KEY_O:
				vm->open_document();
				break;
			case KEY_S:
				vm->save();
				break;
			case KEY_P:
				vm->print_document();
				break;
			case KEY_F:
				vm->show_find(false);
				break;
			case KEY_H:
				vm->show_find(true);
				break;
			case KEY_G:
				if (!vm->word_wrap()) {
					vm->show_go_to();
				}
				break;
			default:
				handled = false;
				break;
		}
	} else if (!control && !key->is_alt_pressed() && !key->is_shift_pressed()) {
		switch (key->get_keycode()) {
			case KEY_F1:
				vm->show_help();
				break;
			case KEY_F3:
				_find_again();
				break;
			case KEY_F5:
				if (document_has_focus()) {
					vm->insert_time_date();
				} else {
					handled = false;
				}
				break;
			default:
				handled = false;
				break;
		}
	} else {
		handled = false;
	}
	if (handled) {
		get_viewport()->set_input_as_handled();
	}
}

void NotepadScreen::_unhandled_key_input(const Ref<InputEvent> &p_event) {
	const Ref<InputEventKey> key = p_event;
	if (key.is_null() || !key->is_pressed() || key->is_echo()) {
		return;
	}
	if (get_tree()->get_first_node_in_group("xp_open_list") != nullptr) {
		return;
	}
	const Key code = key->get_keycode();
	if ((code == KEY_ENTER || code == KEY_KP_ENTER) &&
			!key->is_alt_pressed() && !key->is_ctrl_pressed() && !key->is_meta_pressed()) {
		if (vm->modal().get_type() != Variant::NIL && modal_host != nullptr && modal_host->get_dialog() != nullptr) {
			if (modal_host->get_dialog()->activate_default_button()) {
				get_viewport()->set_input_as_handled();
			}
		} else if (find_dialog != nullptr && _focus_in(find_dialog)) {
			if (find_dialog->activate_default_button()) {
				get_viewport()->set_input_as_handled();
			}
		}
	}
}

String NotepadScreen::_letter_of(const Ref<InputEventKey> &p_key) {
	const Key code = p_key->get_keycode();
	if (code >= KEY_A && code <= KEY_Z) {
		return String::chr((char32_t)code).to_lower();
	}
	return "";
}

int NotepadScreen::_menu_index_for(const String &p_letter) const {
	if (p_letter.is_empty()) {
		return -1;
	}
	const TypedArray<XpMenu> all = menus();
	for (int64_t index = 0; index < all.size(); index++) {
		const Ref<XpMenu> menu = all[index];
		if (MenuLabel::parse(menu->label)->mnemonic() == p_letter) {
			return (int)index;
		}
	}
	return -1;
}

void NotepadScreen::_handle_menu_key(const Ref<InputEventKey> &p_key, int p_open_index) {
	const TypedArray<XpMenu> all = menus();
	const TypedArray<XpMenuItem> items = items_of(p_open_index);
	const int count = (int)all.size();
	switch (p_key->get_keycode()) {
		case KEY_ESCAPE:
			_close_menu();
			break;
		case KEY_DOWN:
			_move_highlight(items, 1);
			break;
		case KEY_UP:
			_move_highlight(items, -1);
			break;
		case KEY_RIGHT:
			if (p_open_index != CONTEXT_MENU) {
				// From the window menu, Right goes to the first menu of the bar.
				_open_menu_from_keyboard(p_open_index == SYSTEM_MENU ? 0 : (p_open_index + 1) % count);
			}
			break;
		case KEY_LEFT:
			if (p_open_index != CONTEXT_MENU) {
				_open_menu_from_keyboard(
						p_open_index == SYSTEM_MENU ? count - 1 : (p_open_index - 1 + count) % count);
			}
			break;
		case KEY_ENTER:
		case KEY_KP_ENTER:
			if (_highlight >= 0) {
				_activate(items[_highlight]);
			}
			break;
		default: {
			const String letter = _letter_of(p_key);
			if (letter.is_empty()) {
				return;
			}
			for (int64_t index = 0; index < items.size(); index++) {
				const Ref<XpMenuItem> item = items[index];
				if (!item->is_separator && item->enabled && MenuLabel::parse(item->label)->mnemonic() == letter) {
					_activate(item);
					return;
				}
			}
			if (p_open_index != CONTEXT_MENU) {
				const int menu_index = _menu_index_for(letter);
				if (menu_index >= 0) {
					_open_menu_from_keyboard(menu_index);
				}
			}
		} break;
	}
}

// Clicks outside an open menu close it. Clicks on the menu bar go to its labels. Right-clicks
// inside the editor open the editor context menu.
void NotepadScreen::_on_pointer_down(const Ref<InputEventMouseButton> &p_event) {
	XpDraw::set_keyboard_active(false);
	if (vm->menu_cue()) {
		vm->set_menu_cue(false);
	}
	const Vector2 position = p_event->get_position();
	const int open_index = vm->open_menu();
	if (open_index == NO_MENU) {
		if (p_event->get_button_index() == MOUSE_BUTTON_RIGHT && vm->modal().get_type() == Variant::NIL &&
				_is_in_editor_text(position)) {
			open_context_menu(position, true);
			get_viewport()->set_input_as_handled();
		}
		return;
	}
	// The title bar and the menu bar belong to their own handlers, which open, switch and close
	// menus themselves.
	if (position.y >= _bar_top() && position.y < _popup_top()) {
		return;
	}
	// The title bar opens and closes the window menu itself, from its icon and from a right
	// click. That includes a right click that has just opened it.
	if (open_index == SYSTEM_MENU && position.y < _bar_top() &&
			(position.x < _ICON_RIGHT || p_event->get_button_index() == MOUSE_BUTTON_RIGHT)) {
		return;
	}
	const TypedArray<XpMenuItem> items = items_of(open_index);
	const Rect2 rect(
			_menu_left(open_index), _menu_top(open_index),
			XpMenuLayout::popup_width(items), XpMenuLayout::popup_height(items));
	if (rect.has_point(position)) {
		return;
	}
	if (p_event->get_button_index() == MOUSE_BUTTON_RIGHT && vm->modal().get_type() == Variant::NIL &&
			_is_in_editor_text(position)) {
		open_context_menu(position, true);
		get_viewport()->set_input_as_handled();
		return;
	}
	_close_menu();
}

bool NotepadScreen::_is_in_editor_text(const Vector2 &p_pos) const {
	if (find_dialog != nullptr && find_dialog->get_global_rect().has_point(p_pos)) {
		return false;
	}
	const Rect2 rect = editor->get_global_rect();
	if (!rect.has_point(p_pos)) {
		return false;
	}
	XpTextEdit *text = vm->get_text();
	VScrollBar *vbar = text->get_v_scroll_bar();
	if (vbar->is_visible() && vbar->get_global_rect().has_point(p_pos)) {
		return false;
	}
	HScrollBar *hbar = text->get_h_scroll_bar();
	if (hbar->is_visible() && hbar->get_global_rect().has_point(p_pos)) {
		return false;
	}
	return true;
}

void NotepadScreen::_bind_methods() {
	const StringName c = get_class_static();
	ClassDB::bind_integer_constant(c, "", "NO_MENU", NO_MENU);
	ClassDB::bind_integer_constant(c, "", "SYSTEM_MENU", SYSTEM_MENU);
	ClassDB::bind_integer_constant(c, "", "CONTEXT_MENU", CONTEXT_MENU);
	ClassDB::bind_static_method(c, D_METHOD("create", "view_model"), &NotepadScreen::create);

	ClassDB::bind_method(D_METHOD("get_vm"), &NotepadScreen::get_vm);
	ClassDB::bind_method(D_METHOD("set_vm", "value"), &NotepadScreen::set_vm);
	ClassDB::bind_method(D_METHOD("get_caption"), &NotepadScreen::get_caption);
	ClassDB::bind_method(D_METHOD("set_caption", "value"), &NotepadScreen::set_caption);
	ClassDB::bind_method(D_METHOD("get_menu_bar"), &NotepadScreen::get_menu_bar);
	ClassDB::bind_method(D_METHOD("set_menu_bar", "value"), &NotepadScreen::set_menu_bar);
	ClassDB::bind_method(D_METHOD("get_editor"), &NotepadScreen::get_editor);
	ClassDB::bind_method(D_METHOD("set_editor", "value"), &NotepadScreen::set_editor);
	ClassDB::bind_method(D_METHOD("get_status_bar"), &NotepadScreen::get_status_bar);
	ClassDB::bind_method(D_METHOD("set_status_bar", "value"), &NotepadScreen::set_status_bar);
	ClassDB::bind_method(D_METHOD("get_popup"), &NotepadScreen::get_popup);
	ClassDB::bind_method(D_METHOD("set_popup", "value"), &NotepadScreen::set_popup);
	ClassDB::bind_method(D_METHOD("get_find_dialog"), &NotepadScreen::get_find_dialog);
	ClassDB::bind_method(D_METHOD("set_find_dialog", "value"), &NotepadScreen::set_find_dialog);
	ClassDB::bind_method(D_METHOD("get_modal_host"), &NotepadScreen::get_modal_host);
	ClassDB::bind_method(D_METHOD("set_modal_host", "value"), &NotepadScreen::set_modal_host);
	ADD_PROPERTY(PropertyInfo(Variant::OBJECT, "vm", PROPERTY_HINT_RESOURCE_TYPE, "NotepadViewModel"), "set_vm", "get_vm");
	ADD_PROPERTY(PropertyInfo(Variant::OBJECT, "caption", PROPERTY_HINT_NODE_TYPE, "XpCaption"), "set_caption", "get_caption");
	ADD_PROPERTY(PropertyInfo(Variant::OBJECT, "menu_bar", PROPERTY_HINT_NODE_TYPE, "XpMenuBar"), "set_menu_bar", "get_menu_bar");
	ADD_PROPERTY(PropertyInfo(Variant::OBJECT, "editor", PROPERTY_HINT_NODE_TYPE, "XpEditor"), "set_editor", "get_editor");
	ADD_PROPERTY(PropertyInfo(Variant::OBJECT, "status_bar", PROPERTY_HINT_NODE_TYPE, "XpStatusBar"), "set_status_bar", "get_status_bar");
	ADD_PROPERTY(PropertyInfo(Variant::OBJECT, "popup", PROPERTY_HINT_NODE_TYPE, "XpMenuPopup"), "set_popup", "get_popup");
	ADD_PROPERTY(PropertyInfo(Variant::OBJECT, "find_dialog", PROPERTY_HINT_NODE_TYPE, "FindDialog"), "set_find_dialog", "get_find_dialog");
	ADD_PROPERTY(PropertyInfo(Variant::OBJECT, "modal_host", PROPERTY_HINT_NODE_TYPE, "ModalDialogHost"), "set_modal_host", "get_modal_host");

	ClassDB::bind_method(D_METHOD("menus"), &NotepadScreen::menus);
	ClassDB::bind_method(D_METHOD("items_of", "index"), &NotepadScreen::items_of);
	ClassDB::bind_method(D_METHOD("open_context_menu", "pos", "by_click"), &NotepadScreen::open_context_menu);
	ClassDB::bind_method(D_METHOD("document_has_focus"), &NotepadScreen::document_has_focus);
}

} // namespace godot
