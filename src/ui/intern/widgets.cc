#include "ui/widgets.hh"

#include <algorithm>
#include <cfloat>
#include <cstdint>

#include <imgui.h>

namespace ui {

/* Regions are ImGui windows placed exactly on our rectangles. The user cannot move them. */
static constexpr ImGuiWindowFlags REGION_FLAGS =
    ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings |
    ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoFocusOnAppearing;

static bool g_menu_bar_open = false;

static void place_next_window(const base::Rect &r)
{
  ImGui::SetNextWindowPos({r.x, r.y});
  ImGui::SetNextWindowSize({r.w, r.h});
}

void begin_header(const char *id, const base::Rect &rect)
{
  place_next_window(rect);
  ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, {4.0f, 0.0f});
  ImGui::Begin(id, nullptr, REGION_FLAGS | ImGuiWindowFlags_MenuBar);
  ImGui::PopStyleVar();
  g_menu_bar_open = ImGui::BeginMenuBar();
}

void end_header()
{
  if (g_menu_bar_open) {
    ImGui::EndMenuBar();
    g_menu_bar_open = false;
  }
  ImGui::End();
}

void begin_region(const char *id, const base::Rect &rect)
{
  place_next_window(rect);
  ImGui::Begin(id, nullptr, REGION_FLAGS);
}

void end_region()
{
  ImGui::End();
}

void label(const std::string &text)
{
  ImGui::TextUnformatted(text.c_str());
}

void label_dim(const std::string &text)
{
  ImGui::TextDisabled("%s", text.c_str());
}

void centered_label(const std::string &text)
{
  const ImVec2 size = ImGui::GetWindowSize();
  const ImVec2 text_size = ImGui::CalcTextSize(text.c_str());
  ImGui::SetCursorPos({std::max(0.0f, (size.x - text_size.x) * 0.5f),
                       std::max(0.0f, (size.y - text_size.y) * 0.5f)});
  ImGui::TextDisabled("%s", text.c_str());
}

void same_line()
{
  ImGui::SameLine();
}

void push_id(int id)
{
  ImGui::PushID(id);
}

void pop_id()
{
  ImGui::PopID();
}

void align_right(float width)
{
  const float x = ImGui::GetWindowWidth() - width - ImGui::GetStyle().WindowPadding.x;
  if (x > ImGui::GetCursorPosX()) {
    ImGui::SetCursorPosX(x);
  }
}

float button_width(const std::string &label)
{
  const ImGuiStyle &style = ImGui::GetStyle();
  return ImGui::CalcTextSize(label.c_str(), nullptr, true).x + style.FramePadding.x * 2.0f +
         style.ItemSpacing.x;
}

bool button(const std::string &label)
{
  return ImGui::Button(label.c_str());
}

bool toggle(const std::string &label, bool active, float width)
{
  if (active) {
    ImGui::PushStyleColor(ImGuiCol_Button, ImGui::GetStyleColorVec4(ImGuiCol_ButtonActive));
  }
  const bool clicked = ImGui::Button(label.c_str(), {width, 0.0f});
  if (active) {
    ImGui::PopStyleColor();
  }
  return clicked;
}

bool begin_menu(const std::string &label, bool enabled)
{
  return ImGui::BeginMenu(label.c_str(), enabled);
}

bool menu_item(const std::string &label, const std::string &shortcut, bool enabled, bool checked)
{
  return ImGui::MenuItem(
      label.c_str(), shortcut.empty() ? nullptr : shortcut.c_str(), checked, enabled);
}

void menu_separator()
{
  ImGui::Separator();
}

void end_menu()
{
  ImGui::EndMenu();
}

/* Rows fill the whole width, as in Blender, so they are easy to click. */
/* AllowOverlap: a widget at the row's end (the eye) gets its own clicks. */
static constexpr ImGuiTreeNodeFlags TREE_FLAGS = ImGuiTreeNodeFlags_SpanAvailWidth |
                                                 ImGuiTreeNodeFlags_AllowOverlap;

/* The id is passed to ImGui as the node's id (the "pointer id" overload). Wrapping the call in
 * PushID/PopID would be wrong: an open node pushes its own id, and PopID would remove that. */
static const void *tree_id(int id)
{
  return reinterpret_cast<const void *>(static_cast<intptr_t>(id));
}

bool begin_tree(const std::string &label, int id, bool selected)
{
  ImGuiTreeNodeFlags flags = TREE_FLAGS | ImGuiTreeNodeFlags_DefaultOpen |
                             ImGuiTreeNodeFlags_OpenOnArrow;
  if (selected) {
    flags |= ImGuiTreeNodeFlags_Selected;
  }
  return ImGui::TreeNodeEx(tree_id(id), flags, "%s", label.c_str());
}

