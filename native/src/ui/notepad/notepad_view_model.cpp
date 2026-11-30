#include "ui/notepad/notepad_view_model.h"

#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/classes/scene_tree.hpp>
#include <godot_cpp/classes/scene_tree_timer.hpp>
#include <godot_cpp/classes/time.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/core/math.hpp>

#include "data/clipboard.h"
#include "data/text_codec.h"
#include "domain/file_error.h"
#include "domain/match_range.h"
#include "domain/replace_all_result.h"
#include "domain/result.h"
#include "domain/text_metrics.h"
#include "domain/text_search.h"
#include "domain/time_date.h"
#include "ui/theme/xp_colors.h"
#include "ui/theme/xp_theme.h"

namespace godot {

namespace {

TypedArray<int> choices(std::initializer_list<int> p_items) {
	TypedArray<int> list;
	for (int entry : p_items) {
		list.push_back(entry);
	}
	return list;
}

// GDScript's `match answer: DialogRequests.MessageChoice.YES:`, which matches an int only.
bool is_choice(const Variant &p_answer, int p_choice) {
	return p_answer.get_type() == Variant::INT && (int64_t)p_answer == p_choice;
}

} // namespace

// ---- NotepadModalTurn ----

void NotepadModalTurn::finish() {
	if (_finished) {
		return;
	}
	_finished = true;
	emit_signal("turn");
}

Task<void> NotepadModalTurn::wait() {
	if (!_finished) {
		co_await await_signal(Signal(this, "turn"));
	}
}

void NotepadModalTurn::_bind_methods() {
	ClassDB::bind_method(D_METHOD("finish"), &NotepadModalTurn::finish);
	ADD_SIGNAL(MethodInfo("turn"));
}

// ---- NotepadViewModel ----

NotepadViewModel::NotepadViewModel() {
	clock = Callable(Time::get_singleton(), "get_datetime_dict_from_system");
	_last_search = SearchOptions::create();
}

Ref<NotepadViewModel> NotepadViewModel::create(const Ref<AppDependencies> &p_dependencies,
		const Ref<NotepadSettings> &p_initial_settings, const Callable &p_clock_override) {
	Ref<NotepadViewModel> vm;
	vm.instantiate();
	vm->documents = p_dependencies->documents;
	vm->settings_repository = p_dependencies->settings;
	vm->file_system = p_dependencies->file_system;
	vm->printing = p_dependencies->printing;
	vm->window = p_dependencies->window;
	if (p_clock_override.is_valid()) {
		vm->clock = p_clock_override;
	}
	vm->_settings = p_initial_settings;
	XpColors::set_dark(p_initial_settings->dark_mode);
	XpTheme::refresh();
	XpTextEdit *text = memnew(XpTextEdit);
	vm->set_text(text);
	text->configure(vm->_settings->font, vm->_settings->word_wrap);
	// The control reports an edit one step after it, so what is asked of the view model is
	// answered from the control's edit count, which is exact at once.
	// These connections hold the view model, as the GDScript lambdas did: it lives as long as
	// its text control does.
	Ref<NotepadViewModel> keep = vm;
	text->connect("text_changed", make_callable0([keep]() {
		keep->_emit_changed();
		return Variant();
	}));
	text->connect("caret_changed", make_callable0([keep]() {
		keep->_emit_changed();
		return Variant();
	}));
	return vm;
}

void NotepadViewModel::_emit_changed() {
	emit_signal("changed");
}

// ---- What the view shows ----

String NotepadViewModel::file_name() const {
	return _path.is_empty() ? String("Untitled") : _path.get_file();
}

String NotepadViewModel::window_title() const {
	return vformat("%s - Notepad", file_name());
}

bool NotepadViewModel::is_modified() {
	if (!_modified && get_text()->document_version() != _clean_version) {
		_modified = true;
	}
	return _modified;
}

bool NotepadViewModel::word_wrap() const {
	return _settings->word_wrap;
}

bool NotepadViewModel::status_bar_checked() const {
	return _settings->status_bar_visible;
}

bool NotepadViewModel::status_bar_visible() const {
	return _settings->status_bar_visible && !_settings->word_wrap;
}

Ref<EditorFont> NotepadViewModel::font() const {
	return _settings->font;
}

Ref<PageSetup> NotepadViewModel::page_setup() const {
	return _settings->page_setup;
}

bool NotepadViewModel::dark_mode() const {
	return _settings->dark_mode;
}

Variant NotepadViewModel::modal() const {
	return _modal.is_valid() ? Variant(_modal) : Variant();
}

Variant NotepadViewModel::find_state() const {
	return _find.is_valid() ? Variant(_find) : Variant();
}

bool NotepadViewModel::has_selection() const {
	return get_text()->has_document_selection();
}

bool NotepadViewModel::has_text() const {
	return get_text()->has_text();
}

bool NotepadViewModel::can_undo() const {
	return get_text()->can_undo_edit();
}

Vector2i NotepadViewModel::caret_position() const {
	XpTextEdit *text = get_text();
	return Vector2i(text->caret_document_line() + 1, TextMetrics::utf16_length(text->caret_prefix()) + 1);
}

String NotepadViewModel::status_text() const {
	const Vector2i position = caret_position();
	return vformat("Ln %d, Col %d", position.x, position.y);
}

// ---- Document lifecycle ----

Task<void> NotepadViewModel::new_document() {
	if (!co_await _confirm_discard_changes()) {
		co_return;
	}
	_set_document("", "", FileEncoding::ANSI);
}

Task<void> NotepadViewModel::open_document() {
	const int64_t asked_version = get_text()->document_version();
	if (!co_await _confirm_discard_changes()) {
		co_return;
	}
	// The user has just agreed to lose these edits, so the load does not ask again. Text
	// typed since the question was asked, such as while the Yes answer was still saving, is
	// different text and was never agreed to, so it is left to ask.
	const bool agreed = get_text()->document_version() == asked_version;
	Task<Variant> asking = _show_modal(FileRequest::create(DialogRequests::OPEN, _start_directory(), _encoding));
	const Ref<FileChoice> choice = co_await asking;
	if (choice.is_null()) {
		co_return;
	}
	co_await _open_path(choice->path, agreed ? asked_version : -1, choice->open_as);
}

Task<bool> NotepadViewModel::save() {
	if (_path.is_empty()) {
		co_return co_await save_as();
	}
	co_return co_await _write_to(_path, _encoding);
}

Task<bool> NotepadViewModel::save_as() {
	Task<Variant> asking = _show_modal(FileRequest::create(DialogRequests::SAVE, _start_directory(), _encoding,
			!_path.is_empty() ? file_name() : String()));
	const Ref<FileChoice> choice = co_await asking;
	if (choice.is_null()) {
		co_return false;
	}
	if (choice->path != _path && file_system->file_exists(choice->path)) {
		const Variant answer = co_await _message(
				"Notepad",
				vformat("%s already exists.\n\nDo you want to replace it?", choice->path.get_file()),
				DialogRequests::ICON_WARNING,
				choices({ DialogRequests::YES, DialogRequests::NO }));
		if (answer != Variant(DialogRequests::YES)) {
			co_return false;
		}
	}
	co_return co_await _write_to(choice->path, choice->encoding);
}

Task<void> NotepadViewModel::edit_page_setup() {
	Task<Variant> asking = _show_modal(PageSetupRequest::create(_settings->page_setup));
	const Variant result = co_await asking;
	if (result.get_type() == Variant::NIL) {
		co_return;
	}
	Dictionary changes;
	changes["page_setup"] = result;
	_settings = _settings->copy_with(changes);
	_persist_settings();
	emit_signal("changed");
}

Task<void> NotepadViewModel::print_document() {
	const Ref<Result> result = co_await await_value(
			printing->print_document(get_text()->document_text(), file_name(), _settings->page_setup));
	if (!result->ok) {
		co_await _message(
				"Notepad", "Notepad cannot print the document.",
				DialogRequests::ICON_ERROR, choices({ DialogRequests::OK }));
	}
}

Task<void> NotepadViewModel::request_exit() {
	if (_exiting) {
		co_return;
	}
	if (!co_await _confirm_discard_changes()) {
		co_return;
	}
	_exiting = true;
	_resize_serial += 1;
	Dictionary updates;
	Vector2 normal = window->is_maximized() ? _normal_bounds : window->current_size();
	if (window->is_maximized() && !_has_normal_bounds) {
		normal = Vector2();
	}
	if (normal != Vector2()) {
		updates["window_width"] = normal.x;
		updates["window_height"] = normal.y;
	}
	if (window->has_position()) {
		const Vector2i pos = window->is_maximized() ? _normal_position : window->current_position();
		if (!window->is_maximized() || _has_normal_position) {
			updates["window_x"] = double(pos.x);
			updates["window_y"] = double(pos.y);
		}
	}
	if (!updates.is_empty()) {
		_settings = _settings->copy_with(updates);
	}
	_save_settings();
	window->set_prevent_close(false);
	window->close_window();
}

// ---- Editing ----

void NotepadViewModel::undo() {
	if (can_undo()) {
		get_text()->undo_edit();
	}
}

void NotepadViewModel::cut() {
	get_text()->cut_selection();
}

void NotepadViewModel::copy() {
	get_text()->copy_selection();
}

void NotepadViewModel::paste() {
	get_text()->paste_clipboard();
}

void NotepadViewModel::delete_selection() {
	if (has_selection()) {
		get_text()->replace_selection("");
	}
}

void NotepadViewModel::select_all() {
	get_text()->select_all_document();
}

void NotepadViewModel::insert_time_date() {
	insert_text(TimeDate::format_time_date(clock.call()));
}

void NotepadViewModel::insert_text(const String &p_value) {
	get_text()->replace_selection(p_value);
}

void NotepadViewModel::refresh_clipboard() {
	const bool available = Clipboard::has_text();
	if (available == _clipboard_has_text) {
		return;
	}
	_clipboard_has_text = available;
	emit_signal("changed");
}

// ---- Find, Replace and Go To ----

void NotepadViewModel::show_find(bool p_replace) {
	if (has_selection()) {
		const String selected = get_text()->selected_document_text();
		if (!selected.contains("\n")) {
			Dictionary changes;
			changes["query"] = selected;
			_last_search = _last_search->copy_with(changes);
		}
	}
	_find = FindState::create(p_replace);
	emit_signal("find_requested");
	emit_signal("changed");
}

void NotepadViewModel::close_find() {
	if (_find.is_null()) {
		return;
	}
	_find = Ref<FindState>();
	emit_signal("changed");
}

void NotepadViewModel::focus_find() {
	emit_signal("find_focus_requested");
}

bool NotepadViewModel::find_next(const Ref<SearchOptions> &p_options) {
	_last_search = p_options;
	XpTextEdit *text = get_text();
	const String full = text->document_text();
	const Vector2i selection = text->selection_offsets(full);
	const int64_t from = p_options->forward ? selection.y : selection.x;
	const Ref<MatchRange> found = TextSearch::find(full, p_options, from);
	if (found.is_null()) {
		_say_cannot_find(p_options->query);
		return false;
	}
	_select(full, found->start, found->end);
	emit_signal("changed");
	return true;
}

void NotepadViewModel::repeat_find() {
	find_next(_last_search);
}

bool NotepadViewModel::replace_current(const Ref<SearchOptions> &p_options, const String &p_replacement) {
	_last_search = p_options;
	if (has_selection()) {
		const String selected = get_text()->selected_document_text();
		Dictionary changes;
		changes["forward"] = true;
		const Ref<MatchRange> exact = TextSearch::find(selected, p_options->copy_with(changes), 0);
		if (exact.is_valid() && exact->start == 0 && exact->end == selected.length()) {
			get_text()->replace_selection(p_replacement);
		}
	}
	return find_next(p_options);
}

bool NotepadViewModel::replace_all_matches(const Ref<SearchOptions> &p_options, const String &p_replacement) {
	_last_search = p_options;
	const Ref<ReplaceAllResult> result = TextSearch::replace_all(get_text()->document_text(), p_options, p_replacement);
	if (result->count == 0) {
		_say_cannot_find(p_options->query);
		return false;
	}
	get_text()->replace_document(result->text);
	return true;
}

Task<void> NotepadViewModel::show_go_to() {
	Task<Variant> asking = _show_modal(GoToRequest::create(caret_position().x));
	const Variant result = co_await asking;
	if (result.get_type() != Variant::NIL) {
		go_to_line(result);
	}
}

void NotepadViewModel::go_to_line(int64_t p_line) {
	get_text()->go_to_document_line(p_line);
}

void NotepadViewModel::_say_cannot_find(const String &p_query) {
	// The message is not waited for: the search that found nothing is over.
	_message(
			"Notepad", vformat("Cannot find \"%s\"", p_query),
			DialogRequests::ICON_INFORMATION, choices({ DialogRequests::OK }));
}

// ---- Format and View ----

void NotepadViewModel::toggle_word_wrap() {
	Dictionary changes;
	changes["word_wrap"] = !_settings->word_wrap;
	_settings = _settings->copy_with(changes);
	get_text()->configure(_settings->font, _settings->word_wrap);
	_persist_settings();
	emit_signal("changed");
}

void NotepadViewModel::toggle_status_bar() {
	if (_settings->word_wrap) {
		return;
	}
	Dictionary changes;
	changes["status_bar_visible"] = !_settings->status_bar_visible;
	_settings = _settings->copy_with(changes);
	_persist_settings();
	emit_signal("changed");
}

Task<void> NotepadViewModel::show_font() {
	Task<Variant> asking = _show_modal(FontRequest::create(_settings->font));
	const Variant result = co_await asking;
	if (result.get_type() == Variant::NIL) {
		co_return;
	}
	Dictionary changes;
	changes["font"] = result;
	_settings = _settings->copy_with(changes);
	get_text()->configure(_settings->font, _settings->word_wrap);
	_persist_settings();
	emit_signal("changed");
}

// ---- Help ----

Task<void> NotepadViewModel::show_about() {
	Task<Variant> asking = _show_modal(Ref<AboutRequest>(memnew(AboutRequest)));
	co_await asking;
}

Task<void> NotepadViewModel::show_help() {
	Task<Variant> asking = _show_modal(Ref<HelpRequest>(memnew(HelpRequest)));
	co_await asking;
}

void NotepadViewModel::toggle_dark_mode() {
	Dictionary changes;
	changes["dark_mode"] = !_settings->dark_mode;
	_settings = _settings->copy_with(changes);
	XpColors::set_dark(_settings->dark_mode);
	XpTheme::refresh();
	get_text()->xp_theme_changed();
	_persist_settings();
	emit_signal("changed");
}

// ---- Menus and keyboard cues ----

void NotepadViewModel::open_menu_at(int p_index, bool p_by_click) {
	_open_menu = p_index;
	_menu_opened_by_click = p_index != NO_MENU && p_by_click;
	emit_signal("changed");
}

void NotepadViewModel::close_menu() {
	if (_open_menu == NO_MENU) {
		return;
	}
	_open_menu = NO_MENU;
	_menu_opened_by_click = false;
	emit_signal("changed");
}

void NotepadViewModel::set_menu_cue(bool p_visible) {
	if (_menu_cue == p_visible) {
		return;
	}
	_menu_cue = p_visible;
	emit_signal("changed");
}

// ---- Window ----

void NotepadViewModel::start_dragging() {
	window->start_dragging();
}

void NotepadViewModel::start_resizing(int64_t p_direction) {
	window->start_resizing(p_direction);
}

void NotepadViewModel::minimize() {
	window->minimize();
}

void NotepadViewModel::toggle_maximize() {
	window->toggle_maximize();
}

Task<void> NotepadViewModel::start(String p_initial_path, int64_t p_initial_encoding, bool p_print_and_exit) {
	const Callable close_requested = callable_mp(this, &NotepadViewModel::on_close_requested);
	if (!window->is_connected("close_requested", close_requested)) {
		window->connect("close_requested", close_requested);
		window->connect("active_changed", callable_mp(this, &NotepadViewModel::on_active_changed));
		window->connect("maximized_changed", callable_mp(this, &NotepadViewModel::on_maximized_changed));
		window->connect("resized", callable_mp(this, &NotepadViewModel::_bound_on_resized));
		window->connect("files_dropped", callable_mp(this, &NotepadViewModel::_bound_on_files_dropped));
	}
	window->set_prevent_close(true);
	window->set_title(window_title());
	refresh_clipboard();
	if (!p_initial_path.is_empty()) {
		co_await _open_path(p_initial_path, -1, p_initial_encoding);
		if (p_print_and_exit && !_path.is_empty()) {
			co_await print_document();
			window->set_prevent_close(false);
			window->close_window();
		}
	}
}

Task<void> NotepadViewModel::on_files_dropped(PackedStringArray p_files) {
	if (p_files.is_empty() || _modal.is_valid()) {
		co_return;
	}
	close_menu();
	const int64_t asked_version = get_text()->document_version();
	if (!co_await _confirm_discard_changes()) {
		co_return;
	}
	const bool agreed = get_text()->document_version() == asked_version;
	co_await _open_path(p_files[0], agreed ? asked_version : -1);
}

void NotepadViewModel::on_close_requested() {
	// The window cannot close while a dialog is open. Otherwise the close would replace that
	// dialog and leave its answer unread.
	if (_modal.is_valid()) {
		return;
	}
	request_exit();
}

void NotepadViewModel::on_active_changed(bool p_active) {
	if (_active == p_active) {
		return;
	}
	_active = p_active;
	if (!p_active) {
		_open_menu = NO_MENU;
	}
	emit_signal("changed");
}

void NotepadViewModel::on_maximized_changed(bool p_maximized) {
	if (_maximized == p_maximized) {
		return;
	}
	_maximized = p_maximized;
	emit_signal("changed");
}

Task<void> NotepadViewModel::on_resized() {
	_resize_serial += 1;
	const int64_t serial = _resize_serial;
	SceneTree *tree = Object::cast_to<SceneTree>(Engine::get_singleton()->get_main_loop());
	co_await await_signal(Signal(tree->create_timer(0.15).ptr(), "timeout"));
	if (serial != _resize_serial || _disposed) {
		co_return;
	}
	_settle_size();
}

// Runs after a resize. Linux window managers can let an edge drag go below the minimum
// size, so the app holds the minimum itself. It also remembers the size the window has when
// it is not maximized.
void NotepadViewModel::_settle_size() {
	const Vector2 size = window->current_size();
	if (size.x < NotepadSettings::minimum_window_width() || size.y < NotepadSettings::minimum_window_height()) {
		window->set_size(
				Math::max((double)size.x, NotepadSettings::minimum_window_width()),
				Math::max((double)size.y, NotepadSettings::minimum_window_height()));
		return;
	}
	if (window->is_maximized()) {
		return;
	}
	_normal_bounds = size;
	_has_normal_bounds = true;
	if (window->has_position()) {
		_normal_position = window->current_position();
		_has_normal_position = true;
	}
}

void NotepadViewModel::dispose() {
	_disposed = true;
	_resize_serial += 1;
	// Indexed over the live list, as GDScript's for loop is: a waiter that finishes takes the
	// next one off the front of the list.
	for (int64_t index = 0; index < _modal_waiters.size(); index++) {
		const Ref<NotepadModalTurn> waiter = _modal_waiters[index];
		waiter->finish();
	}
	_modal_waiters.clear();
	XpTextEdit *text = get_text();
	_text_id = ObjectID();
	if (text != nullptr) {
		if (text->is_inside_tree()) {
			text->queue_free();
		} else {
			memdelete(text);
		}
	}
}

// ---- Internals ----

void NotepadViewModel::_set_document(const String &p_content, const String &p_new_path, int64_t p_new_encoding) {
	_document_request += 1;
	_path = p_new_path;
	_encoding = p_new_encoding;
	XpTextEdit *text = get_text();
	text->load_document(p_content);
	_clean_version = text->document_version();
	_modified = false;
	_sync_title();
	emit_signal("changed");
}

void NotepadViewModel::_select(const String &p_full, int64_t p_start, int64_t p_end) {
	get_text()->select_offsets(p_full, p_start, p_end);
}

// Reads p_file_path and shows it, as p_as_encoding when the Open dialog was told to, and by
// detecting it otherwise. p_discard_agreed_at is the edit count the user has already agreed
// to lose, from the save prompt shown before the file dialog, or -1. While the text is still
// at that count, the replacement needs no second prompt.
Task<void> NotepadViewModel::_open_path(String p_file_path, int64_t p_discard_agreed_at, int64_t p_as_encoding) {
	_document_request += 1;
	const int64_t request = _document_request;
	const Ref<Result> result = co_await await_value(documents->read(p_file_path, p_as_encoding));
	// A newer New, Open or start-up file has taken over, so this result is no longer wanted.
	if (request != _document_request || _disposed) {
		co_return;
	}
	if (result->ok) {
		// Text typed while the file was read is not in the file. Ask before it is replaced.
		const bool agreed = p_discard_agreed_at >= 0 && get_text()->document_version() == p_discard_agreed_at;
		const StillWanted wanted = [this, request]() { return request == _document_request; };
		if (!agreed) {
			if (!co_await _confirm_discard_changes(wanted)) {
				co_return;
			}
		}
		const Ref<TextFile> file = result->value;
		if (file->text.length() > large_document_characters) {
			if (!co_await _confirm_large_document(p_file_path.get_file(), file, wanted)) {
				co_return;
			}
		}
		// A question may have waited behind another dialog, and the user may have opened
		// something else meanwhile.
		if (!wanted()) {
			co_return;
		}
		Dictionary changes;
		changes["last_directory"] = p_file_path.get_base_dir();
		_settings = _settings->copy_with(changes);
		_persist_settings();
		_set_document(file->text, p_file_path, file->encoding);
		// In Windows XP Notepad, a file starting with ".LOG" on the first line automatically
		// appends a newline and the current time and date when opened.
		if (file->text.begins_with(".LOG")) {
			get_text()->move_caret_to_end();
			insert_text("\n" + TimeDate::format_time_date(clock.call()) + "\n");
		}
	} else {
		const String name = p_file_path.get_file();
		const String reason = FileError::describe(result->error);
		// A missing file has its own XP wording. Any other reason is told as it is.
		const FileError *error = Object::cast_to<FileError>(result->error);
		const bool missing = (error != nullptr && error->kind == FileError::NOT_FOUND) ||
				(reason.is_empty() && !file_system->file_exists(p_file_path));
		const String message = missing
				? vformat("Cannot find \"%s\". Make sure the path and file name are correct.", name)
				: vformat("Cannot open \"%s\".%s", name, reason.is_empty() ? String() : "\n\n" + reason);
		co_await _message(
				"Notepad", message, DialogRequests::ICON_ERROR, choices({ DialogRequests::OK }),
				[this, request]() { return request == _document_request; });
	}
}

Task<bool> NotepadViewModel::_write_to(String p_file_path, int64_t p_new_encoding) {
	// XP warns before ANSI silently replaces characters Windows-1252 cannot hold.
	if (p_new_encoding == FileEncoding::ANSI && !TextCodec::can_encode_ansi(get_text()->document_text())) {
		const Variant answer = co_await _message(
				"Notepad",
				vformat("%s\nThis file contains Unicode characters which will be lost if\n", p_file_path.get_file()) +
						"you save this file in the ANSI encoding.\n" +
						"To keep these characters, click Cancel, and then select\n" +
						"one of the Unicode options in the Encoding drop down list.\n" +
						"Continue?",
				DialogRequests::ICON_WARNING,
				choices({ DialogRequests::OK, DialogRequests::CANCEL }));
		if (answer != Variant(DialogRequests::OK)) {
			co_return false;
		}
	}
	if (_saving) {
		co_return false;
	}
	_saving = true;
	const int64_t saved_version = get_text()->document_version();
	const Ref<Result> result = co_await await_value(
			documents->write(p_file_path, get_text()->document_text(), p_new_encoding));
	_saving = false;
	if (!result->ok) {
		const String reason = FileError::describe(result->error);
		co_await _message(
				"Notepad",
				vformat("Cannot save \"%s\" in \"%s\".%s",
						p_file_path.get_file(), p_file_path.get_base_dir(),
						reason.is_empty() ? String() : "\n\n" + reason),
				DialogRequests::ICON_ERROR, choices({ DialogRequests::OK }));
		co_return false;
	}
	_path = p_file_path;
	_encoding = p_new_encoding;
	// Typing during the save is not in the file, so the document stays modified.
	_clean_version = saved_version;
	_modified = get_text()->document_version() != saved_version;
	Dictionary changes;
	changes["last_directory"] = p_file_path.get_base_dir();
	_settings = _settings->copy_with(changes);
	_persist_settings();
	_sync_title();
	emit_signal("changed");
	co_return true;
}

// Warns that a large file takes a while to open and uses a lot of memory, and asks whether
// to open it anyway.
Task<bool> NotepadViewModel::_confirm_large_document(String p_name, Ref<TextFile> p_file, StillWanted p_still_wanted) {
	const String millions = vformat("%.1f", double(p_file->text.length()) / 1000000.0);
	const Variant answer = co_await _message(
			"Notepad",
			vformat("The file \"%s\" is large (%s million characters).\n\n", p_name, millions) +
					"It takes a while to open a file this size, and it uses a lot of memory.\n\n" +
					"Do you want to open it anyway?",
			DialogRequests::ICON_WARNING,
			choices({ DialogRequests::YES, DialogRequests::NO }), p_still_wanted);
	co_return answer == Variant(DialogRequests::YES);
}

// Asks whether to save changes before the text is replaced or the window closes. Returns
// true when the caller may go ahead.
Task<bool> NotepadViewModel::_confirm_discard_changes(StillWanted p_still_wanted) {
	if (!is_modified()) {
		co_return true;
	}
	const Variant answer = co_await _message(
			"Notepad",
			vformat("The text in the %s file has changed.\n\nDo you want to save the changes?", file_name()),
			DialogRequests::ICON_WARNING,
			choices({ DialogRequests::YES, DialogRequests::NO, DialogRequests::CANCEL }),
			p_still_wanted);
	if (is_choice(answer, DialogRequests::YES)) {
		co_return co_await save();
	}
	if (is_choice(answer, DialogRequests::NO)) {
		co_return true;
	}
	co_return false;
}

Task<Variant> NotepadViewModel::_message(String p_title, String p_message, int p_icon, TypedArray<int> p_choices,
		StillWanted p_still_wanted) {
	Task<Variant> asking = _show_modal(MessageRequest::create(p_title, p_message, p_icon, p_choices), p_still_wanted);
	co_return co_await asking;
}

// A coroutine's frame here outlives the view model until whatever it waits for lets it go,
// while GDScript released a coroutine's locals as soon as its object was freed. So no frame
// holds a request or a turn while it waits on that same object: the two would keep each
// other alive. The view model holds them (in _modal and _modal_waiters) instead, and when it
// is freed they go, and the frames waiting on them with them. The requests are built inside
// the call for the same reason, rather than kept in a local or a temporary of the await.
//
// Shows one modal dialog and waits for its answer. Only one is shown at a time. A dialog
// asked for while another is open waits for its turn, as a message that is ready while About
// is open, instead of being refused. p_still_wanted is asked once its turn has come: when it
// says no, because the request has been replaced meanwhile, the dialog is not shown and the
// answer is null, which counts as a cancel.
Task<Variant> NotepadViewModel::_show_modal(Ref<DialogRequest> p_request, StillWanted p_still_wanted) {
	if (_modal_busy) {
		Task<void> turn = _join_modal_line();
		co_await turn;
		if (_disposed || (p_still_wanted && !p_still_wanted())) {
			_end_modal_turn();
			co_return Variant();
		}
	}
	_modal_busy = true;
	_modal = p_request;
	emit_signal("changed");
	Task<Variant> answering = p_request->result();
	p_request.unref();
	const Variant answer = co_await answering;
	_end_modal_turn();
	co_return answer;
}

Task<void> NotepadViewModel::_join_modal_line() {
	Ref<NotepadModalTurn> turn;
	turn.instantiate();
	_modal_waiters.append(turn);
	return turn->wait();
}

// Gives the screen to the next dialog in line, or clears it.
void NotepadViewModel::_end_modal_turn() {
	if (!_modal_waiters.is_empty()) {
		const Ref<NotepadModalTurn> next = _modal_waiters.pop_front();
		next->finish();
		return;
	}
	const bool shown = _modal.is_valid();
	_modal = Ref<DialogRequest>();
	_modal_busy = false;
	if (shown && !_disposed) {
		emit_signal("changed");
	}
}

// The folder the file dialogs start in. The dialog itself moves up to the nearest folder
// that exists, if the last one has been deleted or moved since.
String NotepadViewModel::_start_directory() const {
	if (!_settings->last_directory.is_empty()) {
		return _settings->last_directory;
	}
	return file_system->home_directory();
}

void NotepadViewModel::_sync_title() {
	window->set_title(window_title());
}

void NotepadViewModel::_persist_settings() {
	_save_settings();
}

void NotepadViewModel::_save_settings() {
	// Settings are a convenience. A failed save must not block editing or closing.
	settings_repository->save_settings(_settings);
}

void NotepadViewModel::_bind_methods() {
	const StringName c = get_class_static();
	ClassDB::bind_integer_constant(c, "", "NO_MENU", NO_MENU);
	ClassDB::bind_integer_constant(c, "", "SYSTEM_MENU", SYSTEM_MENU);
	ClassDB::bind_integer_constant(c, "", "CONTEXT_MENU", CONTEXT_MENU);
	ClassDB::bind_integer_constant(c, "", "DEFAULT_LARGE_DOCUMENT_CHARACTERS", DEFAULT_LARGE_DOCUMENT_CHARACTERS);

	ClassDB::bind_static_method(c, D_METHOD("create", "dependencies", "initial_settings", "clock_override"),
			&NotepadViewModel::create, DEFVAL(Callable()));

	ClassDB::bind_method(D_METHOD("get_documents"), &NotepadViewModel::get_documents);
	ClassDB::bind_method(D_METHOD("set_documents", "value"), &NotepadViewModel::set_documents);
	ClassDB::bind_method(D_METHOD("get_settings_repository"), &NotepadViewModel::get_settings_repository);
	ClassDB::bind_method(D_METHOD("set_settings_repository", "value"), &NotepadViewModel::set_settings_repository);
	ClassDB::bind_method(D_METHOD("get_file_system"), &NotepadViewModel::get_file_system);
	ClassDB::bind_method(D_METHOD("set_file_system", "value"), &NotepadViewModel::set_file_system);
	ClassDB::bind_method(D_METHOD("get_printing"), &NotepadViewModel::get_printing);
	ClassDB::bind_method(D_METHOD("set_printing", "value"), &NotepadViewModel::set_printing);
	ClassDB::bind_method(D_METHOD("get_window"), &NotepadViewModel::get_window);
	ClassDB::bind_method(D_METHOD("set_window", "value"), &NotepadViewModel::set_window);
	ClassDB::bind_method(D_METHOD("get_clock"), &NotepadViewModel::get_clock);
	ClassDB::bind_method(D_METHOD("set_clock", "value"), &NotepadViewModel::set_clock);
	ClassDB::bind_method(D_METHOD("get_large_document_characters"), &NotepadViewModel::get_large_document_characters);
	ClassDB::bind_method(D_METHOD("set_large_document_characters", "value"), &NotepadViewModel::set_large_document_characters);
	ClassDB::bind_method(D_METHOD("get_text"), &NotepadViewModel::get_text);
	ClassDB::bind_method(D_METHOD("set_text", "value"), &NotepadViewModel::set_text);
	ADD_PROPERTY(PropertyInfo(Variant::OBJECT, "documents", PROPERTY_HINT_RESOURCE_TYPE, "DocumentRepository"), "set_documents", "get_documents");
	ADD_PROPERTY(PropertyInfo(Variant::OBJECT, "settings_repository", PROPERTY_HINT_RESOURCE_TYPE, "SettingsRepository"), "set_settings_repository", "get_settings_repository");
	ADD_PROPERTY(PropertyInfo(Variant::OBJECT, "file_system", PROPERTY_HINT_RESOURCE_TYPE, "FileSystemService"), "set_file_system", "get_file_system");
	ADD_PROPERTY(PropertyInfo(Variant::OBJECT, "printing", PROPERTY_HINT_RESOURCE_TYPE, "PrintingService"), "set_printing", "get_printing");
	ADD_PROPERTY(PropertyInfo(Variant::OBJECT, "window", PROPERTY_HINT_RESOURCE_TYPE, "WindowService"), "set_window", "get_window");
	ADD_PROPERTY(PropertyInfo(Variant::CALLABLE, "clock"), "set_clock", "get_clock");
	ADD_PROPERTY(PropertyInfo(Variant::INT, "large_document_characters"), "set_large_document_characters", "get_large_document_characters");
	ADD_PROPERTY(PropertyInfo(Variant::OBJECT, "text", PROPERTY_HINT_NODE_TYPE, "XpTextEdit"), "set_text", "get_text");

	// What the view shows
	ClassDB::bind_method(D_METHOD("file_name"), &NotepadViewModel::file_name);
	ClassDB::bind_method(D_METHOD("window_title"), &NotepadViewModel::window_title);
	ClassDB::bind_method(D_METHOD("is_modified"), &NotepadViewModel::is_modified);
	ClassDB::bind_method(D_METHOD("word_wrap"), &NotepadViewModel::word_wrap);
	ClassDB::bind_method(D_METHOD("status_bar_checked"), &NotepadViewModel::status_bar_checked);
	ClassDB::bind_method(D_METHOD("status_bar_visible"), &NotepadViewModel::status_bar_visible);
	ClassDB::bind_method(D_METHOD("font"), &NotepadViewModel::font);
	ClassDB::bind_method(D_METHOD("page_setup"), &NotepadViewModel::page_setup);
	ClassDB::bind_method(D_METHOD("dark_mode"), &NotepadViewModel::dark_mode);
	ClassDB::bind_method(D_METHOD("settings"), &NotepadViewModel::settings);
	ClassDB::bind_method(D_METHOD("open_menu"), &NotepadViewModel::open_menu);
	ClassDB::bind_method(D_METHOD("menu_opened_by_click"), &NotepadViewModel::menu_opened_by_click);
	ClassDB::bind_method(D_METHOD("menu_cue"), &NotepadViewModel::menu_cue);
	ClassDB::bind_method(D_METHOD("clipboard_has_text"), &NotepadViewModel::clipboard_has_text);
	ClassDB::bind_method(D_METHOD("modal"), &NotepadViewModel::modal);
	ClassDB::bind_method(D_METHOD("find_state"), &NotepadViewModel::find_state);
	ClassDB::bind_method(D_METHOD("last_search"), &NotepadViewModel::last_search);
	ClassDB::bind_method(D_METHOD("is_active"), &NotepadViewModel::is_active);
	ClassDB::bind_method(D_METHOD("is_maximized"), &NotepadViewModel::is_maximized);
	ClassDB::bind_method(D_METHOD("path"), &NotepadViewModel::path);
	ClassDB::bind_method(D_METHOD("encoding"), &NotepadViewModel::encoding);
	ClassDB::bind_method(D_METHOD("has_selection"), &NotepadViewModel::has_selection);
	ClassDB::bind_method(D_METHOD("has_text"), &NotepadViewModel::has_text);
	ClassDB::bind_method(D_METHOD("can_undo"), &NotepadViewModel::can_undo);
	ClassDB::bind_method(D_METHOD("caret_position"), &NotepadViewModel::caret_position);
	ClassDB::bind_method(D_METHOD("status_text"), &NotepadViewModel::status_text);

	// Document lifecycle
	ClassDB::bind_method(D_METHOD("new_document"), &NotepadViewModel::_bound_new_document);
	ClassDB::bind_method(D_METHOD("open_document"), &NotepadViewModel::_bound_open_document);
	ClassDB::bind_method(D_METHOD("save"), &NotepadViewModel::_bound_save);
	ClassDB::bind_method(D_METHOD("save_as"), &NotepadViewModel::_bound_save_as);
	ClassDB::bind_method(D_METHOD("edit_page_setup"), &NotepadViewModel::_bound_edit_page_setup);
	ClassDB::bind_method(D_METHOD("print_document"), &NotepadViewModel::_bound_print_document);
	ClassDB::bind_method(D_METHOD("request_exit"), &NotepadViewModel::_bound_request_exit);

	// Editing
	ClassDB::bind_method(D_METHOD("undo"), &NotepadViewModel::undo);
	ClassDB::bind_method(D_METHOD("cut"), &NotepadViewModel::cut);
	ClassDB::bind_method(D_METHOD("copy"), &NotepadViewModel::copy);
	ClassDB::bind_method(D_METHOD("paste"), &NotepadViewModel::paste);
	ClassDB::bind_method(D_METHOD("delete_selection"), &NotepadViewModel::delete_selection);
	ClassDB::bind_method(D_METHOD("select_all"), &NotepadViewModel::select_all);
	ClassDB::bind_method(D_METHOD("insert_time_date"), &NotepadViewModel::insert_time_date);
	ClassDB::bind_method(D_METHOD("insert_text", "value"), &NotepadViewModel::insert_text);
	ClassDB::bind_method(D_METHOD("refresh_clipboard"), &NotepadViewModel::refresh_clipboard);

	// Find, Replace and Go To
	ClassDB::bind_method(D_METHOD("show_find", "replace"), &NotepadViewModel::show_find);
	ClassDB::bind_method(D_METHOD("close_find"), &NotepadViewModel::close_find);
	ClassDB::bind_method(D_METHOD("focus_find"), &NotepadViewModel::focus_find);
	ClassDB::bind_method(D_METHOD("find_next", "options"), &NotepadViewModel::find_next);
	ClassDB::bind_method(D_METHOD("repeat_find"), &NotepadViewModel::repeat_find);
	ClassDB::bind_method(D_METHOD("replace_current", "options", "replacement"), &NotepadViewModel::replace_current);
	ClassDB::bind_method(D_METHOD("replace_all_matches", "options", "replacement"), &NotepadViewModel::replace_all_matches);
	ClassDB::bind_method(D_METHOD("show_go_to"), &NotepadViewModel::_bound_show_go_to);
	ClassDB::bind_method(D_METHOD("go_to_line", "line"), &NotepadViewModel::go_to_line);

	// Format, View and Help
	ClassDB::bind_method(D_METHOD("toggle_word_wrap"), &NotepadViewModel::toggle_word_wrap);
	ClassDB::bind_method(D_METHOD("toggle_status_bar"), &NotepadViewModel::toggle_status_bar);
	ClassDB::bind_method(D_METHOD("show_font"), &NotepadViewModel::_bound_show_font);
	ClassDB::bind_method(D_METHOD("show_about"), &NotepadViewModel::_bound_show_about);
	ClassDB::bind_method(D_METHOD("show_help"), &NotepadViewModel::_bound_show_help);
	ClassDB::bind_method(D_METHOD("toggle_dark_mode"), &NotepadViewModel::toggle_dark_mode);

	// Menus and keyboard cues
	ClassDB::bind_method(D_METHOD("open_menu_at", "index", "by_click"), &NotepadViewModel::open_menu_at, DEFVAL(false));
	ClassDB::bind_method(D_METHOD("close_menu"), &NotepadViewModel::close_menu);
	ClassDB::bind_method(D_METHOD("set_menu_cue", "visible"), &NotepadViewModel::set_menu_cue);

	// Window
	ClassDB::bind_method(D_METHOD("start_dragging"), &NotepadViewModel::start_dragging);
	ClassDB::bind_method(D_METHOD("start_resizing", "direction"), &NotepadViewModel::start_resizing);
	ClassDB::bind_method(D_METHOD("minimize"), &NotepadViewModel::minimize);
	ClassDB::bind_method(D_METHOD("toggle_maximize"), &NotepadViewModel::toggle_maximize);
	ClassDB::bind_method(D_METHOD("start", "initial_path", "initial_encoding", "print_and_exit"), &NotepadViewModel::_bound_start,
			DEFVAL(""), DEFVAL((int64_t)FileEncoding::DETECT), DEFVAL(false));
	ClassDB::bind_method(D_METHOD("on_files_dropped", "files"), &NotepadViewModel::_bound_on_files_dropped);
	ClassDB::bind_method(D_METHOD("on_close_requested"), &NotepadViewModel::on_close_requested);
	ClassDB::bind_method(D_METHOD("on_active_changed", "active"), &NotepadViewModel::on_active_changed);
	ClassDB::bind_method(D_METHOD("on_maximized_changed", "maximized"), &NotepadViewModel::on_maximized_changed);
	ClassDB::bind_method(D_METHOD("on_resized"), &NotepadViewModel::_bound_on_resized);
	ClassDB::bind_method(D_METHOD("dispose"), &NotepadViewModel::dispose);

	// Something the view shows has changed.
	ADD_SIGNAL(MethodInfo("changed"));
	// Ctrl+F, Edit > Find or Ctrl+H was asked for while the Find dialog is open: it loads the
	// current query and takes focus.
	ADD_SIGNAL(MethodInfo("find_requested"));
	// Keyboard focus should return to the open Find box, keeping the text typed there.
	ADD_SIGNAL(MethodInfo("find_focus_requested"));
}

} // namespace godot
