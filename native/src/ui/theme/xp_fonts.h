#pragma once

#include <godot_cpp/classes/font.hpp>
#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/classes/system_font.hpp>
#include <godot_cpp/variant/packed_string_array.hpp>

#include "domain/editor_font.h"

namespace godot {

// Fonts for the XP chrome and the editor. Each lists fallbacks, so the look holds where the
// original Microsoft fonts are missing (Linux, for example). Godot draws text at whole
// pixel sizes.
class XpFonts : public RefCounted {
	GDCLASS(XpFonts, RefCounted)

public:
	// Tahoma 8pt is 11px. Where Tahoma is missing, Liberation Sans is drawn at 95%, which
	// rounds to 10px.
	static int ui_size();
	// Trebuchet MS 10pt Bold in Luna title bars is 13px (or 12px for fallback sans-serif).
	static int title_size();
	static Ref<Font> ui();
	static Ref<Font> ui_bold();
	static Ref<Font> title();
	// The editor font. The default Lucida Console 10pt uses XP's 13px line pitch.
	static Ref<Font> editor(const Ref<EditorFont> &p_font);
	static int editor_size(const Ref<EditorFont> &p_font);
	static bool is_monospaced(const String &p_family);
	// The height of a line of the editor: 13px for the default font, as in XP, and the font's
	// own height otherwise.
	static int editor_line_height(const Ref<EditorFont> &p_font);
	static double measure_ui(const String &p_text);

	// Drops the cached fonts; called as the extension unloads.
	static void release_statics();

protected:
	static void _bind_methods();

private:
	static PackedStringArray _names(const String &p_family, const PackedStringArray &p_fallback);
	static Ref<SystemFont> _system_font(const PackedStringArray &p_names, bool p_bold, bool p_italic);
};

} // namespace godot
