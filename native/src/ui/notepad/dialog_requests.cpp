#include "ui/notepad/dialog_requests.h"

#include <godot_cpp/core/class_db.hpp>

namespace godot {

void DialogRequests::_bind_methods() {
	const StringName c = get_class_static();
	ClassDB::bind_integer_constant(c, _gde_constant_get_enum_name(ICON_INFORMATION, "INFORMATION"), "INFORMATION", ICON_INFORMATION);
	ClassDB::bind_integer_constant(c, _gde_constant_get_enum_name(ICON_WARNING, "WARNING"), "WARNING", ICON_WARNING);
	ClassDB::bind_integer_constant(c, _gde_constant_get_enum_name(ICON_ERROR, "ERROR"), "ERROR", ICON_ERROR);
	BIND_ENUM_CONSTANT(YES);
	BIND_ENUM_CONSTANT(NO);
	BIND_ENUM_CONSTANT(CANCEL);
	BIND_ENUM_CONSTANT(OK);
	BIND_ENUM_CONSTANT(OPEN);
	BIND_ENUM_CONSTANT(SAVE);
}

// ---- DialogRequest ----

void DialogRequest::complete(const Variant &p_value) {
	if (is_done) {
		return;
	}
	is_done = true;
	answer = p_value;
	emit_signal("completed", p_value);
}

Task<Variant> DialogRequest::result() {
	if (is_done) {
		co_return answer;
	}
	co_await await_signal(Signal(this, "completed"));
	co_return answer;
}

void DialogRequest::_bind_methods() {
	ClassDB::bind_method(D_METHOD("get_is_done"), &DialogRequest::get_is_done);
	ClassDB::bind_method(D_METHOD("set_is_done", "value"), &DialogRequest::set_is_done);
	ClassDB::bind_method(D_METHOD("get_answer"), &DialogRequest::get_answer);
	ClassDB::bind_method(D_METHOD("set_answer", "value"), &DialogRequest::set_answer);
	ClassDB::bind_method(D_METHOD("complete", "value"), &DialogRequest::complete, DEFVAL(Variant()));
	ClassDB::bind_method(D_METHOD("result"), &DialogRequest::result_bound);
	ADD_PROPERTY(PropertyInfo(Variant::BOOL, "is_done"), "set_is_done", "get_is_done");
	ADD_PROPERTY(PropertyInfo(Variant::NIL, "answer", PROPERTY_HINT_NONE, "", PROPERTY_USAGE_DEFAULT | PROPERTY_USAGE_NIL_IS_VARIANT), "set_answer", "get_answer");
	ADD_SIGNAL(MethodInfo("completed", PropertyInfo(Variant::NIL, "value", PROPERTY_HINT_NONE, "", PROPERTY_USAGE_DEFAULT | PROPERTY_USAGE_NIL_IS_VARIANT)));
}

// ---- MessageRequest ----

Ref<MessageRequest> MessageRequest::create(const String &p_message_title, const String &p_message_text, int p_message_icon,
		const TypedArray<int> &p_message_choices) {
	Ref<MessageRequest> request;
	request.instantiate();
	request->title = p_message_title;
	request->text = p_message_text;
	request->icon = p_message_icon;
	request->choices = p_message_choices;
	return request;
}

void MessageRequest::_bind_methods() {
	ClassDB::bind_static_method("MessageRequest", D_METHOD("create", "message_title", "message_text", "message_icon", "message_choices"), &MessageRequest::create);
	ClassDB::bind_method(D_METHOD("get_title"), &MessageRequest::get_title);
	ClassDB::bind_method(D_METHOD("set_title", "value"), &MessageRequest::set_title);
	ClassDB::bind_method(D_METHOD("get_text"), &MessageRequest::get_text);
	ClassDB::bind_method(D_METHOD("set_text", "value"), &MessageRequest::set_text);
	ClassDB::bind_method(D_METHOD("get_icon"), &MessageRequest::get_icon);
	ClassDB::bind_method(D_METHOD("set_icon", "value"), &MessageRequest::set_icon);
	ClassDB::bind_method(D_METHOD("get_choices"), &MessageRequest::get_choices);
	ClassDB::bind_method(D_METHOD("set_choices", "value"), &MessageRequest::set_choices);
	ADD_PROPERTY(PropertyInfo(Variant::STRING, "title"), "set_title", "get_title");
	ADD_PROPERTY(PropertyInfo(Variant::STRING, "text"), "set_text", "get_text");
	ADD_PROPERTY(PropertyInfo(Variant::INT, "icon"), "set_icon", "get_icon");
	ADD_PROPERTY(PropertyInfo(Variant::ARRAY, "choices", PROPERTY_HINT_ARRAY_TYPE, "int"), "set_choices", "get_choices");
}

// ---- GoToRequest ----

Ref<GoToRequest> GoToRequest::create(int p_line) {
	Ref<GoToRequest> request;
	request.instantiate();
	request->current_line = p_line;
	return request;
}

void GoToRequest::_bind_methods() {
	ClassDB::bind_static_method("GoToRequest", D_METHOD("create", "line"), &GoToRequest::create);
	ClassDB::bind_method(D_METHOD("get_current_line"), &GoToRequest::get_current_line);
	ClassDB::bind_method(D_METHOD("set_current_line", "value"), &GoToRequest::set_current_line);
	ADD_PROPERTY(PropertyInfo(Variant::INT, "current_line"), "set_current_line", "get_current_line");
}

// ---- FontRequest ----

Ref<FontRequest> FontRequest::create(const Ref<EditorFont> &p_font) {
	Ref<FontRequest> request;
	request.instantiate();
	request->initial = p_font;
	return request;
}

void FontRequest::_bind_methods() {
	ClassDB::bind_static_method("FontRequest", D_METHOD("create", "font"), &FontRequest::create);
	ClassDB::bind_method(D_METHOD("get_initial"), &FontRequest::get_initial);
	ClassDB::bind_method(D_METHOD("set_initial", "value"), &FontRequest::set_initial);
	ADD_PROPERTY(PropertyInfo(Variant::OBJECT, "initial", PROPERTY_HINT_NONE, "", PROPERTY_USAGE_DEFAULT, "EditorFont"), "set_initial", "get_initial");
}

// ---- PageSetupRequest ----

Ref<PageSetupRequest> PageSetupRequest::create(const Ref<PageSetup> &p_setup) {
	Ref<PageSetupRequest> request;
	request.instantiate();
	request->initial = p_setup;
	return request;
}

void PageSetupRequest::_bind_methods() {
	ClassDB::bind_static_method("PageSetupRequest", D_METHOD("create", "setup"), &PageSetupRequest::create);
	ClassDB::bind_method(D_METHOD("get_initial"), &PageSetupRequest::get_initial);
	ClassDB::bind_method(D_METHOD("set_initial", "value"), &PageSetupRequest::set_initial);
	ADD_PROPERTY(PropertyInfo(Variant::OBJECT, "initial", PROPERTY_HINT_NONE, "", PROPERTY_USAGE_DEFAULT, "PageSetup"), "set_initial", "get_initial");
}

// ---- FileChoice ----

Ref<FileChoice> FileChoice::create(const String &p_choice_path, int p_choice_encoding, int p_choice_open_as) {
	Ref<FileChoice> choice;
	choice.instantiate();
	choice->path = p_choice_path;
	choice->encoding = p_choice_encoding;
	choice->open_as = p_choice_open_as;
	return choice;
}

void FileChoice::_bind_methods() {
	ClassDB::bind_static_method("FileChoice", D_METHOD("create", "choice_path", "choice_encoding", "choice_open_as"), &FileChoice::create,
			DEFVAL(""), DEFVAL(FileEncoding::ANSI), DEFVAL(FileEncoding::DETECT));
	ClassDB::bind_method(D_METHOD("get_path"), &FileChoice::get_path);
	ClassDB::bind_method(D_METHOD("set_path", "value"), &FileChoice::set_path);
	ClassDB::bind_method(D_METHOD("get_encoding"), &FileChoice::get_encoding);
	ClassDB::bind_method(D_METHOD("set_encoding", "value"), &FileChoice::set_encoding);
	ClassDB::bind_method(D_METHOD("get_open_as"), &FileChoice::get_open_as);
	ClassDB::bind_method(D_METHOD("set_open_as", "value"), &FileChoice::set_open_as);
	ADD_PROPERTY(PropertyInfo(Variant::STRING, "path"), "set_path", "get_path");
	ADD_PROPERTY(PropertyInfo(Variant::INT, "encoding"), "set_encoding", "get_encoding");
	ADD_PROPERTY(PropertyInfo(Variant::INT, "open_as"), "set_open_as", "get_open_as");
}

// ---- FileRequest ----

Ref<FileRequest> FileRequest::create(int p_file_mode, const String &p_directory, int p_file_encoding, const String &p_name) {
	Ref<FileRequest> request;
	request.instantiate();
	request->mode = p_file_mode;
	request->start_directory = p_directory;
	request->encoding = p_file_encoding;
	request->suggested_name = p_name;
	return request;
}

void FileRequest::_bind_methods() {
	ClassDB::bind_static_method("FileRequest", D_METHOD("create", "file_mode", "directory", "file_encoding", "name"), &FileRequest::create, DEFVAL(""));
	ClassDB::bind_method(D_METHOD("get_mode"), &FileRequest::get_mode);
	ClassDB::bind_method(D_METHOD("set_mode", "value"), &FileRequest::set_mode);
	ClassDB::bind_method(D_METHOD("get_start_directory"), &FileRequest::get_start_directory);
	ClassDB::bind_method(D_METHOD("set_start_directory", "value"), &FileRequest::set_start_directory);
	ClassDB::bind_method(D_METHOD("get_encoding"), &FileRequest::get_encoding);
	ClassDB::bind_method(D_METHOD("set_encoding", "value"), &FileRequest::set_encoding);
	ClassDB::bind_method(D_METHOD("get_suggested_name"), &FileRequest::get_suggested_name);
	ClassDB::bind_method(D_METHOD("set_suggested_name", "value"), &FileRequest::set_suggested_name);
	ADD_PROPERTY(PropertyInfo(Variant::INT, "mode"), "set_mode", "get_mode");
	ADD_PROPERTY(PropertyInfo(Variant::STRING, "start_directory"), "set_start_directory", "get_start_directory");
	ADD_PROPERTY(PropertyInfo(Variant::INT, "encoding"), "set_encoding", "get_encoding");
	ADD_PROPERTY(PropertyInfo(Variant::STRING, "suggested_name"), "set_suggested_name", "get_suggested_name");
}

// ---- FindState ----

Ref<FindState> FindState::create(bool p_for_replace) {
	Ref<FindState> state;
	state.instantiate();
	state->replace = p_for_replace;
	return state;
}

void FindState::_bind_methods() {
	ClassDB::bind_static_method("FindState", D_METHOD("create", "for_replace"), &FindState::create, DEFVAL(false));
	ClassDB::bind_method(D_METHOD("get_replace"), &FindState::get_replace);
	ClassDB::bind_method(D_METHOD("set_replace", "value"), &FindState::set_replace);
	ADD_PROPERTY(PropertyInfo(Variant::BOOL, "replace"), "set_replace", "get_replace");
}

} // namespace godot
