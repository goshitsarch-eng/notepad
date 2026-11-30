#include "core/async.h"

#include <godot_cpp/core/class_db.hpp>

namespace godot {

void AsyncCall::_bind_methods() {
	ADD_SIGNAL(MethodInfo("completed", PropertyInfo(Variant::NIL, "value", PROPERTY_HINT_NONE, "", PROPERTY_USAGE_NIL_IS_VARIANT)));
}

namespace async_detail {

Task<void> emit_when_done(Task<Variant> task, Ref<AsyncCall> call) {
	Variant value = co_await task;
	call->emit_signal("completed", value);
}

Task<void> emit_when_done_void(Task<void> task, Ref<AsyncCall> call) {
	co_await task;
	call->emit_signal("completed", Variant());
}

namespace {

class FunctionCallable : public CallableCustom {
public:
	std::function<Variant(const Variant **, int)> fn;

	explicit FunctionCallable(std::function<Variant(const Variant **, int)> p_fn) : fn(std::move(p_fn)) {}

	uint32_t hash() const override { return (uint32_t)(uintptr_t)this; }
	String get_as_text() const override { return "<native lambda>"; }
	static bool compare_equal(const CallableCustom *a, const CallableCustom *b) { return a == b; }
	static bool compare_less(const CallableCustom *a, const CallableCustom *b) { return a < b; }
	CompareEqualFunc get_compare_equal_func() const override { return &compare_equal; }
	CompareLessFunc get_compare_less_func() const override { return &compare_less; }
	ObjectID get_object() const override { return ObjectID(); }
	bool is_valid() const override { return true; }
	int get_argument_count(bool &r_is_valid) const override {
		r_is_valid = false;
		return 0;
	}
	void call(const Variant **p_arguments, int p_argcount, Variant &r_return_value, GDExtensionCallError &r_call_error) const override {
		r_call_error.error = GDEXTENSION_CALL_OK;
		r_return_value = fn(p_arguments, p_argcount);
	}
};

} // namespace

} // namespace async_detail

Variant to_variant(Task<Variant> task) {
	if (task.is_done()) {
		return task.value();
	}
	Ref<AsyncCall> call;
	call.instantiate();
	Signal signal(call.ptr(), "completed");
	async_detail::emit_when_done(std::move(task), call);
	return signal;
}

Variant to_variant(Task<void> task) {
	if (task.is_done()) {
		return Variant();
	}
	Ref<AsyncCall> call;
	call.instantiate();
	Signal signal(call.ptr(), "completed");
	async_detail::emit_when_done_void(std::move(task), call);
	return signal;
}

Callable make_callable(std::function<Variant(const Variant **, int)> fn) {
	return Callable(memnew(async_detail::FunctionCallable(std::move(fn))));
}

} // namespace godot
