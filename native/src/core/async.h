#pragma once

// C++20 coroutines that behave like GDScript's `await`, so code ported from GDScript keeps
// the same control flow and the same timing:
//
//  * A coroutine starts at once and runs synchronously until its first real suspension, as a
//    GDScript coroutine does.
//  * `co_await await_value(v)` is GDScript's `await v`: a Signal is waited for, a
//    GDScriptFunctionState (a GDScript coroutine that suspended) is waited for through its
//    `completed` signal, and anything else is returned at once.
//  * `co_await await_signal(sig)` resumes inside the signal's emit, synchronously, with the
//    emitted value (null for no arguments, the value for one, an Array for several).
//  * `co_await other_task` waits for another Task and gives its value.
//  * A coroutine started from a method of an Object stops (its frame is destroyed, nothing
//    after the await runs) if that Object has been freed when it would resume, as GDScript
//    drops the coroutines of a freed instance. A coroutine whose wait can never end (its
//    signal's object is freed) is destroyed too, together with the coroutines waiting on it,
//    so nothing it holds leaks.
//
// Exposing a coroutine to GDScript: bind a method that returns `to_variant(task)`. When the
// task already finished, that is its value; otherwise it is a Signal that fires with the
// value, which `await` in GDScript waits for. So `await vm.save()` works as it did.

#include <coroutine>
#include <exception>
#include <functional>
#include <memory>
#include <optional>
#include <type_traits>
#include <utility>

#include <godot_cpp/classes/object.hpp>
#include <godot_cpp/classes/ref.hpp>
#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/core/object_id.hpp>
#include <godot_cpp/variant/array.hpp>
#include <godot_cpp/variant/callable.hpp>
#include <godot_cpp/variant/callable_custom.hpp>
#include <godot_cpp/variant/signal.hpp>
#include <godot_cpp/variant/variant.hpp>

namespace godot {

// Emits `completed(value)` when a coroutine exposed to GDScript finishes.
class AsyncCall : public RefCounted {
	GDCLASS(AsyncCall, RefCounted)

protected:
	static void _bind_methods();
};

namespace async_detail {

// What every promise carries: the Object the coroutine belongs to, if any, so a resume after
// that Object was freed destroys the frame instead.
struct PromiseBase {
	ObjectID owner;
	bool has_owner = false;

	template <typename Self, typename... Args>
	void capture_owner(Self &self, Args &&...) {
		using Plain = std::remove_cvref_t<Self>;
		if constexpr (std::is_base_of_v<Object, Plain>) {
			owner = self.get_instance_id();
			has_owner = true;
		} else if constexpr (std::is_pointer_v<Plain>) {
			if constexpr (std::is_base_of_v<Object, std::remove_pointer_t<Plain>>) {
				if (self != nullptr) {
					owner = self->get_instance_id();
					has_owner = true;
				}
			}
		}
	}
	void capture_owner() {}

	bool owner_alive() const {
		return !has_owner || ObjectDB::get_instance(owner) != nullptr;
	}
};

using Handle = std::coroutine_handle<PromiseBase>;

// Resumes [h] unless its owner is gone, in which case the frame is destroyed.
inline void resume_or_drop(std::coroutine_handle<> h, PromiseBase *promise) {
	if (promise != nullptr && !promise->owner_alive()) {
		h.destroy();
		return;
	}
	h.resume();
}

template <typename T>
struct State {
	bool done = false;
	std::optional<T> value;
	std::coroutine_handle<> waiter;
	PromiseBase *waiter_promise = nullptr;
};

template <>
struct State<void> {
	bool done = false;
	std::coroutine_handle<> waiter;
	PromiseBase *waiter_promise = nullptr;
};

// A one-shot connection that resumes a coroutine when a signal fires. If it is destroyed
// without having fired (its object was freed), it destroys the waiting frame.
class ResumeCallable : public CallableCustom {
public:
	std::coroutine_handle<> handle;
	PromiseBase *promise = nullptr;
	Variant *slot = nullptr;
	bool fired = false;

