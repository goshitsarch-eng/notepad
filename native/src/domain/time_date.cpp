#include "domain/time_date.h"

#include <godot_cpp/variant/utility_functions.hpp>

namespace godot {

String TimeDate::format_time_date(const Dictionary &p_moment) {
	return vformat("%s %s", format_short_time(p_moment), format_short_date(p_moment));
}

String TimeDate::format_short_time(const Dictionary &p_moment) {
	int64_t hour = p_moment.get("hour", 0);
	int64_t shown = hour % 12 == 0 ? 12 : hour % 12;
	int64_t minute = p_moment.get("minute", 0);
	String period = hour < 12 ? "AM" : "PM";
	return vformat("%d:%02d %s", shown, minute, period);
}

String TimeDate::format_short_date(const Dictionary &p_moment) {
	// The values go to the formatter as they are, as GDScript's % passed them.
	return vformat("%d/%d/%d", p_moment.get("month", 1), p_moment.get("day", 1), p_moment.get("year", 1970));
}

String TimeDate::format_modified(const Dictionary &p_moment) {
	return vformat("%s %s", format_short_date(p_moment), format_short_time(p_moment));
}

void TimeDate::_bind_methods() {
	ClassDB::bind_static_method("TimeDate", D_METHOD("format_time_date", "moment"), &TimeDate::format_time_date);
	ClassDB::bind_static_method("TimeDate", D_METHOD("format_short_time", "moment"), &TimeDate::format_short_time);
	ClassDB::bind_static_method("TimeDate", D_METHOD("format_short_date", "moment"), &TimeDate::format_short_date);
	ClassDB::bind_static_method("TimeDate", D_METHOD("format_modified", "moment"), &TimeDate::format_modified);
}

} // namespace godot
