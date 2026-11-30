#pragma once

#include <godot_cpp/classes/ref.hpp>
#include <godot_cpp/classes/ref_counted.hpp>

namespace godot {

// Reads values out of a settings file whose contents may be of any type. A value of the
// wrong type gives the fallback instead of failing.
class SettingsValues : public RefCounted {
	GDCLASS(SettingsValues, RefCounted)

public:
	static String text(const Variant &p_value, const String &p_fallback);
	static double number(const Variant &p_value, double p_fallback);
	static bool flag(const Variant &p_value, bool p_fallback);

protected:
	static void _bind_methods();
};

} // namespace godot
