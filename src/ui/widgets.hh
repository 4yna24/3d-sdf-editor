#pragma once

/* Widgets for editors. Every function draws into the region begun last. */

#include <string>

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

/** A collapsible panel ("Transform"). True while open; no end call needed. */
bool panel(const std::string &label);

/** The right widget for a property, chosen from its description: a float is a number field,
 * a vec3 three of them (X, Y, Z), Unit::Angle is shown in degrees. True when the user changed
 * `value` this frame. The caller then runs "props.set"; this function changes no data. */
bool property(const props::PropertyDesc &desc, props::Value &value);

/* Menus. begin_menu() is true while the menu is open; call end_menu() only then. */
bool begin_menu(const std::string &label, bool enabled = true);
bool menu_item(const std::string &label,
               const std::string &shortcut = {},
               bool enabled = true,
               bool checked = false);
void menu_separator();
void end_menu();

/* Trees (Outliner). begin_tree() is true while the branch is open; call end_tree() only then.
 * `id` keeps rows apart when two have the same label. */
bool begin_tree(const std::string &label, int id);
void end_tree();
/** One row without children. Drawn highlighted when `selected`. True when clicked. */
bool tree_item(const std::string &label, int id, bool selected);

}  // namespace ui