	ResumeCallable(std::coroutine_handle<> p_handle, PromiseBase *p_promise, Variant *p_slot) :
			handle(p_handle), promise(p_promise), slot(p_slot) {}
	~ResumeCallable() override {
		if (!fired && handle) {
			handle.destroy();
		}
	}

	uint32_t hash() const override { return (uint32_t)(uintptr_t)this; }
	String get_as_text() const override { return "<coroutine resume>"; }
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
		ResumeCallable *self = const_cast<ResumeCallable *>(this);
		if (self->fired) {
			return;
		}
		self->fired = true;
		if (p_argcount == 0) {
			*self->slot = Variant();
		} else if (p_argcount == 1) {
			*self->slot = *p_arguments[0];
		} else {
			Array values;
			for (int i = 0; i < p_argcount; i++) {
				values.push_back(*p_arguments[i]);
			}
			*self->slot = values;
		}
		std::coroutine_handle<> h = self->handle;
		self->handle = nullptr;
		resume_or_drop(h, self->promise);
	}
};

template <typename Promise>
PromiseBase *base_of(std::coroutine_handle<Promise> h) {
	if constexpr (std::is_base_of_v<PromiseBase, Promise>) {
		return &h.promise();
	} else {
		return nullptr;
	}
}

} // namespace async_detail

// Waits for a signal: `Variant v = co_await await_signal(sig);`
struct SignalAwaiter {
	Signal signal;
	Variant result;
	bool ready = false;

	explicit SignalAwaiter(const Signal &p_signal) : signal(p_signal) {}

	bool await_ready() {
		// A signal of an object that no longer exists never fires; GDScript does not resume.
		return false;
	}
	template <typename Promise>
	bool await_suspend(std::coroutine_handle<Promise> h) {
		Object *object = signal.get_object();
		if (object == nullptr) {
			h.destroy();
			return true;
		}
		auto *callable = memnew(async_detail::ResumeCallable(h, async_detail::base_of(h), &result));
		object->connect(signal.get_name(), Callable(callable), Object::CONNECT_ONE_SHOT);
		return true;
	}
	Variant await_resume() { return result; }
};

inline SignalAwaiter await_signal(const Signal &p_signal) {
	return SignalAwaiter(p_signal);
}

inline SignalAwaiter await_signal(Object *p_object, const StringName &p_name) {
	return SignalAwaiter(Signal(p_object, p_name));
}

// GDScript's `await value`: waits for a Signal or a suspended GDScript coroutine, and gives
// anything else back at once.
struct ValueAwaiter {
	Variant value;
	Variant result;
	Signal signal;
	bool ready = true;

	explicit ValueAwaiter(const Variant &p_value) : value(p_value) {
		if (value.get_type() == Variant::SIGNAL) {
			signal = value;
			ready = false;
		} else if (value.get_type() == Variant::OBJECT) {
			Object *object = value;
			if (object != nullptr && object->is_class("GDScriptFunctionState")) {
				signal = Signal(object, "completed");
				ready = false;
			}
		}
		if (ready) {
			result = value;
		}
	}
	bool await_ready() const { return ready; }
	template <typename Promise>
	bool await_suspend(std::coroutine_handle<Promise> h) {
		Object *object = signal.get_object();
		if (object == nullptr) {
			h.destroy();
			return true;
		}
		auto *callable = memnew(async_detail::ResumeCallable(h, async_detail::base_of(h), &result));
		object->connect(signal.get_name(), Callable(callable), Object::CONNECT_ONE_SHOT);
		return true;
	}
	Variant await_resume() { return result; }
};

inline ValueAwaiter await_value(const Variant &p_value) {
	return ValueAwaiter(p_value);
}

template <typename T>
class Task;

namespace async_detail {

template <typename T>
struct TaskPromiseCommon : PromiseBase {
	std::shared_ptr<State<T>> state = std::make_shared<State<T>>();

	TaskPromiseCommon() = default;
	template <typename Self, typename... Args>
	TaskPromiseCommon(Self &&self, Args &&...args) {
		capture_owner(self, args...);
	}

