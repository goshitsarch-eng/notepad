#pragma once

#include <functional>

#include <godot_cpp/classes/ref.hpp>
#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/core/object_id.hpp>
#include <godot_cpp/variant/array.hpp>
#include <godot_cpp/variant/callable.hpp>
#include <godot_cpp/variant/packed_string_array.hpp>
#include <godot_cpp/variant/typed_array.hpp>
#include <godot_cpp/variant/variant.hpp>
#include <godot_cpp/variant/vector2.hpp>
#include <godot_cpp/variant/vector2i.hpp>

#include "config/app_dependencies.h"
#include "core/async.h"
#include "data/document_repository.h"
#include "data/file_system_service.h"
#include "data/printing_service.h"
#include "data/settings_repository.h"
#include "data/text_file.h"
#include "data/window_service.h"
#include "domain/editor_font.h"
#include "domain/file_encoding.h"
#include "domain/notepad_settings.h"
#include "domain/page_setup.h"
#include "domain/search_options.h"
#include "ui/notepad/dialog_requests.h"
#include "ui/notepad/xp_text_edit.h"

namespace godot {

// One place in the line of dialogs waiting to be shown (was the inner class Turn of the view
// model). finish() hands the screen to whoever waits in wait().
class NotepadModalTurn : public RefCounted {
	GDCLASS(NotepadModalTurn, RefCounted)

public:
	void finish();
	Task<void> wait();

protected:
	static void _bind_methods();

private:
	bool _finished = false;
};

// State and commands of the Notepad window. The view reads it and calls its methods. It
// reaches files, settings, printing and the window only through their interfaces, so tests
// build it with fakes. Commands that ask the user something wait for the answer, so they
// are called with `await`.
class NotepadViewModel : public RefCounted {
	GDCLASS(NotepadViewModel, RefCounted)

public:
	// The value of open_menu() while no menu is open.
	static constexpr int NO_MENU = -2;
	// The value of open_menu() while the window menu of the title bar is open. The menus of the
	// menu bar are numbered from 0.
	static constexpr int SYSTEM_MENU = -1;
	// The value of open_menu() while the editor's right-click context menu is open.
	static constexpr int CONTEXT_MENU = -3;

	// Documents longer than this many characters get a warning before they open. Past this size
	// opening takes several seconds, and the text and the copies that editing makes of it use a
	// lot of memory.
	static constexpr int64_t DEFAULT_LARGE_DOCUMENT_CHARACTERS = 16 * 1024 * 1024;

	using StillWanted = std::function<bool()>;

	Ref<DocumentRepository> documents;
	Ref<SettingsRepository> settings_repository;
	Ref<FileSystemService> file_system;
	Ref<PrintingService> printing;
	Ref<WindowService> window;
	// Returns the current moment as a datetime dictionary. Tests replace it.
	Callable clock;
	// Tests lower this to avoid building huge strings.
	int64_t large_document_characters = DEFAULT_LARGE_DOCUMENT_CHARACTERS;

	NotepadViewModel();

	// GDScript: NotepadViewModel.create(...) (was NotepadViewModel.new(...)).
	static Ref<NotepadViewModel> create(const Ref<AppDependencies> &p_dependencies,
			const Ref<NotepadSettings> &p_initial_settings, const Callable &p_clock_override = Callable());

	// ---- Properties ----
	Ref<DocumentRepository> get_documents() const { return documents; }
	void set_documents(const Ref<DocumentRepository> &p_v) { documents = p_v; }
	Ref<SettingsRepository> get_settings_repository() const { return settings_repository; }
	void set_settings_repository(const Ref<SettingsRepository> &p_v) { settings_repository = p_v; }
	Ref<FileSystemService> get_file_system() const { return file_system; }
	void set_file_system(const Ref<FileSystemService> &p_v) { file_system = p_v; }
	Ref<PrintingService> get_printing() const { return printing; }
	void set_printing(const Ref<PrintingService> &p_v) { printing = p_v; }
	Ref<WindowService> get_window() const { return window; }
	void set_window(const Ref<WindowService> &p_v) { window = p_v; }
	Callable get_clock() const { return clock; }
	void set_clock(const Callable &p_v) { clock = p_v; }
	int64_t get_large_document_characters() const { return large_document_characters; }
	void set_large_document_characters(int64_t p_v) { large_document_characters = p_v; }
	// The document text. The editor shows this control. Null once it has been freed.
	XpTextEdit *get_text() const { return Object::cast_to<XpTextEdit>(ObjectDB::get_instance(_text_id)); }
	void set_text(XpTextEdit *p_v) { _text_id = p_v != nullptr ? p_v->get_instance_id() : ObjectID(); }

