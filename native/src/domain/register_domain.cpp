#include <godot_cpp/core/class_db.hpp>

#include "domain/file_encoding.h"
#include "domain/file_error.h"
#include "domain/result.h"

using namespace godot;

void register_domain_types() {
	GDREGISTER_CLASS(Result);
	GDREGISTER_CLASS(FileEncoding);
	GDREGISTER_CLASS(FileError);
}
