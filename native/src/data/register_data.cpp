#include <godot_cpp/core/class_db.hpp>

#include "data/clipboard.h"

using namespace godot;

void register_data_types() {
	GDREGISTER_CLASS(Clipboard);
}

void unregister_data_types() {
}
