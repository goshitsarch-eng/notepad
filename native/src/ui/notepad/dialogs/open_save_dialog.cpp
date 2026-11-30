#include "ui/notepad/dialogs/open_save_dialog.h"

#include <godot_cpp/core/class_db.hpp>

#include "domain/file_error.h"
#include "domain/result.h"
#include "ui/core/ui.h"

namespace godot {

OpenSaveDialog::OpenSaveDialog() {
	filter = FileTypeFilter::text_documents();
}

OpenSaveDialog *OpenSaveDialog::create(const Ref<FileRequest> &p_file_request, const Ref<FileSystemService> &p_files) {
	OpenSaveDialog *dialog = memnew(OpenSaveDialog);
	dialog->init_dialog(p_file_request->mode == DialogRequests::SAVE ? "Save As" : "Open", DIALOG_WIDTH);
	dialog->request = p_file_request;
	dialog->file_system = p_files;
	dialog->directory = p_file_request->start_directory;
	dialog->encoding = p_file_request->encoding;
	dialog->connect("close_requested", callable_mp(dialog, &OpenSaveDialog::cancel));
	const bool is_save = dialog->is_save_mode();
	dialog->_is_save = is_save;

	XpComboBox *look_in_combo = memnew(XpComboBox);
	dialog->look_in_combo = look_in_combo;
	look_in_combo->set_accessible_name(is_save ? "Save in" : "Look in");
	look_in_combo->connect("changed", callable_mp(dialog, &OpenSaveDialog::_on_look_in_changed));
	Ui::expand(look_in_combo);
	dialog->up_button = XpButton::create("Up", false, 40.0);
	dialog->up_button->connect("pressed", callable_mp(dialog, &OpenSaveDialog::go_up));
	HBoxContainer *top_row = Ui::hbox(children({
			dialog->_row_label(is_save ? "Save in:" : "Look in:"), look_in_combo, Ui::spacer(6), dialog->up_button }));

	dialog->list = FileListView::create(LIST_HEIGHT);
	dialog->list->connect("row_selected", callable_mp(dialog, &OpenSaveDialog::select_row));
	dialog->list->connect("row_activated", callable_mp(dialog, &OpenSaveDialog::_on_row_activated));

	XpTextBox *name_box = memnew(XpTextBox);
	dialog->name_box = name_box;
	name_box->set_accessible_name("File name");
	name_box->set_text(p_file_request->suggested_name);
	name_box->connect("text_changed", callable_mp(dialog, &OpenSaveDialog::_on_name_changed));
	name_box->connect("text_submitted", callable_mp(dialog, &OpenSaveDialog::_on_name_submitted));
	Ui::expand(name_box);

	PackedStringArray type_labels;
	type_labels.push_back(FileTypeFilter::text_documents()->label);
	type_labels.push_back(FileTypeFilter::all_files()->label);
	XpComboBox *type_combo = XpComboBox::create(type_labels);
	dialog->type_combo = type_combo;
	type_combo->set_accessible_name("Files of type");
	type_combo->connect("changed", callable_mp(dialog, &OpenSaveDialog::_on_type_changed));
	Ui::expand(type_combo);

	PackedStringArray encoding_labels;
	if (!is_save) {
		encoding_labels.append("Detect automatically");
	}
	const TypedArray<int> kinds = FileEncoding::all();
	for (int64_t index = 0; index < kinds.size(); index++) {
		encoding_labels.append(FileEncoding::label(kinds[index]));
	}
	XpComboBox *encoding_combo = XpComboBox::create(encoding_labels);
	dialog->encoding_combo = encoding_combo;
	encoding_combo->set_accessible_name("Encoding");
	encoding_combo->set_selected(is_save ? dialog->encoding : 0);
	encoding_combo->connect("changed", callable_mp(dialog, &OpenSaveDialog::_on_encoding_changed));
	Ui::expand(encoding_combo);

	Control *fields = Ui::expand(Ui::vbox(children({
			Ui::hbox(children({ dialog->_row_label("File name:"), name_box })), Ui::spacer(0, 8),
			Ui::hbox(children({ dialog->_row_label("Files of type:"), type_combo })), Ui::spacer(0, 8),
			Ui::hbox(children({ dialog->_row_label("Encoding:"), encoding_combo })) })));
	dialog->action_button = XpButton::create(is_save ? "Save" : "Open", true);
	dialog->action_button->connect("pressed", callable_mp(dialog, &OpenSaveDialog::submit));
	dialog->cancel_button = XpButton::create("Cancel");
	dialog->cancel_button->connect("pressed", callable_mp(dialog, &OpenSaveDialog::cancel));
	VBoxContainer *buttons = Ui::vbox(children({ dialog->action_button, Ui::spacer(0, 6), dialog->cancel_button }));
	dialog->set_content(Ui::vbox(children({
			top_row, Ui::spacer(0, 8), dialog->list, Ui::spacer(0, 8),
			Ui::hbox(children({ fields, Ui::spacer(12), buttons })) })));
	dialog->load_directory();
	return dialog;
}

void OpenSaveDialog::_on_look_in_changed(int p_index) {
	navigate(_folder_values[p_index]);
}

void OpenSaveDialog::_on_row_activated(int p_index) {
	activate(entries[p_index]);
}

void OpenSaveDialog::_on_name_changed(const String &p_new_text) {
	_name_from_list = false;
}

void OpenSaveDialog::_on_name_submitted(const String &p_text) {
	submit();
}

void OpenSaveDialog::_on_type_changed(int p_index) {
	filter = p_index == 0 ? FileTypeFilter::text_documents() : FileTypeFilter::all_files();
	load_directory();
}

void OpenSaveDialog::_on_encoding_changed(int p_index) {
	if (_is_save) {
		encoding = FileEncoding::all()[p_index];
	} else {
		open_as = p_index == 0 ? FileEncoding::DETECT : (int)FileEncoding::all()[p_index - 1];
	}
}

bool OpenSaveDialog::is_save_mode() const {
	return request->mode == DialogRequests::SAVE;
}

Control *OpenSaveDialog::_row_label(const String &p_text) const {
	XpLabel *label = Ui::label(p_text);
	label->set_custom_minimum_size(Vector2(LABEL_WIDTH, 0));
	return label;
}

void OpenSaveDialog::load_directory() {
	String folder = directory;
	Array found;
	String why;
	while (true) {
		const Ref<Result> result = file_system->list_directory(folder, filter);
		if (result->ok) {
			found = result->value;
			break;
		}
		const Variant error = result->error;
		const Ref<FileError> file_error = error;
		if (file_error.is_valid() && file_error->kind == FileError::NOT_FOUND) {
			const String parent = folder.get_base_dir();
			if (parent != folder) {
				folder = parent;
				continue;
			}
		}
		why = _folder_problem(error);
		break;
	}
	directory = folder;
	entries = found;
	problem = why;
	selected = -1;
	list->set_problem(problem);
	list->set_entries(entries);
	_refresh_folder_list();
}

String OpenSaveDialog::_folder_problem(const Variant &p_error) {
	const String reason = FileError::describe(p_error);
	return reason.is_empty() ? String("This folder cannot be opened.")
							 : vformat("This folder cannot be opened.\n%s", reason);
}

void OpenSaveDialog::_refresh_folder_list() {
	PackedStringArray labels;
	_folder_values.clear();
	const String normal = directory.replace("\\", "/");
	const PackedStringArray parts = normal.split("/");
	String current;
	for (int64_t index = 0; index < parts.size(); index++) {
		const String part = parts[index];
		if (index == 0 && part.is_empty()) {
			current = "/";
			labels.append("/");
			_folder_values.append("/");
			continue;
		}
		if (part.is_empty()) {
			continue;
		}
		current = !current.is_empty() ? current.path_join(part) : part;
		labels.append(part);
		_folder_values.append(current);
	}
	look_in_combo->set_labels(labels);
	look_in_combo->set_selected((int)labels.size() - 1);
	look_in_combo->queue_redraw();
}

void OpenSaveDialog::navigate(const String &p_new_directory) {
	directory = p_new_directory;
	load_directory();
}

void OpenSaveDialog::enter(const String &p_new_directory) {
	name_box->set_text("");
	navigate(p_new_directory);
}

void OpenSaveDialog::go_up() {
	const String parent = directory.get_base_dir();
	if (parent != directory) {
		navigate(parent);
	}
}

void OpenSaveDialog::cancel() {
	request->complete(Variant());
}

void OpenSaveDialog::activate(const Ref<DirectoryEntry> &p_entry) {
	if (p_entry->is_directory) {
		// Going into a folder from the list keeps what was typed, as Up and Look in do.
		navigate(p_entry->path);
		// Keep typing in the file name box after entering a folder, as XP does.
		name_box->grab_focus();
		return;
	}
	request->complete(FileChoice::create(
			p_entry->path, encoding, is_save_mode() ? FileEncoding::DETECT : open_as));
}

void OpenSaveDialog::select_row(int p_index) {
	selected = p_index;
	list->set_selected(p_index);
	const Ref<DirectoryEntry> entry = entries[p_index];
	if (!entry->is_directory) {
		name_box->set_text(entry->name);
		_name_from_list = true;
	} else if (_name_from_list) {
		name_box->set_text("");
		_name_from_list = false;
	}
}

Ref<DirectoryEntry> OpenSaveDialog::_entry_named(const String &p_entry_name, bool p_want_directory) const {
	for (int64_t index = 0; index < entries.size(); index++) {
		const Ref<DirectoryEntry> entry = entries[index];
		if (entry->is_directory == p_want_directory && entry->name == p_entry_name) {
			return entry;
		}
	}
	return Ref<DirectoryEntry>();
}

void OpenSaveDialog::submit() {
	const String typed = name_box->get_text().strip_edges();
	if (typed.is_empty()) {
		if (selected >= 0) {
			activate(entries[selected]);
		}
		return;
	}
	const Ref<DirectoryEntry> folder = _entry_named(typed, true);
	if (folder.is_valid()) {
		enter(folder->path);
		return;
	}
	const String target = typed.is_absolute_path() ? typed : directory.path_join(typed);
	// A typed path that names a folder opens the folder, as XP does. Without this a folder
	// path typed into Save As was saved as a file with that name.
	if (file_system->directory_exists(target)) {
		enter(target.simplify_path());
		return;
	}
	if (!is_save_mode()) {
		// A missing file is reported by the view model, so the user is told why nothing
		// opened.
		request->complete(FileChoice::create(target, encoding, open_as));
		return;
	}
	String path = target;
	if (!filter->extensions.is_empty() && typed.get_extension().is_empty()) {
		path = target + filter->extensions[0];
	}
	request->complete(FileChoice::create(path, encoding));
}

Control *OpenSaveDialog::focus_target() const {
	return name_box;
}

void OpenSaveDialog::_bind_methods() {
	ClassDB::bind_static_method("OpenSaveDialog", D_METHOD("create", "file_request", "files"), &OpenSaveDialog::create);
	BIND_DIALOG_FIELD(OpenSaveDialog, request, OBJECT_INFO(request, FileRequest));
	BIND_DIALOG_FIELD(OpenSaveDialog, file_system, OBJECT_INFO(file_system, FileSystemService));
	BIND_DIALOG_FIELD(OpenSaveDialog, directory, PropertyInfo(Variant::STRING, "directory"));
	BIND_DIALOG_FIELD(OpenSaveDialog, encoding, PropertyInfo(Variant::INT, "encoding"));
	BIND_DIALOG_FIELD(OpenSaveDialog, open_as, PropertyInfo(Variant::INT, "open_as"));
	BIND_DIALOG_FIELD(OpenSaveDialog, filter, OBJECT_INFO(filter, FileTypeFilter));
	BIND_DIALOG_FIELD(OpenSaveDialog, entries, PropertyInfo(Variant::ARRAY, "entries"));
	BIND_DIALOG_FIELD(OpenSaveDialog, selected, PropertyInfo(Variant::INT, "selected"));
	BIND_DIALOG_FIELD(OpenSaveDialog, problem, PropertyInfo(Variant::STRING, "problem"));
	BIND_DIALOG_FIELD(OpenSaveDialog, look_in_combo, OBJECT_INFO(look_in_combo, XpComboBox));
	BIND_DIALOG_FIELD(OpenSaveDialog, up_button, OBJECT_INFO(up_button, XpButton));
	BIND_DIALOG_FIELD(OpenSaveDialog, list, OBJECT_INFO(list, FileListView));
	BIND_DIALOG_FIELD(OpenSaveDialog, name_box, OBJECT_INFO(name_box, XpTextBox));
	BIND_DIALOG_FIELD(OpenSaveDialog, type_combo, OBJECT_INFO(type_combo, XpComboBox));
	BIND_DIALOG_FIELD(OpenSaveDialog, encoding_combo, OBJECT_INFO(encoding_combo, XpComboBox));
	BIND_DIALOG_FIELD(OpenSaveDialog, action_button, OBJECT_INFO(action_button, XpButton));
	BIND_DIALOG_FIELD(OpenSaveDialog, cancel_button, OBJECT_INFO(cancel_button, XpButton));
	ClassDB::bind_method(D_METHOD("is_save_mode"), &OpenSaveDialog::is_save_mode);
	ClassDB::bind_method(D_METHOD("load_directory"), &OpenSaveDialog::load_directory);
	ClassDB::bind_method(D_METHOD("navigate", "new_directory"), &OpenSaveDialog::navigate);
	ClassDB::bind_method(D_METHOD("enter", "new_directory"), &OpenSaveDialog::enter);
	ClassDB::bind_method(D_METHOD("go_up"), &OpenSaveDialog::go_up);
	ClassDB::bind_method(D_METHOD("cancel"), &OpenSaveDialog::cancel);
	ClassDB::bind_method(D_METHOD("activate", "entry"), &OpenSaveDialog::activate);
	ClassDB::bind_method(D_METHOD("select_row", "index"), &OpenSaveDialog::select_row);
	ClassDB::bind_method(D_METHOD("submit"), &OpenSaveDialog::submit);
	ClassDB::bind_method(D_METHOD("focus_target"), &OpenSaveDialog::focus_target);
}

} // namespace godot
