#include "domain/file_filter.h"

namespace godot {

namespace {
Ref<FileTypeFilter> &text_documents_filter() {
	static Ref<FileTypeFilter> filter;
	return filter;
}
Ref<FileTypeFilter> &all_files_filter() {
	static Ref<FileTypeFilter> filter;
	return filter;
}
} // namespace

Ref<FileTypeFilter> FileTypeFilter::create(const String &p_label, const PackedStringArray &p_extensions) {
	Ref<FileTypeFilter> filter;
	filter.instantiate();
	filter->label = p_label;
	filter->extensions = p_extensions;
	return filter;
}

bool FileTypeFilter::matches(const String &p_file_name) const {
	if (extensions.is_empty()) {
		return true;
	}
	String lower = p_file_name.to_lower();
	for (const String &extension : extensions) {
		if (lower.ends_with(extension)) {
			return true;
		}
	}
	return false;
}

bool FileTypeFilter::equals(const Ref<FileTypeFilter> &p_other) const {
	return p_other.is_valid() && p_other->label == label;
}

Ref<FileTypeFilter> FileTypeFilter::text_documents() {
	Ref<FileTypeFilter> &filter = text_documents_filter();
	if (filter.is_null()) {
		PackedStringArray extensions;
		extensions.push_back(".txt");
		filter = create("Text Documents (*.txt)", extensions);
	}
	return filter;
}

Ref<FileTypeFilter> FileTypeFilter::all_files() {
	Ref<FileTypeFilter> &filter = all_files_filter();
	if (filter.is_null()) {
		filter = create("All Files (*.*)");
	}
	return filter;
}

void FileTypeFilter::cleanup() {
	text_documents_filter().unref();
	all_files_filter().unref();
}

void FileTypeFilter::_bind_methods() {
	ClassDB::bind_static_method("FileTypeFilter", D_METHOD("create", "filter_label", "filter_extensions"), &FileTypeFilter::create, DEFVAL(""), DEFVAL(PackedStringArray()));
	ClassDB::bind_static_method("FileTypeFilter", D_METHOD("text_documents"), &FileTypeFilter::text_documents);
	ClassDB::bind_static_method("FileTypeFilter", D_METHOD("all_files"), &FileTypeFilter::all_files);
	ClassDB::bind_method(D_METHOD("matches", "file_name"), &FileTypeFilter::matches);
	ClassDB::bind_method(D_METHOD("equals", "other"), &FileTypeFilter::equals);
	ClassDB::bind_method(D_METHOD("get_label"), &FileTypeFilter::get_label);
	ClassDB::bind_method(D_METHOD("set_label", "label"), &FileTypeFilter::set_label);
	ClassDB::bind_method(D_METHOD("get_extensions"), &FileTypeFilter::get_extensions);
	ClassDB::bind_method(D_METHOD("set_extensions", "extensions"), &FileTypeFilter::set_extensions);
	ADD_PROPERTY(PropertyInfo(Variant::STRING, "label"), "set_label", "get_label");
	ADD_PROPERTY(PropertyInfo(Variant::PACKED_STRING_ARRAY, "extensions"), "set_extensions", "get_extensions");
}

} // namespace godot
