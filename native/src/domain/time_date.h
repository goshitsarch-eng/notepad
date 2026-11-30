#pragma once

#include <godot_cpp/classes/ref.hpp>
#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/variant/dictionary.hpp>

namespace godot {

// Text that Edit > Time/Date inserts, in the en-US form Windows XP uses by default. Moments
// are the dictionaries Time.get_datetime_dict_from_system returns.
class TimeDate : public RefCounted {
	GDCLASS(TimeDate, RefCounted)

public:
	// The time without seconds, a space, then the short date, such as "3:45 PM 10/7/2026".
	static String format_time_date(const Dictionary &p_moment);
	// The time without seconds, such as "3:45 PM". Midnight and noon are 12.
	static String format_short_time(const Dictionary &p_moment);
	// The short date, month first, such as "10/7/2026".
	static String format_short_date(const Dictionary &p_moment);
	// The Open dialog's "Date Modified" form, such as "10/7/2026 3:45 PM".
	static String format_modified(const Dictionary &p_moment);

protected:
	static void _bind_methods();
};

} // namespace godot