void end_tree()
{
  ImGui::TreePop();
}

bool tree_item(const std::string &label, int id, bool selected)
{
  ImGuiTreeNodeFlags flags = TREE_FLAGS | ImGuiTreeNodeFlags_Leaf |
                             ImGuiTreeNodeFlags_NoTreePushOnOpen;
  if (selected) {
    flags |= ImGuiTreeNodeFlags_Selected;
  }
  ImGui::TreeNodeEx(tree_id(id), flags, "%s", label.c_str());
  return item_clicked();
}

bool eye_toggle(int id, bool open)
{
  const float size = ImGui::GetTextLineHeight();
  ImGui::SameLine();
  align_right(size);
  ImGui::PushID(id);
  const bool clicked = ImGui::InvisibleButton("##eye", {size, size});
  ImGui::PopID();
  if (ImGui::IsItemHovered()) {
    ImGui::SetTooltip("Show / hide in the viewport");
  }

  /* An eye drawn with lines: open = outline + pupil, closed = a lid curve, dimmed. */
  ImDrawList *draw = ImGui::GetWindowDrawList();
  const ImVec2 min = ImGui::GetItemRectMin();
  const ImVec2 c{min.x + size * 0.5f, min.y + size * 0.5f};
  const float r = size * 0.4f;
  const ImU32 color = ImGui::GetColorU32(open ? ImGuiCol_Text : ImGuiCol_TextDisabled);
  if (open) {
    draw->AddEllipse(c, {r, r * 0.55f}, color, 0.0f, 0, 1.2f);
    draw->AddCircleFilled(c, r * 0.28f, color);
  }
  else {
    /* An arc below a point above the eye: from 45° to 135°, the lower part of a circle. */
    draw->PathArcTo({c.x, c.y - r * 0.9f}, r * 1.1f, 0.785f, 2.356f);
    draw->PathStroke(color, 0, 1.2f);
  }
  return clicked;
}

static bool mouse_was_dragged()
{
  const ImGuiIO &io = ImGui::GetIO();
  return io.MouseDragMaxDistanceSqr[ImGuiMouseButton_Left] >
         io.MouseDragThreshold * io.MouseDragThreshold;
}

bool item_clicked()
{
  /* A row becomes "active" while the button is held on it; it stops being active on release. */
  return ImGui::IsItemDeactivated() && !mouse_was_dragged() &&
         ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenBlockedByActiveItem);
}

bool item_double_clicked()
{
  return ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left);
}

bool empty_space(const char *id)
{
  ImVec2 size = ImGui::GetContentRegionAvail();
  size.x = std::max(size.x, 1.0f);
  size.y = std::max(size.y, ImGui::GetFrameHeight());
  ImGui::InvisibleButton(id, size, ImGuiButtonFlags_MouseButtonLeft);
  return item_clicked();
}

void open_popup(const char *id)
{
  ImGui::OpenPopup(id); /* ImGui places it at the mouse. */
}

bool begin_popup(const char *id)
{
  return ImGui::BeginPopup(id);
}

void end_popup()
{
  ImGui::EndPopup();
}

bool begin_context_menu()
{
  return ImGui::BeginPopupContextItem();
}

void end_context_menu()
{
  ImGui::EndPopup();
}

EditResult rename_field(std::string &text, bool start)
{
  /* ImGui edits a char array. Copy in and out every frame; while the field is active ImGui keeps
   * its own copy, so nothing is lost. */
  char buffer[256];
  const size_t n = std::min(text.size(), sizeof(buffer) - 1);
  text.copy(buffer, n);
  buffer[n] = '\0';

  if (start) {
    ImGui::SetKeyboardFocusHere();
  }
  ImGui::SetNextItemWidth(-FLT_MIN);
  ImGui::InputText("##rename",
                   buffer,
                   sizeof(buffer),
                   ImGuiInputTextFlags_AutoSelectAll | ImGuiInputTextFlags_EnterReturnsTrue);
  text = buffer;
  if (ImGui::IsItemDeactivated()) {
    return ImGui::IsKeyPressed(ImGuiKey_Escape, false) ? EditResult::Cancel : EditResult::Confirm;
  }
  return EditResult::Editing;
}