	// ---- What the view shows ----
	String file_name() const;
	String window_title() const;
	bool is_modified();
	bool word_wrap() const;
	// The View > Status Bar check mark.
	bool status_bar_checked() const;
	// The bar is shown only when the setting is on and word wrap is off, as in XP.
	bool status_bar_visible() const;
	Ref<EditorFont> font() const;
	Ref<PageSetup> page_setup() const;
	bool dark_mode() const;
	Ref<NotepadSettings> settings() const { return _settings; }
	int open_menu() const { return _open_menu; }
	bool menu_opened_by_click() const { return _menu_opened_by_click; }
	bool menu_cue() const { return _menu_cue; }
	bool clipboard_has_text() const { return _clipboard_has_text; }
	// The dialog that is open, or null.
	Variant modal() const;
	// The Find or Replace dialog's state while it is open, or null.
	Variant find_state() const;
	Ref<SearchOptions> last_search() const { return _last_search; }
	bool is_active() const { return _active; }
	bool is_maximized() const { return _maximized; }
	String path() const { return _path; }
	int64_t encoding() const { return _encoding; }
	bool has_selection() const;
	bool has_text() const;
	bool can_undo() const;
	// The caret's 1-based line and column, as a Vector2i. The column counts UTF-16 units, as the
	// status bar of XP Notepad does.
	Vector2i caret_position() const;
	String status_text() const;

	// ---- Document lifecycle ----
	Task<void> new_document();
	Task<void> open_document();
	Task<bool> save();
	Task<bool> save_as();
	Task<void> edit_page_setup();
	Task<void> print_document();
	// File > Exit, the caption close button and Alt+F4 all end here.
	Task<void> request_exit();

	// ---- Editing ----
	void undo();
	void cut();
	void copy();
	void paste();
	void delete_selection();
	void select_all();
	void insert_time_date();
	void insert_text(const String &p_value);
	// Refreshes whether Edit > Paste is available. Called when a menu opens.
	void refresh_clipboard();

	// ---- Find, Replace and Go To ----
	void show_find(bool p_replace);
	void close_find();
	// Gives focus back to the open Find box, for example after a message box closes.
	void focus_find();
	// Selects the next match from the caret. Returns false and says so when nothing matches.
	bool find_next(const Ref<SearchOptions> &p_options);
	void repeat_find();
	bool replace_current(const Ref<SearchOptions> &p_options, const String &p_replacement);
	// Replace All. Reports when nothing matched, as XP does.
	bool replace_all_matches(const Ref<SearchOptions> &p_options, const String &p_replacement);
	Task<void> show_go_to();
	void go_to_line(int64_t p_line);

	// ---- Format and View ----
	void toggle_word_wrap();
	void toggle_status_bar();
	Task<void> show_font();

	// ---- Help ----
	Task<void> show_about();
	// Help > Help Topics and F1. Lists the shortcuts the app really responds to.
	Task<void> show_help();
	// View > Dark Mode. The colours switch on the next frame and the choice is saved.
	void toggle_dark_mode();

	// ---- Menus and keyboard cues ----
	// Opens the menu at p_index, or closes the menu when p_index is NO_MENU.
	void open_menu_at(int p_index, bool p_by_click = false);
	void close_menu();
	void set_menu_cue(bool p_visible);

