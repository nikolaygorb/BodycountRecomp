#include "layout.h"

#include <string_view>

#include <fmt/format.h>

#include "../../menu/xml/markup.h"

namespace bodycount::settings::ego
{
  namespace
  {
    using menu::xml::InsertBefore;

    struct Place
    {
      const menu::xml::Style &style;
      std::string_view prefix;  // of the names in the layout, which all screens share
      std::string_view screen;
      std::string_view parent;  // the options screen
      std::string_view video;   // shown behind the screen, empty in the pause menu
      std::string_view prompts; // the options screen's button prompts
      std::string_view attributes;
      int rows_top;
      int button_top; // of PC SETTINGS in the options screen
      std::string_view title;
    };

    constexpr Place kFrontEndPlace{
        menu::xml::kFrontEnd, "", kFrontEndScreen.text, "optionsMenu", "mainMenuVideo", "optionsBtnBar",
        "", 329, 513,
        R"(<AgcComposite shortName="pcTitle" drawOrder="10" introOutro="true">
<AnimationClip type="intro">
  <Keyframe time="0.0" alpha="0" />
  <Keyframe time="0.2" alpha="255" />
</AnimationClip>
<AgcComposite shortName="mainbar" template="FECandyCane" position="0, -96">
  <CompositeText shortName="title" textTag="" fontHeight="36" position="285, 393" alignment="left" fontStyle="fe_network" tintColour="255, 255, 255, 255" drawDepth="-50" />
</AgcComposite>
</AgcComposite>
)"};

    constexpr Place kPausePlace{
        menu::xml::kPause, "pause_", kPauseScreen.text, "pauseOptsMenu", "", "pauseOptBtnBar",
        R"( start="clearStack")", 255, 393,
        R"(<AgcComposite shortName="pause_pcTitle" template="TPauseMenuBG" drawDepth="-1000" drawOrder="-1000">
<DrawLayer index="1">
  <AgcComposite shortName="lowerRightMask" texture="hud.effects" size="1280, 720" position="640, 360" textureRegion="0,0,0,0" origin="0.0, 0.0" drawDepth="0" />
</DrawLayer>
<CompositeText shortName="title" textTag="" fontHeight="36" position="290, 222" alignment="left" fontStyle="fe_network" tintColour="255, 255, 255, 255" drawDepth="-30" />
<AgcComposite shortName="candyCane" template="candyCaneIG" position="0, -170" />
</AgcComposite>
)"};

    std::string ButtonName(const Place &place) { return fmt::format("{}pcBtn", place.prefix); }

    bool AddLayout(std::string &layout, const Place &place)
    {
      std::string text = "<DrawLayer index=\"2\">\n";
      text += menu::xml::Button(place.style, ButtonName(place), "PC SETTINGS", place.button_top);
      text += place.title;
      for (int slot = 0; slot < kSlots; ++slot)
        text += menu::xml::ListButton(place.style,
                                      fmt::format("{}{}", place.prefix, kSlotIds[slot].text),
                                      place.rows_top + slot * menu::xml::kListStep);
      text += fmt::format(
          R"(<AgcComposite shortName="{}{}" position="640, {}" drawDepth="{}">
<AgcComposite shortName="panel" texture="{}" position="0, 2" size="478, 170" origin="-0.5, -0.5" textureRegion="80,886, 100,10" alpha="200" />
<CompositeText shortName="text" textTag="" fontHeight="24" position="12, 32" alignment="left" textWidth="454" fontStyle="general_usage" tintColour="255, 255, 255, 255" drawDepth="-50" />
</AgcComposite>
</DrawLayer>
)",
          place.prefix, kHelpId.text, place.rows_top, place.style.depth, place.style.texture);
      return InsertBefore(layout, "<xml>", "</xml>", text);
    }

    std::string Element(std::string_view name, std::string_view composite, bool highlightable)
    {
      return fmt::format("<element name=\"{}\" composite=\"{}\"{} />\n", name, composite,
                         highlightable ? "" : R"( highlightable="false")");
    }

    bool AddScreen(std::string &menus, const Place &place)
    {
      std::string text = fmt::format(R"(<menu name="{}" parent="{}" allowedToBackOut="true"{}>
<audio>
  <event name="SelectionChange" value="MouseOver" />
  <event name="Select" value="Select" />
  <event name="Close" value="Back" />
</audio>
)",
                                     place.screen, place.parent, place.attributes);
      if (!place.video.empty())
        text += Element(place.video, place.video, false);
      const auto own = [&](const menu::GuestId &id, bool highlightable)
      { return Element(id.text, fmt::format("{}{}", place.prefix, id.text), highlightable); };
      text += own(kTitleId, false);
      for (const auto &slot : kSlotIds)
        text += own(slot, true);
      text += own(kHelpId, false);
      text += Element(place.prompts, place.prompts, false) + "</menu>\n";

      const auto options = fmt::format(R"(<menu name="{}")", place.parent);
      const auto button = fmt::format(R"(<element name="{0}" composite="{0}" onSelect="{1}" />)",
                                      ButtonName(place), place.screen);
      // The front end's last element is its prompts, the pause menu's last one a button.
      return InsertBefore(menus, options,
                          place.video.empty() ? "</menu>" : R"(<element name="optionsBtnBar")",
                          button) &&
             InsertBefore(menus, "", options, text);
    }
  } // namespace

  bool AddFrontEndLayout(std::string &layout) { return AddLayout(layout, kFrontEndPlace); }
  bool AddFrontEndScreen(std::string &menus) { return AddScreen(menus, kFrontEndPlace); }
  bool AddPauseLayout(std::string &layout) { return AddLayout(layout, kPausePlace); }
  bool AddPauseScreen(std::string &menus) { return AddScreen(menus, kPausePlace); }
} // namespace bodycount::settings::ego
