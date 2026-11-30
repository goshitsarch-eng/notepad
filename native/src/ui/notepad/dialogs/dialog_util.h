#pragma once

#include <initializer_list>

#include <godot_cpp/variant/array.hpp>
#include <godot_cpp/variant/variant.hpp>

namespace godot {

// The children of a Ui.vbox or Ui.hbox, written as GDScript's array literals were.
inline Array children(std::initializer_list<Variant> p_items) {
	Array list;
	for (const Variant &entry : p_items) {
		list.push_back(entry);
	}
	return list;
}

} // namespace godot

// A public GDScript var of the dialogs: a plain field with a getter and a setter, bound as a
// property of the same name.
#define DIALOG_FIELD(m_type, m_name)                    \
	m_type get_##m_name() const { return m_name; }     \
	void set_##m_name(m_type p_value) { m_name = p_value; }

#define BIND_DIALOG_FIELD(m_class, m_name, m_info)                                                \
	ClassDB::bind_method(D_METHOD("get_" #m_name), &m_class::get_##m_name);                      \
	ClassDB::bind_method(D_METHOD("set_" #m_name, "value"), &m_class::set_##m_name);              \
	ADD_PROPERTY(m_info, "set_" #m_name, "get_" #m_name)

// A property holding an object of class m_type (a node or a reference).
#define OBJECT_INFO(m_name, m_type) \
	PropertyInfo(Variant::OBJECT, #m_name, PROPERTY_HINT_NONE, "", PROPERTY_USAGE_DEFAULT, #m_type)
