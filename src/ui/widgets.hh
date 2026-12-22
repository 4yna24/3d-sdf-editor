#pragma once

/* Widgets for editors. Every function draws into the region begun last. */

#include <initializer_list>
#include <string>
#include <vector>

#include "base/rect.hh"
#include "gpu/texture.hh"
#include "props/props.hh"

namespace ui {

/* Regions: the rectangles of an area. Calls between begin and end draw inside. */
void begin_header(const char *id, const base::Rect &rect); /* One line: menus and buttons. */
void end_header();
void begin_region(const char *id, const base::Rect &rect); /* The main part of an area. */
void end_region();

void label(const std::string &text);
void label_dim(const std::string &text);
void centered_label(const std::string &text); /* In the middle of the region. Placeholders. */
void same_line();
/** Keep widgets of repeated blocks apart (two modifier panels both have a "##name" field). */
void push_id(int id);
void pop_id();

/** Move to the right edge so that `width` still fits. Use button_width() to measure. */
void align_right(float width);
float button_width(const std::string &label);

bool button(const std::string &label);
/** A button that shows whether it is on. `width` 0 = fit the label. */
bool toggle(const std::string &label, bool active, float width = 0.0f);
void spacing();
/** Shown while the mouse is over the widget drawn last. */
void tooltip(const std::string &text);
/** Shift is held now (e.g. Shift+click to extend a selection). */
bool shift_down();

/* Columns side by side: begin_column(), end_column(), same_line(), begin_column(), ...
 * `width` 0 = the rest of the width. */
void begin_column(const char *id, float width);
void end_column();

/** Show a texture filling `rect` (window units), e.g. the viewport image. Not a widget: the
 * mouse goes past it to the editor's keymap. */
void image(const gpu::Texture &texture, const base::Rect &rect);
/** Window units → pixels. 2 on a HiDPI screen. An image for `rect` needs rect.w * this pixels. */
float pixel_scale();
/** Where the mouse is, in window units. */
base::vec2 mouse_position();

/* Drawing on top of the region begun last (gizmos). Window units; colors 0..1.
 * Not widgets: the mouse goes past them to the editor's keymap. */
void draw_polyline(const std::vector<base::vec2> &points, base::vec4 color, float thickness,
                   bool closed = false);
void draw_convex(const std::vector<base::vec2> &points, base::vec4 color); /* filled */

/** A column of buttons at `pos` (window units), all as wide as the widest, the `active` one
 * shown pressed: Blender's toolbar. Returns the index clicked, or -1. */
int toolbar(base::vec2 pos, const std::vector<std::string> &labels, int active);

/** A small floating panel in the bottom left corner of `rect` with an open/close title: Blender's
 * "Adjust Last Operation". True while open: draw its widgets. Always call end_overlay_panel(). */
bool begin_overlay_panel(const char *id, const base::Rect &rect, const std::string &title);
void end_overlay_panel();
/** The mouse was over an overlay panel when it was last drawn (ui::wants_mouse() asks). */
bool overlay_hovered();

/** A collapsible panel ("Transform"). True while open; no end call needed. */
bool panel(const std::string &label);

/** The right widget for a property, chosen from its description: a float is a number field,
 * a vec3 three of them (X, Y, Z), Unit::Angle is shown in degrees, a bool a checkbox, an enum a
 * row of buttons (a dropdown when it has many items), a string a text field. True when the user
 * changed `value` this frame. The caller then runs "props.set"; this function changes no data.
 * Type::Pointer needs a list to choose from: use pointer_property(). */
bool property(const props::PropertyDesc &desc, props::Value &value);

/** One thing a pointer property can point at. */
struct Choice {
  int id = 0;
  std::string label;
};
/** A Type::Pointer property: a dropdown of `choices` plus "None" (id 0), as Blender's object
 * field. True when the user picked another one. */
bool pointer_property(const props::PropertyDesc &desc, int &id, const std::vector<Choice> &choices);

/* Panels with widgets on their header line (Blender's modifier panels):
 *   open = panel_header("##mod1", open); same_line(); checkbox(...); same_line(); text_field(...)
 * `open` comes from the data; the result is the state after this frame's click. */
bool panel_header(const char *id, bool open);
/** The width left on this line. */
float available_width();
bool checkbox(const char *id, bool &value);
/** A one-line text field. True when the user finished editing (Enter or clicking away) and the
 * text changed. Esc puts the old text back. `width` 0 = the rest of the line. */
bool text_field(const char *id, std::string &text, float width = 0.0f);
/** A button that fits on a header line. */
bool small_button(const std::string &label);
float small_button_width(const std::string &label);

/** A button that opens a popup below it. True while it is open: draw its contents, then call
 * end_dropdown(). `width` 0 = fit the label, -1 = the whole line. */
bool begin_dropdown(const std::string &label, float width = 0.0f);
void end_dropdown();

/* Columns inside a popup or menu, Blender's Add Modifier panel: one column per category.
 * if (begin_menu_columns()) { for each column: next_menu_column(), menu_heading(), items;
 * end_menu_columns(); } */
bool begin_menu_columns(const char *id, int count);
void next_menu_column();
void end_menu_columns();
void menu_heading(const std::string &label);

/* A menu that pops up at the mouse (Shift+A). open_popup() once; then every frame
 * if (begin_popup(id)) { items; end_popup(); }. begin_popup() is false once it was closed. */
void open_popup(const char *id);
bool begin_popup(const char *id);
void end_popup();

/* Menus. begin_menu() is true while the menu is open; call end_menu() only then. */
bool begin_menu(const std::string &label, bool enabled = true);
bool menu_item(const std::string &label,
               const std::string &shortcut = {},
               bool enabled = true,
               bool checked = false);
void menu_separator();
void end_menu();

/* Trees (Outliner). begin_tree() is true while the branch is open; call end_tree() only then.
 * `id` keeps rows apart when two have the same label. The arrow opens and closes a branch;
 * clicking the label does not, so the row can be selected. */
bool begin_tree(const std::string &label, int id, bool selected = false);
void end_tree();
/** One row without children. Drawn highlighted when `selected`. True when clicked. */
bool tree_item(const std::string &label, int id, bool selected);
/** An eye icon at the right end of the row drawn last (open or closed), as Blender's Outliner
 * shows. True when clicked. `id` keeps the rows' eyes apart. */
bool eye_toggle(int id, bool open);

/* Asking about the widget drawn last. */

/** Clicked: the left button went up over it and the mouse was not dragged. On release, not on
 * press, so pressing on a row and dragging it does not change the selection first. */
bool item_clicked();
bool item_double_clicked();

/** The rest of the region below the last widget, as one invisible widget, so the empty space can
 * take clicks, right clicks and drops. True when clicked. */
bool empty_space(const char *id);

/* Right click (context) menu of the widget drawn last. True while open: draw items with
 * menu_item() / begin_menu(), then call end_context_menu(). */
bool begin_context_menu();
void end_context_menu();

/** Text field for renaming in place. `start` = the first frame: it takes the keyboard focus and
 * selects all text. Enter or clicking elsewhere confirms, Esc cancels. */
enum class EditResult { Editing, Confirm, Cancel };
EditResult rename_field(std::string &text, bool start);

/* Drag and drop. `type` names what is dragged ("OUTLINER_OBJECT"); an int travels with it. */

/** Call after a widget: dragging it carries `id`. `label` is shown next to the mouse. */
void drag_source(const char *type, int id, const std::string &label);

struct Drop {
  std::string type; /* Empty = nothing was dropped. */
  int id = 0;
  explicit operator bool() const
  {
    return !type.empty();
  }
};
/** Call after a widget: something of one of `types` was dropped on it this frame. */
Drop drop_target(std::initializer_list<const char *> types);

}  // namespace ui
