//! Everything Notepad remembers between runs. Port of `NotepadSettings`,
//! `EditorFont`, `PageSetup`, `FontFaceStyle`, `SettingsValues`.
//! JSON keys match the Flutter/Godot versions exactly so existing files carry over.

use serde_json::{json, Value};

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
#[repr(i32)]
pub enum FontFaceStyle {
    Regular = 0,
    Italic = 1,
    Bold = 2,
    BoldItalic = 3,
}

impl FontFaceStyle {
    pub fn all() -> [Self; 4] {
        [Self::Regular, Self::Italic, Self::Bold, Self::BoldItalic]
    }
    pub fn label(self) -> &'static str {
        match self {
            Self::Regular => "Regular",
            Self::Italic => "Italic",
            Self::Bold => "Bold",
            Self::BoldItalic => "Bold Italic",
        }
    }
    pub fn style_name(self) -> &'static str {
        match self {
            Self::Regular => "regular",
            Self::Italic => "italic",
            Self::Bold => "bold",
            Self::BoldItalic => "boldItalic",
        }
    }
    pub fn from_name(name: Option<&str>, fallback: Self) -> Self {
        match name {
            Some("regular") => Self::Regular,
            Some("italic") => Self::Italic,
            Some("bold") => Self::Bold,
            Some("boldItalic") => Self::BoldItalic,
            _ => fallback,
        }
    }
    pub fn from_i32(v: i32, fallback: Self) -> Self {
        Self::all()
            .into_iter()
            .find(|s| *s as i32 == v)
            .unwrap_or(fallback)
    }
    pub fn is_bold(self) -> bool {
        matches!(self, Self::Bold | Self::BoldItalic)
    }
    pub fn is_italic(self) -> bool {
        matches!(self, Self::Italic | Self::BoldItalic)
    }
}

/// The editor font chosen in Format > Font. Sizes are points.
#[derive(Debug, Clone, PartialEq)]
pub struct EditorFont {
    pub family: String,
    pub size_points: f64,
    pub style: FontFaceStyle,
}

impl Default for EditorFont {
    fn default() -> Self {
        Self {
            family: "Lucida Console".to_string(),
            size_points: 10.0,
            style: FontFaceStyle::Regular,
        }
    }
}

impl EditorFont {
    pub const MINIMUM_SIZE_POINTS: f64 = 1.0;
    pub const MAXIMUM_SIZE_POINTS: f64 = 1638.0;

    pub fn families() -> [&'static str; 13] {
        [
            "Arial",
            "Comic Sans MS",
            "Courier New",
            "Georgia",
            "Impact",
            "Lucida Console",
            "Lucida Sans Unicode",
            "Microsoft Sans Serif",
            "Palatino Linotype",
            "Tahoma",
            "Times New Roman",
            "Trebuchet MS",
            "Verdana",
        ]
    }
    pub fn sizes() -> [i32; 16] {
        [8, 9, 10, 11, 12, 14, 16, 18, 20, 22, 24, 26, 28, 36, 48, 72]
    }
    /// Pixel size at 96 DPI, which is how Windows XP draws point sizes.
    pub fn size_pixels(&self) -> f64 {
        self.size_points * 96.0 / 72.0
    }
    pub fn to_json(&self) -> Value {
        json!({ "family": self.family, "size": self.size_points, "style": self.style.style_name() })
    }
    pub fn from_json(v: &Value) -> Self {
        let family = v
            .get("family")
            .and_then(|x| x.as_str())
            .unwrap_or("Lucida Console")
            .to_string();
        let points = font_points(v.get("size"), 10.0);
        let style = FontFaceStyle::from_name(
            v.get("style").and_then(|x| x.as_str()),
            FontFaceStyle::Regular,
        );
        Self {
            family,
            size_points: points,
            style,
        }
    }
}

fn font_points(v: Option<&Value>, fallback: f64) -> f64 {
    let points = value_number(v, fallback);
    if points.is_finite()
        && (EditorFont::MINIMUM_SIZE_POINTS..=EditorFont::MAXIMUM_SIZE_POINTS).contains(&points)
    {
        points
    } else {
        fallback
    }
}

fn value_number(v: Option<&Value>, fallback: f64) -> f64 {
    match v {
        Some(Value::Number(n)) => n.as_f64().unwrap_or(fallback),
        _ => fallback,
    }
}
fn value_flag(v: Option<&Value>, fallback: bool) -> bool {
    match v {
        Some(Value::Bool(b)) => *b,
        _ => fallback,
    }
}
fn value_text<'a>(v: Option<&'a Value>, fallback: &'a str) -> &'a str {
    match v {
        Some(Value::String(s)) => s.as_str(),
        _ => fallback,
    }
}

/// Header, footer and margins from File > Page Setup. Margins are in inches.
#[derive(Debug, Clone, PartialEq)]
pub struct PageSetup {
    pub header: String,
    pub footer: String,
    pub left_inches: f64,
    pub top_inches: f64,
    pub right_inches: f64,
    pub bottom_inches: f64,
}

