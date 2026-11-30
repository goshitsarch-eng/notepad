#pragma once

#include <godot_cpp/classes/ref.hpp>
#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/variant/typed_array.hpp>
#include <godot_cpp/variant/variant.hpp>

#include "core/async.h"
#include "domain/editor_font.h"
#include "domain/file_encoding.h"
#include "domain/page_setup.h"

namespace godot {

// The dialogs the window can ask for. A request is shown by the screen and answered with
// DialogRequest.complete(); the view model waits for the answer with DialogRequest.result().
// The request classes were inner classes of this script; they are top-level classes now
// (DialogRequests.MessageRequest -> MessageRequest, DialogRequests.Request -> DialogRequest).
class DialogRequests : public RefCounted {
	GDCLASS(DialogRequests, RefCounted)

public:
	// Bound as INFORMATION, WARNING and ERROR; the C++ names avoid the ERROR macro of Windows.
	enum MessageIcon {
		ICON_INFORMATION,
		ICON_WARNING,
		ICON_ERROR,
	};
	enum MessageChoice {
		YES,
		NO,
		CANCEL,
		OK,
	};
	enum FileDialogMode {
		OPEN,
		SAVE,
	};

protected:
	static void _bind_methods();
};

// A dialog that blocks the window until it is answered (was DialogRequests.Request).
class DialogRequest : public RefCounted {
	GDCLASS(DialogRequest, RefCounted)

public:
	bool is_done = false;
	Variant answer;

	bool get_is_done() const { return is_done; }
	void set_is_done(bool p_value) { is_done = p_value; }
	Variant get_answer() const { return answer; }
	void set_answer(const Variant &p_value) { answer = p_value; }

	// Answers the dialog. A null p_value means the dialog was cancelled. Only the first
	// answer counts.
	void complete(const Variant &p_value = Variant());
	// Waits for the answer.
	Task<Variant> result();
	Variant result_bound() { return to_variant(result()); }

protected:
	static void _bind_methods();
};

class MessageRequest : public DialogRequest {
	GDCLASS(MessageRequest, DialogRequest)

public:
	String title;
	String text;
	int icon = 0;
	TypedArray<int> choices;

	// GDScript: MessageRequest.create(...) (was DialogRequests.MessageRequest.new(...)).
	static Ref<MessageRequest> create(const String &p_message_title, const String &p_message_text, int p_message_icon,
			const TypedArray<int> &p_message_choices);

	String get_title() const { return title; }
	void set_title(const String &p_value) { title = p_value; }
	String get_text() const { return text; }
	void set_text(const String &p_value) { text = p_value; }
	int get_icon() const { return icon; }
	void set_icon(int p_value) { icon = p_value; }
	TypedArray<int> get_choices() const { return choices; }
	void set_choices(const TypedArray<int> &p_value) { choices = p_value; }

protected:
	static void _bind_methods();
};

class GoToRequest : public DialogRequest {
	GDCLASS(GoToRequest, DialogRequest)

public:
	int current_line = 0;

	static Ref<GoToRequest> create(int p_line);

	int get_current_line() const { return current_line; }
	void set_current_line(int p_value) { current_line = p_value; }

protected:
	static void _bind_methods();
};

class FontRequest : public DialogRequest {
	GDCLASS(FontRequest, DialogRequest)

public:
	Ref<EditorFont> initial;

	static Ref<FontRequest> create(const Ref<EditorFont> &p_font);

	Ref<EditorFont> get_initial() const { return initial; }
	void set_initial(const Ref<EditorFont> &p_value) { initial = p_value; }

protected:
	static void _bind_methods();
};

class PageSetupRequest : public DialogRequest {
	GDCLASS(PageSetupRequest, DialogRequest)

public:
	Ref<PageSetup> initial;

	static Ref<PageSetupRequest> create(const Ref<PageSetup> &p_setup);

	Ref<PageSetup> get_initial() const { return initial; }
	void set_initial(const Ref<PageSetup> &p_value) { initial = p_value; }

protected:
	static void _bind_methods();
};

class AboutRequest : public DialogRequest {
	GDCLASS(AboutRequest, DialogRequest)

protected:
	static void _bind_methods() {}
};

// Help > Help Topics. Shows the keyboard shortcuts the app responds to.
class HelpRequest : public DialogRequest {
	GDCLASS(HelpRequest, DialogRequest)

protected:
	static void _bind_methods() {}
};

// The file a user picked in the Open or Save As dialog, and the encoding to save with.
class FileChoice : public RefCounted {
	GDCLASS(FileChoice, RefCounted)

public:
	String path;
	// The encoding Save As writes the file in.
	int encoding = FileEncoding::ANSI;
	// The encoding the Open dialog was told to read the file as, or FileEncoding.DETECT.
	int open_as = FileEncoding::DETECT;

	// GDScript: FileChoice.create(...) (was DialogRequests.FileChoice.new(...)).
	static Ref<FileChoice> create(const String &p_choice_path = "", int p_choice_encoding = FileEncoding::ANSI,
			int p_choice_open_as = FileEncoding::DETECT);

	String get_path() const { return path; }
	void set_path(const String &p_value) { path = p_value; }
	int get_encoding() const { return encoding; }
	void set_encoding(int p_value) { encoding = p_value; }
	int get_open_as() const { return open_as; }
	void set_open_as(int p_value) { open_as = p_value; }

protected:
	static void _bind_methods();
};

class FileRequest : public DialogRequest {
	GDCLASS(FileRequest, DialogRequest)

public:
	int mode = 0;
	String start_directory;
	int encoding = 0;
	String suggested_name;

	static Ref<FileRequest> create(int p_file_mode, const String &p_directory, int p_file_encoding, const String &p_name = "");

	int get_mode() const { return mode; }
	void set_mode(int p_value) { mode = p_value; }
	String get_start_directory() const { return start_directory; }
	void set_start_directory(const String &p_value) { start_directory = p_value; }
	int get_encoding() const { return encoding; }
	void set_encoding(int p_value) { encoding = p_value; }
	String get_suggested_name() const { return suggested_name; }
	void set_suggested_name(const String &p_value) { suggested_name = p_value; }

protected:
	static void _bind_methods();
};

// The modeless Find or Replace dialog. It stays open while the document is edited.
class FindState : public RefCounted {
	GDCLASS(FindState, RefCounted)

public:
	bool replace = false;

	static Ref<FindState> create(bool p_for_replace = false);

	bool get_replace() const { return replace; }
	void set_replace(bool p_value) { replace = p_value; }

protected:
	static void _bind_methods();
};

} // namespace godot

VARIANT_ENUM_CAST(DialogRequests::MessageIcon);
VARIANT_ENUM_CAST(DialogRequests::MessageChoice);
VARIANT_ENUM_CAST(DialogRequests::FileDialogMode);
