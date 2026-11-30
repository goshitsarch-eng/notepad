#include "ui/notepad/notepad_menus.h"

#include <initializer_list>

#include <godot_cpp/core/class_db.hpp>

#include "domain/search_options.h"

namespace godot {

namespace {

// The view model is passed as an Object, so its methods are reached by name.
bool ask(Object *p_vm, const StringName &p_method) {
	return p_vm->call(p_method);
}

Callable command(Object *p_vm, const StringName &p_method) {
	return Callable(p_vm, p_method);
}

Ref<XpMenuItem> item(const String &p_label, const String &p_shortcut, bool p_enabled, bool p_checked, bool p_checkable,
		const Callable &p_selected) {
	return XpMenuItem::make(p_label, p_shortcut, p_enabled, p_checked, p_checkable, p_selected);
}

TypedArray<XpMenuItem> items(std::initializer_list<Ref<XpMenuItem>> p_items) {
	TypedArray<XpMenuItem> list;
	for (const Ref<XpMenuItem> &entry : p_items) {
		list.push_back(entry);
	}
	return list;
}

} // namespace

TypedArray<XpMenu> NotepadMenus::build(Object *p_vm) {
	Object *vm = p_vm;
	TypedArray<XpMenu> menus;
	menus.push_back(XpMenu::create("&File", items({
													item("&New", "Ctrl+N", true, false, false, command(vm, "new_document")),
													item("&Open...", "Ctrl+O", true, false, false, command(vm, "open_document")),
													item("&Save", "Ctrl+S", true, false, false, command(vm, "save")),
													item("Save &As...", "", true, false, false, command(vm, "save_as")),
													XpMenuItem::separator(),
													item("Page Se&tup...", "", true, false, false, command(vm, "edit_page_setup")),
													item("&Print...", "Ctrl+P", true, false, false, command(vm, "print_document")),
													XpMenuItem::separator(),
													item("E&xit", "", true, false, false, command(vm, "request_exit")),
											})));
	const Ref<SearchOptions> last = vm->call("last_search");
	menus.push_back(XpMenu::create("&Edit", items({
													item("&Undo", "Ctrl+Z", ask(vm, "can_undo"), false, false, command(vm, "undo")),
													XpMenuItem::separator(),
													item("Cu&t", "Ctrl+X", ask(vm, "has_selection"), false, false, command(vm, "cut")),
													item("&Copy", "Ctrl+C", ask(vm, "has_selection"), false, false, command(vm, "copy")),
													item("&Paste", "Ctrl+V", ask(vm, "clipboard_has_text"), false, false, command(vm, "paste")),
													item("De&lete", "Del", ask(vm, "has_selection"), false, false, command(vm, "delete_selection")),
													XpMenuItem::separator(),
													item("&Find...", "Ctrl+F", true, false, false, command(vm, "show_find").bind(false)),
													item("Find &Next", "F3", !last->get_query().is_empty(), false, false, command(vm, "repeat_find")),
													item("&Replace...", "Ctrl+H", true, false, false, command(vm, "show_find").bind(true)),
													item("&Go To...", "Ctrl+G", !ask(vm, "word_wrap"), false, false, command(vm, "show_go_to")),
													XpMenuItem::separator(),
													item("Select &All", "Ctrl+A", ask(vm, "has_text"), false, false, command(vm, "select_all")),
													item("Time/&Date", "F5", true, false, false, command(vm, "insert_time_date")),
											})));
	menus.push_back(XpMenu::create("F&ormat", items({
													  item("&Word Wrap", "", true, ask(vm, "word_wrap"), true, command(vm, "toggle_word_wrap")),
													  item("&Font...", "", true, false, false, command(vm, "show_font")),
											  })));
	menus.push_back(XpMenu::create("&View", items({
													item("&Status Bar", "", !ask(vm, "word_wrap"), ask(vm, "status_bar_checked"), true, command(vm, "toggle_status_bar")),
													XpMenuItem::separator(),
													item("&Dark Mode", "", true, ask(vm, "dark_mode"), true, command(vm, "toggle_dark_mode")),
											})));
	menus.push_back(XpMenu::create("&Help", items({
													item("&Help Topics", "F1", true, false, false, command(vm, "show_help")),
													XpMenuItem::separator(),
													item("&About Notepad", "", true, false, false, command(vm, "show_about")),
											})));
	return menus;
}

TypedArray<XpMenuItem> NotepadMenus::build_system_menu(Object *p_vm) {
	Object *vm = p_vm;
	return items({
			item("&Restore", "", ask(vm, "is_maximized"), false, false, command(vm, "toggle_maximize")),
			XpMenuItem::make("&Move", "", false),
			XpMenuItem::make("&Size", "", false),
			item("Mi&nimize", "", true, false, false, command(vm, "minimize")),
			item("Ma&ximize", "", !ask(vm, "is_maximized"), false, false, command(vm, "toggle_maximize")),
			XpMenuItem::separator(),
			item("&Close", "Alt+F4", true, false, false, command(vm, "request_exit")),
	});
}

TypedArray<XpMenuItem> NotepadMenus::build_context_menu(Object *p_vm) {
	Object *vm = p_vm;
	return items({
			item("&Undo", "", ask(vm, "can_undo"), false, false, command(vm, "undo")),
			XpMenuItem::separator(),
			item("Cu&t", "", ask(vm, "has_selection"), false, false, command(vm, "cut")),
			item("&Copy", "", ask(vm, "has_selection"), false, false, command(vm, "copy")),
			item("&Paste", "", ask(vm, "clipboard_has_text"), false, false, command(vm, "paste")),
			item("&Delete", "", ask(vm, "has_selection"), false, false, command(vm, "delete_selection")),
			XpMenuItem::separator(),
			item("Select &All", "", ask(vm, "has_text"), false, false, command(vm, "select_all")),
	});
}

void NotepadMenus::_bind_methods() {
	ClassDB::bind_static_method("NotepadMenus", D_METHOD("build", "vm"), &NotepadMenus::build);
	ClassDB::bind_static_method("NotepadMenus", D_METHOD("build_system_menu", "vm"), &NotepadMenus::build_system_menu);
	ClassDB::bind_static_method("NotepadMenus", D_METHOD("build_context_menu", "vm"), &NotepadMenus::build_context_menu);
}

} // namespace godot