impl Default for PageSetup {
    fn default() -> Self {
        Self {
            header: "&f".to_string(),
            footer: "Page &p".to_string(),
            left_inches: 0.75,
            top_inches: 1.0,
            right_inches: 0.75,
            bottom_inches: 1.0,
        }
    }
}

impl PageSetup {
    pub const MAXIMUM_MARGIN_INCHES: f64 = 6.0;

    /// Why these margins cannot be used, or an empty string when they can.
    pub fn margin_problem(&self) -> &'static str {
        for m in [
            self.left_inches,
            self.top_inches,
            self.right_inches,
            self.bottom_inches,
        ] {
            if !m.is_finite() || !(0.0..=Self::MAXIMUM_MARGIN_INCHES).contains(&m) {
                return "Each margin must be from 0 to 6 inches.";
            }
        }
        if self.left_inches + self.right_inches > 8.5 - 1.0 {
            return "The left and right margins leave no room to print.";
        }
        if self.top_inches + self.bottom_inches > 11.0 - 1.0 {
            return "The top and bottom margins leave no room to print.";
        }
        ""
    }
    pub fn to_json(&self) -> Value {
        json!({ "header": self.header, "footer": self.footer, "left": self.left_inches,
                "top": self.top_inches, "right": self.right_inches, "bottom": self.bottom_inches })
    }
    pub fn from_json(v: &Value) -> Self {
        let loaded = Self {
            header: value_text(v.get("header"), "&f").to_string(),
            footer: value_text(v.get("footer"), "Page &p").to_string(),
            left_inches: inches(v.get("left"), 0.75),
            top_inches: inches(v.get("top"), 1.0),
            right_inches: inches(v.get("right"), 0.75),
            bottom_inches: inches(v.get("bottom"), 1.0),
        };
        if loaded.margin_problem().is_empty() {
            loaded
        } else {
            Self {
                header: loaded.header,
                footer: loaded.footer,
                ..Self::default()
            }
        }
    }
}

fn inches(v: Option<&Value>, fallback: f64) -> f64 {
    let x = value_number(v, fallback);
    if x.is_finite() && (0.0..=PageSetup::MAXIMUM_MARGIN_INCHES).contains(&x) {
        x
    } else {
        fallback
    }
}

/// Everything Notepad remembers between runs.
#[derive(Debug, Clone, PartialEq)]
pub struct NotepadSettings {
    pub word_wrap: bool,
    pub status_bar_visible: bool,
    pub font: EditorFont,
    pub page_setup: PageSetup,
    pub last_directory: String,
    pub window_width: f64,
    pub window_height: f64,
    pub window_x: Option<i64>,
    pub window_y: Option<i64>,
    pub dark_mode: bool,
    /// Manual UI scale override (0.5..=4.0), or 0.0 to follow the display.
    pub ui_scale: f64,
}

impl Default for NotepadSettings {
    fn default() -> Self {
        Self {
            word_wrap: true,
            status_bar_visible: true,
            font: EditorFont::default(),
            page_setup: PageSetup::default(),
            last_directory: String::new(),
            window_width: 600.0,
            window_height: 404.0,
            window_x: None,
            window_y: None,
            dark_mode: false,
            ui_scale: 0.0,
        }
    }
}

impl NotepadSettings {
    pub const MINIMUM_WINDOW_WIDTH: f64 = 400.0;
    pub const MINIMUM_WINDOW_HEIGHT: f64 = 310.0;
    pub const MINIMUM_UI_SCALE: f64 = 0.5;
    pub const MAXIMUM_UI_SCALE: f64 = 4.0;

    pub fn has_window_position(&self) -> bool {
        self.window_x.is_some() && self.window_y.is_some()
    }

    pub fn to_json(&self) -> Value {
        let mut data = json!({
            "wordWrap": self.word_wrap,
            "statusBarVisible": self.status_bar_visible,
            "font": self.font.to_json(),
            "pageSetup": self.page_setup.to_json(),
            "lastDirectory": if self.last_directory.is_empty() { Value::Null } else { json!(self.last_directory) },
            "windowWidth": self.window_width,
            "windowHeight": self.window_height,
            "darkMode": self.dark_mode,
        });
        if self.has_window_position() {
            data["windowX"] = json!(self.window_x);
            data["windowY"] = json!(self.window_y);
        }
        if self.ui_scale > 0.0 {
            data["uiScale"] = json!(self.ui_scale);
        }
        data
    }

