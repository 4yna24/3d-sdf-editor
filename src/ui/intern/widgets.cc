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
static constexpr ImGuiTreeNodeFlags TREE_FLAGS = ImGuiTreeNodeFlags_SpanAvailWidth;

/* The id is passed to ImGui as the node's id (the "pointer id" overload). Wrapping the call in
 * PushID/PopID would be wrong: an open node pushes its own id, and PopID would remove that. */
static const void *tree_id(int id)
{
  return reinterpret_cast<const void *>(static_cast<intptr_t>(id));
}

bool begin_tree(const std::string &label, int id)
{
  return ImGui::TreeNodeEx(
      tree_id(id), TREE_FLAGS | ImGuiTreeNodeFlags_DefaultOpen, "%s", label.c_str());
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
  return ImGui::IsItemClicked(ImGuiMouseButton_Left);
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
  else {
    /* TODO(roadmap 4): bool (checkbox), int, string (text field), enum (dropdown), color. */
    row_label(desc.label.c_str());
    ImGui::TextDisabled("(no widget yet)");
  }
  if (!desc.tooltip.empty()) {
    tooltip(desc.tooltip);
  }
  ImGui::PopID();
  return changed;
}

}  // namespace ui
