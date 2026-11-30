#include "core/async_probe.h"

#include <godot_cpp/core/class_db.hpp>

namespace godot {

Task<Variant> AsyncProbe::wait_for(Signal p_signal) {
	log.push_back("wait start");
	Variant v = co_await await_value(p_signal);
	log.push_back("wait end " + String(v));
	co_return v;
}

Task<Variant> AsyncProbe::chain(Signal p_signal) {
	log.push_back("chain start");
	Variant v = co_await wait_for(p_signal);
	log.push_back("chain end");
	co_return String(v) + "!";
}

Task<Variant> AsyncProbe::through(Callable p_callable) {
	log.push_back("through start");
	Variant v = co_await await_value(p_callable.call());
	log.push_back("through end");
	co_return v;
}

void AsyncProbe::_bind_methods() {
	ClassDB::bind_method(D_METHOD("wait_for", "signal"), &AsyncProbe::wait_for_bound);
	ClassDB::bind_method(D_METHOD("chain", "signal"), &AsyncProbe::chain_bound);
	ClassDB::bind_method(D_METHOD("through", "callable"), &AsyncProbe::through_bound);
	ClassDB::bind_method(D_METHOD("get_log"), &AsyncProbe::get_log);
}

} // namespace godot