    pub fn from_json(v: &Value) -> Self {
        let (window_x, window_y) = match (
            window_coord(v.get("windowX")),
            window_coord(v.get("windowY")),
        ) {
            (Some(x), Some(y)) => (Some(x), Some(y)),
            _ => (None, None),
        };
        Self {
            word_wrap: value_flag(v.get("wordWrap"), true),
            status_bar_visible: value_flag(v.get("statusBarVisible"), true),
            font: v
                .get("font")
                .filter(|f| f.is_object())
                .map(EditorFont::from_json)
                .unwrap_or_default(),
            page_setup: v
                .get("pageSetup")
                .filter(|p| p.is_object())
                .map(PageSetup::from_json)
                .unwrap_or_default(),
            last_directory: value_text(v.get("lastDirectory"), "").to_string(),
            window_width: window_side(v.get("windowWidth"), 600.0, Self::MINIMUM_WINDOW_WIDTH),
            window_height: window_side(v.get("windowHeight"), 404.0, Self::MINIMUM_WINDOW_HEIGHT),
            window_x,
            window_y,
            dark_mode: value_flag(v.get("darkMode"), false),
            ui_scale: scale_value(v.get("uiScale")),
        }
    }
}

fn window_side(v: Option<&Value>, fallback: f64, minimum: f64) -> f64 {
    let side = value_number(v, fallback);
    if !side.is_finite() {
        return fallback;
    }
    side.clamp(minimum, 8192.0)
}

fn window_coord(v: Option<&Value>) -> Option<i64> {
    let n = match v {
        Some(Value::Number(n)) => n.as_f64()?,
        _ => return None,
    };
    if !n.is_finite() || n.abs() > 32768.0 {
        return None;
    }
    Some(n.round() as i64)
}

fn scale_value(v: Option<&Value>) -> f64 {
    let n = match v {
        Some(Value::Number(n)) => n.as_f64().unwrap_or(0.0),
        _ => return 0.0,
    };
    if !n.is_finite()
        || !(NotepadSettings::MINIMUM_UI_SCALE..=NotepadSettings::MAXIMUM_UI_SCALE).contains(&n)
    {
        return 0.0;
    }
    n
}

#[cfg(test)]
mod tests {
    use super::*;
    #[test]
    fn round_trips_and_tolerates_damage() {
        let s = NotepadSettings::default();
        let back = NotepadSettings::from_json(&s.to_json());
        assert_eq!(back, s);
        let damaged = json!({"wordWrap": "yes", "windowWidth": 10, "uiScale": 99.0,
            "font": {"family": 3, "size": -5, "style": "nope"},
            "pageSetup": {"left": 9.0, "right": 9.0}});
        let s = NotepadSettings::from_json(&damaged);
        assert!(s.word_wrap);
        assert_eq!(s.window_width, NotepadSettings::MINIMUM_WINDOW_WIDTH);
        assert_eq!(s.ui_scale, 0.0);
        assert_eq!(s.font, EditorFont::default());
        assert_eq!(s.page_setup.left_inches, 0.75);
    }
    #[test]
    fn boundary_values_are_kept_or_rejected_as_documented() {
        // A window position needs both coordinates, in range, and rounds.
        let s = NotepadSettings::from_json(&json!({"windowX": 10}));
        assert_eq!((s.window_x, s.window_y), (None, None));
        assert!(s.to_json().get("windowX").is_none());
        let s = NotepadSettings::from_json(&json!({"windowX": 40000, "windowY": 5}));
        assert_eq!((s.window_x, s.window_y), (None, None));
        let s = NotepadSettings::from_json(&json!({"windowX": -5.4, "windowY": 2.6}));
        assert_eq!((s.window_x, s.window_y), (Some(-5), Some(3)));
        // The manual scale range is inclusive; outside it means "follow display".
        for (given, kept) in [(0.5, 0.5), (4.0, 4.0), (0.49, 0.0), (4.01, 0.0)] {
            let s = NotepadSettings::from_json(&json!({"uiScale": given}));
            assert_eq!(s.ui_scale, kept, "uiScale {given}");
        }
        assert!(NotepadSettings::default()
            .to_json()
            .get("uiScale")
            .is_none());
        let s = NotepadSettings {
            ui_scale: 2.0,
            ..NotepadSettings::default()
        };
        assert_eq!(NotepadSettings::from_json(&s.to_json()).ui_scale, 2.0);
        // Font sizes at the limits are kept; just outside falls back to 10.
        for (given, kept) in [(1.0, 1.0), (1638.0, 1638.0), (1639.0, 10.0), (0.5, 10.0)] {
            let f = EditorFont::from_json(&json!({"size": given}));
            assert_eq!(f.size_points, kept, "font size {given}");
        }
        // Margins that exactly fill the printable bound are usable.
        let p = PageSetup {
            left_inches: 3.75,
            right_inches: 3.75,
            ..PageSetup::default()
        };
        assert_eq!(p.margin_problem(), "");
        let p = PageSetup {
            left_inches: 3.76,
            right_inches: 3.75,
            ..PageSetup::default()
        };
        assert!(!p.margin_problem().is_empty());
        // An empty last directory is stored as null and reads back empty.
        let s = NotepadSettings::default();
        assert!(s.to_json()["lastDirectory"].is_null());
        assert_eq!(NotepadSettings::from_json(&s.to_json()).last_directory, "");
    }
}
