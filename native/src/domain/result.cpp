#include "domain/result.h"

namespace godot {

Ref<Result> Result::success(const Variant &p_value) {
	Ref<Result> result;
	result.instantiate();
	result->ok = true;
	result->value = p_value;
	return result;
}

Ref<Result> Result::failure(const Variant &p_error) {
	Ref<Result> result;
	result.instantiate();
	result->ok = false;
	result->error = p_error;
	return result;
}

void Result::_bind_methods() {
	ClassDB::bind_static_method("Result", D_METHOD("success", "result_value"), &Result::success, DEFVAL(Variant()));
	ClassDB::bind_static_method("Result", D_METHOD("failure", "result_error"), &Result::failure);
	ClassDB::bind_method(D_METHOD("get_ok"), &Result::get_ok);
	ClassDB::bind_method(D_METHOD("set_ok", "ok"), &Result::set_ok);
	ClassDB::bind_method(D_METHOD("get_value"), &Result::get_value);
	ClassDB::bind_method(D_METHOD("set_value", "value"), &Result::set_value);
	ClassDB::bind_method(D_METHOD("get_error"), &Result::get_error);
	ClassDB::bind_method(D_METHOD("set_error", "error"), &Result::set_error);
	ADD_PROPERTY(PropertyInfo(Variant::BOOL, "ok"), "set_ok", "get_ok");
	ADD_PROPERTY(PropertyInfo(Variant::NIL, "value", PROPERTY_HINT_NONE, "", PROPERTY_USAGE_DEFAULT | PROPERTY_USAGE_NIL_IS_VARIANT), "set_value", "get_value");
	ADD_PROPERTY(PropertyInfo(Variant::NIL, "error", PROPERTY_HINT_NONE, "", PROPERTY_USAGE_DEFAULT | PROPERTY_USAGE_NIL_IS_VARIANT), "set_error", "get_error");
}

} // namespace godot