	// ---- Window ----
	void start_dragging();
	void start_resizing(int64_t p_direction);
	void minimize();
	void toggle_maximize();
	// Connects the window events and sets the first title. Opens p_initial_path if given.
	Task<void> start(String p_initial_path = "", int64_t p_initial_encoding = FileEncoding::DETECT,
			bool p_print_and_exit = false);
	// Opens a file dropped onto the window from the desktop or file manager, asking to save
	// unsaved edits first just as File > Open does.
	Task<void> on_files_dropped(PackedStringArray p_files);
	void on_close_requested();
	void on_active_changed(bool p_active);
	void on_maximized_changed(bool p_maximized);
	Task<void> on_resized();
	void dispose();

protected:
	static void _bind_methods();

private:
	Ref<NotepadSettings> _settings;
	// Counts the requests that replace the document. A read that finishes after a newer request
	// has started is dropped, so it cannot replace what the user chose since.
	int64_t _document_request = 0;
	// The text control's edit count when the document was opened or last saved. Once the count
	// has moved on, the document counts as modified, and it stays so.
	int64_t _clean_version = 0;
	bool _has_normal_bounds = false;
	// The last size the window had while it was not maximized, in logical pixels. Saved at
	// exit, so a maximized window does not persist its maximized size as the normal one.
	Vector2 _normal_bounds;
	bool _has_normal_position = false;
	Vector2i _normal_position;
	String _path;
	int64_t _encoding = FileEncoding::ANSI;
	bool _modified = false;
	bool _active = true;
	bool _maximized = false;
	bool _exiting = false;
	int _open_menu = NO_MENU;
	bool _menu_opened_by_click = false;
	bool _menu_cue = false;
	bool _clipboard_has_text = false;
	Ref<DialogRequest> _modal;
	Ref<FindState> _find;
	Ref<SearchOptions> _last_search;
	bool _saving = false;
	int64_t _resize_serial = 0;
	// True from the moment a dialog is shown until the last one waiting has closed. A dialog
	// that closes hands the screen straight to the next one, so none slips in between.
	bool _modal_busy = false;
	Array _modal_waiters;
	bool _disposed = false;
	ObjectID _text_id;

	void _emit_changed();
	void _settle_size();
	void _say_cannot_find(const String &p_query);
	void _set_document(const String &p_content, const String &p_new_path, int64_t p_new_encoding);
	void _select(const String &p_full, int64_t p_start, int64_t p_end);
	Task<void> _open_path(String p_file_path, int64_t p_discard_agreed_at = -1,
			int64_t p_as_encoding = FileEncoding::DETECT);
	Task<bool> _write_to(String p_file_path, int64_t p_new_encoding);
	Task<bool> _confirm_large_document(String p_name, Ref<TextFile> p_file, StillWanted p_still_wanted);
	Task<bool> _confirm_discard_changes(StillWanted p_still_wanted = StillWanted());
	Task<Variant> _message(String p_title, String p_message, int p_icon, TypedArray<int> p_choices,
			StillWanted p_still_wanted = StillWanted());
	Task<Variant> _show_modal(Ref<DialogRequest> p_request, StillWanted p_still_wanted = StillWanted());
	// Puts a new turn at the end of the line of dialogs, and returns the wait for it.
	Task<void> _join_modal_line();
	void _end_modal_turn();
	String _start_directory() const;
	void _sync_title();
	void _persist_settings();
	void _save_settings();

	// Bound wrappers of the coroutines: their value when they finished, a Signal to await
	// otherwise.
	Variant _bound_new_document() { return to_variant(new_document()); }
	Variant _bound_open_document() { return to_variant(open_document()); }
	Variant _bound_save() { return to_variant(save()); }
	Variant _bound_save_as() { return to_variant(save_as()); }
	Variant _bound_edit_page_setup() { return to_variant(edit_page_setup()); }
	Variant _bound_print_document() { return to_variant(print_document()); }
	Variant _bound_request_exit() { return to_variant(request_exit()); }
	Variant _bound_show_go_to() { return to_variant(show_go_to()); }
	Variant _bound_show_font() { return to_variant(show_font()); }
	Variant _bound_show_about() { return to_variant(show_about()); }
	Variant _bound_show_help() { return to_variant(show_help()); }
	Variant _bound_start(const String &p_initial_path, int64_t p_initial_encoding, bool p_print_and_exit) {
		return to_variant(start(p_initial_path, p_initial_encoding, p_print_and_exit));
	}
	Variant _bound_on_files_dropped(const PackedStringArray &p_files) { return to_variant(on_files_dropped(p_files)); }
	Variant _bound_on_resized() { return to_variant(on_resized()); }
};

} // namespace godot
