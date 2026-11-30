extends TestCase
## The C++ coroutines of native/src/core/async.h, through AsyncProbe: they must keep the
## timing and order of GDScript's await, since the ported view model relies on it.

signal fire(value: Variant)


func _gd_coroutine() -> String:
	await fire
	return "from gd"


func _gd_plain() -> String:
	return "plain"


func test_a_finished_call_gives_its_value_and_a_waiting_one_a_signal() -> void:
	var probe := AsyncProbe.new()
	var pending: Variant = probe.chain(fire)
	assert_eq(typeof(pending), TYPE_SIGNAL)
	assert_eq(probe.get_log(), PackedStringArray(["chain start", "wait start"]))
	fire.emit("x")
	assert_eq(probe.get_log(), PackedStringArray(["chain start", "wait start", "wait end x", "chain end"]),
		"the chain resumes inside emit")
	assert_eq(probe.through(_gd_plain), "plain", "nothing to wait for returns at once")


func test_await_in_gdscript_gets_the_value() -> void:
	var probe := AsyncProbe.new()
	(func() -> void:
		await tree.process_frame
		fire.emit("y")).call()
	assert_eq(await probe.chain(fire), "y!")


func test_a_suspended_gdscript_coroutine_is_waited_for() -> void:
	var probe := AsyncProbe.new()
	var pending: Variant = probe.through(_gd_coroutine)
	assert_eq(typeof(pending), TYPE_SIGNAL)
	fire.emit(null)
	assert_eq(probe.get_log(), PackedStringArray(["through start", "through end"]))


func test_a_freed_owner_drops_the_coroutine() -> void:
	var probe := AsyncProbe.new()
	var weak: WeakRef = weakref(probe)
	probe.chain(fire)
	probe = null
	assert_null(weak.get_ref(), "a waiting coroutine does not keep its object alive")
	fire.emit("z")
	assert_true(true, "emitting after the owner went away does not crash")


func test_a_signal_whose_object_is_freed_releases_the_waiting_frames() -> void:
	var probe := AsyncProbe.new()
	var emitter := Node.new()
	emitter.add_user_signal("go")
	probe.chain(Signal(emitter, "go"))
	emitter.free()
	assert_eq(probe.get_log(), PackedStringArray(["chain start", "wait start"]))
