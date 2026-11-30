#pragma once

#include "core/async.h"

namespace godot {

// Exercises src/core/async.h from GDScript, for test/core/test_async.gd. Not used by the app.
class AsyncProbe : public RefCounted {
	GDCLASS(AsyncProbe, RefCounted)

public:
	// Steps recorded as the coroutines run, to check the order against GDScript's.
	PackedStringArray log;

	Task<Variant> wait_for(Signal p_signal);
	Task<Variant> chain(Signal p_signal);
	Task<Variant> through(Callable p_callable);

	Variant wait_for_bound(const Signal &p_signal) { return to_variant(wait_for(p_signal)); }
	Variant chain_bound(const Signal &p_signal) { return to_variant(chain(p_signal)); }
	Variant through_bound(const Callable &p_callable) { return to_variant(through(p_callable)); }
	PackedStringArray get_log() const { return log; }

protected:
	static void _bind_methods();
};

} // namespace godot
