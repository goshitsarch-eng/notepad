# Porting GDScript to C++ (GDExtension)

**Status: complete.** All of `src/**/*.gd` is now C++ in `native/src/**`; only the tests
(`test/`) and the tools (`tools/*.gd`) are GDScript. This file stays as the record of how GDScript
names map to the native API, and as the rules for adding classes.

The app moved from GDScript (`src/**/*.gd`) to C++ (`native/src/**`), one class at a time.
Each C++ class keeps the GDScript `class_name`, so the GDScript that is left, the tests and the
tools keep working. **The GDScript test suite is the regression oracle**: it must stay green after
every class. Only adapt tests mechanically, where the API cannot be expressed natively (listed
below). Never change what a test asserts, and never weaken or delete a test.

## Build and test

```sh
cd native && scons -j12          # debug library -> bin/libnotepad.linux.template_debug.x86_64.so
cd .. && tools/run_tests.sh      # 465 tests at the start of the port; all must pass
tools/run_tests.sh --file=text_codec
```

After deleting a `.gd` file that had a `class_name`, `tools/run_tests.sh` re-imports, which
unregisters the script class. Delete the `.gd` and its `.gd.uid` with `git rm`.

The project treats GDScript warnings as errors (for example, a type inferred from a Variant).
Edited GDScript must stay warning-free.

## Layout

- `native/src/<layer>/<file>.h|.cpp` mirrors `src/<layer>/<file>.gd`.
- Each layer registers its classes in `native/src/<layer>/register_<layer>.cpp`, in dependency
  order (a base class before the classes that extend it). `register_types.cpp` calls the layers
  in order: domain, data, config, theme, ui_core, notepad. Edit only your layer's file.
- `#include "domain/editor_font.h"` style includes, relative to `native/src`.
- Style: tabs, `p_` for parameters, the GDScript `##` doc comments become `//` comments. Keep the
  explanatory comments: they record why XP behaves as it does.
- Examples to copy: `domain/file_error.*` (enum, statics, properties), `domain/editor_font.*`
  (constructor arguments, array constants), `data/clipboard.*` (static state), `core/async.*`.

## API mapping

| GDScript                                   | C++ / what GDScript callers now write                                     |
|--------------------------------------------|----------------------------------------------------------------------------|
| `var x: T` (public)                        | member + `get_x`/`set_x` bound + `ADD_PROPERTY`. Same name, same type.     |
| `var x: Variant`                           | `PropertyInfo(Variant::NIL, ..., PROPERTY_USAGE_DEFAULT \| PROPERTY_USAGE_NIL_IS_VARIANT)` |
| `func f()` / `static func f()`             | `bind_method` / `bind_static_method`, same name and parameter names, `DEFVAL` for defaults |
| `_private` used by tests or other scripts  | bind it under the same name. Otherwise keep it unbound.                    |
| `signal s(a: T)`                           | `ADD_SIGNAL(MethodInfo("s", PropertyInfo(...)))`                           |
| `enum Kind { A, B }`                       | `enum Kind`, `BIND_ENUM_CONSTANT`, `VARIANT_ENUM_CAST`. `Class.Kind.A` and `Class.A` both work. |
| `enum { A, B }` (unnamed) / `const N := 3` | `bind_integer_constant(get_class_static(), "", "A", A)`                    |
| `const F := 4.0` (float), arrays, dicts, Colors, other non-int consts | static method in lower snake case: `XpMetrics.FRAME` -> `XpMetrics.frame()`, `EditorFont.FAMILIES` -> `EditorFont.families()` |
| `static var v` read or written outside the class | static `get_v()` / `set_v(value)`: `XpColors.dark = true` -> `XpColors.set_dark(true)`, `XpColors.dark` -> `XpColors.get_dark()`. Store the value in a function-local static or a namespace-scope variable in the .cpp. |
| `_init(a, b)` with arguments               | `Foo.new(a, b)` -> `Foo.create(a, b)` (static factory, same defaults). `Foo.new()` keeps working when every argument had a default; the C++ default constructor must then give the same state. |
| inner `class Inner` used outside the file  | a top-level native class; pick a clear unique name and update every user  |
| lambdas `func(): ...`                      | `callable_mp(this, &C::m)`, `callable_mp_static`, or `make_callable(...)` from `core/async.h` |
| `extends Control` + `_draw`, `_gui_input`, `_notification`, ... | override the godot-cpp virtual (`void _draw() override;`) |
| `@onready`, `preload("res://...")`         | do it in `_ready()` / load with `ResourceLoader`                           |

Update every GDScript caller in `src/`, `test/` and `tools/` when a name has to change (search
the whole repo with `grep -rn`). Mention each such change in your report.

## Methods that GDScript code overrides (test fakes, subclasses still in GDScript)

GDScript cannot override a non-virtual native method, and C++ would not call the override. The
service interfaces (`DocumentRepository`, `SettingsRepository`, `FileSystemService`,
`PrintingService`, `WindowService`) are overridden by the fakes in `test/support/`. For each
overridable method `read(...)`:

- declare `GDVIRTUAL2R(Variant, _read, String, int)` (the `R` variants return; use `Variant` as the
  return type of any method a fake might implement as a coroutine, so its suspended state can come
  back) and `GDVIRTUAL_BIND(_read, "path", "encoding")` in `_bind_methods`;
- the bound, public `read(...)` calls `GDVIRTUAL_CALL(_read, ...)` when it is overridden, and the
  native implementation otherwise (C++ subclasses override a plain C++ `virtual`);
- rename the fake's `func read(...)` to `func _read(...)`. Its callers keep calling `read(...)`.

## Coroutines (`await`)

Use `native/src/core/async.h`, tested by `test/core/test_async.gd`. It keeps GDScript's timing:
a coroutine runs synchronously until its first real suspension, a signal resumes its waiters
inside `emit`, and a coroutine of a freed object is dropped.

- A GDScript function that contains `await` becomes `Task<Variant>` (or `Task<void>`, `Task<bool>`).
- `await some_signal` -> `co_await await_signal(Signal(obj, "name"))`.
- `await x.method()` where the method may be GDScript (a fake) or may return a Signal ->
  `co_await await_value(x->call("method", ...))` or `co_await await_value(x->method(...))`.
  It waits for a suspended GDScript coroutine or a Signal, and returns anything else at once.
- `await native_task()` -> `co_await native_task()`.
- Bind a coroutine method through a wrapper that returns `to_variant(task)`: the value when it
  finished, a Signal to `await` otherwise. So `await vm.save()` in GDScript still works.
- `await get_tree().process_frame` / `create_timer(t).timeout` -> `await_signal` on those.

## Done means

- No `.gd` left for the classes you ported; their C++ is registered.
- `cd native && scons -j12` builds with no errors or new warnings.
- `tools/run_tests.sh` reports `0 failed`, and the passed count is not lower than before. No new
  `ERROR:`, leak or orphan lines in its output compared with before your change.
- `tools/bench_large.gd` and `tools/shoot.gd` still parse (run
  `godot --headless --path . --check-only -s tools/bench_large.gd` if unsure).
