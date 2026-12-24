#include "markup.h"

#include <fmt/format.h>

namespace bodycount::menu::xml
{
  namespace
  {
    std::string ValueBar(const Style &style)
    {
      return fmt::format(
          R"(<CompositeMenuElement shortName="valueBar">
<CompositeMenuElement shortName="arrowBar">
  <CompositeMenuElement shortName="selectListBar" template="selectListBar{}" />
  <CompositeMenuElement shortName="unselectListBar" template="{}" />
</CompositeMenuElement>
<CompositeMenuElement shortName="plainBar">
  <CompositeMenuElement shortName="bar" texture="{}" position="0, 43" size="200, 20" origin="-0.5, -0.5" textureRegion="65,882, 200,19" alpha="160" />
</CompositeMenuElement>
<CompositeMenuElement shortName="value" textTag="-" position="115, 62" alignment="centre" fontStyle="multi_plist_sm" fontHeight="22" dropShadow="false">
  <AnimationClip type="unhighlighted">
    <Keyframe time="0.0" tintColour="74, 137, 252, 255" />
    <Keyframe time="0.1" tintColour="74, 137, 252, 255" />
  </AnimationClip>
  <AnimationClip type="highlighted">
    <Keyframe time="0.0" tintColour="255, 255, 255, 255" />
    <Keyframe time="0.1" tintColour="255, 255, 255, 255" />
  </AnimationClip>
</CompositeMenuElement>
</CompositeMenuElement>
)",
          style.template_suffix, style.unselected_bar, style.texture);
    }

    // `below` is drawn under the button.
    std::string Element(const Style &style, std::string_view name, std::string_view label, int top,
                        std::string_view below)
    {
      return fmt::format(
          R"(<CompositeMenuElement shortName="{0}" position="{1}, {2}" drawDepth="{3}">
{4}<CompositeMenuElement shortName="blueButton" template="blueButton{5}" />
<CompositeMenuElement shortName="yellowButton" template="yellowButton{5}" />
<CompositeMenuElement shortName="label" template="buttonLabel" textTag="{6}" />
<CompositeMenuElement shortName="lensFlares" template="lensFlares{5}" position="6, 6" />
</CompositeMenuElement>
)",
          name, kButtonLeft, top, style.depth, below, style.template_suffix, label);
    }
  } // namespace

  std::string Button(const Style &style, std::string_view name, std::string_view label, int top)
  {
    return Element(style, name, label, top, "");
  }

  std::string ListButton(const Style &style, std::string_view name, int top)
  {
    return Element(style, name, "", top, ValueBar(style));
  }

  bool InsertBefore(std::string &text, std::string_view after, std::string_view next,
                    std::string_view piece)
  {
    const size_t from = text.find(after);
    const size_t at = from == std::string::npos ? from : text.find(next, from);
    if (at == std::string::npos)
      return false;
    text.insert(at, piece);
    return true;
  }
} // namespace bodycount::menu::xml