void drag_source(const char *type, int id, const std::string &label)
{
  if (ImGui::BeginDragDropSource(ImGuiDragDropFlags_None)) {
    ImGui::SetDragDropPayload(type, &id, sizeof(id));
    ImGui::TextUnformatted(label.c_str());
    ImGui::EndDragDropSource();
  }
}

Drop drop_target(std::initializer_list<const char *> types)
{
  Drop drop;
  if (!ImGui::BeginDragDropTarget()) {
    return drop;
  }
  for (const char *type : types) {
    if (const ImGuiPayload *payload = ImGui::AcceptDragDropPayload(type)) {
      drop.type = type;
      drop.id = *static_cast<const int *>(payload->Data);
      break;
    }
  }
  ImGui::EndDragDropTarget();
  return drop;
}

void spacing()
{
  ImGui::Spacing();
}

void tooltip(const std::string &text)
{
  if (ImGui::IsItemHovered()) {
    ImGui::SetTooltip("%s", text.c_str());
  }
}

bool shift_down()
{
  return ImGui::GetIO().KeyShift;
}

void begin_column(const char *id, float width)
{
  ImGui::BeginChild(id, {width, 0.0f});
}

void end_column()
{
  ImGui::EndChild();
}

void image(const gpu::Texture &texture, const base::Rect &rect)
{
  /* OpenGL images start at the bottom row, ImGui at the top: flip v. */
  ImGui::GetWindowDrawList()->AddImage(ImTextureID(texture.id()),
                                       {rect.x, rect.y},
                                       {rect.x + rect.w, rect.y + rect.h},
                                       {0.0f, 1.0f},
                                       {1.0f, 0.0f});
}

base::vec2 mouse_position()
{
  const ImVec2 p = ImGui::GetMousePos();
  return {p.x, p.y};
}

static std::vector<ImVec2> to_imgui(const std::vector<base::vec2> &points)
{
  std::vector<ImVec2> out;
  out.reserve(points.size());
  for (const base::vec2 &p : points) {
    out.push_back({p.x, p.y});
  }
  return out;
}

static ImU32 to_color(base::vec4 c)
{
  return ImGui::GetColorU32(ImVec4{c.r, c.g, c.b, c.a});
}

void draw_polyline(const std::vector<base::vec2> &points, base::vec4 color, float thickness,
                   bool closed)
{
  const std::vector<ImVec2> p = to_imgui(points);
  ImGui::GetWindowDrawList()->AddPolyline(
      p.data(), int(p.size()), to_color(color), closed ? ImDrawFlags_Closed : 0, thickness);
}

void draw_convex(const std::vector<base::vec2> &points, base::vec4 color)
{
  const std::vector<ImVec2> p = to_imgui(points);
  ImGui::GetWindowDrawList()->AddConvexPolyFilled(p.data(), int(p.size()), to_color(color));
}

int toolbar(base::vec2 pos, const std::vector<std::string> &labels, int active)
{
  float width = 0.0f;
  for (const std::string &label : labels) {
    width = std::max(width, ImGui::CalcTextSize(label.c_str()).x);
  }
  width += ImGui::GetStyle().FramePadding.x * 2.0f;
  int clicked = -1;
  for (int i = 0; i < int(labels.size()); i++) {
    ImGui::SetCursorScreenPos({pos.x, pos.y + i * ImGui::GetFrameHeightWithSpacing()});
    if (toggle(labels[i], i == active, width)) {
      clicked = i;
    }
  }
  return clicked;
}

static int g_overlay_hovered_frame = -1;

bool begin_overlay_panel(const char *id, const base::Rect &rect, const std::string &title)
{
  const float margin = 8.0f;
  /* A fixed width, as Blender's: number fields fill the width, so a panel sized to its content
   * would shrink them to nothing. The height follows the content. */
  const float width = std::min(ImGui::GetFontSize() * 20.0f, rect.w - 2.0f * margin);
  ImGui::SetNextWindowPos({rect.x + margin, rect.y + rect.h - margin}, ImGuiCond_Always, {0.0f, 1.0f});
  ImGui::SetNextWindowSizeConstraints({width, 0.0f}, {width, FLT_MAX});
  ImGui::Begin(id,
               nullptr,
               ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize |
                   ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoSavedSettings |
                   ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoScrollbar);
  return ImGui::CollapsingHeader(title.c_str(), ImGuiTreeNodeFlags_DefaultOpen);
}

void end_overlay_panel()
{
  if (ImGui::IsWindowHovered(ImGuiHoveredFlags_ChildWindows)) {
    g_overlay_hovered_frame = ImGui::GetFrameCount();
  }
  ImGui::End();
}

