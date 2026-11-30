#pragma once

#include <godot_cpp/variant/array.hpp>
#include <godot_cpp/variant/packed_string_array.hpp>

#include "data/directory_entry.h"
#include "data/file_system_service.h"
#include "domain/file_encoding.h"
#include "domain/file_filter.h"
#include "ui/core/xp_button.h"
#include "ui/core/xp_combo_box.h"
#include "ui/core/xp_dialog_window.h"
#include "ui/core/xp_text_box.h"
#include "ui/notepad/dialog_requests.h"
#include "ui/notepad/dialogs/dialog_util.h"
#include "ui/notepad/dialogs/file_list_view.h"

namespace godot {

// The Open and Save As dialogs. They list folders and files with the XP columns, and provide
// "Look in", "File name", "Files of type" and "Encoding".
class OpenSaveDialog : public XpDialogWindow {
	GDCLASS(OpenSaveDialog, XpDialogWindow)

public:
	static constexpr double DIALOG_WIDTH = 510.0;
	static constexpr double LABEL_WIDTH = 72.0;
	static constexpr double LIST_HEIGHT = 200.0;

	OpenSaveDialog();
	// GDScript: OpenSaveDialog.create(request, files) (was OpenSaveDialog.new(...)).
	static OpenSaveDialog *create(const Ref<FileRequest> &p_file_request, const Ref<FileSystemService> &p_files);

	DIALOG_FIELD(Ref<FileRequest>, request)
	DIALOG_FIELD(Ref<FileSystemService>, file_system)
	DIALOG_FIELD(String, directory)
	DIALOG_FIELD(int, encoding)
	// What the Open dialog reads the file as. DETECT is to detect it from the file.
	DIALOG_FIELD(int, open_as)
	DIALOG_FIELD(Ref<FileTypeFilter>, filter)
	DIALOG_FIELD(Array, entries)
	DIALOG_FIELD(int, selected)
	// Why the current folder cannot be shown, or an empty string when it listed normally.
	DIALOG_FIELD(String, problem)
	DIALOG_FIELD(XpComboBox *, look_in_combo)
	DIALOG_FIELD(XpButton *, up_button)
	DIALOG_FIELD(FileListView *, list)
	DIALOG_FIELD(XpTextBox *, name_box)
	DIALOG_FIELD(XpComboBox *, type_combo)
	DIALOG_FIELD(XpComboBox *, encoding_combo)
	DIALOG_FIELD(XpButton *, action_button)
	DIALOG_FIELD(XpButton *, cancel_button)

	bool is_save_mode() const;
	// Lists `directory`. A folder that has been deleted or moved since it was last used shows
	// the nearest folder above it that still exists, rather than an empty list.
	void load_directory();
	void navigate(const String &p_new_directory);
	// Opens a folder that was named in the File name box. The name typed to get here is
	// cleared, so it is not taken for a file name in the new folder.
	void enter(const String &p_new_directory);
	void go_up();
	void cancel();
	void activate(const Ref<DirectoryEntry> &p_entry);
	void select_row(int p_index);
	void submit();
	Control *focus_target() const;

protected:
	static void _bind_methods();

private:
	Ref<FileRequest> request;
	Ref<FileSystemService> file_system;
	String directory;
	int encoding = 0;
	int open_as = FileEncoding::DETECT;
	Ref<FileTypeFilter> filter;
	Array entries;
	int selected = -1;
	String problem;

	XpComboBox *look_in_combo = nullptr;
	XpButton *up_button = nullptr;
	FileListView *list = nullptr;
	XpTextBox *name_box = nullptr;
	XpComboBox *type_combo = nullptr;
	XpComboBox *encoding_combo = nullptr;
	XpButton *action_button = nullptr;
	XpButton *cancel_button = nullptr;

	PackedStringArray _folder_values;
	bool _name_from_list = false;
	bool _is_save = false;

	Control *_row_label(const String &p_text) const;
	static String _folder_problem(const Variant &p_error);
	// The folder hierarchy from the root down to the current folder, for "Look in".
	void _refresh_folder_list();
	Ref<DirectoryEntry> _entry_named(const String &p_entry_name, bool p_want_directory) const;

	void _on_look_in_changed(int p_index);
	void _on_row_activated(int p_index);
	void _on_name_changed(const String &p_new_text);
	void _on_name_submitted(const String &p_text);
	void _on_type_changed(int p_index);
	void _on_encoding_changed(int p_index);
};

} // namespace godot
