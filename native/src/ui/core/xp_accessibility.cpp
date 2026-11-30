#include "ui/core/xp_accessibility.h"

#include <godot_cpp/classes/window.hpp>
#include <godot_cpp/core/object.hpp>
#include <godot_cpp/variant/typed_array.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

namespace godot {

namespace {
// An ObjectID rather than a pointer, so a host that was freed reads as no host.
ObjectID modal_root_id;

const char *ROWS_META = "xp_accessibility_rows";

struct RoleName {
	const char *name;
	DisplayServer::AccessibilityRole role;
};

const RoleName ROLE_NAMES[] = {
	{ "button", DisplayServer::ROLE_BUTTON },
	{ "default_button", DisplayServer::ROLE_DEFAULT_BUTTON },
	{ "check_box", DisplayServer::ROLE_CHECK_BOX },
	{ "radio_button", DisplayServer::ROLE_RADIO_BUTTON },
	{ "menu_bar", DisplayServer::ROLE_MENU_BAR },
	{ "menu", DisplayServer::ROLE_MENU },
	{ "menu_item", DisplayServer::ROLE_MENU_ITEM },
	{ "menu_item_check", DisplayServer::ROLE_MENU_ITEM_CHECK_BOX },
	{ "list", DisplayServer::ROLE_LIST_BOX },
	{ "list_option", DisplayServer::ROLE_LIST_BOX_OPTION },
	{ "dialog", DisplayServer::ROLE_DIALOG },
	{ "region", DisplayServer::ROLE_REGION },
	{ "group", DisplayServer::ROLE_CONTAINER },
	{ "title_bar", DisplayServer::ROLE_TITLE_BAR },
	{ "text", DisplayServer::ROLE_STATIC_TEXT },
};
} // namespace

Node *XpAccessibility::get_modal_root() {
	if (modal_root_id.is_null()) {
		return nullptr;
	}
	return Object::cast_to<Node>(ObjectDB::get_instance(modal_root_id));
}

void XpAccessibility::set_modal_root(Node *p_value) {
	modal_root_id = p_value != nullptr ? ObjectID(p_value->get_instance_id()) : ObjectID();
}

Dictionary XpAccessibility::roles() {
	Dictionary result;
	for (const RoleName &entry : ROLE_NAMES) {
		result[entry.name] = entry.role;
	}
	return result;
}

DisplayServer::AccessibilityRole XpAccessibility::_role(const Variant &p_name) {
	const String name = p_name;
	for (const RoleName &entry : ROLE_NAMES) {
		if (name == entry.name) {
			return entry.role;
		}
	}
	ERR_FAIL_V_MSG(DisplayServer::ROLE_UNKNOWN, vformat("Unknown accessibility role \"%s\".", name));
}

bool XpAccessibility::is_hidden(Control *p_control) {
	Node *root = get_modal_root();
	if (root == nullptr) {
		return false;
	}
	return p_control != root && !root->is_ancestor_of(p_control);
}

void XpAccessibility::refresh_all(SceneTree *p_tree) {
	if (p_tree != nullptr && DisplayServer::get_singleton()->accessibility_screen_reader_active() > 0) {
		p_tree->get_root()->propagate_call("queue_accessibility_update");
	}
}

void XpAccessibility::changed(Control *p_control) {
	if (p_control->is_inside_tree() && DisplayServer::get_singleton()->accessibility_screen_reader_active() > 0) {
		p_control->queue_accessibility_update();
	}
}

void XpAccessibility::apply(Control *p_control, const Dictionary &p_info) {
	const RID element = p_control->get_accessibility_element();
	if (!element.is_valid()) {
		return;
	}
	release(p_control);
	_write(element, p_info, p_control);
	TypedArray<RID> made;
	const Array children = p_info.get("children", Array());
	DisplayServer *server = DisplayServer::get_singleton();
	for (int64_t index = 0; index < children.size(); index++) {
		const Dictionary row = children[index];
		const RID sub = server->accessibility_create_sub_element(element, _role(row["role"]), -1);
		_write(sub, row, p_control);
		if (row.has("rect")) {
			server->accessibility_update_set_bounds(sub, row["rect"]);
		}
		made.push_back(sub);
	}
	p_control->set_meta(ROWS_META, made);
}

void XpAccessibility::release(Control *p_control) {
	if (!p_control->has_meta(ROWS_META)) {
		return;
	}
	const Array rows = p_control->get_meta(ROWS_META);
	DisplayServer *server = DisplayServer::get_singleton();
	for (int64_t index = 0; index < rows.size(); index++) {
		const RID sub = rows[index];
		if (server->accessibility_has_element(sub)) {
			server->accessibility_free_element(sub);
		}
	}
	p_control->remove_meta(ROWS_META);
}

void XpAccessibility::_write(const RID &p_element, const Dictionary &p_info, Control *p_control) {
	DisplayServer *server = DisplayServer::get_singleton();
	server->accessibility_update_set_role(p_element, _role(p_info["role"]));
	server->accessibility_update_set_name(p_element, p_info.get("name", ""));
	if (p_info.has("value")) {
		server->accessibility_update_set_value(p_element, p_info["value"]);
	}
	if (p_info.has("checked")) {
		server->accessibility_update_set_checked(p_element, p_info["checked"]);
	}
	if (p_info.has("selected")) {
		server->accessibility_update_set_list_item_selected(p_element, p_info["selected"]);
	}
	if (p_info.has("shortcut") && !String(p_info["shortcut"]).is_empty()) {
		server->accessibility_update_set_shortcut(p_element, p_info["shortcut"]);
	}
	if (p_info.get("expanded", false).booleanize()) {
		server->accessibility_update_set_state_description(p_element, "expanded");
	}
	server->accessibility_update_set_flag(p_element, DisplayServer::FLAG_DISABLED, p_info.get("disabled", false));
	server->accessibility_update_set_flag(p_element, DisplayServer::FLAG_MODAL, p_info.get("modal", false));
	server->accessibility_update_set_flag(p_element, DisplayServer::FLAG_HIDDEN, is_hidden(p_control));
	if (p_info.get("alert", false).booleanize()) {
		server->accessibility_update_set_live(p_element, DisplayServer::LIVE_ASSERTIVE);
	}
	if (p_info.has("action")) {
		server->accessibility_update_add_action(p_element, DisplayServer::ACTION_CLICK, p_info["action"]);
	}
}

void XpAccessibility::_bind_methods() {
	const StringName c = "XpAccessibility";
	ClassDB::bind_static_method(c, D_METHOD("get_modal_root"), &XpAccessibility::get_modal_root);
	ClassDB::bind_static_method(c, D_METHOD("set_modal_root", "value"), &XpAccessibility::set_modal_root);
	ClassDB::bind_static_method(c, D_METHOD("roles"), &XpAccessibility::roles);
	ClassDB::bind_static_method(c, D_METHOD("is_hidden", "control"), &XpAccessibility::is_hidden);
	ClassDB::bind_static_method(c, D_METHOD("refresh_all", "tree"), &XpAccessibility::refresh_all);
	ClassDB::bind_static_method(c, D_METHOD("changed", "control"), &XpAccessibility::changed);
	ClassDB::bind_static_method(c, D_METHOD("apply", "control", "info"), &XpAccessibility::apply);
	ClassDB::bind_static_method(c, D_METHOD("release", "control"), &XpAccessibility::release);
}

} // namespace godot
