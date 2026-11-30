#pragma once

#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/classes/ref.hpp>
#include <godot_cpp/variant/variant.hpp>

namespace godot {

// The outcome of an operation that can fail. Callers handle both cases explicitly.
class Result : public RefCounted {
	GDCLASS(Result, RefCounted)

public:
	bool ok = true;
	// The value of a successful outcome.
	Variant value;
	// What went wrong, for a failed outcome: usually a FileError.
	Variant error;

	static Ref<Result> success(const Variant &p_value = Variant());
	static Ref<Result> failure(const Variant &p_error);

	bool get_ok() const { return ok; }
	void set_ok(bool p_ok) { ok = p_ok; }
	Variant get_value() const { return value; }
	void set_value(const Variant &p_value) { value = p_value; }
	Variant get_error() const { return error; }
	void set_error(const Variant &p_error) { error = p_error; }

protected:
	static void _bind_methods();
};

} // namespace godot
