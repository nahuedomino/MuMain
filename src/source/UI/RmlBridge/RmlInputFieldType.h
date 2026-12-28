#pragma once

#include <RmlUi/Core/Types.h>

namespace Rml
{
class Element;
}

namespace UI::RmlBridge
{
// Sets the "type" of an RmlUi <input> whose type changes while its document lives ("text", "password").
//
// Setting the attribute alone rebuilds the field's text widget, and RmlUi gives the new widget's text its
// position only when the field's box changes size. A field that keeps its size would then draw its caret,
// which follows the field, but not its text.
void SetInputFieldType(Rml::Element& field, const Rml::String& type);
} // namespace UI::RmlBridge
