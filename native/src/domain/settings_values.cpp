#include "domain/settings_values.h"

namespace godot {

String SettingsValues::text(const Variant &p_value, const String &p_fallback) {
	return p_value.get_type() == Variant::STRING ? String(p_value) : p_fallback;
}

double SettingsValues::number(const Variant &p_value, double p_fallback) {
	if (p_value.get_type() == Variant::FLOAT || p_value.get_type() == Variant::INT) {
		return double(p_value);
	}
	return p_fallback;
}

bool SettingsValues::flag(const Variant &p_value, bool p_fallback) {
	return p_value.get_type() == Variant::BOOL ? bool(p_value) : p_fallback;
}

void SettingsValues::_bind_methods() {
	ClassDB::bind_static_method("SettingsValues", D_METHOD("text", "value", "fallback"), &SettingsValues::text);
	ClassDB::bind_static_method("SettingsValues", D_METHOD("number", "value", "fallback"), &SettingsValues::number);
	ClassDB::bind_static_method("SettingsValues", D_METHOD("flag", "value", "fallback"), &SettingsValues::flag);
}

} // namespace godot