bool overlay_hovered()
{
  /* Events come between frames: the count is still the one of the frame drawn last. */
  return g_overlay_hovered_frame == ImGui::GetFrameCount();
}

float pixel_scale()
{
  return ImGui::GetIO().DisplayFramebufferScale.x;
}

bool panel(const std::string &label)
{
  return ImGui::CollapsingHeader(label.c_str(), ImGuiTreeNodeFlags_DefaultOpen);
}

/* ------------------------------------------------------------------------------------------ */
/* Properties. Laid out as in Blender: the label right-aligned in the left part of the row,
 * the field filling the rest. A vec3 is three rows: "Location X", "Y", "Z". */

static constexpr float LABEL_SHARE = 0.4f;

static void row_label(const char *text)
{
  const float label_width = ImGui::GetContentRegionAvail().x * LABEL_SHARE;
  const float text_width = ImGui::CalcTextSize(text).x;
  const float start = ImGui::GetCursorPosX();
  ImGui::AlignTextToFramePadding();
  ImGui::SetCursorPosX(start + std::max(0.0f, label_width - text_width));
  ImGui::TextUnformatted(text);
  ImGui::SameLine(start + label_width + ImGui::GetStyle().ItemSpacing.x);
  ImGui::SetNextItemWidth(-FLT_MIN);
}

/* One number field. Shown in degrees when the unit is Angle; `v` stays in radians. */
static bool float_field(const char *id, const props::PropertyDesc &desc, float &v)
{
  const bool angle = desc.unit == props::Unit::Angle;
  const float to_shown = angle ? 180.0f / glm::pi<float>() : 1.0f;
  const float speed = angle ? 1.0f : 0.01f;
  const char *format = angle                               ? "%.1f°"
                       : desc.unit == props::Unit::Length ? "%.3f m"
                                                           : "%.3f";
  float shown = v * to_shown;
  if (!ImGui::DragFloat(id,
                        &shown,
                        speed,
                        desc.min * to_shown,
                        desc.max * to_shown,
                        format,
                        ImGuiSliderFlags_AlwaysClamp)) {
    return false;
  }
  v = shown / to_shown;
  return true;
}

/* Few items: a row of buttons, one per item (Blender's "expanded" enum). Many: a dropdown. */
static bool enum_field(const props::PropertyDesc &desc, int &v)
{
  const int count = int(desc.items.size());
  if (count == 0) {
    return false;
  }
  bool changed = false;
  if (count <= 4) {
    const float spacing = ImGui::GetStyle().ItemSpacing.x * 0.25f;
    const float width = (ImGui::GetContentRegionAvail().x - spacing * float(count - 1)) / float(count);
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, {spacing, ImGui::GetStyle().ItemSpacing.y});
    for (int i = 0; i < count; i++) {
      if (i > 0) {
        ImGui::SameLine();
      }
      ImGui::PushID(i);
      if (toggle(desc.items[i].label, v == i, width) && v != i) {
        v = i;
        changed = true;
      }
      if (!desc.items[i].tooltip.empty()) {
        tooltip(desc.items[i].tooltip);
      }
      ImGui::PopID();
    }
    ImGui::PopStyleVar();
    return changed;
  }
  const char *current = v >= 0 && v < count ? desc.items[v].label.c_str() : "";
  if (ImGui::BeginCombo("##value", current)) {
    for (int i = 0; i < count; i++) {
      if (ImGui::Selectable(desc.items[i].label.c_str(), v == i) && v != i) {
        v = i;
        changed = true;
      }
    }
    ImGui::EndCombo();
  }
  return changed;
}

bool property(const props::PropertyDesc &desc, props::Value &value)
{
  bool changed = false;
  ImGui::PushID(desc.id.c_str());
  if (float *f = std::get_if<float>(&value)) {
    row_label(desc.label.c_str());
    changed = float_field("##value", desc, *f);
  }
  else if (base::vec3 *v = std::get_if<base::vec3>(&value)) {
    static const char *axes[3] = {"X", "Y", "Z"};
    static const char *ids[3] = {"##x", "##y", "##z"};
    for (int i = 0; i < 3; i++) {
      const std::string text = i == 0 ? desc.label + " X" : axes[i];
      row_label(text.c_str());
      changed |= float_field(ids[i], desc, (*v)[i]);
    }
  }
  else if (bool *b = std::get_if<bool>(&value)) {
    row_label(desc.label.c_str());
    changed = ImGui::Checkbox("##value", b);
  }
  else if (int *i = std::get_if<int>(&value); i && desc.type == props::Type::Enum) {
    row_label(desc.label.c_str());
    changed = enum_field(desc, *i);
  }
  else if (int *i = std::get_if<int>(&value); i && desc.type == props::Type::Int) {
    row_label(desc.label.c_str());
    changed = ImGui::DragInt("##value", i, 0.1f, int(desc.min), int(desc.max), "%d",
                             ImGuiSliderFlags_AlwaysClamp);
  }
  else if (std::string *text = std::get_if<std::string>(&value)) {
    row_label(desc.label.c_str());
    changed = text_field("##value", *text);
  }
  else {
    /* TODO(roadmap 4): color. Pointers: pointer_property(). */
    row_label(desc.label.c_str());
    ImGui::TextDisabled("(no widget yet)");
  }
  if (!desc.tooltip.empty()) {
    tooltip(desc.tooltip);
  }
  ImGui::PopID();
  return changed;
}