	~TaskPromiseCommon() {
		// Destroyed without finishing: whoever waits for it can never go on either.
		if (!state->done && state->waiter) {
			std::coroutine_handle<> w = state->waiter;
			state->waiter = nullptr;
			w.destroy();
		}
	}

	std::suspend_never initial_suspend() noexcept { return {}; }

	struct FinalAwaiter {
		bool await_ready() noexcept { return false; }
		template <typename Promise>
		void await_suspend(std::coroutine_handle<Promise> h) noexcept {
			std::shared_ptr<State<T>> state = h.promise().state;
			std::coroutine_handle<> waiter = state->waiter;
			PromiseBase *waiter_promise = state->waiter_promise;
			state->waiter = nullptr;
			h.destroy();
			if (waiter) {
				resume_or_drop(waiter, waiter_promise);
			}
		}
		void await_resume() noexcept {}
	};
	FinalAwaiter final_suspend() noexcept { return {}; }
	void unhandled_exception() { std::terminate(); }
};

} // namespace async_detail

// A coroutine that gives a T. Discarding the Task does not cancel it.
template <typename T = void>
class Task {
public:
	struct promise_type : async_detail::TaskPromiseCommon<T> {
		using async_detail::TaskPromiseCommon<T>::TaskPromiseCommon;
		Task get_return_object() { return Task(this->state); }
		template <typename U>
		void return_value(U &&p_value) {
			this->state->value.emplace(std::forward<U>(p_value));
			this->state->done = true;
		}
	};

	explicit Task(std::shared_ptr<async_detail::State<T>> p_state) : state(std::move(p_state)) {}

	bool is_done() const { return state->done; }
	const T &value() const { return *state->value; }

	bool await_ready() const { return state->done; }
	template <typename Promise>
	void await_suspend(std::coroutine_handle<Promise> h) {
		state->waiter = h;
		state->waiter_promise = async_detail::base_of(h);
	}
	T await_resume() { return std::move(*state->value); }

	std::shared_ptr<async_detail::State<T>> state;
};

template <>
class Task<void> {
public:
	struct promise_type : async_detail::TaskPromiseCommon<void> {
		using async_detail::TaskPromiseCommon<void>::TaskPromiseCommon;
		Task get_return_object() { return Task(this->state); }
		void return_void() { this->state->done = true; }
	};

	explicit Task(std::shared_ptr<async_detail::State<void>> p_state) : state(std::move(p_state)) {}

	bool is_done() const { return state->done; }

	bool await_ready() const { return state->done; }
	template <typename Promise>
	void await_suspend(std::coroutine_handle<Promise> h) {
		state->waiter = h;
		state->waiter_promise = async_detail::base_of(h);
	}
	void await_resume() {}

	std::shared_ptr<async_detail::State<void>> state;
};

namespace async_detail {

// Waits for [task] and emits [call]'s `completed` with its value. Holds [call] alive while
// it waits, since a Signal does not keep its object alive.
Task<void> emit_when_done(Task<Variant> task, Ref<AsyncCall> call);
Task<void> emit_when_done_void(Task<void> task, Ref<AsyncCall> call);

} // namespace async_detail

// What a bound method returns for a coroutine: its value when it already finished, and a
// Signal to `await` otherwise.
Variant to_variant(Task<Variant> task);
Variant to_variant(Task<void> task);

template <typename T>
Variant to_variant(Task<T> task) {
	if (task.is_done()) {
		return Variant(task.value());
	}
	struct Adapter {
		static Task<Variant> run(Task<T> inner) {
			T v = co_await inner;
			co_return Variant(v);
		}
	};
	return to_variant(Adapter::run(std::move(task)));
}

// A Callable that runs [fn]. Used where GDScript passed a lambda.
Callable make_callable(std::function<Variant(const Variant **, int)> fn);

// A Callable from a lambda with no arguments that returns a Variant.
inline Callable make_callable0(std::function<Variant()> fn) {
	return make_callable([fn](const Variant **, int) { return fn(); });
}

} // namespace godot
