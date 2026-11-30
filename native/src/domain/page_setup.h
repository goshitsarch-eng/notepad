#pragma once

#include <godot_cpp/classes/ref.hpp>
#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/variant/dictionary.hpp>

namespace godot {

// Header, footer and margins from File > Page Setup. Margins are in inches. The printer
// lays out letter paper, so margins must leave at least an inch of printable space.
class PageSetup : public RefCounted {
	GDCLASS(PageSetup, RefCounted)

public:
	static constexpr double MAXIMUM_MARGIN_INCHES = 6.0;

	String header = "&f";
	String footer = "Page &p";
	double left_inches = 0.75;
	double top_inches = 1.0;
	double right_inches = 0.75;
	double bottom_inches = 1.0;

	// GDScript: PageSetup.create(header, footer, left, top, right, bottom).
	static Ref<PageSetup> create(const String &p_header = "&f", const String &p_footer = "Page &p",
			double p_left = 0.75, double p_top = 1.0, double p_right = 0.75, double p_bottom = 1.0);
	// Was the MAXIMUM_MARGIN_INCHES constant.
	static double maximum_margin_inches() { return MAXIMUM_MARGIN_INCHES; }

	// Why these margins cannot be used, or an empty string when they can.
	String margin_problem() const;
	Ref<PageSetup> copy_with(const Dictionary &p_changes) const;
	bool equals(const Ref<PageSetup> &p_other) const;
	Dictionary to_json() const;
	static Ref<PageSetup> from_json(const Dictionary &p_json);

	String get_header() const { return header; }
	void set_header(const String &p_v) { header = p_v; }
	String get_footer() const { return footer; }
	void set_footer(const String &p_v) { footer = p_v; }
	double get_left_inches() const { return left_inches; }
	void set_left_inches(double p_v) { left_inches = p_v; }
	double get_top_inches() const { return top_inches; }
	void set_top_inches(double p_v) { top_inches = p_v; }
	double get_right_inches() const { return right_inches; }
	void set_right_inches(double p_v) { right_inches = p_v; }
	double get_bottom_inches() const { return bottom_inches; }
	void set_bottom_inches(double p_v) { bottom_inches = p_v; }

protected:
	static void _bind_methods();

private:
	// A margin in inches from the settings file, or the fallback when it is not a usable
	// number.
	static double _inches(const Variant &p_value, double p_fallback);
};

} // namespace godot
