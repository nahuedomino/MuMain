#include "stdafx.h"
#include "UI/RmlBridge/RmlInputFieldType.h"

#include <RmlUi/Core/Box.h>
#include <RmlUi/Core/Element.h>

namespace UI::RmlBridge
{
void SetInputFieldType(Rml::Element& field, const Rml::String& type)
{
    if (field.GetAttribute<Rml::String>("type", "text") == type)
        return;

    field.SetAttribute("type", type);
    // The next layout then finds a new size, which places the new widget's text.
    field.SetBox(Rml::Box());
}
} // namespace UI::RmlBridge
