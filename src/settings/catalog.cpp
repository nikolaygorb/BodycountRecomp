#include "catalog.h"

#include <algorithm>
#include <cmath>

#include <fmt/format.h>
#include <rex/cvar.h>
#include <rex/filesystem.h>

#include "../platform/language.h"
#include "entry.h"
#include "launcher/launcher_bindings.h"

namespace bodycount::settings
{
  namespace
  {
    using rex::launcher::Choice;
    using rex::launcher::Row;
    using rex::launcher::RowKind;

    // Upscaling, sharpening, anti-aliasing, filtering and the game's own. Renderer, API and adapter
    // stay in the launcher.
    constexpr std::string_view kGraphics[] = {
        "resolution_scale",       "native_resolution_scale", "native_temporal_upscaler",
        "native_scene_upscale",   "native_fsr_sharpness",    "native_frame_generation",
        "present_effect",         "present_fsr_sharpness_reduction",
        "present_cas_additional_sharpness", "swap_post_effect", "anisotropic_override",
        "bodycount_draw_distance"};

    // Rows of one rendering API; the native renderer is Vulkan's.
    bool ForThisBackend(const Row &row)
    {
      if (row.backend.empty())
        return true;
      if (rex::cvar::GetFlagByName("gpu_plugin") == "native")
        return row.backend == "vulkan";
      return row.backend == rex::cvar::GetFlagByName("graphics_backend");
    }

    bool Include(const Row &row)
    {
      // Buttons (bindings, logs, reset) and read-only rows are the launcher's.
      if (row.key.empty() || row.disabled || !row.action.empty() || !ForThisBackend(row))
        return false;
      if (row.key == "user_language" || row.page == "Game")
        return true;
      if (row.page == "Display")
        return row.key != "monitor";
      if (row.page == "Controls")
        return row.key != "input_backend";
      return row.page == "Graphics" && std::ranges::find(kGraphics, row.key) != std::end(kGraphics);
    }

    std::vector<Choice> SliderChoices(const Row &row)
    {
      std::vector<Choice> choices;
      const long count = std::clamp(std::lround((row.max - row.min) / row.step), 0L, 1000L);
      for (long index = 0; index <= count; ++index)
      {
        const double value = row.min + double(index) * row.step;
        choices.push_back(
            {row.integer ? fmt::format("{}", std::lround(value)) : fmt::format("{:.6g}", value),
             fmt::format("{:.{}f}{}", value, row.decimals, row.suffix), ""});
      }
      return choices;
    }

    void FillChoices(Row &row, const Capabilities &caps)
    {
      if (row.kind == RowKind::kToggle)
        row.choices = {{row.invert ? "true" : "false", "Off", ""},
                       {row.invert ? "false" : "true", "On", ""}};
      else if (row.kind == RowKind::kSlider && row.step > 0)
        row.choices = SliderChoices(row);
      else if (row.source == "display_modes")
        row.choices = caps.resolutions;

      const bool generation = row.key == "native_frame_generation";
      const bool provider = generation || row.key == "native_temporal_upscaler";
      const bool language = row.key == "user_language";
      std::erase_if(row.choices,
                    [&](const Choice &choice)
                    {
                      return !caps.Allows(choice.only) ||
                             (provider && !caps.Supports(CvarValue(choice.value), generation)) ||
                             (language && !platform::IsShippedLanguage(std::stoul(choice.value)));
                    });
    }

    // keybind_<suffix> of mapping.toml for every pad button, as the launcher's pad picture.
    void AddBindings(std::vector<Row> &rows)
    {
      for (const auto &element : rex::launcher::bindings::PadElements())
      {
        for (const auto &key : element.keys)
        {
          Row row;
          row.page = kBindingsPage;
          row.file = "mapping";
          row.kind = RowKind::kKeybind;
          row.key = std::string("keybind_") + key.suffix;
          row.label = element.keys.size() > 1 ? fmt::format("{} {}", element.label, key.label)
                                              : std::string(element.label);
          row.help = "Keyboard and mouse keys for this gamepad input.";
          rows.push_back(std::move(row));
        }
      }
    }
  } // namespace

  std::vector<Row> LoadCatalog(const Capabilities &caps, std::string &error)
  {
    rex::launcher::Manifest manifest;
    if (!rex::launcher::LoadManifest(rex::filesystem::GetExecutableFolder() / "launcher", manifest,
                                     error))
      return {};
    std::vector<Row> rows;
    for (auto &row : manifest.rows)
    {
      if (!Include(row))
        continue;
      if (row.key == "user_language")
        row.page = "Game";
      // The window follows at once, the video mode the game was told about does not.
      if (row.key == "resolution")
        row.restart = true;
      FillChoices(row, caps);
      if (!row.choices.empty())
        rows.push_back(std::move(row));
    }
    AddBindings(rows);
    return rows;
  }
} // namespace bodycount::settings
