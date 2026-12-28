#include <doctest.h>
#include "RmlLayoutFixture.h"
#include "UI/RmlBridge/RmlInputFieldType.h"

#include <RmlUi/Core/Elements/ElementFormControlInput.h>
#include <RmlUi/Core/ElementText.h>

#include <string>

namespace
{
// The node the field's widget draws `text` with.
Rml::ElementText* FindTextNode(Rml::Element& field, const Rml::String& text)
{
    constexpr bool IncludeWidgetNodes = true;
    for (int i = 0; i < field.GetNumChildren(IncludeWidgetNodes); ++i)
    {
        auto* node = dynamic_cast<Rml::ElementText*>(field.GetChild(i));
        if (node != nullptr && node->GetText() == text)
            return node;
    }
    return nullptr;
}

void CheckTextDrawnInField(Rml::Element& field, const Rml::String& text)
{
    Rml::ElementText* node = FindTextNode(field, text);
    REQUIRE(node != nullptr);
    const Rml::Vector2f content = field.GetAbsoluteOffset(Rml::BoxArea::Content);
    const Rml::Vector2f drawn = node->GetAbsoluteOffset(Rml::BoxArea::Border);
    CHECK(drawn.x == doctest::Approx(content.x));
    CHECK(drawn.y == doctest::Approx(content.y));
}
} // namespace

TEST_CASE("The confirm dialog's field draws its text after a masked prompt used it [ui][dialog-input]")
{
    UI::Tests::RmlLayoutFixture fixture;
    for (const std::string theme : {"legacy", "classic", "modern"})
    {
        CAPTURE(theme);
        auto* document = fixture.Load(theme, "generic_confirm_dialog");
        auto* field = dynamic_cast<Rml::ElementFormControlInput*>(document->GetElementById("gcd_input"));
        REQUIRE(field != nullptr);

        // A store price, a vault or guild password, and a store price again.
        for (const Rml::String type : {"text", "password", "text"})
        {
            CAPTURE(type);
            document->Hide();
            fixture.Refresh();
            document->Show();
            UI::RmlBridge::SetInputFieldType(*field, type);
            field->SetValue("");
            fixture.Refresh();
            field->Focus();
            fixture.context->ProcessTextInput("1111111");
            fixture.Refresh();

            CHECK(field->GetValue() == "1111111");
            CheckTextDrawnInField(*field, type == "password" ? "*******" : "1111111");
        }
        document->Close();
        fixture.Refresh();
    }
}