bool pointer_property(const props::PropertyDesc &desc, int &id, const std::vector<Choice> &choices)
{
  ImGui::PushID(desc.id.c_str());
  row_label(desc.label.c_str());
  const char *current = "";
  for (const Choice &c : choices) {
    if (c.id == id) {
      current = c.label.c_str();
    }
  }
  bool changed = false;
  if (ImGui::BeginCombo("##value", current)) {
    if (ImGui::Selectable("None", id == 0) && id != 0) {
      id = 0;
      changed = true;
    }
    for (const Choice &c : choices) {
      ImGui::PushID(c.id);
      if (ImGui::Selectable(c.label.c_str(), c.id == id) && c.id != id) {
        id = c.id;
        changed = true;
      }
      ImGui::PopID();
    }
    if (choices.empty()) {
      ImGui::TextDisabled("Nothing to choose");
    }
    ImGui::EndCombo();
  }
  if (!desc.tooltip.empty()) {
    tooltip(desc.tooltip);
  }
  ImGui::PopID();
  return changed;
}

bool panel_header(const char *id, bool open)
{
  ImGui::SetNextItemOpen(open, ImGuiCond_Always);
  return ImGui::CollapsingHeader(id, ImGuiTreeNodeFlags_AllowOverlap);
}

float available_width()
{
  return ImGui::GetContentRegionAvail().x;
}

bool checkbox(const char *id, bool &value)
{
  return ImGui::Checkbox(id, &value);
}

bool text_field(const char *id, std::string &text, float width)
{
  char buffer[256];
  const size_t n = std::min(text.size(), sizeof(buffer) - 1);
  text.copy(buffer, n);
  buffer[n] = '\0';
  ImGui::SetNextItemWidth(width > 0.0f ? width : -FLT_MIN);
  ImGui::InputText(id, buffer, sizeof(buffer));
  const bool done = ImGui::IsItemDeactivatedAfterEdit() && !ImGui::IsKeyPressed(ImGuiKey_Escape);
  if (done && text != buffer) {
    text = buffer;
    return true;
  }
  return false;
}

bool small_button(const std::string &label)
{
  return ImGui::SmallButton(label.c_str());
}

float small_button_width(const std::string &label)
{
  return ImGui::CalcTextSize(label.c_str(), nullptr, true).x +
         ImGui::GetStyle().FramePadding.x * 2.0f + ImGui::GetStyle().ItemSpacing.x;
}

bool begin_dropdown(const std::string &label, float width)
{
  const std::string popup = label + "##dropdown";
  if (ImGui::Button(label.c_str(), {width < 0.0f ? -FLT_MIN : width, 0.0f})) {
    ImGui::OpenPopup(popup.c_str());
  }
  /* Right below the button, as Blender's menus. */
  const ImVec2 below{ImGui::GetItemRectMin().x, ImGui::GetItemRectMax().y};
  if (!ImGui::IsPopupOpen(popup.c_str())) {
    return false;
  }
  ImGui::SetNextWindowPos(below, ImGuiCond_Appearing);
  return ImGui::BeginPopup(popup.c_str());
}

void end_dropdown()
{
  ImGui::EndPopup();
}

bool begin_menu_columns(const char *id, int count)
{
  return ImGui::BeginTable(id, std::max(count, 1), ImGuiTableFlags_SizingFixedFit);
}

void next_menu_column()
{
  ImGui::TableNextColumn();
}

void end_menu_columns()
{
  ImGui::EndTable();
}

void menu_heading(const std::string &label)
{
  ImGui::TextDisabled("%s", label.c_str());
  ImGui::Separator();
}

}  // namespace ui
