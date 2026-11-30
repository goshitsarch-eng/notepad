#include "domain/page_setup.h"

#include <godot_cpp/core/math.hpp>

#include "domain/settings_values.h"

namespace godot {

namespace {
constexpr double LETTER_WIDTH_INCHES = 8.5;
constexpr double LETTER_HEIGHT_INCHES = 11.0;
constexpr double MINIMUM_PRINTABLE_INCHES = 1.0;
} // namespace

Ref<PageSetup> PageSetup::create(const String &p_header, const String &p_footer, double p_left, double p_top, double p_right, double p_bottom) {
	Ref<PageSetup> setup;
	setup.instantiate();
	setup->header = p_header;
	setup->footer = p_footer;
	setup->left_inches = p_left;
	setup->top_inches = p_top;
	setup->right_inches = p_right;
	setup->bottom_inches = p_bottom;
	return setup;
}

String PageSetup::margin_problem() const {
	for (double margin : { left_inches, top_inches, right_inches, bottom_inches }) {
		if (!Math::is_finite(margin) || margin < 0.0 || margin > MAXIMUM_MARGIN_INCHES) {
			return "Each margin must be from 0 to 6 inches.";
		}
	}
	if (left_inches + right_inches > LETTER_WIDTH_INCHES - MINIMUM_PRINTABLE_INCHES) {
		return "The left and right margins leave no room to print.";
	}
	if (top_inches + bottom_inches > LETTER_HEIGHT_INCHES - MINIMUM_PRINTABLE_INCHES) {
		return "The top and bottom margins leave no room to print.";
	}
	return "";
}

Ref<PageSetup> PageSetup::copy_with(const Dictionary &p_changes) const {
	return create(
			p_changes.get("header", header),
			p_changes.get("footer", footer),
			p_changes.get("left_inches", left_inches),
			p_changes.get("top_inches", top_inches),
			p_changes.get("right_inches", right_inches),
			p_changes.get("bottom_inches", bottom_inches));
}

bool PageSetup::equals(const Ref<PageSetup> &p_other) const {
	return p_other.is_valid() && p_other->header == header && p_other->footer == footer && p_other->left_inches == left_inches && p_other->top_inches == top_inches && p_other->right_inches == right_inches && p_other->bottom_inches == bottom_inches;
}

Dictionary PageSetup::to_json() const {
	Dictionary json;
	json["header"] = header;
	json["footer"] = footer;
	json["left"] = left_inches;
	json["top"] = top_inches;
	json["right"] = right_inches;
	json["bottom"] = bottom_inches;
	return json;
}

Ref<PageSetup> PageSetup::from_json(const Dictionary &p_json) {
	// A margin outside the allowed range, or one that leaves no room to print, is damaged.
	// Those settings fall back to the defaults rather than failing the print later.
	Ref<PageSetup> loaded = create(
			SettingsValues::text(p_json.get("header", Variant()), "&f"),
			SettingsValues::text(p_json.get("footer", Variant()), "Page &p"),
			_inches(p_json.get("left", Variant()), 0.75),
			_inches(p_json.get("top", Variant()), 1.0),
			_inches(p_json.get("right", Variant()), 0.75),
			_inches(p_json.get("bottom", Variant()), 1.0));
	if (loaded->margin_problem().is_empty()) {
		return loaded;
	}
	return create(loaded->header, loaded->footer);
}

double PageSetup::_inches(const Variant &p_value, double p_fallback) {
	double inches = SettingsValues::number(p_value, p_fallback);
	if (Math::is_finite(inches) && inches >= 0.0 && inches <= MAXIMUM_MARGIN_INCHES) {
		return inches;
	}
	return p_fallback;
}

void PageSetup::_bind_methods() {
	ClassDB::bind_static_method("PageSetup", D_METHOD("create", "page_header", "page_footer", "left", "top", "right", "bottom"), &PageSetup::create, DEFVAL("&f"), DEFVAL("Page &p"), DEFVAL(0.75), DEFVAL(1.0), DEFVAL(0.75), DEFVAL(1.0));
	ClassDB::bind_static_method("PageSetup", D_METHOD("maximum_margin_inches"), &PageSetup::maximum_margin_inches);
	ClassDB::bind_static_method("PageSetup", D_METHOD("from_json", "json"), &PageSetup::from_json);
	ClassDB::bind_method(D_METHOD("margin_problem"), &PageSetup::margin_problem);
	ClassDB::bind_method(D_METHOD("copy_with", "changes"), &PageSetup::copy_with);
	ClassDB::bind_method(D_METHOD("equals", "other"), &PageSetup::equals);
	ClassDB::bind_method(D_METHOD("to_json"), &PageSetup::to_json);
	ClassDB::bind_method(D_METHOD("get_header"), &PageSetup::get_header);
	ClassDB::bind_method(D_METHOD("set_header", "header"), &PageSetup::set_header);
	ClassDB::bind_method(D_METHOD("get_footer"), &PageSetup::get_footer);
	ClassDB::bind_method(D_METHOD("set_footer", "footer"), &PageSetup::set_footer);
	ClassDB::bind_method(D_METHOD("get_left_inches"), &PageSetup::get_left_inches);
	ClassDB::bind_method(D_METHOD("set_left_inches", "left_inches"), &PageSetup::set_left_inches);
	ClassDB::bind_method(D_METHOD("get_top_inches"), &PageSetup::get_top_inches);
	ClassDB::bind_method(D_METHOD("set_top_inches", "top_inches"), &PageSetup::set_top_inches);
	ClassDB::bind_method(D_METHOD("get_right_inches"), &PageSetup::get_right_inches);
	ClassDB::bind_method(D_METHOD("set_right_inches", "right_inches"), &PageSetup::set_right_inches);
	ClassDB::bind_method(D_METHOD("get_bottom_inches"), &PageSetup::get_bottom_inches);
	ClassDB::bind_method(D_METHOD("set_bottom_inches", "bottom_inches"), &PageSetup::set_bottom_inches);
	ADD_PROPERTY(PropertyInfo(Variant::STRING, "header"), "set_header", "get_header");
	ADD_PROPERTY(PropertyInfo(Variant::STRING, "footer"), "set_footer", "get_footer");
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "left_inches"), "set_left_inches", "get_left_inches");
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "top_inches"), "set_top_inches", "get_top_inches");
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "right_inches"), "set_right_inches", "get_right_inches");
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "bottom_inches"), "set_bottom_inches", "get_bottom_inches");
}

} // namespace godot
