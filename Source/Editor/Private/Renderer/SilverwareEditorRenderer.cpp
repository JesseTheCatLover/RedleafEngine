// Copyright 2026 JesseTheCatLover. All Rights Reserved.

#include "SilverwareEditorRenderer.h"

#include "Backends/SilverwareEditorBackend.h"

#include "Silverware/Core/Styling/StyleModel.h"
#include "Silverware/Core/Widgets/ContainerWidget.h"
#include "Silverware/Core/Widgets/CoreWidget.h"
#include "Silverware/Core/Widgets/Styling/WidgetLayout.h"
#include "Silverware/Core/Widgets/Styling/TextStyle.h"
#include "Silverware/Core/Widgets/Styling/WidgetEffectStyle.h"
#include "Silverware/Core/Widgets/Styling/WidgetVisualStyle.h"
#include "Silverware/Core/Widgets/Styling/BackgroundStyle.h"
#include "Silverware/Core/Resources/ResourcePath.h"
#include "Silverware/UI/Widgets/TextWidget.h"

#include <cstddef>
#include <chrono>
#include <iomanip>
#include <memory>
#include <iostream>
#include <sstream>
#include <string>
#include <type_traits>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

#include "Silverware/UI/Widgets/ButtonWidget.h"
#include "Silverware/UI/Widgets/CheckboxWidget.h"
#include "Silverware/UI/Widgets/ImageWidget.h"
#include "Silverware/UI/DragDrop/IDragDropSource.h"
#include "Silverware/UI/DragDrop/IDragDropTarget.h"
#include "Silverware/UI/DragDrop/TextDragDropEvents.h"
#include "Silverware/UI/Widgets/DragDrop/DragPreviewWidget.h"
#include "Silverware/UI/Widgets/ProgressBarWidget.h"
#include "Silverware/UI/Widgets/RadioButtonWidget.h"
#include "Silverware/UI/Widgets/ToggleWidget.h"
#include "Silverware/UI/Widgets/SliderWidget.h"
#include "Silverware/UI/Widgets/RangedSliderWidget.h"
#include "Silverware/UI/Widgets/ScrollViewWidget.h"
#include "Silverware/UI/Widgets/TextInputWidget.h"
#include "Silverware/UI/Widgets/TextAreaWidget.h"
#include "Silverware/UI/Widgets/NumericInputWidget.h"
#include "Silverware/UI/Widgets/ListViewWidget.h"
#include "Silverware/UI/Widgets/TreeViewWidget.h"
#include "Silverware/UI/Widgets/TooltipWidget.h"
#include "Silverware/UI/Widgets/ContextMenuWidget.h"
#include "Silverware/UI/Widgets/MenuItemWidget.h"
#include "Silverware/UI/Widgets/MenuBarWidget.h"
#include "Silverware/UI/Widgets/DropdownWidget.h"
#include "Silverware/UI/Widgets/Modals/ModalWidget.h"

namespace
{
    using namespace Silverware;

    struct FTypographySample
    {
        Silverware::TextWidget* widget = nullptr;
        Silverware::FTextStyle baseStyle;
    };

    void SetPadding(Silverware::FWidgetLayout &layout, float top, float right, float bottom, float left)
    {
        layout.padding.top = Silverware::FLayoutLength::Units(top);
        layout.padding.right = Silverware::FLayoutLength::Units(right);
        layout.padding.bottom = Silverware::FLayoutLength::Units(bottom);
        layout.padding.left = Silverware::FLayoutLength::Units(left);
    }

    Silverware::FContainerLayout MakeContainerLayout(
        Silverware::ELayoutDirection direction,
        float gap,
        Silverware::EAlignment alignItems = Silverware::EAlignment::Stretch,
        Silverware::EJustification justifyContent = Silverware::EJustification::Start)
    {
        Silverware::FContainerLayout layout;
        layout.direction = direction;
        layout.gap = Silverware::FLayoutLength::Units(gap);
        layout.alignItems = alignItems;
        layout.justifyContent = justifyContent;
        return layout;
    }

    Silverware::ContainerWidget* AddContainer(
        Silverware::ContainerWidget& parent,
        const char* variant,
        Silverware::FWidgetLayout layout,
        Silverware::FContainerLayout containerLayout)
    {
        using namespace Silverware;

        auto widget = Silverware::MakeUnique<ContainerWidget>();

        if (variant && *variant)
            widget->SetStyleVariant(variant);

        widget->SetLayout(layout);
        widget->SetContainerLayout(containerLayout);

        ContainerWidget* rawWidget = widget.get();

        if (!parent.AddChild(Silverware::TUniquePtr<CoreWidget>(widget.release())))
            return nullptr;

        return rawWidget;
    }

    Silverware::ScrollViewWidget* AddScrollView(
        Silverware::ContainerWidget& parent,
        Silverware::FWidgetLayout layout,
        Silverware::EScrollbarVisibility horizontalVisibility = Silverware::EScrollbarVisibility::Auto,
        Silverware::EScrollbarVisibility verticalVisibility = Silverware::EScrollbarVisibility::Auto)
    {
        using namespace Silverware;

        auto widget = Silverware::MakeUnique<ScrollViewWidget>();
        widget->SetLayout(std::move(layout));
        widget->SetHorizontalScrollbarVisibility(horizontalVisibility);
        widget->SetVerticalScrollbarVisibility(verticalVisibility);

        ScrollViewWidget* rawWidget = widget.get();
        if (!parent.AddChild(Silverware::TUniquePtr<CoreWidget>(widget.release())))
            return nullptr;

        return rawWidget;
    }

    Silverware::TextWidget* AddText(
        Silverware::ContainerWidget& parent,
        std::string text,
        const char* variant)
    {
        using namespace Silverware;

        auto widget = Silverware::MakeUnique<TextWidget>(std::move(text));

        if (variant && *variant)
            widget->SetStyleVariant(variant);

        TextWidget* rawWidget = widget.get();

        if (!parent.AddChild(Silverware::TUniquePtr<CoreWidget>(widget.release())))
            return nullptr;

        return rawWidget;
    }

    Silverware::TextWidget* AddStyledText(
        Silverware::ContainerWidget& parent,
        std::string text,
        Silverware::FTextStyle style)
    {
        using namespace Silverware;

        auto widget = Silverware::MakeUnique<TextWidget>(std::move(text));

        FWidgetLayout layout;
        layout.width = FLayoutLength::Percent(100.0f);
        layout.height = FLayoutLength::Auto();
        widget->SetLayout(layout);
        widget->SetTextStyle(std::move(style));

        TextWidget* rawWidget = widget.get();

        if (!parent.AddChild(Silverware::TUniquePtr<CoreWidget>(widget.release())))
            return nullptr;

        return rawWidget;
    }

    bool AddFontEffectSample(
        Silverware::ContainerWidget& parent,
        const char* label,
        const char* sampleText,
        Silverware::FFontEffectList effects,
        std::vector<FTypographySample>& outSamples)
    {
        using namespace Silverware;

        if (!AddText(parent, label, "Kicker"))
            return false;

        FTextStyle style;
        style.fontSize = 16.0f;
        style.fontWeight = EFontWeight::Bold;
        style.color = FColor{0.91f, 0.95f, 1.0f, 1.0f};
        style.fontEffects = std::move(effects);

        FTextStyle baseStyle = style;
        TextWidget* widget = AddStyledText(parent, sampleText, std::move(style));

        if (!widget)
            return false;

        outSamples.push_back({widget, std::move(baseStyle)});
        return true;
    }

    bool AddFontEffectSamples(
        Silverware::ContainerWidget& parent,
        std::vector<FTypographySample>& outSamples)
    {
        using namespace Silverware;

        if (!AddText(parent, "FONT EFFECTS", "PanelTitle") ||
            !AddText(parent, "Glyph-specific blur, glow, outline and shadow.", "Body"))
            return false;

        if (!AddFontEffectSample(
            parent,
            "FONT BLUR",
            "Soft blurred glyphs",
            FFontEffectList{
                FFontBlurEffect{
                    1.6f,
                    FColor{0.28f, 0.72f, 1.0f, 0.95f}
                }
            },
            outSamples))
            return false;


        if (!AddFontEffectSample(
            parent,
            "FONT GLOW",
            "Cyan glow around the text",
            FFontEffectList{
                FFontGlowEffect{
                    1.2f,
                    4.0f,
                    0.0f,
                    0.0f,
                    FColor{0.12f, 0.62f, 1.0f, 1.0f}
                }
            },
            outSamples))
            return false;

        if (!AddFontEffectSample(
            parent,
            "FONT OUTLINE",
            "Outlined typography",
            FFontEffectList{
                FFontOutlineEffect{
                    1.4f,
                    FColor{0.68f, 0.40f, 1.0f, 1.0f}
                }
            },
            outSamples))
            return false;

        if (!AddFontEffectSample(
            parent,
            "FONT SHADOW",
            "Offset hard glyph shadow",
            FFontEffectList{
                FFontHardShadowEffect{
                    2.0f,
                    3.0f,
                    FColor{0.0f, 0.0f, 0.0f, 0.90f}
                }
            },
            outSamples))
            return false;

        return AddFontEffectSample(
            parent,
            "COMBINED FONT EFFECTS",
            "Shadow + outline + glow",
            FFontEffectList{
                FFontHardShadowEffect{
                    1.5f,
                    2.0f,
                    FColor{0.0f, 0.0f, 0.0f, 0.85f}
                },
                FFontOutlineEffect{
                    0.2f,
                    FColor{0.18f, 0.58f, 0.95f, 1.0f}
                },
                FFontGlowEffect{
                    0.5f,
                    2.0f,
                    0.0f,
                    0.0f,
                    FColor{0.12f, 0.48f, 0.95f, 0.72f}
                }
            },
            outSamples);
        return true;
    }

    bool AddTypographySamples(
        Silverware::ContainerWidget& parent,
        std::vector<FTypographySample>& outSamples)
    {
        using namespace Silverware;

        const auto addHeading = [&parent, &outSamples](const char* text)
        {
            TextWidget* widget = AddText(parent, text, "Kicker");

            if (!widget)
                return false;

            outSamples.push_back({widget, FTextStyle{}});
            return true;
        };

        const auto addSample = [&parent, &outSamples](const char* text, FTextStyle style)
        {
            FTextStyle baseStyle = style;
            TextWidget* widget = AddStyledText(parent, text, std::move(style));

            if (!widget)
                return false;

            outSamples.push_back({widget, std::move(baseStyle)});
            return true;
        };

        if (!addHeading("FONT WEIGHT:"))
            return false;

        const auto addWeight = [&addSample](const char* label, EFontWeight weight)
        {
            FTextStyle style;
            style.fontSize = 12.0f;
            style.fontWeight = weight;
            return addSample(label, std::move(style));
        };

        if (!addWeight("Weight 100 - Thin", EFontWeight::Thin) ||
            !addWeight("Weight 300 - Light", EFontWeight::Light) ||
            !addWeight("Weight 400 - Normal", EFontWeight::Normal) ||
            !addWeight("Weight 600 - SemiBold", EFontWeight::SemiBold) ||
            !addWeight("Weight 700 - Bold", EFontWeight::Bold) ||
            !addWeight("Weight 900 - Black", EFontWeight::Black))
            return false;

        if (!addHeading("FONT STYLE:"))
            return false;

        FTextStyle normalStyle;
        normalStyle.fontSize = 14.0f;
        normalStyle.fontWeight = EFontWeight::SemiBold;
        normalStyle.fontStyle = EFontStyle::Normal;

        FTextStyle italicStyle;
        italicStyle.fontSize = 14.0f;
        italicStyle.fontWeight = EFontWeight::SemiBold;
        italicStyle.fontStyle = EFontStyle::Italic;

        if (!addSample("Normal font face", std::move(normalStyle)) ||
            !addSample("Italic font face", std::move(italicStyle)))
            return false;

        if (!addHeading("FONT KERNING:"))
            return false;

        FTextStyle kerningAuto;
        kerningAuto.fontSize = 17.0f;
        kerningAuto.fontKerning = EFontKerning::Auto;

        FTextStyle kerningNormal;
        kerningNormal.fontSize = 17.0f;
        kerningNormal.fontKerning = EFontKerning::Normal;

        FTextStyle kerningNone;
        kerningNone.fontSize = 17.0f;
        kerningNone.fontKerning = EFontKerning::None;

        if (!addSample("AVATAR To Wa - kerning auto", std::move(kerningAuto)) ||
            !addSample("AVATAR To Wa - kerning normal", std::move(kerningNormal)) ||
            !addSample("AVATAR To Wa - kerning none", std::move(kerningNone)))
            return false;

        if (!addHeading("LETTER SPACING:"))
            return false;

        FTextStyle normalSpacing;
        normalSpacing.letterSpacing = FLetterSpacing::Normal();

        FTextStyle wideSpacing;
        wideSpacing.letterSpacing = FLetterSpacing::Units(1.5f);

        FTextStyle tightSpacing;
        tightSpacing.letterSpacing = FLetterSpacing::Units(-0.5f);

        if (!addSample("SILVERWARE - normal spacing", std::move(normalSpacing)) ||
            !addSample("SILVERWARE - wide spacing", std::move(wideSpacing)) ||
            !addSample("SILVERWARE - tight spacing", std::move(tightSpacing)))
            return false;

        if (!addHeading("LINE HEIGHT:"))
            return false;

        FTextStyle compactLineHeight;
        compactLineHeight.lineHeight = FLineHeight::Multiplier(1.0f);

        FTextStyle relaxedLineHeight;
        relaxedLineHeight.lineHeight = FLineHeight::Multiplier(1.55f);

        if (!addSample("1.0 - Line height controls the rhythm between wrapped lines in a text block. This is an example.",
                       std::move(compactLineHeight)) ||
            !addSample("1.55 - Line height controls the rhythm between wrapped lines in a text block. This is an exmaple.",
                       std::move(relaxedLineHeight)))
            return false;

        if (!addHeading("TEXT DECORATION:"))
            return false;

        FTextStyle underline;
        underline.textDecoration = ETextDecoration::Underline;

        FTextStyle overline;
        overline.textDecoration = ETextDecoration::Overline;

        FTextStyle lineThrough;
        lineThrough.textDecoration = ETextDecoration::LineThrough;

        if (!addSample("Underline decoration", std::move(underline)) ||
            !addSample("Overline decoration", std::move(overline)) ||
            !addSample("Line-through decoration", std::move(lineThrough)))
            return false;

        if (!addHeading("TEXT TRANSFORM:"))
            return false;

        FTextStyle uppercase;
        uppercase.textTransform = ETextTransform::Uppercase;

        FTextStyle lowercase;
        lowercase.textTransform = ETextTransform::Lowercase;

        FTextStyle capitalize;
        capitalize.textTransform = ETextTransform::Capitalize;

        constexpr char kTransformSample[] = "Silverware typography sample";

        if (!addSample(("Uppercase: " + std::string(kTransformSample)).c_str(), std::move(uppercase)) ||
            !addSample(("Lowercase: " + std::string(kTransformSample)).c_str(), std::move(lowercase)) ||
            !addSample(("Capitalize: " + std::string(kTransformSample)).c_str(), std::move(capitalize)))
            return false;

        return true;
    }

     bool AddOverflowTextCase(
        ContainerWidget &parent,
        const char *label,
        EOverflowVisibility overflowX,
        EOverflowVisibility overflowY,
        EClipMode clipMode,
        EWhiteSpace whiteSpace,
        std::string text,
        bool translateText = false,
        bool ignoreAncestorClip = false)
    {
        if (!AddText(parent, label, "Kicker"))
            return false;

        FWidgetLayout frameLayout;
        frameLayout.width = FLayoutLength::Percent(65.0f);
        frameLayout.height = FLayoutLength::Units(52.0f);
        SetPadding(frameLayout, 5.0f, 6.0f, 5.0f, 6.0f);

        ContainerWidget *frame = AddContainer(
            parent,
            nullptr,
            frameLayout,
            MakeContainerLayout(
                ELayoutDirection::Vertical,
                0.0f,
                EAlignment::Start,
                EJustification::Start));

        if (!frame)
            return false;

        FWidgetVisualStyle frameVisualStyle;
        frameVisualStyle.backgroundColor = FColor{0.055f, 0.070f, 0.095f, 1.0f};
        frameVisualStyle.borderColor = FColor{0.25f, 0.32f, 0.42f, 1.0f};
        frameVisualStyle.borderWidth = 1.0f;
        frameVisualStyle.cornerRadius = 6.0f;

        frame->SetVisualStyle(std::move(frameVisualStyle));

        FWidgetOverflowStyle overflowStyle;
        overflowStyle.overflowX = overflowX;
        overflowStyle.overflowY = overflowY;
        overflowStyle.clip = clipMode;

        frame->SetOverflowStyle(std::move(overflowStyle));

        FTextStyle textStyle;
        textStyle.fontSize = 11.0f;
        textStyle.whiteSpace = whiteSpace;

        TextWidget *content = AddStyledText(
            *frame,
            std::move(text),
            std::move(textStyle));

        if (!content)
            return false;

        if (translateText)
        {
            FWidgetTransformStyle transformStyle;
            transformStyle.operations = FTransformOperationList{
                FTranslateTransform{
                    FLayoutLength::Units(180.0f),
                    FLayoutLength::Units(0.0f)
                }
            };

            content->SetTransformStyle(std::move(transformStyle));
        }

        if (ignoreAncestorClip)
        {
            FWidgetOverflowStyle childOverflowStyle;
            childOverflowStyle.clip = EClipMode::None;
            content->SetOverflowStyle(std::move(childOverflowStyle));
        }

        return true;
    }

    bool AddOverflowScrollViewSample(
        ContainerWidget& parent,
        const char* label,
        bool bHorizontal)
    {
        using namespace Silverware;

        if (!AddText(parent, label, "Kicker"))
            return false;

        FWidgetLayout scrollViewLayout;
        scrollViewLayout.width = FLayoutLength::Percent(65.0f);
        scrollViewLayout.height = FLayoutLength::Units(62.0f);

        ScrollViewWidget* scrollView = AddScrollView(
            parent,
            scrollViewLayout,
            bHorizontal ? EScrollbarVisibility::Always : EScrollbarVisibility::Hidden,
            bHorizontal ? EScrollbarVisibility::Hidden : EScrollbarVisibility::Always);

        if (!scrollView)
            return false;

        FTextStyle textStyle;
        textStyle.fontSize = 11.0f;
        textStyle.whiteSpace = bHorizontal ? EWhiteSpace::NoWrap : EWhiteSpace::Pre;

        const std::string sampleText = bHorizontal
            ? "This is a horizontally scrollable Silverware content sample. Drag the Silverware scrollbar thumb to reveal the rest of this long line."
            : "VERTICAL SCROLL SAMPLE\nSECOND LINE\nTHIRD LINE\nFOURTH LINE\nFIFTH LINE\nSIXTH LINE\nSEVENTH LINE";

        TextWidget* content = AddStyledText(
            scrollView->GetContentWidget(),
            sampleText,
            std::move(textStyle));

        if (!content)
            return false;

        FWidgetLayout contentLayout = content->GetLayout();
        contentLayout.width = bHorizontal
            ? FLayoutLength::Auto()
            : FLayoutLength::Percent(100.0f);
        contentLayout.height = FLayoutLength::Auto();
        content->SetLayout(contentLayout);

        return true;
    }

    bool AddOverflowSamples(ContainerWidget& parent)
    {
        using namespace Silverware;

        constexpr char kLongLine[] =
            "This is deliberately long content that should extend beyond "
            "the right boundary of its containing widget. It keeps going "
            "to make overflow behavior easy to observe.";

        if (!AddOverflowTextCase(
                parent,
                "VISIBLE / VISIBLE",
                EOverflowVisibility::Visible,
                EOverflowVisibility::Visible,
                EClipMode::Auto,
                EWhiteSpace::NoWrap,
                kLongLine))
        {
            return false;
        }

        if (!AddOverflowTextCase(
                parent,
                "HIDDEN / HIDDEN",
                EOverflowVisibility::Hidden,
                EOverflowVisibility::Hidden,
                EClipMode::Auto,
                EWhiteSpace::NoWrap,
                kLongLine))
        {
            return false;
        }

        if (!AddOverflowTextCase(
                parent,
                "HIDDEN X / VISIBLE Y",
                EOverflowVisibility::Hidden,
                EOverflowVisibility::Visible,
                EClipMode::Auto,
                EWhiteSpace::Pre,
                "FIRST LINE - LONG CONTENT THAT EXTENDS OUTSIDE THE FRAME\n"
                "SECOND LINE - THIS SHOULD ALSO CONTINUE BEYOND THE FRAME YOHOOOOOOOOOOOOOOOOOOOOOOOOO\n"
                "THIRD LINE - MORE CONTENT TO TEST VERTICAL OVERFLOW\n"
                "FOURTH LINE - STILL MORE CONTENT\n"
                "FIFTH LINE - END OF TEST\n"
                "SIXTH LINE - END OF TEST"))
        {
            return false;
        }

        if (!AddOverflowScrollViewSample(parent, "SILVERWARE SCROLL VIEW / HORIZONTAL", true) ||
            !AddOverflowScrollViewSample(parent, "SILVERWARE SCROLL VIEW / VERTICAL", false))
        {
            return false;
        }

        if (!AddOverflowTextCase(
                parent,
                "TRANSFORMED CHILD - FORCED CLIPPING",
                EOverflowVisibility::Hidden,
                EOverflowVisibility::Hidden,
                EClipMode::Always,
                EWhiteSpace::NoWrap,
                kLongLine,
                true))
        {
            return false;
        }

        if (!AddOverflowTextCase(
                parent,
                "TRANSFORMED CHILD - IGNORE ANCESTOR CLIP",
                EOverflowVisibility::Hidden,
                EOverflowVisibility::Hidden,
                EClipMode::Always,
                EWhiteSpace::NoWrap,
                kLongLine,
                true,
                true))
        {
            return false;
        }

        return true;
    }

    bool AddTextOverflowSamples(
    Silverware::ContainerWidget& parent,
    std::vector<FTypographySample>& outSamples)
{
    using namespace Silverware;

    constexpr char kSampleText[] =
        "Silverware is a retained UI framework designed to make complex interfaces easier to build and maintain.";

    const auto addSample = [&parent, &outSamples, &kSampleText](
        const char* label,
        FTextOverflow textOverflow) -> bool
    {
        if (!AddText(parent, label, "Kicker"))
            return false;

        FWidgetLayout frameLayout;
        frameLayout.width = FLayoutLength::Units(600.0f);
        frameLayout.height = FLayoutLength::Units(38.0f);
        SetPadding(frameLayout, 4.0f, 6.0f, 4.0f, 6.0f);

        ContainerWidget* frame = AddContainer(
            parent,
            nullptr,
            frameLayout,
            MakeContainerLayout(
                ELayoutDirection::Vertical,
                0.0f,
                EAlignment::Stretch,
                EJustification::Start));

        if (!frame)
            return false;

        FWidgetVisualStyle frameStyle;
        frameStyle.backgroundColor = FColor{0.055f, 0.070f, 0.095f, 1.0f};
        frameStyle.borderColor = FColor{0.25f, 0.32f, 0.42f, 1.0f};
        frameStyle.borderWidth = 1.0f;
        frame->SetVisualStyle(std::move(frameStyle));

        FTextStyle textStyle;
        textStyle.fontSize = 13.0f;
        textStyle.whiteSpace = EWhiteSpace::NoWrap;
        textStyle.textOverflow = std::move(textOverflow);

        FTextStyle baseStyle = textStyle;

        TextWidget* textWidget = AddStyledText(
            *frame,
            kSampleText,
            std::move(textStyle));

        if (!textWidget)
            return false;

        FWidgetLayout textLayout = textWidget->GetLayout();
        textLayout.width = FLayoutLength::Percent(100.0f);
        textLayout.height = FLayoutLength::Units(28.0f);
        textWidget->SetLayout(textLayout);

        FWidgetOverflowStyle overflowStyle;
        overflowStyle.overflowX = EOverflowVisibility::Hidden;
        overflowStyle.overflowY = EOverflowVisibility::Hidden;
        textWidget->SetOverflowStyle(std::move(overflowStyle));

        outSamples.push_back({textWidget, std::move(baseStyle)});

        return true;
    };

    if (!addSample("TEXT OVERFLOW: CLIP", FTextOverflow::Clip()) ||
        !addSample("TEXT OVERFLOW: ELLIPSIS", FTextOverflow::Ellipsis()) ||
        !addSample("TEXT OVERFLOW: CUSTOM MARKER", FTextOverflow::Custom(" [more]")))
        return false;

    return true;
}

    Silverware::ButtonWidget *AddButton(
        Silverware::ContainerWidget& parent,
    const char* variant,
    Silverware::FWidgetLayout layout,
    Silverware::FContainerLayout contentLayout)
    {
        using namespace Silverware;

        auto widget = Silverware::MakeUnique<ButtonWidget>();

        if (variant && *variant)
            widget->SetStyleVariant(variant);

        widget->SetLayout(layout);
        widget->SetContainerLayout(contentLayout);

        ButtonWidget* rawWidget = widget.get();

        if (!parent.AddChild(Silverware::TUniquePtr<CoreWidget>(widget.release())))
            return nullptr;

        return rawWidget;
    }

    CheckboxWidget* AddCheckbox(
    ContainerWidget& parent,
    const char* label,
    const char* variant,
    FWidgetLayout rowLayout,
    FContainerLayout contentLayout)
    {
        using namespace Silverware;

        auto row = Silverware::MakeUnique<ContainerWidget>();
        row->SetLayout(rowLayout);
        row->SetContainerLayout(MakeContainerLayout(
            ELayoutDirection::Horizontal,
            6.0f,
            EAlignment::Center,
            EJustification::Start));

        auto content = Silverware::MakeUnique<ContainerWidget>();

        FWidgetLayout contentWidgetLayout;
        contentWidgetLayout.width = FLayoutLength::Units(0.0f);
        contentWidgetLayout.height = FLayoutLength::Auto();
        contentWidgetLayout.flexGrow = 1.0f;

        content->SetStyleVariant("CheckboxLabelContent");
        content->SetLayout(contentWidgetLayout);
        content->SetContainerLayout(contentLayout);

        auto checkbox = Silverware::MakeUnique<CheckboxWidget>();

        if (variant && *variant)
            checkbox->SetStyleVariant(variant);

        FWidgetLayout checkboxLayout;
        checkboxLayout.width = FLayoutLength::Units(20.0f);
        checkboxLayout.height = FLayoutLength::Units(20.0f);

        checkbox->SetLayout(checkboxLayout);

        CheckboxWidget* rawCheckbox = checkbox.get();
        ContainerWidget* rawContent = content.get();

        // Add the content before the checkbox to preserve left-to-right order.
        if (!row->AddChild(Silverware::TUniquePtr<CoreWidget>(content.release())))
            return nullptr;

        if (!row->AddChild(Silverware::TUniquePtr<CoreWidget>(checkbox.release())))
            return nullptr;

        if (!rawCheckbox->SetContentWidget(rawContent))
            return nullptr;

        TextWidget* labelWidget = AddText(*rawContent, label, "CheckboxLabel");

        if (!labelWidget)
            return nullptr;

        FWidgetTransformStyle labelTransform;
        labelTransform.operations = FTransformOperationList{
            FTranslateTransform{
                FLayoutLength::Units(0.0f),
                FLayoutLength::Units(4.0f)
            }
        };

        labelWidget->SetTransformStyle(std::move(labelTransform));

        if (!parent.AddChild(Silverware::TUniquePtr<CoreWidget>(row.release())))
            return nullptr;

        return rawCheckbox;
    }

    RadioButtonWidget* AddRadioButton(
        ContainerWidget& parent,
        const char* label,
        const char* groupName,
        FWidgetLayout rowLayout,
        FContainerLayout contentLayout)
    {
        using namespace Silverware;

        auto row = Silverware::MakeUnique<ContainerWidget>();
        row->SetLayout(rowLayout);
        row->SetContainerLayout(MakeContainerLayout(
            ELayoutDirection::Horizontal,
            6.0f,
            EAlignment::Center,
            EJustification::Start));

        auto radioButton = Silverware::MakeUnique<RadioButtonWidget>();

        FWidgetLayout radioButtonLayout;
        radioButtonLayout.width = FLayoutLength::Units(20.0f);
        radioButtonLayout.height = FLayoutLength::Units(20.0f);
        radioButton->SetLayout(radioButtonLayout);
        radioButton->SetGroupName(groupName ? groupName : "");

        auto content = Silverware::MakeUnique<ContainerWidget>();

        FWidgetLayout contentWidgetLayout;
        contentWidgetLayout.width = FLayoutLength::Units(0.0f);
        contentWidgetLayout.height = FLayoutLength::Auto();
        contentWidgetLayout.flexGrow = 1.0f;

        content->SetStyleVariant("RadioButtonLabelContent");
        content->SetLayout(contentWidgetLayout);
        content->SetContainerLayout(contentLayout);

        RadioButtonWidget* rawRadioButton = radioButton.get();
        ContainerWidget* rawContent = content.get();

        // Keep the indicator before its label in the horizontal row.
        if (!row->AddChild(Silverware::TUniquePtr<CoreWidget>(radioButton.release())))
            return nullptr;

        if (!row->AddChild(Silverware::TUniquePtr<CoreWidget>(content.release())))
            return nullptr;

        if (!rawRadioButton->SetContentWidget(rawContent))
            return nullptr;

        if (!AddText(*rawContent, label, "RadioButtonLabel"))
            return nullptr;

        if (!parent.AddChild(Silverware::TUniquePtr<CoreWidget>(row.release())))
            return nullptr;

        return rawRadioButton;
    }

    ToggleWidget* AddToggle(
        ContainerWidget& parent,
        const char* label,
        const char* variant,
        FWidgetLayout rowLayout)
    {
        using namespace Silverware;

        auto row = Silverware::MakeUnique<ContainerWidget>();
        row->SetLayout(rowLayout);
        row->SetContainerLayout(MakeContainerLayout(
            ELayoutDirection::Horizontal,
            8.0f,
            EAlignment::Center,
            EJustification::Start));

        auto content = Silverware::MakeUnique<ContainerWidget>();

        FWidgetLayout contentWidgetLayout;
        contentWidgetLayout.width = FLayoutLength::Units(0.0f);
        contentWidgetLayout.height = FLayoutLength::Auto();
        contentWidgetLayout.flexGrow = 1.0f;

        content->SetStyleVariant("ToggleLabelContent");
        content->SetLayout(contentWidgetLayout);
        content->SetContainerLayout(MakeContainerLayout(
            ELayoutDirection::Horizontal,
            0.0f,
            EAlignment::Center,
            EJustification::Start));

        auto toggle = Silverware::MakeUnique<ToggleWidget>();

        if (variant && *variant)
            toggle->SetStyleVariant(variant);

        FWidgetLayout toggleLayout;
        toggleLayout.width = FLayoutLength::Units(44.0f);
        toggleLayout.height = FLayoutLength::Units(24.0f);
        toggle->SetLayout(toggleLayout);

        ToggleWidget* rawToggle = toggle.get();
        ContainerWidget* rawContent = content.get();

        // Keep the label content before the switch in the horizontal row.
        if (!row->AddChild(Silverware::TUniquePtr<CoreWidget>(content.release())))
            return nullptr;

        if (!row->AddChild(Silverware::TUniquePtr<CoreWidget>(toggle.release())))
            return nullptr;

        if (!rawToggle->SetContentWidget(rawContent))
            return nullptr;

        if (!AddText(*rawContent, label, "ToggleLabel"))
            return nullptr;

        if (!parent.AddChild(Silverware::TUniquePtr<CoreWidget>(row.release())))
            return nullptr;

        return rawToggle;
    }

    std::string FormatSliderValue(double value, int precision, const char* suffix)
    {
        std::ostringstream stream;
        stream << std::fixed << std::setprecision(precision) << value;

        if (suffix && *suffix)
            stream << suffix;

        return stream.str();
    }

    std::string FormatRangedSliderValues(
        const FRangedSliderValues& values,
        int precision,
        const char* suffix)
    {
        return FormatSliderValue(values.low, precision, suffix) + "  –  " +
               FormatSliderValue(values.high, precision, suffix);
    }

    RangedSliderWidget* AddRangedSlider(
        ContainerWidget& parent,
        const char* variant,
        FWidgetLayout layout,
        double minimum,
        double maximum,
        double step,
        double lowValue,
        double highValue,
        ESliderOrientation orientation = ESliderOrientation::Horizontal)
    {
        using namespace Silverware;

        auto widget = Silverware::MakeUnique<RangedSliderWidget>();

        if (variant && *variant)
            widget->SetStyleVariant(variant);

        widget->SetLayout(layout);
        widget->SetOrientation(orientation);

        if (!widget->SetRange(minimum, maximum) || !widget->SetStep(step))
            return nullptr;

        widget->SetValues(lowValue, highValue);

        RangedSliderWidget* rawWidget = widget.get();

        if (!parent.AddChild(Silverware::TUniquePtr<CoreWidget>(widget.release())))
            return nullptr;

        return rawWidget;
    }

    SliderWidget* AddSlider(
        ContainerWidget& parent,
        const char* variant,
        FWidgetLayout layout,
        double minimum,
        double maximum,
        double step,
        double value,
        ESliderOrientation orientation = ESliderOrientation::Horizontal)
    {
        using namespace Silverware;

        auto widget = Silverware::MakeUnique<SliderWidget>();

        if (variant && *variant)
            widget->SetStyleVariant(variant);

        widget->SetLayout(layout);
        widget->SetOrientation(orientation);

        if (!widget->SetRange(minimum, maximum) || !widget->SetStep(step))
            return nullptr;

        widget->SetValue(value);

        SliderWidget* rawWidget = widget.get();

        if (!parent.AddChild(Silverware::TUniquePtr<CoreWidget>(widget.release())))
            return nullptr;

        return rawWidget;
    }

    TextInputWidget* AddTextInput(
        ContainerWidget& parent,
        FWidgetLayout layout,
        std::string hintText)
    {
        using namespace Silverware;

        auto widget = Silverware::MakeUnique<TextInputWidget>();
        widget->SetLayout(std::move(layout));
        widget->SetHintText(std::move(hintText));

        TextInputWidget* rawWidget = widget.get();

        if (!parent.AddChild(Silverware::TUniquePtr<CoreWidget>(widget.release())))
            return nullptr;

        return rawWidget;
    }

    TextAreaWidget* AddTextArea(
        ContainerWidget& parent,
        FWidgetLayout layout,
        std::string hintText)
    {
        using namespace Silverware;

        auto widget = Silverware::MakeUnique<TextAreaWidget>();
        widget->SetLayout(std::move(layout));
        widget->SetHintText(std::move(hintText));

        TextAreaWidget* rawWidget = widget.get();

        if (!parent.AddChild(Silverware::TUniquePtr<CoreWidget>(widget.release())))
            return nullptr;

        return rawWidget;
    }

    Silverware::ListViewWidget* AddListView(
        Silverware::ContainerWidget& parent,
        Silverware::FWidgetLayout layout)
    {
        using namespace Silverware;

        auto widget = Silverware::MakeUnique<ListViewWidget>();
        widget->SetLayout(std::move(layout));
        widget->SetDragSourceEnabled(true);
        widget->SetDropTargetEnabled(true);

        ListViewWidget* rawWidget = widget.get();
        if (!parent.AddChild(Silverware::TUniquePtr<CoreWidget>(widget.release())))
            return nullptr;

        return rawWidget;
    }

    Silverware::DropdownWidget* AddDropdown(
        Silverware::ContainerWidget& parent,
        Silverware::FWidgetLayout layout,
        bool bSearchEnabled,
        std::string placeholderText,
        std::string searchHintText)
    {
        using namespace Silverware;

        auto widget = Silverware::MakeUnique<DropdownWidget>(bSearchEnabled);
        widget->SetLayout(std::move(layout));
        widget->SetPlaceholderText(std::move(placeholderText));
        widget->SetSearchHintText(std::move(searchHintText));

        DropdownWidget* rawWidget = widget.get();
        if (!parent.AddChild(Silverware::TUniquePtr<CoreWidget>(widget.release())))
            return nullptr;

        return rawWidget;
    }

    struct FPlaygroundAssetRecord
    {
        Silverware::FListViewItemID id = Silverware::InvalidListViewItemID;
        const char* kind = nullptr;
        const char* name = nullptr;
        const char* metadata = nullptr;
        Silverware::FListViewItemOptions options{};
    };

    const std::vector<FPlaygroundAssetRecord>& GetPlaygroundAssetRecords()
    {
        using namespace Silverware;

        static const std::vector<FPlaygroundAssetRecord> records{
            {1001, "MESH", "SM_Robot.mesh", "Static mesh  |  2.4 MB", {true, true}},
            {1002, "TEX", "T_Environment.png", "Texture  |  8.1 MB", {true, true}},
            {1003, "MAT", "M_Chrome.mat", "Material  |  14 parameters", {true, true}},
            {1004, "SRC", "Player.cpp", "C++ source  |  12.6 KB", {true, true}},
            {1005, "SCN", "Main.scene", "Scene  |  18 objects", {true, true}},
            {1006, "ANIM", "Walk.anim", "Animation  |  24 frames", {true, true}},
            {1007, "SHDR", "PBR.shader", "Shader  |  HLSL", {true, true}},
            {1008, "DIR", "Materials", "Folder  |  16 assets", {true, true}},
            {1009, "PREF", "Player.prefab", "Prefab  |  7 components", {true, true}},
            {1010, "AUDIO", "Ambience.wav", "Audio  |  44.8 MB", {true, true}},
            {1011, "LOCK", "LegacyAsset.uasset", "Disabled item example", {false, true}},
            {1012, "INFO", "Readme.txt", "Enabled, but not selectable", {true, false}},
            {2001, "MESH", "Rock_Formation.mesh", "Static mesh  |  3.8 MB", {true, true}},
            {2002, "TEX", "T_Stone.png", "Texture  |  5.2 MB", {true, true}},
            {2003, "MAT", "M_Stone.mat", "Material  |  9 parameters", {true, true}},
            {2004, "PREF", "Rock_Cluster.prefab", "Prefab  |  4 objects", {true, true}}
        };

        return records;
    }

    const FPlaygroundAssetRecord* FindPlaygroundAssetRecord(
        Silverware::FListViewItemID id)
    {
        for (const FPlaygroundAssetRecord& record : GetPlaygroundAssetRecords())
            if (record.id == id)
                return &record;

        return nullptr;
    }

    class FPlaygroundAssetItemWidget final : public Silverware::ContainerWidget
    {
    private:
        Silverware::FListViewItemID m_BoundItemID = Silverware::InvalidListViewItemID;
        Silverware::TextWidget* m_KindText = nullptr;
        Silverware::TextWidget* m_NameText = nullptr;
        Silverware::TextWidget* m_MetadataText = nullptr;
        Silverware::ListViewWidget* m_OwnerListView = nullptr;

    public:
        explicit FPlaygroundAssetItemWidget(
            bool bGridPresentation,
            Silverware::ContextMenuWidget* singleSelectionMenu,
            Silverware::ContextMenuWidget* multiSelectionMenu,
            Silverware::ListViewWidget* ownerListView)
            : m_OwnerListView(ownerListView)
        {
            using namespace Silverware;

            AssignContextMenu(singleSelectionMenu);
            SetContextMenuSelector(
                [ownerListView, singleSelectionMenu, multiSelectionMenu](const FContextMenuRequest&) -> CoreWidget*
                {
                    if (ownerListView && ownerListView->GetSelectedItems().size() > 1)
                        return multiSelectionMenu;
                    return singleSelectionMenu;
                });

            FContainerLayout rootLayout = MakeContainerLayout(
                bGridPresentation ? ELayoutDirection::Vertical : ELayoutDirection::Horizontal,
                bGridPresentation ? 3.0f : 10.0f,
                EAlignment::Center,
                EJustification::Start);
            SetContainerLayout(rootLayout);

            FWidgetLayout kindLayout;
            kindLayout.width = bGridPresentation
                ? FLayoutLength::Percent(100.0f)
                : FLayoutLength::Units(52.0f);
            kindLayout.height = bGridPresentation
                ? FLayoutLength::Units(20.0f)
                : FLayoutLength::Auto();
            if (bGridPresentation)
                kindLayout.flexGrow = 0.0f;

            m_KindText = AddText(*this, "ASSET", "ListViewAssetKind");
            if (m_KindText)
                m_KindText->SetLayout(kindLayout);

            FWidgetLayout detailsLayout;
            detailsLayout.width = bGridPresentation
                ? FLayoutLength::Percent(100.0f)
                : FLayoutLength::Units(0.0f);
            detailsLayout.height = FLayoutLength::Auto();
            detailsLayout.flexGrow = bGridPresentation ? 0.0f : 1.0f;
            detailsLayout.flexShrink = 1.0f;

            ContainerWidget* details = AddContainer(
                *this,
                nullptr,
                detailsLayout,
                MakeContainerLayout(
                    ELayoutDirection::Vertical,
                    2.0f,
                    EAlignment::Start,
                    EJustification::Center));

            if (!details)
                return;

            m_NameText = AddText(*details, "Asset name", "ListViewAssetName");
            m_MetadataText = AddText(*details, "Asset metadata", "ListViewAssetMetadata");
        }

        [[nodiscard]] Silverware::FListViewItemID GetBoundItemID() const noexcept
        {
            return m_BoundItemID;
        }

        [[nodiscard]] Silverware::ListViewWidget* GetOwnerListView() const noexcept
        {
            return m_OwnerListView;
        }

        void Bind(const FPlaygroundAssetRecord& record)
        {
            m_BoundItemID = record.id;
            if (m_KindText)
                m_KindText->SetText(record.kind ? record.kind : "ASSET");
            if (m_NameText)
                m_NameText->SetText(record.name ? record.name : "Unnamed asset");
            if (m_MetadataText)
                m_MetadataText->SetText(record.metadata ? record.metadata : "");
        }
    };

    bool ConfigurePlaygroundAssetList(
        Silverware::ListViewWidget& listView,
        bool bGridPresentation,
        Silverware::ContextMenuWidget* singleSelectionMenu,
        Silverware::ContextMenuWidget* multiSelectionMenu,
        const std::vector<Silverware::FListViewItemID>* itemIDs = nullptr)
    {
        using namespace Silverware;

        listView.SetSelectionMode(EListViewSelectionMode::Multiple);
        listView.SetOverscanRows(2);
        if (bGridPresentation)
        {
            listView.SetLayoutMode(EListViewLayoutMode::Grid);
            listView.SetGridItemSize(FUIInputVector2{132.0f, 76.0f});
        }
        else
        {
            listView.SetLayoutMode(EListViewLayoutMode::Vertical);
            listView.SetItemExtent(44.0f);
        }

        const bool bFactoryConfigured = listView.SetItemWidgetFactory(
            [bGridPresentation, singleSelectionMenu, multiSelectionMenu, &listView]() -> Silverware::TUniquePtr<CoreWidget>
            {
                return Silverware::TUniquePtr<CoreWidget>(
                    Silverware::MakeUnique<FPlaygroundAssetItemWidget>(
                        bGridPresentation, singleSelectionMenu, multiSelectionMenu, &listView).release());
            });
        if (!bFactoryConfigured)
            return false;

        listView.SetItemWidgetBinder(
            [](CoreWidget& widget, FListViewItemID id)
            {
                auto* presenter = dynamic_cast<FPlaygroundAssetItemWidget*>(&widget);
                const FPlaygroundAssetRecord* record = FindPlaygroundAssetRecord(id);
                if (presenter && record)
                    presenter->Bind(*record);
            });

        std::vector<FListViewItemDescriptor> descriptors;
        descriptors.reserve(itemIDs ? itemIDs->size() : GetPlaygroundAssetRecords().size());
        for (const FPlaygroundAssetRecord& record : GetPlaygroundAssetRecords())
        {
            if (!itemIDs || std::find(itemIDs->begin(), itemIDs->end(), record.id) != itemIDs->end())
                descriptors.push_back({record.id, record.options});
        }
        if (itemIDs && descriptors.size() != itemIDs->size())
            return false;

        return listView.AddItems(descriptors);
    }

    std::string FormatListViewStatus(const Silverware::ListViewWidget& listView)
    {
        std::ostringstream stream;
        stream << listView.GetSelectedItems().size() << " selected"
               << "  |  active: ";

        if (listView.GetActiveItem() == Silverware::InvalidListViewItemID)
            stream << "none";
        else
            stream << listView.GetActiveItem();

        stream << "  |  presenters: " << listView.GetPresenterCount();
        return stream.str();
    }

    std::unordered_map<Silverware::FTreeViewNodeID, bool>& GetPlaygroundTreeVisibilityStates()
    {
        static std::unordered_map<Silverware::FTreeViewNodeID, bool> states;
        return states;
    }

    const char* GetTreeNodeKindLabel(std::string_view presentationType)
    {
        using namespace Silverware;

        if (presentationType == "Scene")
            return "SCENE";
        if (presentationType == "Folder")
            return "FOLDER";
        if (presentationType == "Actor")
            return "ACTOR";
        if (presentationType == "Component")
            return "COMP";
        if (presentationType == "Widget")
            return "WIDGET";
        if (presentationType == "Audio")
            return "AUDIO";
        return "NODE";
    }

    struct FPlaygroundAssetDragPayload
    {
        std::string assetName;
    };

    struct FPlaygroundExternalFilesDragPayload
    {
        std::uint32_t fileCount = 0;
    };

    enum class EPlaygroundDragPreviewStatus : std::uint8_t
    {
        Neutral,
        Accepted,
        Rejected
    };

    struct FPlaygroundDragPreviewContent
    {
        Silverware::DragPreviewWidget* widget = nullptr;
        Silverware::TextWidget* primaryText = nullptr;
        Silverware::TextWidget* secondaryText = nullptr;
        Silverware::ImageWidget* rejectionIcon = nullptr;
        Silverware::ImageWidget* acceptanceIcon = nullptr;

        void SetMessage(
            std::string primary,
            std::string secondary,
            EPlaygroundDragPreviewStatus status = EPlaygroundDragPreviewStatus::Neutral)
        {
            if (primaryText)
                primaryText->SetText(std::move(primary));
            if (secondaryText)
                secondaryText->SetText(std::move(secondary));

            if (rejectionIcon || acceptanceIcon)
            {
                const auto setIconVisibility = [](Silverware::ImageWidget* icon, bool bVisible)
                {
                    if (!icon)
                        return;

                    Silverware::FWidgetLayout layout = icon->GetLayout();
                    layout.visibility = bVisible
                        ? Silverware::EVisibility::Visible
                        : Silverware::EVisibility::Collapsed;
                    icon->SetLayout(std::move(layout));
                };

                setIconVisibility(rejectionIcon, status == EPlaygroundDragPreviewStatus::Rejected);
                setIconVisibility(acceptanceIcon, status == EPlaygroundDragPreviewStatus::Accepted);
            }
        }

        [[nodiscard]] Silverware::FDragDropPreviewDescriptor MakeDescriptor() const
        {
            Silverware::FDragDropPreviewDescriptor descriptor;
            descriptor.widget = widget ? widget->GetHandle() : Silverware::FWidgetHandle{};
            return descriptor;
        }
    };

    [[nodiscard]] Silverware::ImageWidget* AddDragPreviewStatusIcon(
        Silverware::DragPreviewWidget& preview,
        const Silverware::FResourcePath& iconPath)
    {
        using namespace Silverware;

        auto icon = Silverware::MakeUnique<ImageWidget>();
        FWidgetLayout iconLayout;
        iconLayout.width = FLayoutLength::Units(18.0f);
        iconLayout.height = FLayoutLength::Units(18.0f);
        iconLayout.visibility = EVisibility::Collapsed;
        icon->SetLayout(iconLayout);
        if (!icon->SetSource(iconPath))
            return nullptr;

        FImageStyle imageStyle;
        imageStyle.fit = EImageFit::Contain;
        icon->SetImageStyle(std::move(imageStyle));
        icon->SetStyleVariant("DragPreviewStatusIcon");

        ImageWidget* result = icon.get();
        if (!preview.AddChild(Silverware::TUniquePtr<CoreWidget>(icon.release())))
            return nullptr;
        return result;
    }

    [[nodiscard]] Silverware::TSharedPtr<FPlaygroundDragPreviewContent> AddTextDragPreview(
        Silverware::ContainerWidget& owner,
        const char* variant,
        const char* primaryText,
        const char* secondaryText,
        const Silverware::FResourcePath* rejectionIconPath = nullptr,
        const Silverware::FResourcePath* acceptanceIconPath = nullptr)
    {
        using namespace Silverware;

        auto preview = Silverware::MakeUnique<DragPreviewWidget>();
        preview->SetStyleVariant(variant ? variant : "Default");
        preview->SetLayout(FWidgetLayout{});
        preview->SetContainerLayout(MakeContainerLayout(
            ELayoutDirection::Horizontal,
            8.0f,
            EAlignment::Center,
            EJustification::Start));

        auto state = Silverware::MakeShared<FPlaygroundDragPreviewContent>();
        state->widget = preview.get();

        FWidgetLayout contentLayout;
        contentLayout.width = FLayoutLength::Auto();
        contentLayout.height = FLayoutLength::Auto();
        ContainerWidget* content = AddContainer(
            *preview,
            "DragPreviewTextStack",
            contentLayout,
            MakeContainerLayout(
                ELayoutDirection::Vertical,
                2.0f,
                EAlignment::Start,
                EJustification::Center));
        if (!content)
            return nullptr;

        state->primaryText = AddText(*content, primaryText ? primaryText : "Dragging", "DragPreviewPrimary");
        state->secondaryText = AddText(*content, secondaryText ? secondaryText : "", "DragPreviewSecondary");
        if (!state->primaryText || !state->secondaryText)
            return nullptr;

        if (rejectionIconPath)
        {
            state->rejectionIcon = AddDragPreviewStatusIcon(*preview, *rejectionIconPath);
            if (!state->rejectionIcon)
                return nullptr;
        }
        if (acceptanceIconPath)
        {
            state->acceptanceIcon = AddDragPreviewStatusIcon(*preview, *acceptanceIconPath);
            if (!state->acceptanceIcon)
                return nullptr;
        }

        if (!owner.AddChild(Silverware::TUniquePtr<CoreWidget>(preview.release())))
            return nullptr;

        return state;
    }

    [[nodiscard]] bool IsTreeNodeDescendant(
        const Silverware::TreeViewWidget& treeView,
        Silverware::FTreeViewNodeID node,
        Silverware::FTreeViewNodeID ancestor)
    {
        using namespace Silverware;

        std::optional<FTreeViewNodeID> parent = treeView.GetParentNode(node);
        while (parent)
        {
            if (*parent == ancestor)
                return true;
            parent = treeView.GetParentNode(*parent);
        }
        return false;
    }

    struct FPlaygroundTreeReparentPreviewState
    {
        Silverware::TSharedPtr<FPlaygroundDragPreviewContent> content;

        void Update(
            const Silverware::TreeViewWidget& treeView,
            const Silverware::FDragDropActiveContext& context) const
        {
            using namespace Silverware;

            if (!content)
                return;

            const auto* payload = context.payload.Get<FTreeViewNodeDragPayload>();
            if (!payload || payload->nodes.empty())
                return;

            const FTreeViewNodeID sourceNode = payload->nodes.front();
            const std::string sourceLabel(treeView.GetNodeLabel(sourceNode));
            const FTreeViewNodeID targetNode = static_cast<FTreeViewNodeID>(context.semanticTargetID);
            const TreeViewWidget* targetTreeView = nullptr;
            for (CoreWidget* current = context.hitWidget.Get(); current; current = current->GetParent())
            {
                if (auto* candidate = dynamic_cast<TreeViewWidget*>(current))
                {
                    targetTreeView = candidate;
                    break;
                }
            }
            const bool bHasTarget = targetTreeView && targetNode != InvalidTreeViewNodeID &&
                targetTreeView->ContainsNode(targetNode);
            const bool bCrossTree = targetTreeView && targetTreeView != &treeView;
            const std::string targetLabel = bHasTarget
                ? std::string(targetTreeView->GetNodeLabel(targetNode))
                : std::string{};

            if (context.acceptance == EDragDropAcceptance::Reject && bHasTarget)
            {
                bool bWouldCreateCycle = false;
                for (const FTreeViewNodeID draggedNode : payload->nodes)
                {
                    if (!bCrossTree && (draggedNode == targetNode ||
                        IsTreeNodeDescendant(treeView, targetNode, draggedNode)))
                    {
                        bWouldCreateCycle = true;
                        break;
                    }
                }

                if (context.dropPosition == EDragDropPosition::On)
                {
                    const bool bReparentingDisabled = !treeView.IsReparentingEnabled() ||
                        (targetTreeView && !targetTreeView->IsReparentingEnabled());
                    content->SetMessage(
                        "Cannot Reparent " + sourceLabel + " to " + targetLabel,
                        bWouldCreateCycle
                            ? "A node cannot be moved into its own descendant."
                            : (bReparentingDisabled
                                ? "Reparenting is disabled for this TreeView."
                                : (bCrossTree ? "Cross-tree transfer is not available." :
                                    "This node cannot contain children.")),
                        EPlaygroundDragPreviewStatus::Rejected);
                }
                else
                {
                    content->SetMessage(
                        "Cannot Reorder " + sourceLabel + " near " + targetLabel,
                        bWouldCreateCycle
                            ? "Moving this node here would create a hierarchy cycle."
                            : "This sibling position is not available.",
                        EPlaygroundDragPreviewStatus::Rejected);
                }
                return;
            }

            if (context.acceptance == EDragDropAcceptance::Accept && bHasTarget)
            {
                switch (context.dropPosition)
                {
                    case EDragDropPosition::Before:
                        content->SetMessage(
                            "Reordering " + sourceLabel + " before " + targetLabel,
                            "Drop to place this node before its sibling.",
                            EPlaygroundDragPreviewStatus::Accepted);
                        return;
                    case EDragDropPosition::After:
                        content->SetMessage(
                            "Reordering " + sourceLabel + " after " + targetLabel,
                            "Drop to place this node after its sibling.",
                            EPlaygroundDragPreviewStatus::Accepted);
                        return;
                    case EDragDropPosition::On:
                    {
                        const std::optional<FTreeViewNodeID> currentParent =
                            treeView.GetParentNode(sourceNode);
                        const bool bKeepsParent = currentParent && *currentParent == targetNode;
                        content->SetMessage(
                            bKeepsParent
                                ? "Reordering " + sourceLabel + " within " + targetLabel
                                : "Reparenting " + sourceLabel + " to " + targetLabel,
                            bCrossTree
                                ? "Drop to transfer this hierarchy into the other TreeView."
                                : (bKeepsParent
                                    ? "Drop to move this node to the end of its current parent."
                                    : "Drop to make this node a child of the destination."),
                            EPlaygroundDragPreviewStatus::Accepted);
                        return;
                    }
                    default:
                        break;
                }
            }

            if (context.acceptance == EDragDropAcceptance::Reject)
            {
                content->SetMessage(
                    "Cannot Move " + sourceLabel,
                    "This drop would change the node's parent or is not allowed.",
                    EPlaygroundDragPreviewStatus::Rejected);
                return;
            }

            if (context.acceptance == EDragDropAcceptance::Accept)
            {
                content->SetMessage(
                    "Move " + sourceLabel,
                    "Drop to append this node to the root collection.",
                    EPlaygroundDragPreviewStatus::Accepted);
                return;
            }

            content->SetMessage(
                "Move " + sourceLabel,
                "Drop above or below a node to reorder, or onto a folder to reparent.");
        }
    };

    struct FPlaygroundAssetMovePreviewState
    {
        Silverware::TSharedPtr<FPlaygroundDragPreviewContent> content;

        void Update(const Silverware::FDragDropActiveContext& context) const
        {
            using namespace Silverware;

            if (!content)
                return;

            const auto* payload = context.payload.Get<FPlaygroundAssetDragPayload>();
            if (!payload)
                return;

            const char* targetName = nullptr;
            switch (context.semanticTargetID)
            {
                case 7101: targetName = "Materials"; break;
                case 7102: targetName = "Read Only"; break;
                default: break;
            }

            if (context.acceptance == EDragDropAcceptance::Reject && targetName)
            {
                content->SetMessage(
                    "Cannot move " + payload->assetName + " to " + targetName,
                    "This destination is read-only.",
                    EPlaygroundDragPreviewStatus::Rejected);
            }
            else if (context.acceptance == EDragDropAcceptance::Accept && targetName)
            {
                content->SetMessage(
                    "Move " + payload->assetName + " to " + targetName,
                    "Drop to move this asset into the folder.",
                    EPlaygroundDragPreviewStatus::Accepted);
            }
            else if (context.acceptance == EDragDropAcceptance::Accept)
            {
                content->SetMessage(
                    "Move " + payload->assetName,
                    "Drop to complete this move.",
                    EPlaygroundDragPreviewStatus::Accepted);
            }
            else
            {
                content->SetMessage(
                    "Move " + payload->assetName,
                    "Choose a destination folder.");
            }
        }
    };

    struct FPlaygroundImportPreviewState
    {
        Silverware::TSharedPtr<FPlaygroundDragPreviewContent> content;

        void Update(const Silverware::FDragDropActiveContext& context) const
        {
            using namespace Silverware;

            if (!content)
                return;

            const auto* payload = context.payload.Get<FPlaygroundExternalFilesDragPayload>();
            if (!payload)
                return;

            if (context.acceptance == EDragDropAcceptance::Accept)
            {
                content->SetMessage(
                    "Import " + std::to_string(payload->fileCount) + " files",
                    "Into Project / Content",
                    EPlaygroundDragPreviewStatus::Accepted);
            }
            else
            {
                content->SetMessage(
                    std::to_string(payload->fileCount) + " external files",
                    "Drop into Project Content to import.");
            }
        }
    };

    [[nodiscard]] Silverware::TSharedPtr<FPlaygroundDragPreviewContent> AddImportDragPreview(
        Silverware::ContainerWidget& owner,
        const Silverware::FResourcePath* rejectionIconPath,
        const Silverware::FResourcePath* acceptanceIconPath)
    {
        using namespace Silverware;

        auto preview = Silverware::MakeUnique<DragPreviewWidget>();
        preview->SetStyleVariant("MinimalFiles");
        preview->SetContainerLayout(MakeContainerLayout(
            ELayoutDirection::Horizontal,
            10.0f,
            EAlignment::Center,
            EJustification::Start));

        auto state = Silverware::MakeShared<FPlaygroundDragPreviewContent>();
        state->widget = preview.get();

        FWidgetLayout stackLayout;
        stackLayout.width = FLayoutLength::Auto();
        stackLayout.height = FLayoutLength::Auto();
        ContainerWidget* fileStack = AddContainer(
            *preview,
            "DragPreviewFileStack",
            stackLayout,
            MakeContainerLayout(
                ELayoutDirection::Horizontal,
                3.0f,
                EAlignment::Center,
                EJustification::Start));
        if (!fileStack)
            return nullptr;

        for (const char* label : {"PNG", "FBX", "WAV", "+4"})
        {
            FWidgetLayout tileLayout;
            tileLayout.width = FLayoutLength::Units(label[0] == '+' ? 28.0f : 34.0f);
            tileLayout.height = FLayoutLength::Units(38.0f);
            ContainerWidget* tile = AddContainer(
                *fileStack,
                label[0] == '+' ? "DragPreviewFileCount" : "DragPreviewFileTile",
                tileLayout,
                MakeContainerLayout(
                    ELayoutDirection::Horizontal,
                    0.0f,
                    EAlignment::Center,
                    EJustification::Center));
            if (!tile || !AddText(*tile, label, "DragPreviewFileTileLabel"))
                return nullptr;
        }

        FWidgetLayout textStackLayout;
        textStackLayout.width = FLayoutLength::Auto();
        textStackLayout.height = FLayoutLength::Auto();
        ContainerWidget* textStack = AddContainer(
            *preview,
            "DragPreviewTextStack",
            textStackLayout,
            MakeContainerLayout(
                ELayoutDirection::Vertical,
                2.0f,
                EAlignment::Start,
                EJustification::Center));
        if (!textStack)
            return nullptr;

        state->primaryText = AddText(*textStack, "7 external files", "DragPreviewPrimary");
        state->secondaryText = AddText(*textStack, "Drop into Project Content to import.", "DragPreviewSecondary");
        if (!state->primaryText || !state->secondaryText)
            return nullptr;

        if (rejectionIconPath)
        {
            state->rejectionIcon = AddDragPreviewStatusIcon(*preview, *rejectionIconPath);
            if (!state->rejectionIcon)
                return nullptr;
        }
        if (acceptanceIconPath)
        {
            state->acceptanceIcon = AddDragPreviewStatusIcon(*preview, *acceptanceIconPath);
            if (!state->acceptanceIcon)
                return nullptr;
        }

        if (!owner.AddChild(Silverware::TUniquePtr<CoreWidget>(preview.release())))
            return nullptr;

        return state;
    }

    class FPlaygroundTreeNodeWidget final : public Silverware::ContainerWidget,
        public Silverware::IDragDropTarget
    {
    private:
        Silverware::TreeViewWidget* m_OwnerTreeView = nullptr;
        Silverware::FTreeViewNodeID m_BoundNodeID = Silverware::InvalidTreeViewNodeID;
        Silverware::TextWidget* m_KindText = nullptr;
        Silverware::TextWidget* m_NameText = nullptr;
        Silverware::CheckboxWidget* m_VisibilityCheckbox = nullptr;
        Silverware::ButtonWidget* m_ActionButton = nullptr;
        Silverware::FEventConnection m_VisibilityChangedConnection;
        Silverware::FEventConnection m_ActionClickedConnection;
        bool m_bBinding = false;

    public:
        explicit FPlaygroundTreeNodeWidget(
            Silverware::TreeViewWidget& ownerTreeView,
            const Silverware::FTreeViewNodeContext& context)
            : m_OwnerTreeView(&ownerTreeView)
        {
            using namespace Silverware;

            SetStyleVariant("PlaygroundDragTreeNode");
            SetPointerInteractable(true);
            SetContainerLayout(MakeContainerLayout(
                ELayoutDirection::Horizontal,
                8.0f,
                EAlignment::Center,
                EJustification::Start));

            FWidgetLayout kindLayout;
            kindLayout.width = FLayoutLength::Units(62.0f);
            kindLayout.height = FLayoutLength::Auto();
            m_KindText = AddText(*this, GetTreeNodeKindLabel(context.presentationType), "ListViewAssetKind");
            if (m_KindText)
                m_KindText->SetLayout(kindLayout);

            FWidgetLayout nameLayout;
            nameLayout.width = FLayoutLength::Units(0.0f);
            nameLayout.height = FLayoutLength::Auto();
            nameLayout.flexGrow = 1.0f;
            nameLayout.flexShrink = 1.0f;
            m_NameText = AddText(*this, std::string(context.label), "ListViewAssetName");
            if (m_NameText)
                m_NameText->SetLayout(nameLayout);

            const bool bHasVisibilityControl =
                context.presentationType == "Actor" ||
                context.presentationType == "Component" ||
                context.presentationType == "Widget";
            if (bHasVisibilityControl)
            {
                auto checkbox = Silverware::MakeUnique<CheckboxWidget>();
                FWidgetLayout checkboxLayout;
                checkboxLayout.width = FLayoutLength::Units(18.0f);
                checkboxLayout.height = FLayoutLength::Units(18.0f);
                checkbox->SetLayout(checkboxLayout);
                m_VisibilityCheckbox = checkbox.get();

                if (!AddChild(Silverware::TUniquePtr<CoreWidget>(checkbox.release())))
                    m_VisibilityCheckbox = nullptr;
            }

            const bool bHasActionButton =
                context.presentationType == "Scene" ||
                context.presentationType == "Actor" ||
                context.presentationType == "Widget";
            if (bHasActionButton)
            {
                FWidgetLayout actionLayout;
                actionLayout.width = FLayoutLength::Units(28.0f);
                actionLayout.height = FLayoutLength::Units(22.0f);
                m_ActionButton = AddButton(
                    *this,
                    nullptr,
                    actionLayout,
                    MakeContainerLayout(
                        ELayoutDirection::Horizontal,
                        0.0f,
                        EAlignment::Center,
                        EJustification::Center));

                if (m_ActionButton)
                {
                    (void)AddText(*m_ActionButton, "...", "Mono");
                    m_ActionClickedConnection = m_ActionButton->OnClick().Connect(
                        [this](FClickEvent& event)
                        {
                            event.MarkHandled();
                            std::cout << "[SilverwarePlayground]: TreeView node action requested for node "
                                      << m_BoundNodeID << ".\n";
                        });
                }
            }

            if (m_VisibilityCheckbox)
            {
                m_VisibilityChangedConnection = m_VisibilityCheckbox->OnCheckedChanged().Connect(
                    [this](TValueChangedEvent<bool>& event)
                    {
                        if (m_bBinding || m_BoundNodeID == InvalidTreeViewNodeID)
                            return;

                        GetPlaygroundTreeVisibilityStates()[m_BoundNodeID] = event.newValue;
                        std::cout << "[SilverwarePlayground]: TreeView node " << m_BoundNodeID
                                  << " visibility " << (event.newValue ? "enabled" : "disabled") << ".\n";
                    });
            }
        }

        [[nodiscard]] Silverware::FTreeViewNodeID GetBoundNodeID() const noexcept
        {
            return m_BoundNodeID;
        }

        [[nodiscard]] const Silverware::CoreWidget* GetDropPositionWidget(
            const Silverware::FDragDropActiveContext& context) const noexcept override
        {
            (void)context;
            return this;
        }

        [[nodiscard]] Silverware::FDragDropEvaluation EvaluateDrop(
            const Silverware::FDragDropActiveContext& context) const override
        {
            using namespace Silverware;

            if (!m_OwnerTreeView || m_BoundNodeID == InvalidTreeViewNodeID ||
                !m_OwnerTreeView->ContainsNode(m_BoundNodeID))
            {
                return FDragDropEvaluation::Ignore();
            }

            // The row owns only the visual treatment for an On drop. Reuse the
            // TreeView's authoritative validation so disabled reparenting, cycle
            // prevention, and the master drop-target switch cannot be bypassed.
            const FDragDropEvaluation evaluation = m_OwnerTreeView->EvaluateDrop(context);
            if (evaluation.position != EDragDropPosition::On ||
                evaluation.semanticTargetID != m_BoundNodeID)
            {
                // Before / After belong to the TreeView ancestor, which resolves
                // the canonical sibling insertion boundary and its indicator.
                return FDragDropEvaluation::Ignore();
            }

            return evaluation;
        }

        void OnDragEnter(const Silverware::FDragDropActiveContext& context) override
        {
            OnDragOver(context);
        }

        void OnDragOver(const Silverware::FDragDropActiveContext& context) override
        {
            const char* state = context.acceptance == Silverware::EDragDropAcceptance::Accept
                ? "accepted"
                : "rejected";
            (void)SetStyleAttribute("drop-state", state);
        }

        void OnDragLeave(const Silverware::FDragDropActiveContext& context) override
        {
            if (m_OwnerTreeView)
                m_OwnerTreeView->OnDragLeave(context);
            (void)RemoveStyleAttribute("drop-state");
        }

        void OnDragDropUpdate(const Silverware::FDragDropActiveContext& context, float deltaSeconds) override
        {
            if (m_OwnerTreeView)
                m_OwnerTreeView->OnDragDropUpdate(context, deltaSeconds);
        }

        [[nodiscard]] bool OnDrop(const Silverware::FDragDropActiveContext& context) override
        {
            // Do not call MoveNode directly here: TreeViewWidget::OnDrop performs
            // the same policy checks as EvaluateDrop at commit time, so changing
            // SetReparentingEnabled(false) during an active drag is still safe.
            return m_OwnerTreeView && m_OwnerTreeView->OnDrop(context);
        }

        void Bind(const Silverware::FTreeViewNodeContext& context)
        {
            using namespace Silverware;

            // Presenters are recycled; never carry drop feedback to a different node.
            (void)RemoveStyleAttribute("drop-state");
            m_BoundNodeID = context.id;
            if (m_KindText)
                m_KindText->SetText(GetTreeNodeKindLabel(context.presentationType));
            if (m_NameText)
                m_NameText->SetText(std::string(context.label));

            if (m_VisibilityCheckbox)
            {
                auto& states = GetPlaygroundTreeVisibilityStates();
                const auto [it, inserted] = states.try_emplace(context.id, true);
                (void)inserted;

                m_bBinding = true;
                m_VisibilityCheckbox->SetChecked(it->second);
                m_bBinding = false;
            }
        }
    };

    class FPlaygroundTreeViewDragSource final : public Silverware::ContainerWidget,
        public Silverware::IDragDropSource
    {
    private:
        Silverware::TreeViewWidget* m_TreeView = nullptr;
        Silverware::TSharedPtr<FPlaygroundTreeReparentPreviewState> m_PreviewState;

        [[nodiscard]] const FPlaygroundTreeNodeWidget* FindNodePresenter(
            const Silverware::CoreWidget* widget) const noexcept
        {
            for (const Silverware::CoreWidget* current = widget; current; current = current->GetParent())
            {
                // Preserve interactive descendants such as the visibility checkbox and
                // action button; dragging should only begin from the rest of the row.
                if (dynamic_cast<const Silverware::CheckboxWidget*>(current) ||
                    dynamic_cast<const Silverware::ButtonWidget*>(current))
                {
                    return nullptr;
                }

                if (auto* presenter = dynamic_cast<const FPlaygroundTreeNodeWidget*>(current))
                    return presenter;
                if (current == m_TreeView)
                    break;
            }
            return nullptr;
        }

        [[nodiscard]] std::vector<Silverware::FTreeViewNodeID> ResolveDraggedNodes(
            const Silverware::CoreWidget* hitWidget) const
        {
            using namespace Silverware;

            if (!m_TreeView)
                return {};

            const FPlaygroundTreeNodeWidget* presenter = FindNodePresenter(hitWidget);
            if (!presenter)
                return {};

            const FTreeViewNodeID hitNode = presenter->GetBoundNodeID();
            if (hitNode == InvalidTreeViewNodeID || !m_TreeView->ContainsNode(hitNode))
                return {};

            std::vector<FTreeViewNodeID> selectedNodes = m_TreeView->IsNodeSelected(hitNode)
                ? m_TreeView->GetSelectedNodes()
                : std::vector<FTreeViewNodeID>{hitNode};
            if (selectedNodes.empty())
                return {};

            std::unordered_set<FTreeViewNodeID> selectedSet(selectedNodes.begin(), selectedNodes.end());
            std::vector<FTreeViewNodeID> topLevelNodes;
            topLevelNodes.reserve(selectedNodes.size());
            for (const FTreeViewNodeID selectedNode : selectedNodes)
            {
                bool bHasSelectedAncestor = false;
                std::optional<FTreeViewNodeID> parent = m_TreeView->GetParentNode(selectedNode);
                while (parent)
                {
                    if (selectedSet.contains(*parent))
                    {
                        bHasSelectedAncestor = true;
                        break;
                    }
                    parent = m_TreeView->GetParentNode(*parent);
                }
                if (!bHasSelectedAncestor)
                    topLevelNodes.push_back(selectedNode);
            }
            return topLevelNodes;
        }

    public:
        explicit FPlaygroundTreeViewDragSource(
            Silverware::TSharedPtr<FPlaygroundTreeReparentPreviewState> previewState)
            : m_PreviewState(std::move(previewState))
        {
            SetPointerInteractable(true);
            SetContainerLayout(MakeContainerLayout(ELayoutDirection::Vertical, 0.0f));
        }

        void SetTreeView(Silverware::TreeViewWidget* treeView) noexcept
        {
            m_TreeView = treeView;
        }

        [[nodiscard]] bool CanStartDrag(const Silverware::FDragDropInitialContext& context) const override
        {
            return m_TreeView && context.button == Silverware::EUIPointerButton::Primary &&
                m_TreeView->IsEnabled() && !ResolveDraggedNodes(context.hitWidget.Get()).empty();
        }

        [[nodiscard]] Silverware::FDragDropPayload CreateDragPayload(
            const Silverware::FDragDropInitialContext& context) override
        {
            if (!m_TreeView)
                return {};

            if (ResolveDraggedNodes(context.hitWidget.Get()).empty())
                return {};

            // Reuse TreeView's payload contract so its built-in target can handle
            // Before / On / After / Append using the authoritative hierarchy model.
            return m_TreeView->CreateDragPayload(context);
        }

        [[nodiscard]] Silverware::EDragDropOperationFlags GetSupportedOperations(
            const Silverware::FDragDropInitialContext& context,
            const Silverware::FDragDropPayload& payload) const override
        {
            (void)context;
            return payload.Get<Silverware::FTreeViewNodeDragPayload>()
                ? Silverware::EDragDropOperationFlags::Move
                : Silverware::EDragDropOperationFlags::None;
        }

        void OnDragStarted(const Silverware::FDragDropActiveContext& context) override
        {
            if (m_TreeView)
                m_TreeView->OnDragStarted(context);
        }

        void OnDragEnded(const Silverware::FDragDropActiveContext& context) override
        {
            if (m_TreeView)
                m_TreeView->OnDragEnded(context);
        }

        [[nodiscard]] std::optional<Silverware::FDragDropPreviewDescriptor> CreateDragPreview(
            const Silverware::FDragDropActiveContext& context) override
        {
            (void)context;
            return m_PreviewState && m_PreviewState->content
                ? std::optional<Silverware::FDragDropPreviewDescriptor>{m_PreviewState->content->MakeDescriptor()}
                : std::nullopt;
        }

        void OnDragPreviewUpdated(const Silverware::FDragDropActiveContext& context) override
        {
            if (m_TreeView && m_PreviewState)
                m_PreviewState->Update(*m_TreeView, context);
        }
    };

    class FPlaygroundAssetDragSourceWidget final : public Silverware::ContainerWidget,
        public Silverware::IDragDropSource
    {
    private:
        std::string m_AssetName;
        Silverware::TSharedPtr<FPlaygroundAssetMovePreviewState> m_PreviewState;

    public:
        FPlaygroundAssetDragSourceWidget(
            std::string assetName,
            Silverware::TSharedPtr<FPlaygroundAssetMovePreviewState> previewState)
            : m_AssetName(std::move(assetName)),
              m_PreviewState(std::move(previewState))
        {
            using namespace Silverware;

            SetStyleVariant("DragPreviewAssetSource");
            SetPointerInteractable(true);
            SetContainerLayout(MakeContainerLayout(
                ELayoutDirection::Horizontal,
                8.0f,
                EAlignment::Center,
                EJustification::Start));
            (void)AddText(*this, "MESH", "ListViewAssetKind");
            (void)AddText(*this, m_AssetName, "ListViewAssetName");
        }

        [[nodiscard]] bool CanStartDrag(const Silverware::FDragDropInitialContext& context) const override
        {
            return context.button == Silverware::EUIPointerButton::Primary && IsEnabled();
        }

        [[nodiscard]] Silverware::FDragDropPayload CreateDragPayload(
            const Silverware::FDragDropInitialContext& context) override
        {
            (void)context;
            return Silverware::FDragDropPayload::Create(FPlaygroundAssetDragPayload{m_AssetName});
        }

        [[nodiscard]] Silverware::EDragDropOperationFlags GetSupportedOperations(
            const Silverware::FDragDropInitialContext& context,
            const Silverware::FDragDropPayload& payload) const override
        {
            (void)context;
            return payload.Get<FPlaygroundAssetDragPayload>()
                ? Silverware::EDragDropOperationFlags::Move
                : Silverware::EDragDropOperationFlags::None;
        }

        [[nodiscard]] std::optional<Silverware::FDragDropPreviewDescriptor> CreateDragPreview(
            const Silverware::FDragDropActiveContext& context) override
        {
            (void)context;
            return m_PreviewState && m_PreviewState->content
                ? std::optional<Silverware::FDragDropPreviewDescriptor>{m_PreviewState->content->MakeDescriptor()}
                : std::nullopt;
        }

        void OnDragPreviewUpdated(const Silverware::FDragDropActiveContext& context) override
        {
            if (m_PreviewState)
                m_PreviewState->Update(context);
        }
    };

    class FPlaygroundAssetFolderTargetWidget final : public Silverware::ContainerWidget,
        public Silverware::IDragDropTarget
    {
    private:
        std::string m_FolderName;
        std::uint64_t m_TargetID = 0;
        bool m_bAcceptsMoves = true;
        Silverware::TextWidget* m_StatusText = nullptr;

    public:
        FPlaygroundAssetFolderTargetWidget(
            std::string folderName,
            std::uint64_t targetID,
            bool bAcceptsMoves,
            Silverware::TextWidget* statusText)
            : m_FolderName(std::move(folderName)),
              m_TargetID(targetID),
              m_bAcceptsMoves(bAcceptsMoves),
              m_StatusText(statusText)
        {
            using namespace Silverware;

            SetStyleVariant("DragPreviewFolderTarget");
            SetPointerInteractable(true);
            SetContainerLayout(MakeContainerLayout(
                ELayoutDirection::Vertical,
                3.0f,
                EAlignment::Center,
                EJustification::Center));
            (void)AddText(*this, "DIR", "ListViewAssetKind");
            (void)AddText(*this, m_FolderName, "ListViewAssetName");
        }

        [[nodiscard]] const Silverware::CoreWidget* GetDropPositionWidget(
            const Silverware::FDragDropActiveContext& context) const noexcept override
        {
            (void)context;
            return this;
        }

        [[nodiscard]] Silverware::FDragDropEvaluation EvaluateDrop(
            const Silverware::FDragDropActiveContext& context) const override
        {
            if (!context.payload.Get<FPlaygroundAssetDragPayload>())
                return Silverware::FDragDropEvaluation::Ignore();

            return m_bAcceptsMoves
                ? Silverware::FDragDropEvaluation::Accept(
                    Silverware::EDragDropOperation::Move,
                    Silverware::EDragDropPosition::On,
                    m_TargetID)
                : Silverware::FDragDropEvaluation::Reject(
                    Silverware::EDragDropPosition::On,
                    m_TargetID);
        }

        void OnDragEnter(const Silverware::FDragDropActiveContext& context) override
        {
            OnDragOver(context);
        }

        void OnDragOver(const Silverware::FDragDropActiveContext& context) override
        {
            (void)SetStyleAttribute("drop-state",
                context.acceptance == Silverware::EDragDropAcceptance::Accept ? "accepted" : "rejected");
        }

        void OnDragLeave(const Silverware::FDragDropActiveContext& context) override
        {
            (void)context;
            (void)RemoveStyleAttribute("drop-state");
        }

        [[nodiscard]] bool OnDrop(const Silverware::FDragDropActiveContext& context) override
        {
            const auto* payload = context.payload.Get<FPlaygroundAssetDragPayload>();
            if (!payload || !m_bAcceptsMoves || context.acceptance != Silverware::EDragDropAcceptance::Accept ||
                context.operation != Silverware::EDragDropOperation::Move)
            {
                return false;
            }

            if (m_StatusText)
                m_StatusText->SetText("Moved " + payload->assetName + " into " + m_FolderName + ".");
            return true;
        }
    };

    class FPlaygroundExternalFilesSourceWidget final : public Silverware::ContainerWidget,
        public Silverware::IDragDropSource
    {
    private:
        std::uint32_t m_FileCount = 7;
        Silverware::TSharedPtr<FPlaygroundImportPreviewState> m_PreviewState;

    public:
        explicit FPlaygroundExternalFilesSourceWidget(
            Silverware::TSharedPtr<FPlaygroundImportPreviewState> previewState)
            : m_PreviewState(std::move(previewState))
        {
            using namespace Silverware;

            SetStyleVariant("DragPreviewExternalFilesSource");
            SetPointerInteractable(true);
            SetContainerLayout(MakeContainerLayout(
                ELayoutDirection::Horizontal,
                8.0f,
                EAlignment::Center,
                EJustification::Start));
            (void)AddText(*this, "PNG  FBX  WAV", "ListViewAssetKind");
            (void)AddText(*this, "7 external files", "ListViewAssetName");
        }

        [[nodiscard]] bool CanStartDrag(const Silverware::FDragDropInitialContext& context) const override
        {
            return context.button == Silverware::EUIPointerButton::Primary && IsEnabled();
        }

        [[nodiscard]] Silverware::FDragDropPayload CreateDragPayload(
            const Silverware::FDragDropInitialContext& context) override
        {
            (void)context;
            return Silverware::FDragDropPayload::Create(FPlaygroundExternalFilesDragPayload{m_FileCount});
        }

        [[nodiscard]] Silverware::EDragDropOperationFlags GetSupportedOperations(
            const Silverware::FDragDropInitialContext& context,
            const Silverware::FDragDropPayload& payload) const override
        {
            (void)context;
            return payload.Get<FPlaygroundExternalFilesDragPayload>()
                ? Silverware::EDragDropOperationFlags::Copy
                : Silverware::EDragDropOperationFlags::None;
        }

        [[nodiscard]] std::optional<Silverware::FDragDropPreviewDescriptor> CreateDragPreview(
            const Silverware::FDragDropActiveContext& context) override
        {
            (void)context;
            return m_PreviewState && m_PreviewState->content
                ? std::optional<Silverware::FDragDropPreviewDescriptor>{m_PreviewState->content->MakeDescriptor()}
                : std::nullopt;
        }

        void OnDragPreviewUpdated(const Silverware::FDragDropActiveContext& context) override
        {
            if (m_PreviewState)
                m_PreviewState->Update(context);
        }
    };

    class FPlaygroundProjectContentTargetWidget final : public Silverware::ContainerWidget,
        public Silverware::IDragDropTarget
    {
    private:
        Silverware::TextWidget* m_StatusText = nullptr;

    public:
        explicit FPlaygroundProjectContentTargetWidget(Silverware::TextWidget* statusText)
            : m_StatusText(statusText)
        {
            using namespace Silverware;

            SetStyleVariant("DragPreviewProjectContentTarget");
            SetPointerInteractable(true);
            SetContainerLayout(MakeContainerLayout(
                ELayoutDirection::Vertical,
                3.0f,
                EAlignment::Center,
                EJustification::Center));
            (void)AddText(*this, "IMPORT", "ListViewAssetKind");
            (void)AddText(*this, "Project Content", "ListViewAssetName");
        }

        [[nodiscard]] const Silverware::CoreWidget* GetDropPositionWidget(
            const Silverware::FDragDropActiveContext& context) const noexcept override
        {
            (void)context;
            return this;
        }

        [[nodiscard]] Silverware::FDragDropEvaluation EvaluateDrop(
            const Silverware::FDragDropActiveContext& context) const override
        {
            return context.payload.Get<FPlaygroundExternalFilesDragPayload>()
                ? Silverware::FDragDropEvaluation::Accept(
                    Silverware::EDragDropOperation::Copy,
                    Silverware::EDragDropPosition::On,
                    7201)
                : Silverware::FDragDropEvaluation::Ignore();
        }

        void OnDragEnter(const Silverware::FDragDropActiveContext& context) override
        {
            OnDragOver(context);
        }

        void OnDragOver(const Silverware::FDragDropActiveContext& context) override
        {
            (void)SetStyleAttribute("drop-state",
                context.acceptance == Silverware::EDragDropAcceptance::Accept ? "accepted" : "rejected");
        }

        void OnDragLeave(const Silverware::FDragDropActiveContext& context) override
        {
            (void)context;
            (void)RemoveStyleAttribute("drop-state");
        }

        [[nodiscard]] bool OnDrop(const Silverware::FDragDropActiveContext& context) override
        {
            const auto* payload = context.payload.Get<FPlaygroundExternalFilesDragPayload>();
            if (!payload || context.acceptance != Silverware::EDragDropAcceptance::Accept ||
                context.operation != Silverware::EDragDropOperation::Copy)
            {
                return false;
            }

            if (m_StatusText)
                m_StatusText->SetText("Import requested for " + std::to_string(payload->fileCount) + " files.");
            return true;
        }
    };

    Silverware::TreeViewWidget* AddTreeView(
        Silverware::ContainerWidget& parent,
        Silverware::FWidgetLayout layout)
    {
        using namespace Silverware;

        auto widget = Silverware::MakeUnique<TreeViewWidget>();
        widget->SetLayout(std::move(layout));

        TreeViewWidget* rawWidget = widget.get();
        if (!parent.AddChild(Silverware::TUniquePtr<CoreWidget>(widget.release())))
            return nullptr;

        return rawWidget;
    }

    Silverware::ContextMenuWidget* AddContextMenu(
        Silverware::ContainerWidget& owner,
        const char* variant)
    {
        using namespace Silverware;

        auto widget = Silverware::MakeUnique<ContextMenuWidget>();
        if (variant && *variant)
            widget->SetStyleVariant(variant);
        widget->SetContainerLayout(MakeContainerLayout(
            ELayoutDirection::Vertical,
            4.0f,
            EAlignment::Stretch,
            EJustification::Start));

        ContextMenuWidget* rawWidget = widget.get();
        if (!owner.AddChild(Silverware::TUniquePtr<CoreWidget>(widget.release())))
            return nullptr;

        return rawWidget;
    }

    Silverware::TUniquePtr<Silverware::ContextMenuWidget> MakeContextMenu(const char* variant)
    {
        using namespace Silverware;

        auto widget = Silverware::MakeUnique<ContextMenuWidget>();
        if (variant && *variant)
            widget->SetStyleVariant(variant);
        widget->SetContainerLayout(MakeContainerLayout(
            ELayoutDirection::Vertical,
            4.0f,
            EAlignment::Stretch,
            EJustification::Start));
        return widget;
    }

    Silverware::MenuItemWidget* AddMenuItem(
        Silverware::ContainerWidget& parent,
        const char* label,
        const char* trailing = nullptr)
    {
        using namespace Silverware;

        auto widget = Silverware::MakeUnique<MenuItemWidget>();
        FWidgetLayout itemLayout;
        itemLayout.width = FLayoutLength::Percent(100.0f);
        itemLayout.height = FLayoutLength::Auto();
        widget->SetLayout(itemLayout);
        widget->SetContainerLayout(MakeContainerLayout(
            ELayoutDirection::Horizontal,
            10.0f,
            EAlignment::Center,
            EJustification::SpaceBetween));

        MenuItemWidget* rawWidget = widget.get();
        if (!parent.AddChild(Silverware::TUniquePtr<CoreWidget>(widget.release())))
            return nullptr;

        TextWidget* labelWidget = AddText(*rawWidget, label ? label : "Action", "Body");
        if (!labelWidget)
            return nullptr;

        FWidgetLayout labelLayout = labelWidget->GetLayout();
        labelLayout.width = FLayoutLength::Units(0.0f);
        labelLayout.height = FLayoutLength::Auto();
        labelLayout.flexGrow = 1.0f;
        labelLayout.flexShrink = 1.0f;
        labelWidget->SetLayout(labelLayout);

        if (trailing && *trailing && !AddText(*rawWidget, trailing, "Mono"))
            return nullptr;

        return rawWidget;
    }

    Silverware::MenuItemWidget* AddSubmenuItem(
        Silverware::ContextMenuWidget& parent,
        const char* label,
        Silverware::TUniquePtr<Silverware::ContextMenuWidget>&& submenu,
        Silverware::ESubmenuOpenTrigger triggers =
            Silverware::ESubmenuOpenTrigger::Hover |
            Silverware::ESubmenuOpenTrigger::Click |
            Silverware::ESubmenuOpenTrigger::Keyboard,
        Silverware::FSubmenuPlacementConfig placement = {})
    {
        using namespace Silverware;

        MenuItemWidget* item = AddMenuItem(parent, label, ">");
        if (!item || !submenu || !parent.AssignSubmenu(*item, std::move(submenu)))
            return nullptr;

        item->SetSubmenuOpenTriggers(triggers);

        FSubmenuHoverPolicy hoverPolicy;
        hoverPolicy.openDelay = std::chrono::milliseconds(180);
        hoverPolicy.closeDelay = std::chrono::milliseconds(260);
        hoverPolicy.bBridgeHoverToSubmenu = true;
        item->SetSubmenuHoverPolicy(hoverPolicy);

        if (placement.offset == FUIInputVector2{})
            placement.offset = {4.0f, 0.0f};
        if (placement.placement == EWidgetPortalPlacement::Automatic)
            placement.placement = EWidgetPortalPlacement::RightStart;
        if (!item->SetSubmenuPlacement(placement))
            return nullptr;

        return item;
    }

    Silverware::MenuItemWidget* AddMenuBarMenu(
        Silverware::MenuBarWidget& menuBar,
        const char* label,
        Silverware::TUniquePtr<Silverware::ContextMenuWidget>&& menu)
    {
        using namespace Silverware;

        if (!menu)
            return nullptr;

        auto item = Silverware::MakeUnique<MenuItemWidget>();
        FWidgetLayout itemLayout;
        itemLayout.width = FLayoutLength::Auto();
        itemLayout.height = FLayoutLength::Auto();
        item->SetLayout(itemLayout);
        item->SetContainerLayout(MakeContainerLayout(
            ELayoutDirection::Horizontal,
            0.0f,
            EAlignment::Center,
            EJustification::Center));

        MenuItemWidget* rawItem = item.get();
        if (!AddText(*rawItem, label ? label : "Menu", "MenuBarItemLabel"))
            return nullptr;

        if (!menuBar.AddItem(std::move(item)) || !menuBar.AssignMenu(*rawItem, std::move(menu)))
            return nullptr;

        return rawItem;
    }

    void ConnectMenuBarAction(
        Silverware::MenuItemWidget* item,
        const char* actionName,
        std::vector<Silverware::FEventConnection>& connections)
    {
        if (!item)
            return;

        const std::string name = actionName ? actionName : "Unnamed action";
        connections.push_back(item->OnTriggered().Connect(
            [name](Silverware::FMenuItemTriggeredEvent&)
            {
                std::cout << "[SilverwarePlayground]: Menu command requested: " << name << ".\n";
            }));
    }

    Silverware::ContainerWidget* AddContextMenuDivider(Silverware::ContainerWidget& parent)
    {
        using namespace Silverware;

        FWidgetLayout dividerLayout;
        dividerLayout.width = FLayoutLength::Percent(100.0f);
        dividerLayout.height = FLayoutLength::Units(1.0f);
        return AddContainer(
            parent,
            "ContextMenuDivider",
            dividerLayout,
            MakeContainerLayout(ELayoutDirection::Horizontal, 0.0f));
    }

    std::string FormatTreeViewStatus(const Silverware::TreeViewWidget& treeView)
    {
        using namespace Silverware;

        std::ostringstream stream;
        stream << treeView.GetSelectedNodes().size() << " selected"
               << "  |  active: ";

        const FTreeViewNodeID activeNode = treeView.GetActiveNode();
        if (activeNode == InvalidTreeViewNodeID)
            stream << "none";
        else
            stream << treeView.GetNodeLabel(activeNode);

        stream << "  |  visible: " << treeView.GetVisibleNodeCount()
               << "  |  presenters: " << treeView.GetPresenterCount();
        return stream.str();
    }

    std::string FormatTextAreaStatus(const std::string& text)
    {
        std::size_t lineCount = 1;
        for (const char character : text)
        {
            if (character == '\n')
                ++lineCount;
        }

        return std::to_string(lineCount) + " lines | " +
               std::to_string(text.size()) + " UTF-8 bytes";
    }

    NumericInputWidget* AddNumericInput(
        ContainerWidget& parent,
        ENumericInputType numericType,
        FWidgetLayout layout,
        std::string hintText,
        const char* variant = "Default")
    {
        using namespace Silverware;

        auto widget = Silverware::MakeUnique<NumericInputWidget>(numericType);
        if (variant && *variant)
            widget->SetStyleVariant(variant);

        widget->SetLayout(std::move(layout));
        widget->SetHintText(std::move(hintText));

        NumericInputWidget* rawWidget = widget.get();
        if (!parent.AddChild(Silverware::TUniquePtr<CoreWidget>(widget.release())))
            return nullptr;

        return rawWidget;
    }

    std::string FormatNumericInputValue(
        const Silverware::FNumericInputValue& value,
        std::uint8_t precision)
    {
        return std::visit([precision](const auto numericValue)
        {
            using TValue = decltype(numericValue);
            if constexpr (std::is_same_v<TValue, std::int32_t>)
            {
                return std::to_string(numericValue);
            }
            else
            {
                std::ostringstream stream;
                stream << std::fixed << std::setprecision(static_cast<int>(precision))
                       << numericValue;
                return stream.str();
            }
        }, value);
    }

    Silverware::ContainerWidget* AddNumericSpinButtonGroup(
        Silverware::ContainerWidget& parent,
        Silverware::ContainerWidget*& outIncrementContent,
        Silverware::ContainerWidget*& outDecrementContent)
    {
        using namespace Silverware;

        outIncrementContent = nullptr;
        outDecrementContent = nullptr;

        FWidgetLayout groupLayout;
        groupLayout.width = FLayoutLength::Units(24.0f);
        groupLayout.height = FLayoutLength::Units(30.0f);

        ContainerWidget* group = AddContainer(
            parent,
            "NumericInputSpinButtonGroup",
            groupLayout,
            MakeContainerLayout(
                ELayoutDirection::Vertical,
                1.0f,
                EAlignment::Stretch,
                EJustification::Start));

        if (!group)
            return nullptr;

        const auto addContent = [group](const char* glyph) -> ContainerWidget*
        {
            FWidgetLayout contentLayout;
            contentLayout.width = FLayoutLength::Percent(100.0f);
            contentLayout.height = FLayoutLength::Units(15.5f);

            ContainerWidget* content = AddContainer(
                *group,
                "NumericInputSpinButtonContent",
                contentLayout,
                MakeContainerLayout(
                    ELayoutDirection::Horizontal,
                    0.0f,
                    EAlignment::Center,
                    EJustification::Center));

            if (!content || !AddText(*content, glyph, "NumericInputSpinButtonGlyph"))
                return nullptr;

            return content;
        };

        outIncrementContent = addContent("+");
        outDecrementContent = addContent("-");
        if (!outIncrementContent || !outDecrementContent)
            return nullptr;

        return group;
    }

    ProgressBarWidget* AddProgressBar(
    ContainerWidget& parent,
    const char* variant,
    FWidgetLayout layout,
    double minimum,
    double maximum,
    double value,
    EProgressBarOrientation orientation = EProgressBarOrientation::Horizontal)
    {
        using namespace Silverware;

        auto widget = Silverware::MakeUnique<ProgressBarWidget>();

        if (variant && *variant)
            widget->SetStyleVariant(variant);

        widget->SetLayout(layout);
        widget->SetOrientation(orientation);

        if (!widget->SetRange(minimum, maximum))
            return nullptr;

        widget->SetValue(value);

        ProgressBarWidget* rawWidget = widget.get();

        if (!parent.AddChild(Silverware::TUniquePtr<CoreWidget>(widget.release())))
            return nullptr;

        return rawWidget;
    }

    Silverware::ImageWidget* AddImage(
    Silverware::ContainerWidget& parent,
    Silverware::FResourcePath source,
    Silverware::FWidgetLayout layout,
    Silverware::FImageStyle style)
    {
        using namespace Silverware;

        auto widget = Silverware::MakeUnique<ImageWidget>();

        if (!widget->SetSource(Silverware::TakeUniqueOwnership(source)))
            return nullptr;

        widget->SetLayout(layout);
        widget->SetImageStyle(Silverware::TakeUniqueOwnership(style));

        ImageWidget* rawWidget = widget.get();

        if (!parent.AddChild(Silverware::TUniquePtr<CoreWidget>(widget.release())))
            return nullptr;

        return rawWidget;
    }
}

SilverwareEditorRenderer::SilverwareEditorRenderer()
{
}

SilverwareEditorRenderer::~SilverwareEditorRenderer()
{
    Shutdown();
}

bool SilverwareEditorRenderer::Initialize(SilverwareEditorBackend& backend)
{
    Shutdown();

    if (!backend.IsInitialized())
    {
        std::cerr << "[SilverwareRenderer]: Backend is not initialized.\n";
        return false;
    }

    m_Backend = &backend;
    m_RootWidget = Silverware::MakeUnique<Silverware::ContainerWidget>();

    if (!BuildPlaygroundLayout())
    {
        std::cerr << "[SilverwareRenderer]: Failed to build the interaction playground.\n";
        Shutdown();
        return false;
    }

    if (!m_Backend->Synchronize(*m_RootWidget, Silverware::EBackendSyncMode::Full))
    {
        std::cerr << "[SilverwareRenderer]: Initial synchronization failed.\n";
        Shutdown();
        return false;
    }

    return true;
}

bool SilverwareEditorRenderer::BuildPlaygroundLayout()
{
    using namespace Silverware;

    if (!m_RootWidget)
        return false;

    FResourcePath dragDropNoSignPath;
    if (!FResourcePath::TryParse("silverware:/Icons/DragDrop-NoSign.svg", dragDropNoSignPath))
        return false;
    FResourcePath dragDropCheckPath;
    if (!FResourcePath::TryParse("silverware:/Icons/DragDrop-Check.svg", dragDropCheckPath))
        return false;

    FWidgetLayout rootLayout;
    rootLayout.width = FLayoutLength::Percent(100.0f);
    rootLayout.height = FLayoutLength::Percent(100.0f);

    m_RootWidget->SetLayout(rootLayout);
    m_RootWidget->SetStyleVariant("Root");
    m_RootWidget->SetContainerLayout(MakeContainerLayout(
        ELayoutDirection::Vertical, 8.0f));

    // Top chrome: the application menu bar sits flush against the top edge,
    // while the existing playground toolbar remains directly beneath it.
    FWidgetLayout topChromeLayout;
    topChromeLayout.width = FLayoutLength::Percent(100.0f);
    topChromeLayout.height = FLayoutLength::Auto();
    topChromeLayout.flexShrink = 0.0f;

    ContainerWidget* topChrome = AddContainer(
        *m_RootWidget,
        nullptr,
        topChromeLayout,
        MakeContainerLayout(
            ELayoutDirection::Vertical,
            0.0f,
            EAlignment::Stretch,
            EJustification::Start));

    if (!topChrome)
        return false;

    FWidgetLayout menuBarLayout;
    menuBarLayout.width = FLayoutLength::Percent(100.0f);

    auto menuBarOwner = Silverware::MakeUnique<MenuBarWidget>();
    menuBarOwner->SetLayout(menuBarLayout);
    MenuBarWidget* menuBar = menuBarOwner.get();

    if (!topChrome->AddChild(Silverware::TUniquePtr<CoreWidget>(menuBarOwner.release())))
        return false;

    // FILE menu.
    auto fileMenu = MakeContextMenu("MainMenuContext");
    auto newFileSubmenu = MakeContextMenu("MainMenuContext");
    if (!fileMenu || !newFileSubmenu)
        return false;

    MenuItemWidget* newProjectItem = AddMenuItem(*newFileSubmenu, "Project...");
    MenuItemWidget* newSceneItem = AddMenuItem(*newFileSubmenu, "Scene");
    MenuItemWidget* newMaterialItem = AddMenuItem(*newFileSubmenu, "Material");
    MenuItemWidget* newFileItem = AddSubmenuItem(
        *fileMenu,
        "New",
        std::move(newFileSubmenu),
        ESubmenuOpenTrigger::Hover | ESubmenuOpenTrigger::Keyboard);
    MenuItemWidget* openProjectItem = AddMenuItem(*fileMenu, "Open Project...", "Ctrl+O");
    if (!newProjectItem || !newSceneItem || !newMaterialItem || !newFileItem || !openProjectItem ||
        !AddContextMenuDivider(*fileMenu))
    {
        return false;
    }

    MenuItemWidget* saveProjectItem = AddMenuItem(*fileMenu, "Save", "Ctrl+S");
    MenuItemWidget* saveAllItem = AddMenuItem(*fileMenu, "Save All", "Ctrl+Shift+S");
    if (!saveProjectItem || !saveAllItem || !AddContextMenuDivider(*fileMenu))
        return false;

    MenuItemWidget* exitItem = AddMenuItem(*fileMenu, "Exit", "Alt+F4");
    if (!exitItem)
        return false;
    MenuItemWidget* fileMenuItem = AddMenuBarMenu(*menuBar, "File", std::move(fileMenu));
    if (!fileMenuItem)
        return false;

    // EDIT menu.
    auto editMenu = MakeContextMenu("MainMenuContext");
    if (!editMenu)
        return false;
    MenuItemWidget* undoItem = AddMenuItem(*editMenu, "Undo", "Ctrl+Z");
    MenuItemWidget* redoItem = AddMenuItem(*editMenu, "Redo", "Ctrl+Shift+Z");
    if (!undoItem || !redoItem || !AddContextMenuDivider(*editMenu))
        return false;
    MenuItemWidget* cutItem = AddMenuItem(*editMenu, "Cut", "Ctrl+X");
    MenuItemWidget* copyItem = AddMenuItem(*editMenu, "Copy", "Ctrl+C");
    MenuItemWidget* pasteItem = AddMenuItem(*editMenu, "Paste", "Ctrl+V");
    if (!cutItem || !copyItem || !pasteItem)
        return false;
    MenuItemWidget* editMenuItem = AddMenuBarMenu(*menuBar, "Edit", std::move(editMenu));
    if (!editMenuItem)
        return false;

    // VIEW menu.
    auto viewMenu = MakeContextMenu("MainMenuContext");
    auto layoutSubmenu = MakeContextMenu("MainMenuContext");
    if (!viewMenu || !layoutSubmenu)
        return false;
    MenuItemWidget* defaultLayoutItem = AddMenuItem(*layoutSubmenu, "Default Layout");
    MenuItemWidget* fourViewLayoutItem = AddMenuItem(*layoutSubmenu, "Four Views");
    MenuItemWidget* viewportLayoutItem = AddSubmenuItem(
        *viewMenu,
        "Viewport Layout",
        std::move(layoutSubmenu),
        ESubmenuOpenTrigger::Hover | ESubmenuOpenTrigger::Keyboard);
    MenuItemWidget* showGridItem = AddMenuItem(*viewMenu, "Show Grid");
    MenuItemWidget* showStatsItem = AddMenuItem(*viewMenu, "Show Statistics");
    if (!defaultLayoutItem || !fourViewLayoutItem || !viewportLayoutItem || !showGridItem || !showStatsItem)
        return false;
    MenuItemWidget* viewMenuItem = AddMenuBarMenu(*menuBar, "View", std::move(viewMenu));
    if (!viewMenuItem)
        return false;

    // WINDOW menu.
    auto windowMenu = MakeContextMenu("MainMenuContext");
    if (!windowMenu)
        return false;
    MenuItemWidget* assetBrowserItem = AddMenuItem(*windowMenu, "Asset Browser");
    MenuItemWidget* sceneHierarchyItem = AddMenuItem(*windowMenu, "Scene Hierarchy");
    MenuItemWidget* inspectorItem = AddMenuItem(*windowMenu, "Inspector");
    MenuItemWidget* outputLogItem = AddMenuItem(*windowMenu, "Output Log");
    if (!assetBrowserItem || !sceneHierarchyItem || !inspectorItem || !outputLogItem)
        return false;
    MenuItemWidget* windowMenuItem = AddMenuBarMenu(*menuBar, "Window", std::move(windowMenu));
    if (!windowMenuItem)
        return false;

    // HELP menu.
    auto helpMenu = MakeContextMenu("MainMenuContext");
    if (!helpMenu)
        return false;
    MenuItemWidget* documentationItem = AddMenuItem(*helpMenu, "Documentation");
    MenuItemWidget* aboutItem = AddMenuItem(*helpMenu, "About Silverware");
    if (!documentationItem || !aboutItem)
        return false;
    MenuItemWidget* helpMenuItem = AddMenuBarMenu(*menuBar, "Help", std::move(helpMenu));
    if (!helpMenuItem)
        return false;

    ConnectMenuBarAction(newProjectItem, "File / New Project", m_MenuBarSampleConnections);
    ConnectMenuBarAction(newSceneItem, "File / New Scene", m_MenuBarSampleConnections);
    ConnectMenuBarAction(newMaterialItem, "File / New Material", m_MenuBarSampleConnections);
    ConnectMenuBarAction(openProjectItem, "File / Open Project", m_MenuBarSampleConnections);
    ConnectMenuBarAction(saveProjectItem, "File / Save", m_MenuBarSampleConnections);
    ConnectMenuBarAction(saveAllItem, "File / Save All", m_MenuBarSampleConnections);
    ConnectMenuBarAction(exitItem, "File / Exit", m_MenuBarSampleConnections);
    ConnectMenuBarAction(undoItem, "Edit / Undo", m_MenuBarSampleConnections);
    ConnectMenuBarAction(redoItem, "Edit / Redo", m_MenuBarSampleConnections);
    ConnectMenuBarAction(cutItem, "Edit / Cut", m_MenuBarSampleConnections);
    ConnectMenuBarAction(copyItem, "Edit / Copy", m_MenuBarSampleConnections);
    ConnectMenuBarAction(pasteItem, "Edit / Paste", m_MenuBarSampleConnections);
    ConnectMenuBarAction(defaultLayoutItem, "View / Default Layout", m_MenuBarSampleConnections);
    ConnectMenuBarAction(fourViewLayoutItem, "View / Four Views", m_MenuBarSampleConnections);
    ConnectMenuBarAction(showGridItem, "View / Show Grid", m_MenuBarSampleConnections);
    ConnectMenuBarAction(showStatsItem, "View / Show Statistics", m_MenuBarSampleConnections);
    ConnectMenuBarAction(assetBrowserItem, "Window / Asset Browser", m_MenuBarSampleConnections);
    ConnectMenuBarAction(sceneHierarchyItem, "Window / Scene Hierarchy", m_MenuBarSampleConnections);
    ConnectMenuBarAction(inspectorItem, "Window / Inspector", m_MenuBarSampleConnections);
    ConnectMenuBarAction(outputLogItem, "Window / Output Log", m_MenuBarSampleConnections);
    ConnectMenuBarAction(documentationItem, "Help / Documentation", m_MenuBarSampleConnections);
    ConnectMenuBarAction(aboutItem, "Help / About Silverware", m_MenuBarSampleConnections);

    // Existing playground toolbar.
    FWidgetLayout toolbarLayout;
    toolbarLayout.height = FLayoutLength::Units(54.0f);
    SetPadding(toolbarLayout, 0.0f, 14.0f, 0.0f, 14.0f);

    ContainerWidget* toolbar = AddContainer(
        *topChrome,
        "Toolbar",
        toolbarLayout,
        MakeContainerLayout(
            ELayoutDirection::Horizontal,
            12.0f,
            EAlignment::Center,
            EJustification::Start));

    if (!toolbar ||
        !AddText(*toolbar, "SILVERWARE", "Accent") ||
        !AddText(*toolbar, "INTERACTION PLAYGROUND", "Header"))
    {
        return false;
    }

    // Two independently scrollable columns.
    FWidgetLayout bodyLayout;
    bodyLayout.width = FLayoutLength::Percent(100.0f);
    bodyLayout.height = FLayoutLength::Units(0.0f);
    bodyLayout.flexGrow = 1.0f;
    bodyLayout.flexShrink = 1.0f;

    ContainerWidget* body = AddContainer(
        *m_RootWidget,
        nullptr,
        bodyLayout,
        MakeContainerLayout(ELayoutDirection::Horizontal, 8.0f));

    if (!body)
        return false;

    FWidgetLayout panelLayout;
    panelLayout.width = FLayoutLength::Units(0.0f);
    panelLayout.height = FLayoutLength::Percent(100.0f);
    panelLayout.flexGrow = 1.0f;
    panelLayout.flexShrink = 1.0f;
    SetPadding(panelLayout, 14.0f, 14.0f, 14.0f, 14.0f);

    ContainerWidget* buttonPanel = AddContainer(
        *body,
        "Panel",
        panelLayout,
        MakeContainerLayout(ELayoutDirection::Vertical, 10.0f));

    ContainerWidget* typographyPanel = AddContainer(
        *body,
        "Panel",
        panelLayout,
        MakeContainerLayout(ELayoutDirection::Vertical, 10.0f));

    if (!buttonPanel || !typographyPanel)
        return false;

    if (!AddText(*buttonPanel, "WIDGETS & CONTROLS", "PanelTitle") ||
        !AddText(*buttonPanel, "Interaction, values, ranges and scrolling.", "Body") ||
        !AddText(*typographyPanel, "TYPOGRAPHY & RENDERING", "PanelTitle") ||
        !AddText(*typographyPanel, "Text shaping, typography, effects and overflow.", "Body"))
    {
        return false;
    }

    FWidgetLayout areaLayout;
    areaLayout.width = FLayoutLength::Percent(100.0f);
    areaLayout.height = FLayoutLength::Units(0.0f);
    areaLayout.flexGrow = 1.0f;
    areaLayout.flexShrink = 1.0f;
    SetPadding(areaLayout, 12.0f, 6.0f, 12.0f, 12.0f);

    ContainerWidget* buttonScrollArea = AddContainer(
        *buttonPanel,
        "PlaygroundArea",
        areaLayout,
        MakeContainerLayout(ELayoutDirection::Vertical, 0.0f));

    ContainerWidget* typographyScrollArea = AddContainer(
        *typographyPanel,
        "PlaygroundArea",
        areaLayout,
        MakeContainerLayout(ELayoutDirection::Vertical, 0.0f));

    if (!buttonScrollArea || !typographyScrollArea)
        return false;

    FWidgetLayout scrollViewLayout;
    scrollViewLayout.width = FLayoutLength::Percent(100.0f);
    scrollViewLayout.height = FLayoutLength::Percent(100.0f);

    ScrollViewWidget* buttonScrollView = AddScrollView(
        *buttonScrollArea,
        scrollViewLayout,
        EScrollbarVisibility::Auto,
        EScrollbarVisibility::Auto);

    ScrollViewWidget* typographyScrollView = AddScrollView(
        *typographyScrollArea,
        scrollViewLayout,
        EScrollbarVisibility::Auto,
        EScrollbarVisibility::Auto);

    if (!buttonScrollView || !typographyScrollView)
        return false;

    m_ButtonPlayground = &buttonScrollView->GetContentWidget();
    ContainerWidget& typographyContent = typographyScrollView->GetContentWidget();

    m_ButtonPlayground->SetContainerLayout(
        MakeContainerLayout(ELayoutDirection::Vertical, 12.0f, EAlignment::Start));
    typographyContent.SetContainerLayout(
        MakeContainerLayout(ELayoutDirection::Vertical, 12.0f, EAlignment::Start));

    // Build typography samples first. The font buttons below update these samples.
    std::vector<FTypographySample> typographySamples;

    if (!AddFontEffectSamples(typographyContent, typographySamples) ||
        !AddTypographySamples(typographyContent, typographySamples) ||
        !AddTextOverflowSamples(typographyContent, typographySamples))
    {
        return false;
    }

    if (!AddText(*m_ButtonPlayground, "BUTTONS", "PanelTitle") ||
        !AddText(*m_ButtonPlayground, "Content composition, activation and font switching.", "Body"))
    {
        return false;
    }

    FWidgetLayout buttonLayout;
    buttonLayout.width = FLayoutLength::Units(258.0f);
    buttonLayout.height = FLayoutLength::Units(76.0f);
    SetPadding(buttonLayout, 8.0f, 8.0f, 8.0f, 8.0f);

    ButtonWidget* richButton = AddButton(
        *m_ButtonPlayground,
        "Primary",
        buttonLayout,
        MakeContainerLayout(
            ELayoutDirection::Horizontal,
            10.0f,
            EAlignment::Center,
            EJustification::Center));

    if (!richButton)
        return false;

    FResourcePath iconSource;
    if (!FResourcePath::TryParse("silverware:/Textures/save02.png", iconSource))
        return false;

    FWidgetLayout iconLayout;
    iconLayout.width = FLayoutLength::Units(24.0f);
    iconLayout.height = FLayoutLength::Units(24.0f);

    FImageStyle iconStyle;
    iconStyle.fit = EImageFit::Contain;

    if (!AddImage(*richButton, std::move(iconSource), iconLayout, iconStyle))
        return false;

    ContainerWidget* textContent = AddContainer(
        *richButton,
        nullptr,
        FWidgetLayout{},
        MakeContainerLayout(
            ELayoutDirection::Vertical,
            2.0f,
            EAlignment::Start,
            EJustification::Center));

    if (!textContent ||
        !AddText(*textContent, "Save Project", "PanelTitle") ||
        !AddText(*textContent, "Write changes to disk", "Body"))
    {
        return false;
    }

    m_PrimaryButtonClickConnection = richButton->OnClick().Connect(
        [](FClickEvent& event)
        {
            event.MarkHandled();
            std::cout << "[SilverwarePlayground]: Rich button clicked.\n";
        });

    // Font-switching buttons. The transforms also exercise transformed layout/hit testing.
    FWidgetTransformStyle transformStyleFontButton1;
    transformStyleFontButton1.operations = FTransformOperationList{
        FTranslateTransform{FLayoutLength::Units(32.0f), FLayoutLength::Units(52.0f)},
        FRotateTransform{-9.0f}
    };
    transformStyleFontButton1.origin = FTransformOrigin{
        FLayoutLength::Percent(50.0f), FLayoutLength::Percent(50.0f)
    };

    FWidgetTransformStyle transformStyleFontButton2;
    transformStyleFontButton2.operations = FTransformOperationList{
        FTranslateTransform{FLayoutLength::Units(350.0f), FLayoutLength::Units(60.0f)},
        FRotateTransform{12.0f}
    };
    transformStyleFontButton2.origin = FTransformOrigin{
        FLayoutLength::Percent(50.0f), FLayoutLength::Percent(50.0f)
    };

    FWidgetTransformStyle transformStyleFontButton3;
    transformStyleFontButton3.operations = FTransformOperationList{
        FTranslateTransform{FLayoutLength::Units(78.0f), FLayoutLength::Units(110.0f)},
        FRotateTransform{15.0f}
    };
    transformStyleFontButton3.origin = FTransformOrigin{
        FLayoutLength::Percent(50.0f), FLayoutLength::Percent(50.0f)
    };

    FWidgetVisualStyle fontButtonVisualStyle;
    FLinearGradient fontButtonGradient;
    fontButtonGradient.angleDegrees = 180.0f;
    fontButtonGradient.stops = {
        {FColor{0.30f, 0.40f, 0.54f, 1.0f}, 0.0f},
        {FColor{0.20f, 0.30f, 0.44f, 1.0f}, 0.5f},
        {FColor{0.13f, 0.21f, 0.33f, 1.0f}, 1.0f}
    };
    fontButtonVisualStyle.backgroundLayers = FBackgroundLayerList{FGradient{fontButtonGradient}};
    fontButtonVisualStyle.borderColor = FColor{0.48f, 0.59f, 0.72f, 0.65f};
    fontButtonVisualStyle.borderWidth = 2.0f;
    fontButtonVisualStyle.borderStyle = EBorderStyle::Dashed;
    fontButtonVisualStyle.cornerRadius = 7.0f;
    fontButtonVisualStyle.bottomRightRadius = 30.0f;
    fontButtonVisualStyle.topLeftRadius = 20.0f;

    FWidgetVisualStyle inkBlueButtonStyle;
    inkBlueButtonStyle.backgroundColor = FColor{0.341f, 0.420f, 0.502f, 1.0f};

    FLinearGradient inkBlueGradient;
    inkBlueGradient.angleDegrees = 180.0f;
    inkBlueGradient.stops = {
        {FColor{0.369f, 0.478f, 0.580f, 1.0f}, 0.0f},
        {FColor{0.341f, 0.420f, 0.502f, 1.0f}, 0.45f},
        {FColor{0.271f, 0.345f, 0.420f, 1.0f}, 1.0f}
    };
    inkBlueButtonStyle.backgroundLayers = FBackgroundLayerList{FGradient{inkBlueGradient}};
    inkBlueButtonStyle.borderColor = FColor{0.341f, 0.420f, 0.502f, 1.0f};
    inkBlueButtonStyle.borderWidth = 1.0f;
    inkBlueButtonStyle.borderStyle = EBorderStyle::Solid;
    inkBlueButtonStyle.cornerRadius = 3.0f;

    const auto addFontButton = [
        this,
        &typographySamples,
        transformStyleFontButton1,
        transformStyleFontButton2,
        transformStyleFontButton3,
        buttonLayout,
        fontButtonVisualStyle,
        inkBlueButtonStyle](
            std::size_t connectionIndex,
            const char* label,
            std::string fontFamily) -> bool
    {
        if (connectionIndex >= 3)
            return false;

        ButtonWidget* button = AddButton(
            *m_ButtonPlayground,
            "Primary",
            buttonLayout,
            MakeContainerLayout(
                ELayoutDirection::Horizontal,
                10.0f,
                EAlignment::Center,
                EJustification::Center));

        if (!button)
            return false;

        switch (connectionIndex)
        {
            case 0:
                button->SetTransformStyle(transformStyleFontButton1);
                button->SetVisualStyle(inkBlueButtonStyle);
                button->SetEnterKeyActivationEnabled(true);
                break;
            case 1:
                button->SetTransformStyle(transformStyleFontButton2);
                button->SetVisualStyle(fontButtonVisualStyle);
                break;
            case 2:
                button->SetTransformStyle(transformStyleFontButton3);
                button->SetVisualStyle(inkBlueButtonStyle);
                button->SetSpaceKeyActivationEnabled(true);
                break;
            default:
                return false;
        }

        if (!AddText(*button, label, "ButtonLabel"))
            return false;

        const std::vector<FTypographySample> samples = typographySamples;
        m_FontButtonClickConnections[connectionIndex] = button->OnClick().Connect(
            [samples, fontFamily = std::move(fontFamily)](FClickEvent& event)
            {
                event.MarkHandled();

                for (const FTypographySample& sample : samples)
                {
                    if (!sample.widget)
                        continue;

                    FTextStyle style = sample.baseStyle;
                    style.fontFamily = fontFamily;
                    sample.widget->SetTextStyle(std::move(style));
                }

                std::cout << "[SilverwarePlayground]: Typography font changed to "
                          << fontFamily << ".\n";
            });

        return true;
    };

    if (!addFontButton(0, "FunnelSans", "Funnel Sans") ||
        !addFontButton(1, "RobotoMono", "Roboto Mono")
        // || !addFontButton(2, "LatoLatin", "LatoLatin")
        )
    {
        return false;
    }

    // Checkboxes.
    FWidgetLayout checkboxListLayout;
    checkboxListLayout.width = FLayoutLength::Units(220.0f);
    checkboxListLayout.height = FLayoutLength::Auto();

    ContainerWidget* checkboxList = AddContainer(
        *m_ButtonPlayground,
        nullptr,
        checkboxListLayout,
        MakeContainerLayout(
            ELayoutDirection::Vertical,
            8.0f,
            EAlignment::Start,
            EJustification::Start));

    if (!checkboxList ||
        !AddText(*checkboxList, "CHECKBOXES", "PanelTitle") ||
        !AddText(*checkboxList, "Pointer, keyboard, checked and disabled states.", "Body"))
    {
        return false;
    }

    FWidgetLayout checkboxRowLayout;
    checkboxRowLayout.width = FLayoutLength::Percent(100.0f);
    checkboxRowLayout.height = FLayoutLength::Units(26.0f);

    const FContainerLayout checkboxContentLayout = MakeContainerLayout(
        ELayoutDirection::Horizontal,
        0.0f,
        EAlignment::Center,
        EJustification::Start);

    CheckboxWidget* vsyncCheckbox = AddCheckbox(
        *checkboxList, "Enable VSync", nullptr, checkboxRowLayout, checkboxContentLayout);
    if (!vsyncCheckbox)
        return false;

    m_CheckboxChangedConnections[0] = vsyncCheckbox->OnCheckedChanged().Connect(
        [](TValueChangedEvent<bool>& event)
        {
            std::cout << "[SilverwarePlayground]: VSync checkbox "
                      << (event.newValue ? "checked" : "unchecked") << ".\n";
        });

    CheckboxWidget* hdrCheckbox = AddCheckbox(
        *checkboxList, "Enable HDR", nullptr, checkboxRowLayout, checkboxContentLayout);
    if (!hdrCheckbox)
        return false;

    hdrCheckbox->SetChecked(true);
    m_CheckboxChangedConnections[1] = hdrCheckbox->OnCheckedChanged().Connect(
        [](TValueChangedEvent<bool>& event)
        {
            std::cout << "[SilverwarePlayground]: HDR checkbox "
                      << (event.newValue ? "checked" : "unchecked") << ".\n";
        });

    CheckboxWidget* disabledCheckbox = AddCheckbox(
        *checkboxList, "Read-only setting", nullptr, checkboxRowLayout, checkboxContentLayout);
    if (!disabledCheckbox)
        return false;

    disabledCheckbox->SetChecked(true);
    disabledCheckbox->SetEnabled(false);

    // Radio button group.
    FWidgetLayout radioButtonListLayout;
    radioButtonListLayout.width = FLayoutLength::Units(260.0f);
    radioButtonListLayout.height = FLayoutLength::Auto();

    ContainerWidget* radioButtonList = AddContainer(
        *m_ButtonPlayground,
        nullptr,
        radioButtonListLayout,
        MakeContainerLayout(
            ELayoutDirection::Vertical,
            8.0f,
            EAlignment::Start,
            EJustification::Start));

    if (!radioButtonList ||
        !AddText(*radioButtonList, "RADIO BUTTONS", "PanelTitle") ||
        !AddText(*radioButtonList, "Mutually exclusive rendering backend selection.", "Body"))
    {
        return false;
    }

    FWidgetLayout radioButtonRowLayout;
    radioButtonRowLayout.width = FLayoutLength::Percent(100.0f);
    radioButtonRowLayout.height = FLayoutLength::Units(26.0f);

    const FContainerLayout radioButtonContentLayout = MakeContainerLayout(
        ELayoutDirection::Horizontal,
        0.0f,
        EAlignment::Center,
        EJustification::Start);

    constexpr char kRenderingBackendGroup[] = "RenderingBackend";

    RadioButtonWidget* openGLRadioButton = AddRadioButton(
        *radioButtonList, "OpenGL", kRenderingBackendGroup,
        radioButtonRowLayout, radioButtonContentLayout);
    RadioButtonWidget* vulkanRadioButton = AddRadioButton(
        *radioButtonList, "Vulkan", kRenderingBackendGroup,
        radioButtonRowLayout, radioButtonContentLayout);
    RadioButtonWidget* metalRadioButton = AddRadioButton(
        *radioButtonList, "Metal", kRenderingBackendGroup,
        radioButtonRowLayout, radioButtonContentLayout);
    RadioButtonWidget* directXRadioButton = AddRadioButton(
        *radioButtonList, "DirectX 12 (unavailable)", kRenderingBackendGroup,
        radioButtonRowLayout, radioButtonContentLayout);

    if (!openGLRadioButton || !vulkanRadioButton ||
        !metalRadioButton || !directXRadioButton)
    {
        return false;
    }

    vulkanRadioButton->SetSelected(true);
    directXRadioButton->SetEnabled(false);

    m_RadioButtonChangedConnections[0] = openGLRadioButton->OnSelectedChanged().Connect(
        [](TValueChangedEvent<bool>& event)
        {
            std::cout << "[SilverwarePlayground]: OpenGL radio button "
                      << (event.newValue ? "selected" : "deselected") << ".\n";
        });

    m_RadioButtonChangedConnections[1] = vulkanRadioButton->OnSelectedChanged().Connect(
        [](TValueChangedEvent<bool>& event)
        {
            std::cout << "[SilverwarePlayground]: Vulkan radio button "
                      << (event.newValue ? "selected" : "deselected") << ".\n";
        });

    m_RadioButtonChangedConnections[2] = metalRadioButton->OnSelectedChanged().Connect(
        [](TValueChangedEvent<bool>& event)
        {
            std::cout << "[SilverwarePlayground]: Metal radio button "
                      << (event.newValue ? "selected" : "deselected") << ".\n";
        });

    m_RadioButtonChangedConnections[3] = directXRadioButton->OnSelectedChanged().Connect(
        [](TValueChangedEvent<bool>& event)
        {
            std::cout << "[SilverwarePlayground]: DirectX 12 radio button "
                      << (event.newValue ? "selected" : "deselected") << ".\n";
        });

    // Toggles.
    FWidgetLayout toggleListLayout;
    toggleListLayout.width = FLayoutLength::Units(280.0f);
    toggleListLayout.height = FLayoutLength::Auto();

    ContainerWidget* toggleList = AddContainer(
        *m_ButtonPlayground,
        nullptr,
        toggleListLayout,
        MakeContainerLayout(
            ELayoutDirection::Vertical,
            8.0f,
            EAlignment::Start,
            EJustification::Start));

    if (!toggleList ||
        !AddText(*toggleList, "TOGGLES", "PanelTitle") ||
        !AddText(*toggleList, "Independent on/off controls with theme-controlled thumbs.", "Body"))
    {
        return false;
    }

    FWidgetLayout toggleRowLayout;
    toggleRowLayout.width = FLayoutLength::Percent(100.0f);
    toggleRowLayout.height = FLayoutLength::Units(28.0f);

    ToggleWidget* temporalUpscalingToggle = AddToggle(
        *toggleList, "Temporal Upscaling", "Default", toggleRowLayout);
    ToggleWidget* dynamicResolutionToggle = AddToggle(
        *toggleList, "Dynamic Resolution", "Default", toggleRowLayout);
    ToggleWidget* rayTracingToggle = AddToggle(
        *toggleList, "Ray Tracing", "Default", toggleRowLayout);
    ToggleWidget* disabledToggle = AddToggle(
        *toggleList, "Read-only feature", "Default", toggleRowLayout);

    if (!temporalUpscalingToggle || !dynamicResolutionToggle ||
        !rayTracingToggle || !disabledToggle)
    {
        return false;
    }

    temporalUpscalingToggle->SetOn(true);
    rayTracingToggle->SetOn(true);
    disabledToggle->SetOn(true);
    disabledToggle->SetEnabled(false);

    m_ToggleChangedConnections[0] = temporalUpscalingToggle->OnToggledChanged().Connect(
        [](TValueChangedEvent<bool>& event)
        {
            std::cout << "[SilverwarePlayground]: Temporal Upscaling "
                      << (event.newValue ? "enabled" : "disabled") << ".\n";
        });

    m_ToggleChangedConnections[1] = dynamicResolutionToggle->OnToggledChanged().Connect(
        [](TValueChangedEvent<bool>& event)
        {
            std::cout << "[SilverwarePlayground]: Dynamic Resolution "
                      << (event.newValue ? "enabled" : "disabled") << ".\n";
        });

    m_ToggleChangedConnections[2] = rayTracingToggle->OnToggledChanged().Connect(
        [](TValueChangedEvent<bool>& event)
        {
            std::cout << "[SilverwarePlayground]: Ray Tracing "
                      << (event.newValue ? "enabled" : "disabled") << ".\n";
        });

    m_ToggleChangedConnections[3] = disabledToggle->OnToggledChanged().Connect(
        [](TValueChangedEvent<bool>& event)
        {
            std::cout << "[SilverwarePlayground]: Read-only feature "
                      << (event.newValue ? "enabled" : "disabled") << ".\n";
        });

    // Slider examples.
    FWidgetLayout sliderListLayout;
    sliderListLayout.width = FLayoutLength::Units(340.0f);
    sliderListLayout.height = FLayoutLength::Auto();

    ContainerWidget* sliderList = AddContainer(
        *m_ButtonPlayground,
        nullptr,
        sliderListLayout,
        MakeContainerLayout(
            ELayoutDirection::Vertical,
            10.0f,
            EAlignment::Start,
            EJustification::Start));

    if (!sliderList ||
        !AddText(*sliderList, "SLIDERS", "PanelTitle") ||
        !AddText(*sliderList, "Pointer drag, keyboard adjustment, snapping and orientation.", "Body"))
    {
        return false;
    }

    const auto addHorizontalSliderSample = [this, sliderList](
        const char* label,
        double minimum,
        double maximum,
        double step,
        double initialValue,
        int precision,
        const char* suffix,
        std::size_t connectionIndex) -> bool
    {
        FWidgetLayout sampleLayout;
        sampleLayout.width = FLayoutLength::Percent(100.0f);
        sampleLayout.height = FLayoutLength::Auto();

        ContainerWidget* sample = AddContainer(
            *sliderList,
            nullptr,
            sampleLayout,
            MakeContainerLayout(ELayoutDirection::Vertical, 5.0f));
        if (!sample)
            return false;

        FWidgetLayout headerLayout;
        headerLayout.width = FLayoutLength::Percent(100.0f);
        headerLayout.height = FLayoutLength::Auto();

        ContainerWidget* header = AddContainer(
            *sample,
            nullptr,
            headerLayout,
            MakeContainerLayout(
                ELayoutDirection::Horizontal,
                8.0f,
                EAlignment::Center,
                EJustification::SpaceBetween));

        if (!header || !AddText(*header, label, "Body"))
            return false;

        TextWidget* valueLabel = AddText(
            *header,
            FormatSliderValue(initialValue, precision, suffix),
            "Mono");
        if (!valueLabel)
            return false;

        FWidgetLayout sliderLayout;
        sliderLayout.width = FLayoutLength::Units(280.0f);
        sliderLayout.height = FLayoutLength::Units(24.0f);

        SliderWidget* slider = AddSlider(
            *sample,
            "Default",
            sliderLayout,
            minimum,
            maximum,
            step,
            initialValue);
        if (!slider)
            return false;

        const std::string sampleName(label);
        const std::string valueSuffix(suffix ? suffix : "");

        m_SliderValueChangedConnections[connectionIndex] = slider->OnValueChanged().Connect(
            [valueLabel, precision, valueSuffix](TValueChangedEvent<double>& event)
            {
                valueLabel->SetText(FormatSliderValue(
                    event.newValue, precision, valueSuffix.c_str()));
            });

        m_SliderValueCommittedConnections[connectionIndex] = slider->OnValueChangeCommitted().Connect(
            [sampleName, precision, valueSuffix](TValueChangeCommittedEvent<double>& event)
            {
                std::cout << "[SilverwarePlayground]: " << sampleName << " committed "
                          << FormatSliderValue(event.oldValue, precision, valueSuffix.c_str())
                          << " -> "
                          << FormatSliderValue(event.newValue, precision, valueSuffix.c_str())
                          << ".\n";
            });

        return true;
    };

    if (!addHorizontalSliderSample("Master Volume", 0.0, 100.0, 1.0, 68.0, 0, "%", 0) ||
        !addHorizontalSliderSample("Render Scale", 50.0, 150.0, 5.0, 100.0, 0, "%", 1))
    {
        return false;
    }

    // Vertical slider.
    FWidgetLayout verticalSampleLayout;
    verticalSampleLayout.width = FLayoutLength::Percent(100.0f);
    verticalSampleLayout.height = FLayoutLength::Auto();

    ContainerWidget* verticalSample = AddContainer(
        *sliderList,
        nullptr,
        verticalSampleLayout,
        MakeContainerLayout(
            ELayoutDirection::Horizontal,
            12.0f,
            EAlignment::Center,
            EJustification::Start));
    if (!verticalSample)
        return false;

    FWidgetLayout exposureInfoLayout;
    exposureInfoLayout.width = FLayoutLength::Units(0.0f);
    exposureInfoLayout.height = FLayoutLength::Auto();
    exposureInfoLayout.flexGrow = 1.0f;

    ContainerWidget* exposureInfo = AddContainer(
        *verticalSample,
        nullptr,
        exposureInfoLayout,
        MakeContainerLayout(ELayoutDirection::Vertical, 5.0f));

    if (!exposureInfo || !AddText(*exposureInfo, "VERTICAL SLIDER", "Kicker"))
        return false;

    TextWidget* exposureValueLabel = AddText(*exposureInfo, "0.0 EV", "Mono");
    if (!exposureValueLabel ||
        !AddText(*exposureInfo, "Move upward to increase exposure.", "Body"))
    {
        return false;
    }

    FWidgetLayout verticalSliderLayout;
    verticalSliderLayout.width = FLayoutLength::Units(24.0f);
    verticalSliderLayout.height = FLayoutLength::Units(160.0f);

    SliderWidget* exposureSlider = AddSlider(
        *verticalSample,
        "Vertical",
        verticalSliderLayout,
        -2.0,
        2.0,
        0.1,
        0.0,
        ESliderOrientation::Vertical);
    if (!exposureSlider)
        return false;

    m_SliderValueChangedConnections[2] = exposureSlider->OnValueChanged().Connect(
        [exposureValueLabel](TValueChangedEvent<double>& event)
        {
            exposureValueLabel->SetText(FormatSliderValue(event.newValue, 1, " EV"));
        });

    m_SliderValueCommittedConnections[2] = exposureSlider->OnValueChangeCommitted().Connect(
        [](TValueChangeCommittedEvent<double>& event)
        {
            std::cout << "[SilverwarePlayground]: Exposure committed "
                      << FormatSliderValue(event.oldValue, 1, " EV")
                      << " -> "
                      << FormatSliderValue(event.newValue, 1, " EV")
                      << ".\n";
        });

    // Disabled slider.
    FWidgetLayout disabledSliderSampleLayout;
    disabledSliderSampleLayout.width = FLayoutLength::Percent(100.0f);
    disabledSliderSampleLayout.height = FLayoutLength::Auto();

    ContainerWidget* disabledSliderSample = AddContainer(
        *sliderList,
        nullptr,
        disabledSliderSampleLayout,
        MakeContainerLayout(ELayoutDirection::Vertical, 5.0f));
    if (!disabledSliderSample)
        return false;

    FWidgetLayout disabledHeaderLayout;
    disabledHeaderLayout.width = FLayoutLength::Percent(100.0f);
    disabledHeaderLayout.height = FLayoutLength::Auto();

    ContainerWidget* disabledHeader = AddContainer(
        *disabledSliderSample,
        nullptr,
        disabledHeaderLayout,
        MakeContainerLayout(
            ELayoutDirection::Horizontal,
            8.0f,
            EAlignment::Center,
            EJustification::SpaceBetween));

    if (!disabledHeader ||
        !AddText(*disabledHeader, "Read-only preview", "Body") ||
        !AddText(*disabledHeader, "75%", "Mono"))
    {
        return false;
    }

    FWidgetLayout disabledSliderLayout;
    disabledSliderLayout.width = FLayoutLength::Units(280.0f);
    disabledSliderLayout.height = FLayoutLength::Units(24.0f);

    SliderWidget* disabledSlider = AddSlider(
        *disabledSliderSample,
        "Default",
        disabledSliderLayout,
        0.0,
        100.0,
        5.0,
        75.0);
    if (!disabledSlider)
        return false;

    disabledSlider->SetEnabled(false);

    // Ranged slider examples.
    if (!AddText(*sliderList, "RANGED SLIDERS", "PanelTitle") ||
        !AddText(*sliderList,
            "Drag either thumb to edit one endpoint. Drag the filled handle to move the whole range.",
            "Body"))
    {
        return false;
    }

    const auto addHorizontalRangedSliderSample = [this, sliderList](
        const char* label,
        double minimum,
        double maximum,
        double step,
        double initialLow,
        double initialHigh,
        int precision,
        const char* suffix,
        std::size_t connectionIndex) -> bool
    {
        FWidgetLayout sampleLayout;
        sampleLayout.width = FLayoutLength::Percent(100.0f);
        sampleLayout.height = FLayoutLength::Auto();

        ContainerWidget* sample = AddContainer(
            *sliderList,
            nullptr,
            sampleLayout,
            MakeContainerLayout(ELayoutDirection::Vertical, 5.0f));
        if (!sample)
            return false;

        FWidgetLayout headerLayout;
        headerLayout.width = FLayoutLength::Percent(100.0f);
        headerLayout.height = FLayoutLength::Auto();

        ContainerWidget* header = AddContainer(
            *sample,
            nullptr,
            headerLayout,
            MakeContainerLayout(
                ELayoutDirection::Horizontal,
                8.0f,
                EAlignment::Center,
                EJustification::SpaceBetween));

        if (!header || !AddText(*header, label, "Body"))
            return false;

        TextWidget* valueLabel = AddText(
            *header,
            FormatRangedSliderValues({initialLow, initialHigh}, precision, suffix),
            "Mono");
        if (!valueLabel)
            return false;

        FWidgetLayout sliderLayout;
        sliderLayout.width = FLayoutLength::Units(280.0f);
        sliderLayout.height = FLayoutLength::Units(24.0f);

        RangedSliderWidget* slider = AddRangedSlider(
            *sample,
            "Default",
            sliderLayout,
            minimum,
            maximum,
            step,
            initialLow,
            initialHigh);
        if (!slider)
            return false;

        const std::string sampleName(label);
        const std::string valueSuffix(suffix ? suffix : "");

        m_RangedSliderValuesChangedConnections[connectionIndex] =
            slider->OnRangeChanged().Connect(
                [valueLabel, precision, valueSuffix](TValueChangedEvent<FRangedSliderValues>& event)
                {
                    valueLabel->SetText(FormatRangedSliderValues(
                        event.newValue, precision, valueSuffix.c_str()));
                });

        m_RangedSliderValuesCommittedConnections[connectionIndex] =
            slider->OnRangeChangeCommitted().Connect(
                [sampleName, precision, valueSuffix](TValueChangeCommittedEvent<FRangedSliderValues>& event)
                {
                    std::cout << "[SilverwarePlayground]: " << sampleName << " committed ["
                              << FormatRangedSliderValues(event.oldValue, precision, valueSuffix.c_str())
                              << "] -> ["
                              << FormatRangedSliderValues(event.newValue, precision, valueSuffix.c_str())
                              << "].\n";
                });

        return true;
    };

    if (!addHorizontalRangedSliderSample(
            "Playback Loop", 0.0, 100.0, 1.0, 20.0, 80.0, 0, "%", 0) ||
        !addHorizontalRangedSliderSample(
            "Temperature Window", -20.0, 50.0, 0.5, 4.0, 28.0, 1, " °C", 1))
    {
        return false;
    }

    // Vertical ranged slider.
    FWidgetLayout verticalRangeSampleLayout;
    verticalRangeSampleLayout.width = FLayoutLength::Percent(100.0f);
    verticalRangeSampleLayout.height = FLayoutLength::Auto();

    ContainerWidget* verticalRangeSample = AddContainer(
        *sliderList,
        nullptr,
        verticalRangeSampleLayout,
        MakeContainerLayout(
            ELayoutDirection::Horizontal,
            12.0f,
            EAlignment::Center,
            EJustification::Start));
    if (!verticalRangeSample)
        return false;

    FWidgetLayout verticalRangeInfoLayout;
    verticalRangeInfoLayout.width = FLayoutLength::Units(0.0f);
    verticalRangeInfoLayout.height = FLayoutLength::Auto();
    verticalRangeInfoLayout.flexGrow = 1.0f;

    ContainerWidget* verticalRangeInfo = AddContainer(
        *verticalRangeSample,
        nullptr,
        verticalRangeInfoLayout,
        MakeContainerLayout(ELayoutDirection::Vertical, 5.0f));

    if (!verticalRangeInfo || !AddText(*verticalRangeInfo, "VERTICAL RANGE", "Kicker"))
        return false;

    TextWidget* verticalRangeValueLabel = AddText(
        *verticalRangeInfo,
        FormatRangedSliderValues({-4.0, 6.0}, 1, " dB"),
        "Mono");

    if (!verticalRangeValueLabel ||
        !AddText(*verticalRangeInfo,
            "Drag either endpoint or move the selected range upward.",
            "Body"))
    {
        return false;
    }

    FWidgetLayout verticalRangeSliderLayout;
    verticalRangeSliderLayout.width = FLayoutLength::Units(24.0f);
    verticalRangeSliderLayout.height = FLayoutLength::Units(160.0f);

    RangedSliderWidget* verticalRangeSlider = AddRangedSlider(
        *verticalRangeSample,
        "Vertical",
        verticalRangeSliderLayout,
        -10.0,
        10.0,
        0.5,
        -4.0,
        6.0,
        ESliderOrientation::Vertical);
    if (!verticalRangeSlider)
        return false;

    m_RangedSliderValuesChangedConnections[2] =
        verticalRangeSlider->OnRangeChanged().Connect(
            [verticalRangeValueLabel](TValueChangedEvent<FRangedSliderValues>& event)
            {
                verticalRangeValueLabel->SetText(
                    FormatRangedSliderValues(event.newValue, 1, " dB"));
            });

    m_RangedSliderValuesCommittedConnections[2] =
        verticalRangeSlider->OnRangeChangeCommitted().Connect(
            [](TValueChangeCommittedEvent<FRangedSliderValues>& event)
            {
                std::cout << "[SilverwarePlayground]: Vertical range committed ["
                          << FormatRangedSliderValues(event.oldValue, 1, " dB")
                          << "] -> ["
                          << FormatRangedSliderValues(event.newValue, 1, " dB")
                          << "].\n";
            });

    // Text inputs.
    if (!AddText(*m_ButtonPlayground, "TEXT INPUTS", "PanelTitle") ||
        !AddText(*m_ButtonPlayground,
            "Single-line editing, hints, selection, maximum length, read-only behavior and selected-text drag/drop.",
            "Body"))
    {
        return false;
    }

    FWidgetLayout textInputLayout;
    textInputLayout.width = FLayoutLength::Percent(90.f);

    TextInputWidget* projectNameInput = AddTextInput(
        *m_ButtonPlayground,
        textInputLayout,
        "Enter a project name...");
    if (!projectNameInput)
        return false;

    TextWidget* projectNameValueLabel = AddText(
        *m_ButtonPlayground,
        "No text entered",
        "Mono");
    if (!projectNameValueLabel ||
        !AddText(*m_ButtonPlayground,
            "Try Ctrl/Cmd+A, Shift+Arrow selection and Enter to commit. Hold Alt/Option while pressing and dragging selected text "
            "to the multiline field. Hold Ctrl/Cmd as well to copy instead of move. This field uses Silverware's default SVG drag preview.",
            "Body"))
    {
        return false;
    }

    m_TextInputChangedConnection = projectNameInput->OnTextChanged().Connect(
        [projectNameValueLabel](FTextInputChangedEvent& event)
        {
            projectNameValueLabel->SetText(
                event.newText.empty() ? "No text entered" : event.newText);
        });

    m_TextInputCommittedConnection = projectNameInput->OnTextCommitted().Connect(
        [](FTextInputCommittedEvent& event)
        {
            const char* reason = event.reason == ETextCommitReason::Enter
                ? "Enter"
                : "Focus lost";

            std::cout << "[SilverwarePlayground]: Text input committed ("
                      << reason << "): \"" << event.text << "\"\n";
        });

    if (!AddText(*m_ButtonPlayground, "MAXIMUM LENGTH", "Kicker"))
        return false;

    TextInputWidget* limitedInput = AddTextInput(
        *m_ButtonPlayground,
        textInputLayout,
        "Maximum 16 characters...");
    if (!limitedInput)
        return false;

    limitedInput->SetMaxLength(std::size_t{16});

    if (!AddText(*m_ButtonPlayground,
            "The limit is measured in Unicode code points, not UTF-8 bytes.",
            "Body") ||
        !AddText(*m_ButtonPlayground, "READ-ONLY", "Kicker"))
    {
        return false;
    }

    TextInputWidget* readOnlyInput = AddTextInput(
        *m_ButtonPlayground,
        textInputLayout,
        "Read-only value");
    if (!readOnlyInput)
        return false;

    readOnlyInput->SetText("Build/Windows/RedleafEditor.exe");
    readOnlyInput->SetReadOnly(true);

    if (!AddText(*m_ButtonPlayground,
            "You can focus and select this value, but cannot modify it. Hold Alt/Option and drag selected text to an editable field; read-only sources always copy.",
            "Body") ||
        !AddText(*m_ButtonPlayground, "DISABLED", "Kicker"))
    {
        return false;
    }

    TextInputWidget* disabledInput = AddTextInput(
        *m_ButtonPlayground,
        textInputLayout,
        "Disabled input");
    if (!disabledInput)
        return false;

    disabledInput->SetText("Unavailable on this platform");
    disabledInput->SetEnabled(false);

    // Multiline text areas.
    if (!AddText(*m_ButtonPlayground, "MULTILINE TEXT AREAS", "PanelTitle") ||
        !AddText(*m_ButtonPlayground,
            "Multiline editing, selection, word wrapping, Silverware-owned scrolling and cross-field text drag/drop.",
            "Body"))
    {
        return false;
    }

    FWidgetLayout textAreaLayout;
    textAreaLayout.width = FLayoutLength::Percent(90.0f);
    textAreaLayout.height = FLayoutLength::Units(120.0f);

    TextAreaWidget* projectDescriptionArea = AddTextArea(
        *m_ButtonPlayground,
        textAreaLayout,
        "Write a short project description...");
    if (!projectDescriptionArea)
        return false;

    projectDescriptionArea->SetText(
        "RedleafEngine is a modular game engine. \n"
        "Silverware provides its editor UI framework. This field supports multiline editing and selection.\n"
        "Each newline remains part of the text model. Long paragraphs wrap when word wrapping is enabled.\n"
        "The viewport clips the editor's full content. Scrolling is routed through Silverware's ScrollView.\n"
        "Its scrollbars are Silverware ScrollbarWidgets.");

    // Demonstrate both text drag preview paths:
    // - projectNameInput uses Silverware's built-in SVG preview fallback.
    // - projectDescriptionArea uses an application-owned DragPreviewWidget.
    auto customTextPreview = Silverware::MakeUnique<DragPreviewWidget>();
    customTextPreview->SetStyleVariant("EditorTextTransfer");
    customTextPreview->SetLayout(FWidgetLayout{});
    customTextPreview->SetContainerLayout(MakeContainerLayout(
        ELayoutDirection::Horizontal,
        10.0f,
        EAlignment::Center,
        EJustification::Start));

    FWidgetLayout customPreviewBodyLayout;
    customPreviewBodyLayout.width = FLayoutLength::Auto();
    customPreviewBodyLayout.height = FLayoutLength::Auto();
    ContainerWidget* customPreviewBody = AddContainer(
        *customTextPreview,
        "EditorTextTransferBody",
        customPreviewBodyLayout,
        MakeContainerLayout(
            ELayoutDirection::Vertical,
            2.0f,
            EAlignment::Start,
            EJustification::Center));
    if (!customPreviewBody)
        return false;

    if (!AddText(*customPreviewBody, "TEXT SELECTION", "EditorTextTransferMeta"))
        return false;

    TextWidget* customPreviewSelectedText = AddText(
        *customPreviewBody,
        "Selected text appears here",
        "EditorTextTransferContent");
    FResourcePath customCutIconPath;
    if (!FResourcePath::TryParse("silverware:/Icons/DragDrop-Cut.svg", customCutIconPath))
        return false;

    FWidgetLayout customPreviewOperationLayout;
    customPreviewOperationLayout.width = FLayoutLength::Units(16.0f);
    customPreviewOperationLayout.height = FLayoutLength::Units(16.0f);

    FImageStyle customPreviewOperationStyle;
    customPreviewOperationStyle.fit = EImageFit::Contain;

    ImageWidget* customPreviewOperation = AddImage(
        *customTextPreview,
        std::move(customCutIconPath),
        customPreviewOperationLayout,
        customPreviewOperationStyle);
    if (!customPreviewSelectedText || !customPreviewOperation ||
        !customPreviewOperation->SetStyleAttribute("drag-preview-part", "operation"))
    {
        return false;
    }

    DragPreviewWidget* customTextPreviewWidget = customTextPreview.get();
    if (!m_ButtonPlayground->AddChild(
            Silverware::TUniquePtr<CoreWidget>(customTextPreview.release())))
    {
        return false;
    }

    if (!projectDescriptionArea->SetDragPreviewWidget(customTextPreviewWidget))
        return false;

    m_TextAreaDragPreviewUpdatedConnection = projectDescriptionArea->OnTextDragPreviewUpdated().Connect(
        [customPreviewSelectedText, customPreviewOperation](FTextDragPreviewUpdatedEvent& event)
        {
            // selectedText is a view into the active drag payload. Copy it into
            // the TextWidget during dispatch rather than retaining the view.
            customPreviewSelectedText->SetText(std::string(event.selectedText));

            const char* iconResource = event.dragOperation == EDragDropOperation::Copy
                ? "silverware:/Icons/DragDrop-Copy.svg"
                : "silverware:/Icons/DragDrop-Cut.svg";
            FResourcePath iconPath;
            if (FResourcePath::TryParse(iconResource, iconPath))
                (void)customPreviewOperation->SetSource(std::move(iconPath));
        });

    TextWidget* textAreaStatusLabel = AddText(
        *m_ButtonPlayground,
        FormatTextAreaStatus(projectDescriptionArea->GetText()),
        "Mono");
    if (!textAreaStatusLabel ||
        !AddText(*m_ButtonPlayground,
            "Try Enter, Ctrl/Cmd+A and Shift+Arrow selection. Drag selected text between this field and the editable single-line input above. "
            "The read-only path field also works as a source and always copies. Hold Alt/Option while pressing and dragging selected text; "
            "hold Ctrl/Cmd as well to copy from editable sources. This field uses an application-owned DragPreviewWidget with SVG cut/copy icons; "
            "the single-line fields use the built-in SVG preview. "
            "A drop replaces the target selection or inserts at its caret.",
            "Body"))
    {
        return false;
    }

    m_TextAreaChangedConnection = projectDescriptionArea->OnTextChanged().Connect(
        [textAreaStatusLabel](FTextChangedEvent& event)
        {
            textAreaStatusLabel->SetText(FormatTextAreaStatus(event.newText));
        });

    m_TextAreaCommittedConnection = projectDescriptionArea->OnTextCommitted().Connect(
        [](FTextCommittedEvent& event)
        {
            std::cout << "[SilverwarePlayground]: Text area committed (focus lost): \""
                      << event.text << "\"\n";
        });

    if (!AddText(*m_ButtonPlayground, "WORD WRAP DISABLED", "Kicker") ||
        !AddText(*m_ButtonPlayground,
            "Long lines remain on one visual line and use Silverware's horizontal scrollbar.",
            "Body"))
    {
        return false;
    }

    FWidgetLayout noWrapTextAreaLayout;
    noWrapTextAreaLayout.width = FLayoutLength::Percent(90.0f);
    noWrapTextAreaLayout.height = FLayoutLength::Units(88.0f);

    TextAreaWidget* noWrapTextArea = AddTextArea(
        *m_ButtonPlayground,
        noWrapTextAreaLayout,
        "Horizontal scrolling example...");
    if (!noWrapTextArea)
        return false;

    noWrapTextArea->SetWordWrapEnabled(false);
    noWrapTextArea->SetText(
        "This is one deliberately long line demonstrating horizontal scrolling "
        "through Silverware's own ScrollView and ScrollbarWidget implementation.");

    // Numeric inputs.
    FWidgetLayout numericInputPlaygroundLayout;
    numericInputPlaygroundLayout.width = FLayoutLength::Percent(100.0f);
    numericInputPlaygroundLayout.height = FLayoutLength::Auto();

    m_NumericInputPlayground = AddContainer(
        *m_ButtonPlayground,
        nullptr,
        numericInputPlaygroundLayout,
        MakeContainerLayout(
            ELayoutDirection::Vertical,
            10.0f,
            EAlignment::Start,
            EJustification::Start));

    if (!m_NumericInputPlayground ||
        !AddText(*m_NumericInputPlayground, "NUMERIC INPUTS", "PanelTitle") ||
        !AddText(*m_NumericInputPlayground,
            "Typed numeric editing, precision, range fill, horizontal scrubbing and customizable step controls.",
            "Body"))
    {
        return false;
    }

    const auto addNumericSampleRow = [this](const char* title, const char* description) -> ContainerWidget*
    {
        if (!AddText(*m_NumericInputPlayground, title, "Kicker") ||
            !AddText(*m_NumericInputPlayground, description, "Body"))
        {
            return nullptr;
        }

        FWidgetLayout rowLayout;
        rowLayout.width = FLayoutLength::Percent(100.0f);
        rowLayout.height = FLayoutLength::Auto();
        return AddContainer(
            *m_NumericInputPlayground,
            nullptr,
            rowLayout,
            MakeContainerLayout(
                ELayoutDirection::Horizontal,
                8.0f,
                EAlignment::Center,
                EJustification::Start));
    };

    // Integer: default constructor semantics, range visualization and root scrubbing.
    ContainerWidget* integerInputRow = addNumericSampleRow(
        "INTEGER / RANGE + CONTENT SCRUBBING",
        "Drag horizontally across the text field to change the value. The fill visualizes its position in the range.");
    if (!integerInputRow)
        return false;

    FWidgetLayout integerInputLayout;
    integerInputLayout.width = FLayoutLength::Units(230.0f);
    integerInputLayout.height = FLayoutLength::Units(30.0f);

    NumericInputWidget* integerInput = AddNumericInput(
        *integerInputRow,
        ENumericInputType::Integer,
        integerInputLayout,
        "Enter an integer...");
    TextWidget* integerValueLabel = AddText(*integerInputRow, "42", "Mono");
    if (!integerInput || !integerValueLabel ||
        !integerInput->SetRange(std::int32_t{0}, std::int32_t{100}) ||
        !integerInput->SetValue(std::int32_t{42}))
    {
        return false;
    }

    integerInput->SetRangeFillVisible(true);
    // DragEnabled defaults to true. Enable the optional content drag target for this sample.
    integerInput->SetContentDragEnabled(true);
    m_NumericInputValueChangedConnections[0] = integerInput->OnValueChanged().Connect(
        [integerValueLabel](TValueChangedEvent<FNumericInputValue>& event)
        {
            integerValueLabel->SetText(FormatNumericInputValue(event.newValue, 0));
        });
    m_NumericInputValueCommittedConnections[0] = integerInput->OnValueChangeCommitted().Connect(
        [](TValueChangeCommittedEvent<FNumericInputValue>& event)
        {
            std::cout << "[SilverwarePlayground]: Integer committed "
                      << FormatNumericInputValue(event.oldValue, 0) << " -> "
                      << FormatNumericInputValue(event.newValue, 0) << ".\n";
        });

    // Float: precision, range fill, step adjustment and external spin-button content.
    ContainerWidget* floatInputRow = addNumericSampleRow(
        "FLOAT / CUSTOM SPIN CONTENT",
        "Precision 2, step 0.25, bounded range and content scrubbing. The external arrow widgets are non-owning associated content.");
    if (!floatInputRow)
        return false;

    FWidgetLayout floatInputLayout;
    floatInputLayout.width = FLayoutLength::Units(230.0f);
    floatInputLayout.height = FLayoutLength::Units(30.0f);

    NumericInputWidget* floatInput = AddNumericInput(
        *floatInputRow,
        ENumericInputType::Float,
        floatInputLayout,
        "Enter a float...",
        "CustomSpinContent");
    if (!floatInput ||
        !floatInput->SetPrecision(2) ||
        !floatInput->SetRange(-10.0f, 10.0f) ||
        !floatInput->SetStep(0.25f) ||
        !floatInput->SetValue(1.25f))
    {
        return false;
    }

    floatInput->SetRangeFillVisible(true);
    floatInput->SetSpinButtonsVisible(true);
    floatInput->SetContentDragEnabled(true);

    ContainerWidget* floatIncrementContent = nullptr;
    ContainerWidget* floatDecrementContent = nullptr;
    if (!AddNumericSpinButtonGroup(
            *floatInputRow, floatIncrementContent, floatDecrementContent) ||
        !floatInput->SetIncrementButtonContentWidget(floatIncrementContent) ||
        !floatInput->SetDecrementButtonContentWidget(floatDecrementContent))
    {
        return false;
    }

    TextWidget* floatValueLabel = AddText(*floatInputRow, "1.25", "Mono");

    m_NumericInputValueChangedConnections[1] = floatInput->OnValueChanged().Connect(
        [floatValueLabel](TValueChangedEvent<FNumericInputValue>& event)
        {
            floatValueLabel->SetText(FormatNumericInputValue(event.newValue, 2));
        });
    m_NumericInputValueCommittedConnections[1] = floatInput->OnValueChangeCommitted().Connect(
        [](TValueChangeCommittedEvent<FNumericInputValue>& event)
        {
            std::cout << "[SilverwarePlayground]: Float committed "
                      << FormatNumericInputValue(event.oldValue, 2) << " -> "
                      << FormatNumericInputValue(event.newValue, 2) << ".\n";
        });

    // Double: higher display precision without a range or spin-button subtree.
    ContainerWidget* doubleInputRow = addNumericSampleRow(
        "DOUBLE / HIGH PRECISION",
        "A double-precision value with eight fractional digits. Optional range fill and spin controls remain unconstructed.");
    if (!doubleInputRow)
        return false;

    FWidgetLayout doubleInputLayout;
    doubleInputLayout.width = FLayoutLength::Units(230.0f);
    doubleInputLayout.height = FLayoutLength::Units(30.0f);

    NumericInputWidget* doubleInput = AddNumericInput(
        *doubleInputRow,
        ENumericInputType::Double,
        doubleInputLayout,
        "Enter a double...");
    TextWidget* doubleValueLabel = AddText(*doubleInputRow, "3.14159265", "Mono");
    if (!doubleInput || !doubleValueLabel ||
        !doubleInput->SetPrecision(8) ||
        !doubleInput->SetStep(0.00000001) ||
        !doubleInput->SetValue(3.14159265))
    {
        return false;
    }

    m_NumericInputValueChangedConnections[2] = doubleInput->OnValueChanged().Connect(
        [doubleValueLabel](TValueChangedEvent<FNumericInputValue>& event)
        {
            doubleValueLabel->SetText(FormatNumericInputValue(event.newValue, 8));
        });
    m_NumericInputValueCommittedConnections[2] = doubleInput->OnValueChangeCommitted().Connect(
        [](TValueChangeCommittedEvent<FNumericInputValue>& event)
        {
            std::cout << "[SilverwarePlayground]: Double committed "
                      << FormatNumericInputValue(event.oldValue, 8) << " -> "
                      << FormatNumericInputValue(event.newValue, 8) << ".\n";
        });

    // Integer: built-in spin controllers with pointer scrubbing disabled.
    ContainerWidget* internalSpinInputRow = addNumericSampleRow(
        "INTEGER / INTERNAL SPINS / DRAG DISABLED",
        "Uses the built-in increment/decrement controllers. Pointer scrubbing is disabled.");
    if (!internalSpinInputRow)
        return false;

    FWidgetLayout internalSpinInputLayout;
    internalSpinInputLayout.width = FLayoutLength::Units(230.0f);
    internalSpinInputLayout.height = FLayoutLength::Units(30.0f);

    NumericInputWidget* internalSpinInput = AddNumericInput(
        *internalSpinInputRow,
        ENumericInputType::Integer,
        internalSpinInputLayout,
        "Use the spin buttons...");
    TextWidget* internalSpinValueLabel = AddText(*internalSpinInputRow, "25", "Mono");
    if (!internalSpinInput || !internalSpinValueLabel ||
        !internalSpinInput->SetRange(std::int32_t{0}, std::int32_t{100}) ||
        !internalSpinInput->SetStep(std::int32_t{5}) ||
        !internalSpinInput->SetValue(std::int32_t{25}))
    {
        return false;
    }

    internalSpinInput->SetSpinButtonsVisible(true);
    internalSpinInput->SetDragEnabled(false);

    m_NumericInputValueChangedConnections[3] = internalSpinInput->OnValueChanged().Connect(
        [internalSpinValueLabel](TValueChangedEvent<FNumericInputValue>& event)
        {
            internalSpinValueLabel->SetText(FormatNumericInputValue(event.newValue, 0));
        });
    m_NumericInputValueCommittedConnections[3] = internalSpinInput->OnValueChangeCommitted().Connect(
        [](TValueChangeCommittedEvent<FNumericInputValue>& event)
        {
            std::cout << "[SilverwarePlayground]: Internal-spin integer committed "
                      << FormatNumericInputValue(event.oldValue, 0) << " -> "
                      << FormatNumericInputValue(event.newValue, 0) << ".\n";
        });

    // Read-only: text remains selectable while the associated spin content is disabled.
    ContainerWidget* readOnlyNumericRow = addNumericSampleRow(
        "READ-ONLY / DISABLED SPIN CONTENT",
        "The text can still receive focus and be copied. Increment/decrement content receives the disabled state.");
    if (!readOnlyNumericRow)
        return false;

    FWidgetLayout readOnlyNumericLayout;
    readOnlyNumericLayout.width = FLayoutLength::Units(230.0f);
    readOnlyNumericLayout.height = FLayoutLength::Units(30.0f);

    NumericInputWidget* readOnlyNumericInput = AddNumericInput(
        *readOnlyNumericRow,
        ENumericInputType::Integer,
        readOnlyNumericLayout,
        "Read-only numeric value...",
        "CustomSpinContent");
    if (!readOnlyNumericInput ||
        !readOnlyNumericInput->SetValue(std::int32_t{75}) ||
        !readOnlyNumericInput->SetRange(std::int32_t{0}, std::int32_t{100}))
    {
        return false;
    }

    readOnlyNumericInput->SetRangeFillVisible(true);
    readOnlyNumericInput->SetSpinButtonsVisible(true);

    ContainerWidget* readOnlyIncrementContent = nullptr;
    ContainerWidget* readOnlyDecrementContent = nullptr;
    if (!AddNumericSpinButtonGroup(
            *readOnlyNumericRow, readOnlyIncrementContent, readOnlyDecrementContent) ||
        !readOnlyNumericInput->SetIncrementButtonContentWidget(readOnlyIncrementContent) ||
        !readOnlyNumericInput->SetDecrementButtonContentWidget(readOnlyDecrementContent))
    {
        return false;
    }

    readOnlyNumericInput->SetReadOnly(true);

    // Context menu surfaces are deliberately distinct: asset actions, multi-selection,
    // scene hierarchy actions, viewport options and an inspector quick-edit surface.
    // All menus are application-composed; MenuItemWidget is used only where menu semantics help.
    ContextMenuWidget* assetSingleContextMenu = AddContextMenu(*m_RootWidget, "PlaygroundContextMenu");
    ContextMenuWidget* assetMultiContextMenu = AddContextMenu(*m_RootWidget, "PlaygroundContextMenu");
    ContextMenuWidget* sceneContextMenu = AddContextMenu(*m_RootWidget, "PlaygroundContextMenu");
    ContextMenuWidget* viewportContextMenu = AddContextMenu(*m_RootWidget, "PlaygroundContextMenu");
    ContextMenuWidget* inspectorContextMenu = AddContextMenu(*m_RootWidget, "PlaygroundContextMenu");
    if (!assetSingleContextMenu || !assetMultiContextMenu || !sceneContextMenu ||
        !viewportContextMenu || !inspectorContextMenu)
    {
        return false;
    }

    TextWidget* assetSingleMenuTitle = AddText(*assetSingleContextMenu, "ASSET ACTIONS", "ContextMenuTitle");
    TextWidget* assetSingleMenuSummary = AddText(
        *assetSingleContextMenu,
        "Selected asset",
        "ContextMenuDescription");
    if (!assetSingleMenuTitle || !assetSingleMenuSummary || !AddContextMenuDivider(*assetSingleContextMenu))
        return false;

    MenuItemWidget* assetOpenItem = AddMenuItem(*assetSingleContextMenu, "Open", "Enter");
    MenuItemWidget* assetRenameItem = AddMenuItem(*assetSingleContextMenu, "Rename", "F2");
    MenuItemWidget* assetDuplicateItem = AddMenuItem(*assetSingleContextMenu, "Duplicate", "Ctrl+D");
    auto assetSendToSubmenu = MakeContextMenu("PlaygroundContextSubmenu");
    if (!assetSendToSubmenu || !AddText(*assetSendToSubmenu, "SEND TO", "Kicker"))
        return false;
    MenuItemWidget* sendToFavoritesItem = AddMenuItem(*assetSendToSubmenu, "Favorites");
    MenuItemWidget* sendToMaterialsItem = AddMenuItem(*assetSendToSubmenu, "Materials");
    MenuItemWidget* sendToEnvironmentItem = AddMenuItem(*assetSendToSubmenu, "Environment");
    FSubmenuPlacementConfig assetSubmenuPlacement;
    assetSubmenuPlacement.placement = EWidgetPortalPlacement::RightStart;
    assetSubmenuPlacement.offset = {4.0f, 0.0f};
    MenuItemWidget* assetSendToItem = AddSubmenuItem(
        *assetSingleContextMenu,
        "Add to Collection",
        std::move(assetSendToSubmenu),
        ESubmenuOpenTrigger::Hover | ESubmenuOpenTrigger::Keyboard,
        assetSubmenuPlacement);
    if (!assetOpenItem || !assetRenameItem || !assetDuplicateItem ||
        !sendToFavoritesItem || !sendToMaterialsItem || !sendToEnvironmentItem || !assetSendToItem)
    {
        return false;
    }

    TextWidget* assetMultiMenuTitle = AddText(
        *assetMultiContextMenu,
        "SELECTION ACTIONS",
        "ContextMenuTitle");
    TextWidget* assetMultiMenuSummary = AddText(
        *assetMultiContextMenu,
        "Multiple assets selected",
        "ContextMenuDescription");
    if (!assetMultiMenuTitle || !assetMultiMenuSummary || !AddContextMenuDivider(*assetMultiContextMenu))
        return false;

    MenuItemWidget* duplicateAssetsItem = AddMenuItem(*assetMultiContextMenu, "Duplicate Selection");
    auto assetExportSubmenu = MakeContextMenu("PlaygroundContextSubmenu");
    if (!assetExportSubmenu || !AddText(*assetExportSubmenu, "EXPORT FORMAT", "Kicker"))
        return false;
    MenuItemWidget* exportFbxItem = AddMenuItem(*assetExportSubmenu, "FBX");
    MenuItemWidget* exportGltfItem = AddMenuItem(*assetExportSubmenu, "glTF 2.0");
    MenuItemWidget* exportUsdItem = AddMenuItem(*assetExportSubmenu, "USD");
    MenuItemWidget* exportSelectionItem = AddSubmenuItem(
        *assetMultiContextMenu,
        "Export Selection",
        std::move(assetExportSubmenu),
        ESubmenuOpenTrigger::Hover | ESubmenuOpenTrigger::Click | ESubmenuOpenTrigger::Keyboard,
        assetSubmenuPlacement);

    auto assetMoveSubmenu = MakeContextMenu("PlaygroundContextSubmenu");
    if (!assetMoveSubmenu || !AddText(*assetMoveSubmenu, "DESTINATION", "Kicker"))
        return false;
    MenuItemWidget* moveToModelsItem = AddMenuItem(*assetMoveSubmenu, "Models");
    MenuItemWidget* moveToTexturesItem = AddMenuItem(*assetMoveSubmenu, "Textures");
    MenuItemWidget* moveToAudioItem = AddMenuItem(*assetMoveSubmenu, "Audio");
    MenuItemWidget* moveAssetsItem = AddSubmenuItem(
        *assetMultiContextMenu,
        "Move to Folder",
        std::move(assetMoveSubmenu),
        ESubmenuOpenTrigger::Hover | ESubmenuOpenTrigger::Click | ESubmenuOpenTrigger::Keyboard,
        assetSubmenuPlacement);
    MenuItemWidget* deleteAssetsItem = AddMenuItem(*assetMultiContextMenu, "Delete Selection", "Del");
    if (!duplicateAssetsItem || !exportFbxItem || !exportGltfItem || !exportUsdItem ||
        !exportSelectionItem || !moveToModelsItem || !moveToTexturesItem || !moveToAudioItem ||
        !moveAssetsItem || !deleteAssetsItem)
    {
        return false;
    }

    TextWidget* sceneMenuTitle = AddText(*sceneContextMenu, "SCENE NODE", "ContextMenuTitle");
    TextWidget* sceneMenuSummary = AddText(*sceneContextMenu, "Actions for the current hierarchy selection.", "ContextMenuDescription");
    if (!sceneMenuTitle || !sceneMenuSummary || !AddContextMenuDivider(*sceneContextMenu))
        return false;

    MenuItemWidget* focusSceneSelectionItem = AddMenuItem(*sceneContextMenu, "Focus Selection", "F");
    auto addActorSubmenu = MakeContextMenu("PlaygroundContextSubmenu");
    if (!addActorSubmenu || !AddText(*addActorSubmenu, "CREATE ACTOR", "Kicker"))
        return false;
    MenuItemWidget* addEmptyActorItem = AddMenuItem(*addActorSubmenu, "Empty Actor");
    MenuItemWidget* addCameraActorItem = AddMenuItem(*addActorSubmenu, "Camera");
    MenuItemWidget* addLightActorItem = AddMenuItem(*addActorSubmenu, "Point Light");
    MenuItemWidget* addActorItem = AddSubmenuItem(
        *sceneContextMenu,
        "Add Actor",
        std::move(addActorSubmenu),
        ESubmenuOpenTrigger::Hover | ESubmenuOpenTrigger::Click | ESubmenuOpenTrigger::Keyboard,
        assetSubmenuPlacement);

    auto addComponentSubmenu = MakeContextMenu("PlaygroundContextSubmenu");
    if (!addComponentSubmenu || !AddText(*addComponentSubmenu, "ADD COMPONENT", "Kicker"))
        return false;
    MenuItemWidget* addMeshComponentItem = AddMenuItem(*addComponentSubmenu, "Static Mesh");
    MenuItemWidget* addAudioComponentItem = AddMenuItem(*addComponentSubmenu, "Audio Source");
    MenuItemWidget* addCameraComponentItem = AddMenuItem(*addComponentSubmenu, "Camera");
    MenuItemWidget* addComponentItem = AddSubmenuItem(
        *sceneContextMenu,
        "Add Component",
        std::move(addComponentSubmenu),
        ESubmenuOpenTrigger::Hover | ESubmenuOpenTrigger::Click | ESubmenuOpenTrigger::Keyboard,
        assetSubmenuPlacement);
    MenuItemWidget* duplicateSceneNodesItem = AddMenuItem(*sceneContextMenu, "Duplicate Nodes", "Ctrl+D");
    MenuItemWidget* deleteSceneNodesItem = AddMenuItem(*sceneContextMenu, "Delete Nodes", "Del");
    if (!focusSceneSelectionItem || !addEmptyActorItem || !addCameraActorItem || !addLightActorItem ||
        !addActorItem || !addMeshComponentItem || !addAudioComponentItem || !addCameraComponentItem ||
        !addComponentItem || !duplicateSceneNodesItem || !deleteSceneNodesItem)
    {
        return false;
    }

    TextWidget* viewportMenuTitle = AddText(*viewportContextMenu, "VIEWPORT OPTIONS", "ContextMenuTitle");
    TextWidget* viewportMenuDescription = AddText(
        *viewportContextMenu,
        "Presentation and navigation settings.",
        "ContextMenuDescription");
    if (!viewportMenuTitle || !viewportMenuDescription || !AddContextMenuDivider(*viewportContextMenu))
        return false;

    FWidgetLayout menuCheckboxLayout;
    menuCheckboxLayout.width = FLayoutLength::Percent(100.0f);
    menuCheckboxLayout.height = FLayoutLength::Units(26.0f);
    CheckboxWidget* viewportShowGrid = AddCheckbox(
        *viewportContextMenu,
        "Show Grid",
        nullptr,
        menuCheckboxLayout,
        MakeContainerLayout(ELayoutDirection::Horizontal, 0.0f));
    CheckboxWidget* viewportShowGuides = AddCheckbox(
        *viewportContextMenu,
        "Show Camera Guides",
        nullptr,
        menuCheckboxLayout,
        MakeContainerLayout(ELayoutDirection::Horizontal, 0.0f));
    if (!viewportShowGrid || !viewportShowGuides)
        return false;
    viewportShowGrid->SetChecked(true);
    viewportShowGuides->SetChecked(false);

    auto orientationSubmenu = MakeContextMenu("PlaygroundContextSubmenu");
    if (!orientationSubmenu || !AddText(*orientationSubmenu, "VIEW ORIENTATION", "Kicker"))
        return false;
    MenuItemWidget* perspectiveViewItem = AddMenuItem(*orientationSubmenu, "Perspective");
    MenuItemWidget* freeCameraViewItem = AddMenuItem(*orientationSubmenu, "Free Camera");
    auto orthographicSubmenu = MakeContextMenu("PlaygroundContextSubmenu");
    if (!orthographicSubmenu || !AddText(*orthographicSubmenu, "ORTHOGRAPHIC", "Kicker"))
        return false;
    MenuItemWidget* topViewItem = AddMenuItem(*orthographicSubmenu, "Top");
    MenuItemWidget* frontViewItem = AddMenuItem(*orthographicSubmenu, "Front");
    MenuItemWidget* rightViewItem = AddMenuItem(*orthographicSubmenu, "Right");
    MenuItemWidget* orthographicItem = AddSubmenuItem(
        *orientationSubmenu,
        "Orthographic",
        std::move(orthographicSubmenu),
        ESubmenuOpenTrigger::Hover | ESubmenuOpenTrigger::Keyboard,
        assetSubmenuPlacement);
    MenuItemWidget* orientationItem = AddSubmenuItem(
        *viewportContextMenu,
        "View Orientation",
        std::move(orientationSubmenu),
        ESubmenuOpenTrigger::Hover | ESubmenuOpenTrigger::Click | ESubmenuOpenTrigger::Keyboard,
        assetSubmenuPlacement);

    auto shadingSubmenu = MakeContextMenu("PlaygroundContextSubmenu");
    if (!shadingSubmenu || !AddText(*shadingSubmenu, "SHADING MODE", "Kicker"))
        return false;
    MenuItemWidget* solidShadingItem = AddMenuItem(*shadingSubmenu, "Solid");
    MenuItemWidget* materialPreviewItem = AddMenuItem(*shadingSubmenu, "Material Preview");
    MenuItemWidget* renderedShadingItem = AddMenuItem(*shadingSubmenu, "Rendered");
    MenuItemWidget* shadingItem = AddSubmenuItem(
        *viewportContextMenu,
        "Shading Mode",
        std::move(shadingSubmenu),
        ESubmenuOpenTrigger::Hover | ESubmenuOpenTrigger::Click | ESubmenuOpenTrigger::Keyboard,
        assetSubmenuPlacement);
    if (!perspectiveViewItem || !freeCameraViewItem || !topViewItem || !frontViewItem || !rightViewItem ||
        !orthographicItem || !orientationItem || !solidShadingItem || !materialPreviewItem ||
        !renderedShadingItem || !shadingItem || !AddContextMenuDivider(*viewportContextMenu))
    {
        return false;
    }

    ContainerWidget* viewportSpeedHeader = AddContainer(
        *viewportContextMenu,
        nullptr,
        FWidgetLayout{},
        MakeContainerLayout(
            ELayoutDirection::Horizontal,
            8.0f,
            EAlignment::Center,
            EJustification::SpaceBetween));
    if (!viewportSpeedHeader || !AddText(*viewportSpeedHeader, "Camera Speed", "Body"))
        return false;
    TextWidget* viewportSpeedValue = AddText(*viewportSpeedHeader, "1.0x", "Mono");
    FWidgetLayout viewportSpeedLayout;
    viewportSpeedLayout.width = FLayoutLength::Percent(100.0f);
    viewportSpeedLayout.height = FLayoutLength::Units(24.0f);
    SliderWidget* viewportSpeedSlider = AddSlider(
        *viewportContextMenu,
        "Default",
        viewportSpeedLayout,
        0.2,
        4.0,
        0.1,
        1.0);
    MenuItemWidget* frameSelectionItem = AddMenuItem(*viewportContextMenu, "Frame Selection", "F");
    if (!viewportSpeedValue || !viewportSpeedSlider || !frameSelectionItem)
        return false;

    TextWidget* inspectorMenuTitle = AddText(*inspectorContextMenu, "INSPECTOR QUICK EDIT", "ContextMenuTitle");
    TextWidget* inspectorMenuDescription = AddText(
        *inspectorContextMenu,
        "A contextual surface can contain real controls, not only commands.",
        "ContextMenuDescription");
    if (!inspectorMenuTitle || !inspectorMenuDescription || !AddContextMenuDivider(*inspectorContextMenu) ||
        !AddText(*inspectorContextMenu, "RENDERING", "Kicker"))
    {
        return false;
    }

    CheckboxWidget* inspectorVisible = AddCheckbox(
        *inspectorContextMenu,
        "Visible",
        nullptr,
        menuCheckboxLayout,
        MakeContainerLayout(ELayoutDirection::Horizontal, 0.0f));
    CheckboxWidget* inspectorCastShadows = AddCheckbox(
        *inspectorContextMenu,
        "Cast Shadows",
        nullptr,
        menuCheckboxLayout,
        MakeContainerLayout(ELayoutDirection::Horizontal, 0.0f));
    if (!inspectorVisible || !inspectorCastShadows)
        return false;
    inspectorVisible->SetChecked(true);
    inspectorCastShadows->SetChecked(true);

    ContainerWidget* inspectorOpacityHeader = AddContainer(
        *inspectorContextMenu,
        nullptr,
        FWidgetLayout{},
        MakeContainerLayout(
            ELayoutDirection::Horizontal,
            8.0f,
            EAlignment::Center,
            EJustification::SpaceBetween));
    if (!inspectorOpacityHeader || !AddText(*inspectorOpacityHeader, "Opacity", "Body"))
        return false;
    TextWidget* inspectorOpacityValue = AddText(*inspectorOpacityHeader, "100%", "Mono");
    FWidgetLayout inspectorOpacityLayout;
    inspectorOpacityLayout.width = FLayoutLength::Percent(100.0f);
    inspectorOpacityLayout.height = FLayoutLength::Units(24.0f);
    SliderWidget* inspectorOpacitySlider = AddSlider(
        *inspectorContextMenu,
        "Default",
        inspectorOpacityLayout,
        0.0,
        100.0,
        1.0,
        100.0);
    if (!inspectorOpacityValue || !inspectorOpacitySlider || !AddContextMenuDivider(*inspectorContextMenu))
        return false;
    MenuItemWidget* resetInspectorItem = AddMenuItem(*inspectorContextMenu, "Reset Inspector Values");
    if (!resetInspectorItem)
        return false;

    // List views.
    FWidgetLayout listViewPlaygroundLayout;
    listViewPlaygroundLayout.width = FLayoutLength::Percent(100.0f);
    listViewPlaygroundLayout.height = FLayoutLength::Auto();

    m_ListViewPlayground = AddContainer(
        *m_ButtonPlayground,
        nullptr,
        listViewPlaygroundLayout,
        MakeContainerLayout(
            ELayoutDirection::Vertical,
            8.0f,
            EAlignment::Start,
            EJustification::Start));

    if (!m_ListViewPlayground ||
        !AddText(*m_ListViewPlayground, "LIST VIEW", "PanelTitle") ||
        !AddText(*m_ListViewPlayground,
            "Arbitrary item widgets, stable IDs, multi-selection, keyboard navigation and presenter recycling.",
            "Body"))
    {
        return false;
    }

    const std::vector<FListViewItemID> assetLibraryIDs{
        1001, 1002, 1003, 1004, 1005, 1006, 1007, 1008, 1009, 1010, 1011, 1012
    };
    const std::vector<FListViewItemID> incomingAssetIDs{2001, 2002, 2003, 2004};

    FWidgetLayout transferListsLayout;
    transferListsLayout.width = FLayoutLength::Percent(94.0f);
    transferListsLayout.height = FLayoutLength::Auto();
    ContainerWidget* transferListsRow = AddContainer(
        *m_ListViewPlayground,
        nullptr,
        transferListsLayout,
        MakeContainerLayout(ELayoutDirection::Horizontal, 12.0f, EAlignment::Start, EJustification::Start));
    if (!transferListsRow)
        return false;

    FWidgetLayout transferListColumnLayout;
    transferListColumnLayout.width = FLayoutLength::Percent(50.0f);
    transferListColumnLayout.height = FLayoutLength::Auto();
    ContainerWidget* assetLibraryColumn = AddContainer(
        *transferListsRow, nullptr, transferListColumnLayout,
        MakeContainerLayout(ELayoutDirection::Vertical, 6.0f, EAlignment::Stretch, EJustification::Start));
    ContainerWidget* incomingAssetsColumn = AddContainer(
        *transferListsRow, nullptr, transferListColumnLayout,
        MakeContainerLayout(ELayoutDirection::Vertical, 6.0f, EAlignment::Stretch, EJustification::Start));
    if (!assetLibraryColumn || !incomingAssetsColumn ||
        !AddText(*assetLibraryColumn, "ASSET LIBRARY", "Kicker") ||
        !AddText(*incomingAssetsColumn, "TRANSFER DESTINATION", "Kicker"))
    {
        return false;
    }

    FWidgetLayout listViewLayout;
    listViewLayout.width = FLayoutLength::Percent(100.0f);
    listViewLayout.height = FLayoutLength::Units(206.0f);

    ListViewWidget* assetListView = AddListView(*assetLibraryColumn, listViewLayout);
    ListViewWidget* incomingAssetListView = AddListView(*incomingAssetsColumn, listViewLayout);
    if (!assetListView || !incomingAssetListView ||
        !ConfigurePlaygroundAssetList(
            *assetListView, false, assetSingleContextMenu, assetMultiContextMenu, &assetLibraryIDs) ||
        !ConfigurePlaygroundAssetList(
            *incomingAssetListView, false, assetSingleContextMenu, assetMultiContextMenu, &incomingAssetIDs))
    {
        return false;
    }

    if (!AddText(*incomingAssetsColumn, "Drop assets here", "Mono"))
        return false;
    if (!AddText(*m_ListViewPlayground,
            "Drag one or more assets between the two lists. Item IDs and presenter identity move with the items; "
            "the destination must not already contain those IDs.",
            "Body"))
    {
        return false;
    }

    TextWidget* listViewStatus = AddText(
        *m_ListViewPlayground,
        FormatListViewStatus(*assetListView),
        "Mono");
    if (!listViewStatus ||
        !AddText(*m_ListViewPlayground,
            "Click to select. Ctrl/Cmd-click toggles items; Shift-click selects a range. "
            "Right-clicking an already-selected item preserves the selection; right-clicking another item selects it first. "
            "The context menu acts on the full selection.",
            "Body"))
    {
        return false;
    }

    const auto refreshListViewStatus = [assetListView, listViewStatus]()
    {
        listViewStatus->SetText(FormatListViewStatus(*assetListView));
    };

    m_ListViewSelectionChangedConnection = assetListView->OnSelectionChanged().Connect(
        [refreshListViewStatus](FListViewSelectionChangedEvent&)
        {
            refreshListViewStatus();
        });
    m_ListViewActiveItemChangedConnection = assetListView->OnActiveItemChanged().Connect(
        [refreshListViewStatus](FListViewActiveItemChangedEvent&)
        {
            refreshListViewStatus();
        });

    m_ListViewItemClickedConnection = assetListView->OnItemClicked().Connect(
        [](FListViewItemClickedEvent& event)
        {
            const FPlaygroundAssetRecord* record = FindPlaygroundAssetRecord(event.item);
            std::cout << "[SilverwarePlayground]: ListView item clicked: "
                      << (record && record->name ? record->name : "unknown")
                      << " (click count " << static_cast<unsigned int>(event.clickCount) << ").\n";
        });

    m_ListViewItemDoubleClickedConnection = assetListView->OnItemDoubleClicked().Connect(
        [](FListViewItemDoubleClickedEvent& event)
        {
            const FPlaygroundAssetRecord* record = FindPlaygroundAssetRecord(event.item);
            std::cout << "[SilverwarePlayground]: ListView item double-clicked: "
                      << (record && record->name ? record->name : "unknown") << ".\n";
        });

    m_ListViewItemContextRequestedConnection = assetListView->OnItemContextRequested().Connect(
        [](FListViewItemContextRequestedEvent& event)
        {
            const FPlaygroundAssetRecord* record = FindPlaygroundAssetRecord(event.item);
            std::cout << "[SilverwarePlayground]: ListView context requested for: "
                      << (record && record->name ? record->name : "empty area") << ".\n";
        });

    m_ListViewItemActivatedConnection = assetListView->OnItemActivated().Connect(
        [](FListViewItemActivatedEvent& event)
        {
            const FPlaygroundAssetRecord* record = FindPlaygroundAssetRecord(event.item);
            const char* source = event.source == EListViewActivationSource::DoubleClick
                ? "double-click"
                : "keyboard";
            std::cout << "[SilverwarePlayground]: ListView item activated by " << source << ": "
                      << (record && record->name ? record->name : "unknown") << ".\n";
        });

    if (!assetListView->SetSelectedItems({1002, 1004}))
        return false;
    (void)assetListView->SetActiveItem(1004);
    listViewStatus->SetText(FormatListViewStatus(*assetListView));

    if (!AddText(*m_ListViewPlayground, "GRID / TILE PRESENTATION", "Kicker") ||
        !AddText(*m_ListViewPlayground,
            "The same item model and presenter factory can be arranged as a grid.",
            "Body"))
    {
        return false;
    }

    FWidgetLayout gridListViewLayout;
    gridListViewLayout.width = FLayoutLength::Percent(94.0f);
    gridListViewLayout.height = FLayoutLength::Units(184.0f);

    ListViewWidget* assetGridView = AddListView(
        *m_ListViewPlayground,
        gridListViewLayout);
    if (!assetGridView || !ConfigurePlaygroundAssetList(
            *assetGridView, true, assetSingleContextMenu, assetMultiContextMenu, &assetLibraryIDs))
        return false;

    (void)assetGridView->SetSelectedItem(1001);

    // Application-composed drag previews: asset-to-folder moves and Finder-style file imports.
    if (!AddText(*m_ListViewPlayground, "APPLICATION-COMPOSED DRAG PREVIEWS", "PanelTitle") ||
        !AddText(*m_ListViewPlayground,
            "Each source owns its preview composition. The preview changes when the semantic drop target changes.",
            "Body"))
    {
        return false;
    }

    auto assetPreviewContent = AddTextDragPreview(
        *m_RootWidget,
        "AssetMove",
        "Move SM_Robot.mesh",
        "Choose a destination folder.",
        &dragDropNoSignPath,
        &dragDropCheckPath);
    if (!assetPreviewContent)
        return false;
    auto assetPreviewState = Silverware::MakeShared<FPlaygroundAssetMovePreviewState>();
    assetPreviewState->content = assetPreviewContent;

    ContainerWidget* assetDragSamples = AddContainer(
        *m_ListViewPlayground,
        "DragPreviewSampleGroup",
        FWidgetLayout{},
        MakeContainerLayout(
            ELayoutDirection::Horizontal,
            10.0f,
            EAlignment::Stretch,
            EJustification::Start));
    if (!assetDragSamples)
        return false;

    FWidgetLayout assetSourceLayout;
    assetSourceLayout.width = FLayoutLength::Units(170.0f);
    assetSourceLayout.height = FLayoutLength::Units(60.0f);
    auto assetSource = Silverware::MakeUnique<FPlaygroundAssetDragSourceWidget>("SM_Robot.mesh", assetPreviewState);
    assetSource->SetLayout(assetSourceLayout);
    if (!assetDragSamples->AddChild(Silverware::TUniquePtr<CoreWidget>(assetSource.release())))
        return false;

    FWidgetLayout folderTargetLayout;
    folderTargetLayout.width = FLayoutLength::Units(112.0f);
    folderTargetLayout.height = FLayoutLength::Units(60.0f);
    TextWidget* assetDragStatus = AddText(
        *m_ListViewPlayground,
        "Drag SM_Robot.mesh onto Materials. Read Only demonstrates a rejected destination.",
        "Mono");
    if (!assetDragStatus)
        return false;

    auto materialsFolder = Silverware::MakeUnique<FPlaygroundAssetFolderTargetWidget>(
        "Materials", 7101, true, assetDragStatus);
    materialsFolder->SetLayout(folderTargetLayout);
    if (!assetDragSamples->AddChild(Silverware::TUniquePtr<CoreWidget>(materialsFolder.release())))
        return false;

    auto readOnlyFolder = Silverware::MakeUnique<FPlaygroundAssetFolderTargetWidget>(
        "Read Only", 7102, false, assetDragStatus);
    readOnlyFolder->SetLayout(folderTargetLayout);
    if (!assetDragSamples->AddChild(Silverware::TUniquePtr<CoreWidget>(readOnlyFolder.release())))
        return false;

    auto importPreviewContent = AddImportDragPreview(
        *m_RootWidget,
        &dragDropNoSignPath,
        &dragDropCheckPath);
    if (!importPreviewContent)
        return false;
    auto importPreviewState = Silverware::MakeShared<FPlaygroundImportPreviewState>();
    importPreviewState->content = importPreviewContent;

    ContainerWidget* importDragSamples = AddContainer(
        *m_ListViewPlayground,
        "DragPreviewSampleGroup",
        FWidgetLayout{},
        MakeContainerLayout(
            ELayoutDirection::Horizontal,
            10.0f,
            EAlignment::Stretch,
            EJustification::Start));
    if (!importDragSamples)
        return false;

    FWidgetLayout importSourceLayout;
    importSourceLayout.width = FLayoutLength::Units(170.0f);
    importSourceLayout.height = FLayoutLength::Units(60.0f);
    auto importSource = Silverware::MakeUnique<FPlaygroundExternalFilesSourceWidget>(importPreviewState);
    importSource->SetLayout(importSourceLayout);
    if (!importDragSamples->AddChild(Silverware::TUniquePtr<CoreWidget>(importSource.release())))
        return false;

    FWidgetLayout importTargetLayout;
    importTargetLayout.width = FLayoutLength::Units(130.0f);
    importTargetLayout.height = FLayoutLength::Units(60.0f);
    TextWidget* importStatus = AddText(
        *m_ListViewPlayground,
        "Drag the external file group onto Project Content to simulate an import.",
        "Mono");
    auto projectContentTarget =
        Silverware::MakeUnique<FPlaygroundProjectContentTargetWidget>(importStatus);
    projectContentTarget->SetLayout(importTargetLayout);
    if (!importStatus || !importDragSamples->AddChild(Silverware::TUniquePtr<CoreWidget>(projectContentTarget.release())))
        return false;

    // Tree view: hierarchical data with application-composed, recycled node content.
    if (!AddText(*m_ButtonPlayground, "TREE VIEW", "PanelTitle") ||
        !AddText(*m_ButtonPlayground,
            "A virtualized hierarchy with custom node compositions, multi-selection and interactive descendants.",
            "Body"))
    {
        return false;
    }

    ContainerWidget* treeViewControls = AddContainer(
        *m_ButtonPlayground,
        nullptr,
        FWidgetLayout{},
        MakeContainerLayout(
            ELayoutDirection::Horizontal,
            6.0f,
            EAlignment::Center,
            EJustification::Start));
    if (!treeViewControls)
        return false;

    FWidgetLayout treeViewControlButtonLayout;
    treeViewControlButtonLayout.width = FLayoutLength::Units(104.0f);
    treeViewControlButtonLayout.height = FLayoutLength::Units(28.0f);

    ButtonWidget* expandTreeButton = AddButton(
        *treeViewControls,
        "Secondary",
        treeViewControlButtonLayout,
        MakeContainerLayout(ELayoutDirection::Horizontal, 0.0f, EAlignment::Center, EJustification::Center));
    ButtonWidget* collapseTreeButton = AddButton(
        *treeViewControls,
        "Secondary",
        treeViewControlButtonLayout,
        MakeContainerLayout(ELayoutDirection::Horizontal, 0.0f, EAlignment::Center, EJustification::Center));
    if (!expandTreeButton || !collapseTreeButton ||
        !AddText(*expandTreeButton, "Expand All", "Body") ||
        !AddText(*collapseTreeButton, "Collapse All", "Body"))
    {
        return false;
    }

    FWidgetLayout treeDoubleClickOptionLayout;
    treeDoubleClickOptionLayout.width = FLayoutLength::Percent(94.0f);
    treeDoubleClickOptionLayout.height = FLayoutLength::Units(26.0f);
    const FContainerLayout treeDoubleClickOptionContentLayout = MakeContainerLayout(
        ELayoutDirection::Horizontal,
        0.0f,
        EAlignment::Center,
        EJustification::Start);
    CheckboxWidget* treeDoubleClickExpansionCheckbox = AddCheckbox(
        *m_ButtonPlayground,
        "Double-click toggles node expansion",
        nullptr,
        treeDoubleClickOptionLayout,
        treeDoubleClickOptionContentLayout);
    if (!treeDoubleClickExpansionCheckbox)
        return false;

    auto treePreviewContent = AddTextDragPreview(
        *m_RootWidget,
        "TreeReparent",
        "Move a scene node",
        "Drag onto a folder to change its parent.",
        &dragDropNoSignPath,
        &dragDropCheckPath);
    if (!treePreviewContent)
        return false;
    auto treePreviewState = Silverware::MakeShared<FPlaygroundTreeReparentPreviewState>();
    treePreviewState->content = treePreviewContent;

    FWidgetLayout treeTransferRowLayout;
    treeTransferRowLayout.width = FLayoutLength::Percent(94.0f);
    treeTransferRowLayout.height = FLayoutLength::Units(292.0f);
    ContainerWidget* treeTransferRow = AddContainer(
        *m_ButtonPlayground,
        nullptr,
        treeTransferRowLayout,
        MakeContainerLayout(ELayoutDirection::Horizontal, 12.0f, EAlignment::Start, EJustification::Start));
    if (!treeTransferRow)
        return false;

    FWidgetLayout treeViewLayout;
    treeViewLayout.width = FLayoutLength::Percent(50.0f);
    treeViewLayout.height = FLayoutLength::Units(268.0f);

    auto treeDragSourceOwner = Silverware::MakeUnique<FPlaygroundTreeViewDragSource>(treePreviewState);
    treeDragSourceOwner->SetLayout(treeViewLayout);
    FPlaygroundTreeViewDragSource* treeDragSource = treeDragSourceOwner.get();
    if (!treeTransferRow->AddChild(Silverware::TUniquePtr<CoreWidget>(treeDragSourceOwner.release())))
        return false;

    FWidgetLayout sceneTreeLayout;
    sceneTreeLayout.width = FLayoutLength::Percent(100.0f);
    sceneTreeLayout.height = FLayoutLength::Percent(100.0f);
    TreeViewWidget* sceneTreeView = AddTreeView(*treeDragSource, sceneTreeLayout);
    if (!sceneTreeView)
        return false;

    treeDragSource->SetTreeView(sceneTreeView);
    // The stable parent wrapper provides the application-specific source and preview.
    // TreeView owns the hierarchy policy and sibling insertion indicator. Individual
    // node rows handle only the On zone so they can provide the parent-item tint.
    sceneTreeView->SetDragSourceEnabled(false);
    sceneTreeView->SetDropTargetEnabled(true);
    sceneTreeView->SetReparentingEnabled(true);
    sceneTreeView->SetSelectionMode(EListViewSelectionMode::Multiple);
    sceneTreeView->SetIndentWidth(18.0f);
    sceneTreeView->SetItemExtent(28.0f);
    sceneTreeView->SetOverscanRows(3);
    sceneTreeView->SetDoubleClickTogglesExpansion(false);

    m_TreeViewDoubleClickExpansionChangedConnection =
        treeDoubleClickExpansionCheckbox->OnCheckedChanged().Connect(
            [sceneTreeView](TValueChangedEvent<bool>& event)
            {
                sceneTreeView->SetDoubleClickTogglesExpansion(event.newValue);
            });

    GetPlaygroundTreeVisibilityStates().clear();

    sceneTreeView->SetNodeWidgetFactory(
        [sceneTreeView](const FTreeViewNodeContext& context) -> Silverware::TUniquePtr<ContainerWidget>
        {
            return Silverware::TUniquePtr<ContainerWidget>(
                Silverware::MakeUnique<FPlaygroundTreeNodeWidget>(*sceneTreeView, context).release());
        });
    sceneTreeView->SetNodeWidgetBinder(
        [](ContainerWidget& widget, const FTreeViewNodeContext& context)
        {
            auto* nodeWidget = dynamic_cast<FPlaygroundTreeNodeWidget*>(&widget);
            if (nodeWidget)
                nodeWidget->Bind(context);
        });

    constexpr FTreeViewNodeID kMainSceneNode = 2001;
    constexpr FTreeViewNodeID kEnvironmentNode = 2002;
    constexpr FTreeViewNodeID kDirectionalLightNode = 2003;
    constexpr FTreeViewNodeID kSkyAtmosphereNode = 2004;
    constexpr FTreeViewNodeID kVolumetricFogNode = 2005;
    constexpr FTreeViewNodeID kPostProcessNode = 2006;
    constexpr FTreeViewNodeID kGameplayNode = 2007;
    constexpr FTreeViewNodeID kPlayerNode = 2008;
    constexpr FTreeViewNodeID kStaticMeshNode = 2009;
    constexpr FTreeViewNodeID kCharacterMovementNode = 2010;
    constexpr FTreeViewNodeID kCameraBoomNode = 2011;
    constexpr FTreeViewNodeID kEnemySpawnerNode = 2012;
    constexpr FTreeViewNodeID kLevelBoundsNode = 2013;
    constexpr FTreeViewNodeID kUINode = 2014;
    constexpr FTreeViewNodeID kMainHUDNode = 2015;
    constexpr FTreeViewNodeID kPauseMenuNode = 2016;
    constexpr FTreeViewNodeID kAudioNode = 2017;
    constexpr FTreeViewNodeID kAmbientSoundNode = 2018;

    if (!sceneTreeView->AddRootNode(
            FTreeViewNodeDescriptor{kMainSceneNode, "Main Scene", "Scene", {}}) ||
        !sceneTreeView->AddNode(
            kMainSceneNode,
            FTreeViewNodeDescriptor{kEnvironmentNode, "Environment", "Folder", {}}) ||
        !sceneTreeView->AddNode(
            kEnvironmentNode,
            FTreeViewNodeDescriptor{kDirectionalLightNode, "Directional Light", "Actor", {}}) ||
        !sceneTreeView->AddNode(
            kEnvironmentNode,
            FTreeViewNodeDescriptor{kSkyAtmosphereNode, "Sky Atmosphere", "Actor", {}}) ||
        !sceneTreeView->AddNode(
            kEnvironmentNode,
            FTreeViewNodeDescriptor{kVolumetricFogNode, "Volumetric Fog", "Actor", {}}) ||
        !sceneTreeView->AddNode(
            kEnvironmentNode,
            FTreeViewNodeDescriptor{kPostProcessNode, "Post Process Volume", "Actor", {}}) ||
        !sceneTreeView->AddNode(
            kMainSceneNode,
            FTreeViewNodeDescriptor{kGameplayNode, "Gameplay", "Folder", {}}) ||
        !sceneTreeView->AddNode(
            kGameplayNode,
            FTreeViewNodeDescriptor{kPlayerNode, "Player", "Actor", {}}) ||
        !sceneTreeView->AddNode(
            kPlayerNode,
            FTreeViewNodeDescriptor{kStaticMeshNode, "Static Mesh Component", "Component", {}}) ||
        !sceneTreeView->AddNode(
            kPlayerNode,
            FTreeViewNodeDescriptor{kCharacterMovementNode, "Character Movement", "Component", {}}) ||
        !sceneTreeView->AddNode(
            kPlayerNode,
            FTreeViewNodeDescriptor{kCameraBoomNode, "Camera Boom", "Component", {}}) ||
        !sceneTreeView->AddNode(
            kGameplayNode,
            FTreeViewNodeDescriptor{kEnemySpawnerNode, "Enemy Spawner", "Actor", {}}) ||
        !sceneTreeView->AddNode(
            kGameplayNode,
            FTreeViewNodeDescriptor{kLevelBoundsNode, "Level Bounds", "Actor", {}}) ||
        !sceneTreeView->AddNode(
            kMainSceneNode,
            FTreeViewNodeDescriptor{kUINode, "UI", "Folder", {}}) ||
        !sceneTreeView->AddNode(
            kUINode,
            FTreeViewNodeDescriptor{kMainHUDNode, "Main HUD", "Widget", {}}) ||
        !sceneTreeView->AddNode(
            kUINode,
            FTreeViewNodeDescriptor{kPauseMenuNode, "Pause Menu", "Widget", {}}) ||
        !sceneTreeView->AddNode(
            kMainSceneNode,
            FTreeViewNodeDescriptor{kAudioNode, "Audio", "Folder", {}}) ||
        !sceneTreeView->AddNode(
            kAudioNode,
            FTreeViewNodeDescriptor{kAmbientSoundNode, "Ambient Sound", "Actor", {}}))
    {
        return false;
    }

    (void)sceneTreeView->SetNodeExpanded(kMainSceneNode, true);
    (void)sceneTreeView->SetNodeExpanded(kEnvironmentNode, true);
    (void)sceneTreeView->SetNodeExpanded(kGameplayNode, true);
    (void)sceneTreeView->SetNodeExpanded(kPlayerNode, true);
    (void)sceneTreeView->SetSelectedNodes({kPlayerNode, kCameraBoomNode});

    ContainerWidget* treeTransferTargetColumn = AddContainer(
        *treeTransferRow,
        nullptr,
        treeViewLayout,
        MakeContainerLayout(ELayoutDirection::Vertical, 6.0f, EAlignment::Stretch, EJustification::Start));
    if (!treeTransferTargetColumn || !AddText(*treeTransferTargetColumn, "CROSS-TREE DESTINATION", "Kicker"))
        return false;

    FWidgetLayout treeTransferTargetLayout;
    treeTransferTargetLayout.width = FLayoutLength::Percent(100.0f);
    treeTransferTargetLayout.height = FLayoutLength::Units(238.0f);
    TreeViewWidget* importedTreeView = AddTreeView(*treeTransferTargetColumn, treeTransferTargetLayout);
    if (!importedTreeView)
        return false;
    importedTreeView->SetDragSourceEnabled(false);
    importedTreeView->SetDropTargetEnabled(true);
    importedTreeView->SetReparentingEnabled(true);
    importedTreeView->SetSelectionMode(EListViewSelectionMode::Multiple);
    importedTreeView->SetIndentWidth(18.0f);
    importedTreeView->SetItemExtent(28.0f);
    importedTreeView->SetOverscanRows(2);
    importedTreeView->SetDragHoverExpandDelay(0.45f);
    importedTreeView->SetNodeWidgetFactory(
        [importedTreeView](const FTreeViewNodeContext& context) -> Silverware::TUniquePtr<ContainerWidget>
        {
            return Silverware::TUniquePtr<ContainerWidget>(
                Silverware::MakeUnique<FPlaygroundTreeNodeWidget>(*importedTreeView, context).release());
        });
    importedTreeView->SetNodeWidgetBinder(
        [](ContainerWidget& widget, const FTreeViewNodeContext& context)
        {
            auto* nodeWidget = dynamic_cast<FPlaygroundTreeNodeWidget*>(&widget);
            if (nodeWidget)
                nodeWidget->Bind(context);
        });
    constexpr FTreeViewNodeID kImportedRootNode = 3001;
    constexpr FTreeViewNodeID kImportedFolderNode = 3002;
    constexpr FTreeViewNodeID kImportedReadmeNode = 3003;
    if (!importedTreeView->AddRootNode(
            FTreeViewNodeDescriptor{kImportedRootNode, "Imported Content", "Folder", {true, true, true}}) ||
        !importedTreeView->AddNode(
            kImportedRootNode,
            FTreeViewNodeDescriptor{kImportedFolderNode, "Drop Folder", "Folder", {true, true, true}}) ||
        !importedTreeView->AddNode(
            kImportedFolderNode,
            FTreeViewNodeDescriptor{kImportedReadmeNode, "Existing Item", "Widget", {}}))
    {
        return false;
    }
    (void)importedTreeView->SetNodeExpanded(kImportedRootNode, true);
    (void)importedTreeView->SetNodeExpanded(kImportedFolderNode, true);
    TextWidget* importedTreeStatus = AddText(
        *treeTransferTargetColumn,
        FormatTreeViewStatus(*importedTreeView),
        "Mono");
    if (!importedTreeStatus)
        return false;
    m_ImportedTreeViewSelectionChangedConnection = importedTreeView->OnSelectionChanged().Connect(
        [importedTreeView, importedTreeStatus](FTreeViewSelectionChangedEvent&)
        {
            importedTreeStatus->SetText(FormatTreeViewStatus(*importedTreeView));
        });

    TextWidget* treeViewStatus = AddText(
        *m_ButtonPlayground,
        FormatTreeViewStatus(*sceneTreeView),
        "Mono");
    if (!treeViewStatus ||
        !AddText(*m_ButtonPlayground,
            "Select rows with click, Ctrl/Cmd-click or Shift-click. Right-click an already-selected node to preserve "
            "the group; right-click an unselected node to select it first. Context actions operate on the full selection. "
            "Use arrow keys, Home/End and Enter. Expand with the expander, "
            "or enable double-click expansion above. Checkboxes and the ... buttons are application-owned node content. "
            "Drag above or below a node to reorder siblings; drag onto a folder to reparent. "
            "The second TreeView accepts whole subtrees, preserving node IDs and expansion state. "
            "Hover over a collapsed folder to expand it while dragging.",
            "Body"))
    {
        return false;
    }

    const auto refreshTreeViewStatus = [sceneTreeView, treeViewStatus]()
    {
        treeViewStatus->SetText(FormatTreeViewStatus(*sceneTreeView));
    };

    m_TreeViewSelectionChangedConnection = sceneTreeView->OnSelectionChanged().Connect(
        [refreshTreeViewStatus](FTreeViewSelectionChangedEvent&)
        {
            refreshTreeViewStatus();
        });
    m_TreeViewNodeExpandedConnection = sceneTreeView->OnNodeExpandedChanged().Connect(
        [sceneTreeView, refreshTreeViewStatus](FTreeViewNodeExpandedEvent& event)
        {
            std::cout << "[SilverwarePlayground]: TreeView node " << event.node
                      << (event.bExpanded ? " expanded" : " collapsed") << ".\n";
            refreshTreeViewStatus();
        });
    m_TreeViewNodeClickedConnection = sceneTreeView->OnNodeClicked().Connect(
        [](FTreeViewNodeClickedEvent& event)
        {
            std::cout << "[SilverwarePlayground]: TreeView node clicked: " << event.node
                      << " (click count " << static_cast<unsigned int>(event.clickCount) << ").\n";
        });
    m_TreeViewNodeDoubleClickedConnection = sceneTreeView->OnNodeDoubleClicked().Connect(
        [](FTreeViewNodeDoubleClickedEvent& event)
        {
            std::cout << "[SilverwarePlayground]: TreeView node double-clicked: " << event.node << ".\n";
        });
    m_TreeViewNodeContextRequestedConnection = sceneTreeView->OnNodeContextRequested().Connect(
        [sceneTreeView, sceneContextMenu](FTreeViewNodeContextRequestedEvent& event)
        {
            // TreeView applies secondary-click selection before dispatching this event.
            // Open a scene-specific menu with the pointer position and the owning TreeView as context.
            if (!sceneContextMenu->OpenAt(
                    event.position,
                    sceneTreeView,
                    {},
                    event.modifiers,
                    event.pointerID))
            {
                std::cout << "[SilverwarePlayground]: Failed to open scene context menu for node "
                          << event.node << ".\n";
                return;
            }

            std::cout << "[SilverwarePlayground]: Scene context menu opened for node "
                      << event.node << " with " << sceneTreeView->GetSelectedNodes().size()
                      << " selected node(s).\n";
        });
    m_TreeViewNodeActivatedConnection = sceneTreeView->OnNodeActivated().Connect(
        [](FTreeViewNodeActivatedEvent& event)
        {
            const char* source = event.source == EListViewActivationSource::DoubleClick
                ? "double-click"
                : "keyboard";
            std::cout << "[SilverwarePlayground]: TreeView node activated by " << source
                      << ": " << event.node << ".\n";
        });
    m_TreeViewNodeMovedConnection = sceneTreeView->OnNodeMoved().Connect(
        [refreshTreeViewStatus](FTreeViewNodeMovedEvent& event)
        {
            std::cout << "[SilverwarePlayground]: TreeView node moved: " << event.node
                      << " (" << event.oldIndex << " -> " << event.newIndex << ").\n";
            refreshTreeViewStatus();
        });

    m_TreeViewExpandAllButtonClickConnection = expandTreeButton->OnClick().Connect(
        [sceneTreeView](FClickEvent& event)
        {
            event.MarkHandled();
            sceneTreeView->ExpandAll();
        });
    m_TreeViewCollapseAllButtonClickConnection = collapseTreeButton->OnClick().Connect(
        [sceneTreeView](FClickEvent& event)
        {
            event.MarkHandled();
            sceneTreeView->CollapseAll();
        });

    refreshTreeViewStatus();

    // Context-menu showcase: different menus, different invocation paths and both
    // semantic menu rows and arbitrary application-composed controls.
    if (!AddText(*m_ButtonPlayground, "CONTEXT MENU", "PanelTitle") ||
        !AddText(*m_ButtonPlayground,
            "Asset items resolve single- or multi-selection menus. Scene nodes have hierarchy actions. "
            "The launchers below open viewport and inspector menus by ordinary button activation.",
            "Body"))
    {
        return false;
    }

    FWidgetLayout contextMenuShowcaseLayout;
    contextMenuShowcaseLayout.width = FLayoutLength::Percent(94.0f);
    contextMenuShowcaseLayout.height = FLayoutLength::Auto();
    SetPadding(contextMenuShowcaseLayout, 10.0f, 10.0f, 10.0f, 10.0f);
    ContainerWidget* contextMenuShowcase = AddContainer(
        *m_ButtonPlayground,
        "Card",
        contextMenuShowcaseLayout,
        MakeContainerLayout(ELayoutDirection::Vertical, 8.0f));
    if (!contextMenuShowcase ||
        !AddText(*contextMenuShowcase, "OPEN A CONTEXTUAL SURFACE", "Kicker") ||
        !AddText(*contextMenuShowcase,
            "These are normal buttons: menu invocation is not tied to right-click. "
            "Each menu has its own composition and submenu behavior.",
            "Body"))
    {
        return false;
    }

    ContainerWidget* contextMenuLauncherRow = AddContainer(
        *contextMenuShowcase,
        nullptr,
        FWidgetLayout{},
        MakeContainerLayout(
            ELayoutDirection::Horizontal,
            8.0f,
            EAlignment::Center,
            EJustification::Start));
    if (!contextMenuLauncherRow)
        return false;

    FWidgetLayout contextMenuLauncherLayout;
    contextMenuLauncherLayout.width = FLayoutLength::Units(128.0f);
    contextMenuLauncherLayout.height = FLayoutLength::Units(32.0f);
    ButtonWidget* viewportMenuButton = AddButton(
        *contextMenuLauncherRow,
        "Secondary",
        contextMenuLauncherLayout,
        MakeContainerLayout(ELayoutDirection::Horizontal, 0.0f, EAlignment::Center, EJustification::Center));
    ButtonWidget* inspectorMenuButton = AddButton(
        *contextMenuLauncherRow,
        "Secondary",
        contextMenuLauncherLayout,
        MakeContainerLayout(ELayoutDirection::Horizontal, 0.0f, EAlignment::Center, EJustification::Center));
    if (!viewportMenuButton || !inspectorMenuButton ||
        !AddText(*viewportMenuButton, "Viewport", "Body") ||
        !AddText(*inspectorMenuButton, "Inspector", "Body"))
    {
        return false;
    }

    // Update asset menus from the current ListView selection. This works for both
    // pointer-driven requests and the explicit ms launcher below.
    const auto updateAssetMenuContext = [assetListView](
        FContextMenuOpeningEvent& event,
        TextWidget* title,
        TextWidget* summary,
        const char* singleTitle,
        const char* multiTitle)
    {
        const auto& selectedItems = assetListView->GetSelectedItems();
        const FListViewItemID activeItem = assetListView->GetActiveItem();
        const FPlaygroundAssetRecord* activeRecord = FindPlaygroundAssetRecord(activeItem);
        title->SetText(selectedItems.size() > 1 ? multiTitle : singleTitle);

        std::ostringstream text;
        text << selectedItems.size() << " selected asset(s)";
        if (activeRecord && activeRecord->name)
            text << "  |  active: " << activeRecord->name;

        if (auto* presenter = dynamic_cast<FPlaygroundAssetItemWidget*>(event.invocation.target.Get()))
        {
            const FPlaygroundAssetRecord* clickedRecord = FindPlaygroundAssetRecord(presenter->GetBoundItemID());
            if (clickedRecord && clickedRecord->name)
                text << "  |  target: " << clickedRecord->name;
        }
        summary->SetText(text.str());
    };

    m_ContextMenuSampleConnections.push_back(assetSingleContextMenu->OnOpening().Connect(
        [updateAssetMenuContext, assetSingleMenuTitle, assetSingleMenuSummary](FContextMenuOpeningEvent& event)
        {
            updateAssetMenuContext(
                event,
                assetSingleMenuTitle,
                assetSingleMenuSummary,
                "ASSET ACTIONS",
                "ASSET ACTIONS");
        }));
    m_ContextMenuSampleConnections.push_back(assetMultiContextMenu->OnOpening().Connect(
        [updateAssetMenuContext, assetMultiMenuTitle, assetMultiMenuSummary](FContextMenuOpeningEvent& event)
        {
            updateAssetMenuContext(
                event,
                assetMultiMenuTitle,
                assetMultiMenuSummary,
                "SELECTION ACTIONS",
                "SELECTION ACTIONS");
        }));

    m_ContextMenuSampleConnections.push_back(sceneContextMenu->OnOpening().Connect(
        [sceneTreeView, sceneMenuTitle, sceneMenuSummary](FContextMenuOpeningEvent&)
        {
            const auto& selectedNodes = sceneTreeView->GetSelectedNodes();
            const FTreeViewNodeID activeNode = sceneTreeView->GetActiveNode();
            sceneMenuTitle->SetText(
                "SCENE NODE ACTIONS (" + std::to_string(selectedNodes.size()) + ")");

            std::ostringstream text;
            text << "Active: "
                 << (activeNode == InvalidTreeViewNodeID
                     ? std::string("none")
                     : sceneTreeView->GetNodeLabel(activeNode));
            sceneMenuSummary->SetText(text.str());
        }));

    // Keep every sample interaction connected for the renderer lifetime.
    const auto connectMenuAction = [this](MenuItemWidget* item, const char* description)
    {
        if (!item)
            return;
        m_ContextMenuSampleConnections.push_back(item->OnTriggered().Connect(
            [description](FMenuItemTriggeredEvent& event)
            {
                event.MarkHandled();
                std::cout << "[SilverwarePlayground]: Context menu action: "
                          << (description ? description : "Unknown action") << ".\n";
            }));
    };

    connectMenuAction(assetOpenItem, "Open asset");
    connectMenuAction(assetRenameItem, "Rename asset");
    connectMenuAction(assetDuplicateItem, "Duplicate asset");
    connectMenuAction(sendToFavoritesItem, "Add asset to Favorites");
    connectMenuAction(sendToMaterialsItem, "Add asset to Materials");
    connectMenuAction(sendToEnvironmentItem, "Add asset to Environment");
    connectMenuAction(duplicateAssetsItem, "Duplicate selected assets");
    connectMenuAction(exportFbxItem, "Export selection as FBX");
    connectMenuAction(exportGltfItem, "Export selection as glTF");
    connectMenuAction(exportUsdItem, "Export selection as USD");
    connectMenuAction(moveToModelsItem, "Move selection to Models");
    connectMenuAction(moveToTexturesItem, "Move selection to Textures");
    connectMenuAction(moveToAudioItem, "Move selection to Audio");
    connectMenuAction(deleteAssetsItem, "Delete selected assets");

    connectMenuAction(focusSceneSelectionItem, "Focus scene selection");
    connectMenuAction(addEmptyActorItem, "Add Empty Actor");
    connectMenuAction(addCameraActorItem, "Add Camera Actor");
    connectMenuAction(addLightActorItem, "Add Point Light Actor");
    connectMenuAction(addMeshComponentItem, "Add Static Mesh Component");
    connectMenuAction(addAudioComponentItem, "Add Audio Source Component");
    connectMenuAction(addCameraComponentItem, "Add Camera Component");
    connectMenuAction(duplicateSceneNodesItem, "Duplicate scene nodes");
    connectMenuAction(deleteSceneNodesItem, "Delete scene nodes");

    connectMenuAction(perspectiveViewItem, "Set Perspective view");
    connectMenuAction(freeCameraViewItem, "Set Free Camera view");
    connectMenuAction(topViewItem, "Set Top view");
    connectMenuAction(frontViewItem, "Set Front view");
    connectMenuAction(rightViewItem, "Set Right view");
    connectMenuAction(solidShadingItem, "Set Solid shading");
    connectMenuAction(materialPreviewItem, "Set Material Preview shading");
    connectMenuAction(renderedShadingItem, "Set Rendered shading");
    connectMenuAction(frameSelectionItem, "Frame viewport selection");
    connectMenuAction(resetInspectorItem, "Reset inspector values");

    m_ContextMenuSampleConnections.push_back(viewportShowGrid->OnCheckedChanged().Connect(
        [](TValueChangedEvent<bool>& event)
        {
            std::cout << "[SilverwarePlayground]: Viewport grid "
                      << (event.newValue ? "enabled" : "disabled") << ".\n";
        }));
    m_ContextMenuSampleConnections.push_back(viewportShowGuides->OnCheckedChanged().Connect(
        [](TValueChangedEvent<bool>& event)
        {
            std::cout << "[SilverwarePlayground]: Camera guides "
                      << (event.newValue ? "enabled" : "disabled") << ".\n";
        }));
    m_ContextMenuSampleConnections.push_back(viewportSpeedSlider->OnValueChanged().Connect(
        [viewportSpeedValue](TValueChangedEvent<double>& event)
        {
            viewportSpeedValue->SetText(FormatSliderValue(event.newValue, 1, "x"));
        }));
    m_ContextMenuSampleConnections.push_back(inspectorVisible->OnCheckedChanged().Connect(
        [](TValueChangedEvent<bool>& event)
        {
            std::cout << "[SilverwarePlayground]: Inspector visibility "
                      << (event.newValue ? "enabled" : "disabled") << ".\n";
        }));
    m_ContextMenuSampleConnections.push_back(inspectorCastShadows->OnCheckedChanged().Connect(
        [](TValueChangedEvent<bool>& event)
        {
            std::cout << "[SilverwarePlayground]: Cast shadows "
                      << (event.newValue ? "enabled" : "disabled") << ".\n";
        }));
    m_ContextMenuSampleConnections.push_back(inspectorOpacitySlider->OnValueChanged().Connect(
        [inspectorOpacityValue](TValueChangedEvent<double>& event)
        {
            inspectorOpacityValue->SetText(FormatSliderValue(event.newValue, 0, "%"));
        }));

    m_ContextMenuSampleConnections.push_back(viewportMenuButton->OnClick().Connect(
        [viewportContextMenu, viewportMenuButton](FClickEvent& event)
        {
            event.MarkHandled();
            (void)viewportContextMenu->Open(*viewportMenuButton);
        }));

    m_ContextMenuSampleConnections.push_back(inspectorMenuButton->OnClick().Connect(
        [inspectorContextMenu, inspectorMenuButton](FClickEvent& event)
        {
            event.MarkHandled();
            (void)inspectorContextMenu->Open(*inspectorMenuButton);
        }));

    // Tooltips: application-composed content with anchor, pointer and manual presentation.
    if (!AddText(*m_ButtonPlayground, "TOOLTIPS", "PanelTitle") ||
        !AddText(*m_ButtonPlayground,
            "Informational overlays with hover/focus triggers, pointer tracking and explicit control.",
            "Body"))
    {
        return false;
    }

    const auto makeTooltipSampleRow = [this](const char* description) -> ContainerWidget*
    {
        FWidgetLayout rowLayout;
        rowLayout.width = FLayoutLength::Percent(94.0f);
        rowLayout.height = FLayoutLength::Units(34.0f);

        ContainerWidget* row = AddContainer(
            *m_ButtonPlayground,
            nullptr,
            rowLayout,
            MakeContainerLayout(
                ELayoutDirection::Horizontal,
                10.0f,
                EAlignment::Center,
                EJustification::Start));
        if (!row || !AddText(*row, description, "Kicker"))
            return nullptr;

        return row;
    };

    const auto makeTooltipButton = [](ContainerWidget& parent, const char* label, float width = 168.0f)
        -> ButtonWidget*
    {
        FWidgetLayout buttonLayout;
        buttonLayout.width = FLayoutLength::Units(width);
        buttonLayout.height = FLayoutLength::Units(28.0f);

        ButtonWidget* button = AddButton(
            parent,
            "Secondary",
            buttonLayout,
            MakeContainerLayout(
                ELayoutDirection::Horizontal,
                0.0f,
                EAlignment::Center,
                EJustification::Center));
        if (!button || !AddText(*button, label, "Body"))
            return nullptr;

        return button;
    };

    const auto makeTooltip = [this](
        CoreWidget& target,
        EWidgetPortalPlacement placement,
        FTooltipTriggerPolicy triggerPolicy,
        FTooltipTimingPolicy timingPolicy,
        ETooltipPositionMode positionMode,
        const char* title,
        const char* description,
        const char* detail = nullptr,
        FUIInputVector2 pointerOffset = {14.0f, 18.0f}) -> TooltipWidget*
    {
        auto tooltip = Silverware::MakeUnique<TooltipWidget>();
        if (!tooltip->SetTarget(&target, placement, {0.0f, 6.0f}))
            return nullptr;

        tooltip->SetTriggerPolicy(triggerPolicy);
        tooltip->SetTimingPolicy(timingPolicy);
        tooltip->SetPositionMode(positionMode);
        if (!tooltip->SetPointerOffset(pointerOffset))
            return nullptr;

        if (!AddText(*tooltip, title, "Kicker") ||
            !AddText(*tooltip, description, "Body") ||
            (detail && !AddText(*tooltip, detail, "Mono")))
        {
            return nullptr;
        }

        TooltipWidget* rawTooltip = tooltip.get();
        if (!m_RootWidget->AddChild(Silverware::TUniquePtr<CoreWidget>(tooltip.release())))
            return nullptr;

        return rawTooltip;
    };

    // Anchor-relative: responds to both pointer hover and keyboard focus.
    ContainerWidget* anchorTooltipRow = makeTooltipSampleRow("ANCHOR / HOVER + FOCUS");
    if (!anchorTooltipRow)
        return false;

    ButtonWidget* anchorTooltipTarget = makeTooltipButton(*anchorTooltipRow, "Hover or focus me");
    if (!anchorTooltipTarget)
        return false;

    if (!makeTooltip(
            *anchorTooltipTarget,
            EWidgetPortalPlacement::AboveStart,
            FTooltipTriggerPolicy{true, true},
            FTooltipTimingPolicy{std::chrono::milliseconds(450), std::chrono::milliseconds(120)},
            ETooltipPositionMode::Anchor,
            "SAVE PROJECT",
            "Writes the current project state to disk.",
            "Keyboard shortcut: Ctrl + S"))
    {
        return false;
    }

    // Pointer-relative: follows the active mouse/pen position while hovering the target.
    ContainerWidget* pointerTooltipRow = makeTooltipSampleRow("POINTER / HOVER");
    if (!pointerTooltipRow)
        return false;

    ButtonWidget* pointerTooltipTarget = makeTooltipButton(*pointerTooltipRow, "Follow the pointer");
    if (!pointerTooltipTarget ||
        !makeTooltip(
            *pointerTooltipTarget,
            EWidgetPortalPlacement::Automatic,
            FTooltipTriggerPolicy{true, false},
            FTooltipTimingPolicy{std::chrono::milliseconds(550), std::chrono::milliseconds(140)},
            ETooltipPositionMode::Pointer,
            "POINTER POSITIONING",
            "This tooltip follows the active pointer.",
            "Offset: 14 x 18 dp",
            {14.0f, 18.0f}))
    {
        return false;
    }

    // Focus-only: useful for testing keyboard traversal without pointer hover.
    ContainerWidget* focusTooltipRow = makeTooltipSampleRow("FOCUS ONLY / BELOW END");
    if (!focusTooltipRow)
        return false;

    ButtonWidget* focusTooltipTarget = makeTooltipButton(*focusTooltipRow, "Tab to focus");
    if (!focusTooltipTarget ||
        !makeTooltip(
            *focusTooltipTarget,
            EWidgetPortalPlacement::BelowEnd,
            FTooltipTriggerPolicy{false, true},
            FTooltipTimingPolicy{std::chrono::milliseconds(250), std::chrono::milliseconds(100)},
            ETooltipPositionMode::Anchor,
            "KEYBOARD FOCUS",
            "This tooltip appears when its target receives keyboard focus.",
            "Try Tab and Shift + Tab"))
    {
        return false;
    }

    // Manual: neither hover nor focus opens this tooltip; the buttons own its lifecycle.
    ContainerWidget* manualTooltipRow = makeTooltipSampleRow("MANUAL / EXPLICIT OPEN + CLOSE");
    if (!manualTooltipRow)
        return false;

    ButtonWidget* manualTooltipTarget = makeTooltipButton(*manualTooltipRow, "Manual anchor", 124.0f);
    ButtonWidget* openManualTooltipButton = makeTooltipButton(*manualTooltipRow, "Open", 70.0f);
    ButtonWidget* closeManualTooltipButton = makeTooltipButton(*manualTooltipRow, "Close", 70.0f);
    if (!manualTooltipTarget || !openManualTooltipButton || !closeManualTooltipButton)
        return false;

    TooltipWidget* manualTooltip = makeTooltip(
        *manualTooltipTarget,
        EWidgetPortalPlacement::BelowStart,
        FTooltipTriggerPolicy{false, false},
        FTooltipTimingPolicy{std::chrono::milliseconds::zero(), std::chrono::milliseconds::zero()},
        ETooltipPositionMode::Anchor,
        "MANUAL TOOLTIP",
        "This tooltip is controlled explicitly by the playground buttons.",
        "No hover or focus trigger is active.");
    if (!manualTooltip)
        return false;

    manualTooltip->SetDismissalPolicy({false, false});
    m_TooltipManualOpenConnection = openManualTooltipButton->OnClick().Connect(
        [manualTooltip](FClickEvent& event)
        {
            event.MarkHandled();
            manualTooltip->Open();
        });
    m_TooltipManualCloseConnection = closeManualTooltipButton->OnClick().Connect(
        [manualTooltip](FClickEvent& event)
        {
            event.MarkHandled();
            manualTooltip->Close();
        });

    // Dropdown: non-searchable mode keeps the trigger as a selection display.
    if (!AddText(*m_ButtonPlayground, "DROPDOWN", "PanelTitle") ||
        !AddText(*m_ButtonPlayground,
            "Single selection with an optional inline search input. This instance keeps search disabled.",
            "Body"))
    {
        return false;
    }

    FWidgetLayout graphicsApiDropdownLayout;
    graphicsApiDropdownLayout.width = FLayoutLength::Units(260.0f);
    graphicsApiDropdownLayout.height = FLayoutLength::Units(26.0f);

    DropdownWidget* graphicsApiDropdown = AddDropdown(
        *m_ButtonPlayground,
        graphicsApiDropdownLayout,
        false,
        "Select graphics API",
        "Search graphics APIs...");
    if (!graphicsApiDropdown)
    {
        return false;
    }

    const FDropdownItemID openGLItem = graphicsApiDropdown->AddItem("OpenGL");
    const FDropdownItemID vulkanItem = graphicsApiDropdown->AddItem("Vulkan");
    const FDropdownItemID directXItem = graphicsApiDropdown->AddItem("Direct3D 12");
    const FDropdownItemID metalItem = graphicsApiDropdown->AddItem("Metal");
    const FDropdownItemID webGPUItem = graphicsApiDropdown->AddItem("WebGPU1");
    const FDropdownItemID webGPUItem1 = graphicsApiDropdown->AddItem("WebGPU2");
    const FDropdownItemID webGPUItem2 = graphicsApiDropdown->AddItem("WebGPU3");
    const FDropdownItemID webGPUItem3 = graphicsApiDropdown->AddItem("WebGPU4");
    const FDropdownItemID webGPUItem4 = graphicsApiDropdown->AddItem("WebGPU5");
    const FDropdownItemID legacyItem = graphicsApiDropdown->AddItem(
        "Legacy renderer (disabled)",
        FDropdownItemOptions{false});

    if (openGLItem == InvalidDropdownItemID ||
        vulkanItem == InvalidDropdownItemID ||
        directXItem == InvalidDropdownItemID ||
        metalItem == InvalidDropdownItemID ||
        webGPUItem == InvalidDropdownItemID ||
        legacyItem == InvalidDropdownItemID ||
        !graphicsApiDropdown->SetSelectedItem(vulkanItem))
    {
        return false;
    }

    TextWidget* graphicsApiSelectionStatus = AddText(
        *m_ButtonPlayground,
        "Selected API: Vulkan",
        "Mono");
    if (!graphicsApiSelectionStatus)
        return false;

    m_DropdownSelectionChangedConnection = graphicsApiDropdown->OnSelectionChanged().Connect(
        [graphicsApiSelectionStatus](FDropdownSelectionChangedEvent& event)
        {
            graphicsApiSelectionStatus->SetText(
                event.selectedItem == InvalidDropdownItemID
                    ? "Selected API: none"
                    : "Selected API: " + event.selectedText);
        });

    // Progress bars.
    FWidgetLayout progressBarPlaygroundLayout;
    progressBarPlaygroundLayout.width = FLayoutLength::Percent(100.0f);
    progressBarPlaygroundLayout.height = FLayoutLength::Auto();

    m_ProgressBarPlayground = AddContainer(
        *m_ButtonPlayground,
        nullptr,
        progressBarPlaygroundLayout,
        MakeContainerLayout(
            ELayoutDirection::Vertical,
            10.0f,
            EAlignment::Start,
            EJustification::Start));

    if (!m_ProgressBarPlayground ||
        !AddText(*m_ProgressBarPlayground, "PROGRESS BARS", "PanelTitle") ||
        !AddText(*m_ProgressBarPlayground,
            "Determinate progress, value ranges and orientation.",
            "Body"))
    {
        return false;
    }

    const auto addProgressStateSample = [this](
        const char* label,
        const char* valueText,
        double minimum,
        double maximum,
        double value,
        bool bEnabled) -> bool
    {
        FWidgetLayout sampleLayout;
        sampleLayout.width = FLayoutLength::Percent(100.0f);
        sampleLayout.height = FLayoutLength::Auto();

        ContainerWidget* sample = AddContainer(
            *m_ProgressBarPlayground,
            nullptr,
            sampleLayout,
            MakeContainerLayout(ELayoutDirection::Vertical, 5.0f));
        if (!sample)
            return false;

        FWidgetLayout headerLayout;
        headerLayout.width = FLayoutLength::Percent(100.0f);
        headerLayout.height = FLayoutLength::Auto();

        ContainerWidget* header = AddContainer(
            *sample,
            nullptr,
            headerLayout,
            MakeContainerLayout(
                ELayoutDirection::Horizontal,
                8.0f,
                EAlignment::Start,
                EJustification::Start));

        if (!header || !AddText(*header, label, "Body") ||
            !AddText(*header, valueText, "Mono"))
        {
            return false;
        }

        FWidgetLayout progressBarLayout;
        progressBarLayout.width = FLayoutLength::Units(180.0f);
        progressBarLayout.height = FLayoutLength::Units(12.0f);

        ProgressBarWidget* progressBar = AddProgressBar(
            *sample,
            "Default",
            progressBarLayout,
            minimum,
            maximum,
            value);
        if (!progressBar)
            return false;

        progressBar->SetEnabled(bEnabled);
        return true;
    };

    if (!addProgressStateSample("Empty", "0%", 0.0, 100.0, 0.0, true) ||
        !addProgressStateSample("Quarter", "25%", 0.0, 100.0, 25.0, true) ||
        !addProgressStateSample("Half", "50%", 0.0, 100.0, 50.0, true) ||
        !addProgressStateSample("Almost complete", "75%", 0.0, 100.0, 75.0, true) ||
        !addProgressStateSample("Complete", "100%", 0.0, 100.0, 100.0, true) ||
        !addProgressStateSample("Custom range", "325 / 500", 0.0, 500.0, 325.0, true) ||
        !addProgressStateSample("Disabled preview", "75%", 0.0, 100.0, 75.0, false))
    {
        return false;
    }

    FWidgetLayout liveProgressSampleLayout;
    liveProgressSampleLayout.width = FLayoutLength::Percent(100.0f);
    liveProgressSampleLayout.height = FLayoutLength::Auto();

    ContainerWidget* liveProgressSample = AddContainer(
        *m_ProgressBarPlayground,
        nullptr,
        liveProgressSampleLayout,
        MakeContainerLayout(ELayoutDirection::Vertical, 6.0f));

    if (!liveProgressSample || !AddText(*liveProgressSample, "LIVE PROGRESS", "Kicker"))
        return false;

    FWidgetLayout liveProgressHeaderLayout;
    liveProgressHeaderLayout.width = FLayoutLength::Percent(100.0f);
    liveProgressHeaderLayout.height = FLayoutLength::Auto();

    ContainerWidget* liveProgressHeader = AddContainer(
        *liveProgressSample,
        nullptr,
        liveProgressHeaderLayout,
        MakeContainerLayout(
            ELayoutDirection::Horizontal,
            8.0f,
            EAlignment::Start,
            EJustification::Start));

    if (!liveProgressHeader || !AddText(*liveProgressHeader, "Importing assets", "Body"))
        return false;

    TextWidget* liveProgressValueLabel = AddText(*liveProgressHeader, "42%", "Mono");
    if (!liveProgressValueLabel)
        return false;

    FWidgetLayout liveProgressBarLayout;
    liveProgressBarLayout.width = FLayoutLength::Units(180.0f);
    liveProgressBarLayout.height = FLayoutLength::Units(12.0f);

    ProgressBarWidget* liveProgressBar = AddProgressBar(
        *liveProgressSample,
        "Default",
        liveProgressBarLayout,
        0.0,
        100.0,
        42.0);
    if (!liveProgressBar)
        return false;

    FWidgetLayout liveProgressSliderLayout;
    liveProgressSliderLayout.width = FLayoutLength::Units(280.0f);
    liveProgressSliderLayout.height = FLayoutLength::Units(24.0f);

    SliderWidget* liveProgressSlider = AddSlider(
        *liveProgressSample,
        "Default",
        liveProgressSliderLayout,
        0.0,
        100.0,
        1.0,
        42.0);
    if (!liveProgressSlider)
        return false;

    m_ProgressBarSliderValueChangedConnection = liveProgressSlider->OnValueChanged().Connect(
        [liveProgressBar, liveProgressValueLabel](TValueChangedEvent<double>& event)
        {
            liveProgressBar->SetValue(event.newValue);
            liveProgressValueLabel->SetText(FormatSliderValue(event.newValue, 0, "%"));
        });

    m_ProgressBarValueChangedConnection = liveProgressBar->OnValueChanged().Connect(
        [](TValueChangedEvent<double>& event)
        {
            std::cout << "[SilverwarePlayground]: Progress changed "
                      << FormatSliderValue(event.oldValue, 0, "%")
                      << " -> "
                      << FormatSliderValue(event.newValue, 0, "%")
                      << ".\n";
        });

    // Vertical progress bar.
    FWidgetLayout verticalProgressSampleLayout;
    verticalProgressSampleLayout.width = FLayoutLength::Percent(100.0f);
    verticalProgressSampleLayout.height = FLayoutLength::Auto();

    ContainerWidget* verticalProgressSample = AddContainer(
        *m_ProgressBarPlayground,
        nullptr,
        verticalProgressSampleLayout,
        MakeContainerLayout(
            ELayoutDirection::Horizontal,
            12.0f,
            EAlignment::Center,
            EJustification::Start));
    if (!verticalProgressSample)
        return false;

    FWidgetLayout verticalProgressInfoLayout;
    verticalProgressInfoLayout.width = FLayoutLength::Units(250.f);
    verticalProgressInfoLayout.height = FLayoutLength::Auto();

    ContainerWidget* verticalProgressInfo = AddContainer(
        *verticalProgressSample,
        nullptr,
        verticalProgressInfoLayout,
        MakeContainerLayout(ELayoutDirection::Vertical, 5.0f));

    if (!verticalProgressInfo ||
        !AddText(*verticalProgressInfo, "VERTICAL PROGRESS", "Kicker") ||
        !AddText(*verticalProgressInfo, "68%", "Mono") ||
        !AddText(*verticalProgressInfo,
            "Vertical progress fill and track orientation.",
            "Body"))
    {
        return false;
    }

    FWidgetLayout verticalProgressBarLayout;
    verticalProgressBarLayout.width = FLayoutLength::Units(12.0f);
    verticalProgressBarLayout.height = FLayoutLength::Units(180.0f);

    ProgressBarWidget* verticalProgressBar = AddProgressBar(
        *verticalProgressSample,
        "Vertical",
        verticalProgressBarLayout,
        0.0,
        100.0,
        68.0,
        EProgressBarOrientation::Vertical);
    if (!verticalProgressBar)
        return false;

    if (!AddText(*m_ButtonPlayground, "OVERLAYS", "PanelTitle") ||
        !AddText(*m_ButtonPlayground, "Portal-based modal presentation, backdrop and focus handling.", "Body"))
    {
        return false;
    }

    FWidgetLayout openModalButtonLayout;
    openModalButtonLayout.width = FLayoutLength::Units(172.0f);
    openModalButtonLayout.height = FLayoutLength::Units(36.0f);

    openModalButtonLayout.margin.left = FLayoutLength::Units(4.0f);
    openModalButtonLayout.margin.bottom = FLayoutLength::Units(4.0f);

    ButtonWidget* openModalButton = AddButton(
        *m_ButtonPlayground,
        "Secondary",
        openModalButtonLayout,
        MakeContainerLayout(
            ELayoutDirection::Horizontal,
            8.0f,
            EAlignment::Center,
            EJustification::Center));

    if (!openModalButton || !AddText(*openModalButton, "Open modal", "Body"))
        return false;

    m_ModalOpenButtonClickConnection = openModalButton->OnClick().Connect(
        [this](FClickEvent& event)
        {
            event.MarkHandled();

            if (m_Modal)
                m_Modal->Open();
        });

    FWidgetLayout openTransparentModalButtonLayout = openModalButtonLayout;
    openTransparentModalButtonLayout.width = FLayoutLength::Units(172.0f);

    ButtonWidget* openTransparentModalButton = AddButton(
        *m_ButtonPlayground,
        "Secondary",
        openTransparentModalButtonLayout,
        MakeContainerLayout(
            ELayoutDirection::Horizontal,
            8.0f,
            EAlignment::Center,
            EJustification::Center));

    if (!openTransparentModalButton ||
        !AddText(*openTransparentModalButton, "Open transparent modal", "Body"))
    {
        return false;
    }

    m_TransparentModalOpenButtonClickConnection = openTransparentModalButton->OnClick().Connect(
        [this](FClickEvent& event)
        {
            event.MarkHandled();

            if (m_TransparentModal)
                m_TransparentModal->Open();
        });

    // Footer.
    FWidgetLayout footerLayout;
    footerLayout.height = FLayoutLength::Units(28.0f);
    footerLayout.width = FLayoutLength::Auto();
    SetPadding(footerLayout, 0.0f, 12.0f, 0.0f, 12.0f);

    ContainerWidget* footer = AddContainer(
        *m_RootWidget,
        "Toolbar",
        footerLayout,
        MakeContainerLayout(
            ELayoutDirection::Horizontal,
            12.0f,
            EAlignment::Center,
            EJustification::SpaceBetween));

    if (!footer ||
        !AddText(*footer, "Primitive Widgets", "Phase3")
        ||!AddText(*footer, "TextArea + ListView + Dropdown + Numeric Input", "Mono")
        )
    {
        return false;
    }

    // Standard modal overlay sample. The modal remains a logical child of the
    // root while OverlayWidget presents it through the context's overlay mount.
    auto modal = Silverware::MakeUnique<ModalWidget>();

    FWidgetLayout modalLayout;
    modalLayout.width = FLayoutLength::Percent(100.0f);
    modalLayout.height = FLayoutLength::Percent(100.0f);
    modal->SetLayout(modalLayout);
    modal->SetContainerLayout(MakeContainerLayout(
        ELayoutDirection::Vertical,
        0.0f,
        EAlignment::Center,
        EJustification::Center));

    ContainerWidget& modalContent = modal->GetContentHost();
    modalContent.SetContainerLayout(MakeContainerLayout(
        ELayoutDirection::Vertical,
        12.0f,
        EAlignment::Stretch,
        EJustification::Start));

    if (!AddText(modalContent, "Modal overlay", "PanelTitle") ||
        !AddText(
            modalContent,
            "This content is rendered through the overlay root, while it remains part of the original widget hierarchy.",
            "Body") ||
        !AddText(
            modalContent,
            "Outside pointer, scroll and keyboard input are blocked. Press Escape or use the button below to close.",
            "Muted") ||
        !AddText(modalContent, "SEARCHABLE DROPDOWN", "Kicker") ||
        !AddText(
            modalContent,
            "Open this dropdown to test an anchored popup inside a modal. Try searching for a preset.",
            "Body"))
    {
        return false;
    }

    FWidgetLayout modalDropdownLayout;
    modalDropdownLayout.width = FLayoutLength::Percent(100.0f);
    modalDropdownLayout.height = FLayoutLength::Units(34.0f);

    DropdownWidget* modalQualityDropdown = AddDropdown(
        modalContent,
        modalDropdownLayout,
        true,
        "Select quality preset",
        "Search quality presets...");
    if (!modalQualityDropdown)
    {
        return false;
    }

    const FDropdownItemID performancePreset = modalQualityDropdown->AddItem("Performance");
    const FDropdownItemID balancedPreset = modalQualityDropdown->AddItem("Balanced");
    const FDropdownItemID qualityPreset = modalQualityDropdown->AddItem("Quality");
    const FDropdownItemID ultraPreset = modalQualityDropdown->AddItem("Ultra");
    const FDropdownItemID cinematicPreset = modalQualityDropdown->AddItem("Cinematic");

    if (performancePreset == InvalidDropdownItemID ||
        balancedPreset == InvalidDropdownItemID ||
        qualityPreset == InvalidDropdownItemID ||
        ultraPreset == InvalidDropdownItemID ||
        cinematicPreset == InvalidDropdownItemID ||
        !modalQualityDropdown->SetSelectedItem(balancedPreset))
    {
        return false;
    }

    TextWidget* modalQualityStatus = AddText(
        modalContent,
        "Selected preset: Balanced",
        "Mono");
    if (!modalQualityStatus)
        return false;

    m_ModalDropdownSelectionChangedConnection = modalQualityDropdown->OnSelectionChanged().Connect(
        [modalQualityStatus](FDropdownSelectionChangedEvent& event)
        {
            modalQualityStatus->SetText(
                event.selectedItem == InvalidDropdownItemID
                    ? "Selected preset: none"
                    : "Selected preset: " + event.selectedText);
        });

    FWidgetLayout modalActionsLayout;
    modalActionsLayout.width = FLayoutLength::Percent(100.0f);
    modalActionsLayout.height = FLayoutLength::Auto();

    ContainerWidget* modalActions = AddContainer(
        modalContent,
        "ModalActions",
        modalActionsLayout,
        MakeContainerLayout(
            ELayoutDirection::Horizontal,
            8.0f,
            EAlignment::Center,
            EJustification::End));

    if (!modalActions)
        return false;

    FWidgetLayout modalActionButtonLayout;
    modalActionButtonLayout.width = FLayoutLength::Units(104.0f);
    modalActionButtonLayout.height = FLayoutLength::Units(34.0f);

    ButtonWidget* closeModalButton = AddButton(
        *modalActions,
        "Primary",
        modalActionButtonLayout,
        MakeContainerLayout(
            ELayoutDirection::Horizontal,
            0.0f,
            EAlignment::Center,
            EJustification::Center));

    closeModalButton->SetEnterKeyActivationEnabled(true);

    if (!closeModalButton || !AddText(*closeModalButton, "Close", "Body"))
        return false;

    if (!modal->SetInitialFocus(closeModalButton))
        return false;

    m_ModalCloseButtonClickConnection = closeModalButton->OnClick().Connect(
        [this](FClickEvent& event)
        {
            event.MarkHandled();

            if (m_Modal)
                m_Modal->Close();
        });

    m_Modal = modal.get();
    if (!m_RootWidget->AddChild(Silverware::TUniquePtr<CoreWidget>(modal.release())))
    {
        m_Modal = nullptr;
        return false;
    }

    // Transparent modal sample. Its visual backdrop is controlled by the
    // "transparent" style variant, while its input policies are configured
    // independently below so this instance can demonstrate scroll pass-through.
    auto transparentModal = Silverware::MakeUnique<ModalWidget>();
    transparentModal->SetStyleVariant("transparent");

    FModalBlockingPolicy transparentModalBlockingPolicy;
    transparentModalBlockingPolicy.pointer = EModalOutsideInputPolicy::Block;
    transparentModalBlockingPolicy.scroll = EModalOutsideInputPolicy::PassThrough;
    transparentModalBlockingPolicy.keyboard = EModalOutsideInputPolicy::Block;
    transparentModal->SetBlockingPolicy(transparentModalBlockingPolicy);

    FWidgetLayout transparentModalLayout;
    transparentModalLayout.width = FLayoutLength::Percent(100.0f);
    transparentModalLayout.height = FLayoutLength::Percent(100.0f);
    transparentModal->SetLayout(transparentModalLayout);
    transparentModal->SetContainerLayout(MakeContainerLayout(
        ELayoutDirection::Vertical,
        0.0f,
        EAlignment::Center,
        EJustification::Center));

    ContainerWidget& transparentModalContent = transparentModal->GetContentHost();
    transparentModalContent.SetContainerLayout(MakeContainerLayout(
        ELayoutDirection::Vertical,
        12.0f,
        EAlignment::Stretch,
        EJustification::Start));

    if (!AddText(transparentModalContent, "Modal overlay", "PanelTitle") ||
        !AddText(
            transparentModalContent,
            "This content is rendered through the overlay root, while it remains part of the original widget hierarchy.",
            "Body") ||
        !AddText(
            transparentModalContent,
            "Pointer and keyboard input remain blocked outside. Scroll input passes through to background scroll views.",
            "Muted"))
    {
        return false;
    }

    FWidgetLayout transparentModalActionsLayout;
    transparentModalActionsLayout.width = FLayoutLength::Percent(100.0f);
    transparentModalActionsLayout.height = FLayoutLength::Auto();

    ContainerWidget* transparentModalActions = AddContainer(
        transparentModalContent,
        "ModalActions",
        transparentModalActionsLayout,
        MakeContainerLayout(
            ELayoutDirection::Horizontal,
            8.0f,
            EAlignment::Center,
            EJustification::End));

    if (!transparentModalActions)
        return false;

    FWidgetLayout transparentModalActionButtonLayout;
    transparentModalActionButtonLayout.width = FLayoutLength::Units(104.0f);
    transparentModalActionButtonLayout.height = FLayoutLength::Units(34.0f);

    ButtonWidget* closeTransparentModalButton = AddButton(
        *transparentModalActions,
        "Secondary",
        transparentModalActionButtonLayout,
        MakeContainerLayout(
            ELayoutDirection::Horizontal,
            0.0f,
            EAlignment::Center,
            EJustification::Center));

    if (!closeTransparentModalButton ||
        !AddText(*closeTransparentModalButton, "Close", "Body"))
    {
        return false;
    }

    if (!transparentModal->SetInitialFocus(closeTransparentModalButton))
        return false;

    m_TransparentModalCloseButtonClickConnection = closeTransparentModalButton->OnClick().Connect(
        [this](FClickEvent& event)
        {
            event.MarkHandled();

            if (m_TransparentModal)
                m_TransparentModal->Close();
        });

    m_TransparentModal = transparentModal.get();
    if (!m_RootWidget->AddChild(Silverware::TUniquePtr<CoreWidget>(transparentModal.release())))
    {
        m_TransparentModal = nullptr;
        return false;
    }

    return true;
}

void SilverwareEditorRenderer::Tick(float deltaTime)
{
    (void)deltaTime;

    if (!m_Backend || !m_RootWidget)
        return;

    if (!m_Backend->Synchronize(*m_RootWidget, Silverware::EBackendSyncMode::Incremental))
        std::cerr << "[SilverwareRenderer]: Incremental synchronization failed.\n";
}

void SilverwareEditorRenderer::Shutdown()
{
    if (m_Backend && m_Backend->IsInitialized())
    {
        m_Backend->ClearActiveTheme();
    }

    m_PrimaryButtonClickConnection.Disconnect();
    m_ModalOpenButtonClickConnection.Disconnect();
    m_ModalCloseButtonClickConnection.Disconnect();
    m_TransparentModalOpenButtonClickConnection.Disconnect();
    m_TransparentModalCloseButtonClickConnection.Disconnect();
    m_TextInputChangedConnection.Disconnect();
    m_TextInputCommittedConnection.Disconnect();

    m_TextAreaChangedConnection.Disconnect();
    m_TextAreaCommittedConnection.Disconnect();
    m_TextAreaDragPreviewUpdatedConnection.Disconnect();

    m_ListViewSelectionChangedConnection.Disconnect();
    m_ListViewActiveItemChangedConnection.Disconnect();
    m_ListViewItemClickedConnection.Disconnect();
    m_ListViewItemDoubleClickedConnection.Disconnect();
    m_ListViewItemContextRequestedConnection.Disconnect();
    m_ListViewItemActivatedConnection.Disconnect();

    m_TreeViewSelectionChangedConnection.Disconnect();
    m_TreeViewNodeExpandedConnection.Disconnect();
    m_TreeViewNodeClickedConnection.Disconnect();
    m_TreeViewNodeDoubleClickedConnection.Disconnect();
    m_TreeViewDoubleClickExpansionChangedConnection.Disconnect();
    m_TreeViewNodeContextRequestedConnection.Disconnect();
    m_TreeViewNodeActivatedConnection.Disconnect();
    m_TreeViewNodeMovedConnection.Disconnect();
    m_ImportedTreeViewSelectionChangedConnection.Disconnect();
    m_TreeViewExpandAllButtonClickConnection.Disconnect();
    m_TreeViewCollapseAllButtonClickConnection.Disconnect();

    m_TooltipManualOpenConnection.Disconnect();
    m_TooltipManualCloseConnection.Disconnect();

    for (auto& connection : m_ContextMenuSampleConnections)
        connection.Disconnect();
    m_ContextMenuSampleConnections.clear();

    for (auto& connection : m_MenuBarSampleConnections)
        connection.Disconnect();
    m_MenuBarSampleConnections.clear();

    m_DropdownSelectionChangedConnection.Disconnect();
    m_ModalDropdownSelectionChangedConnection.Disconnect();

    for (auto& connection : m_NumericInputValueChangedConnections)
        connection.Disconnect();

    for (auto& connection : m_NumericInputValueCommittedConnections)
        connection.Disconnect();

    for (auto& connection : m_FontButtonClickConnections)
        connection.Disconnect();

    for (auto& connection : m_CheckboxChangedConnections)
        connection.Disconnect();

    for (auto& connection : m_RadioButtonChangedConnections)
        connection.Disconnect();

    for (auto& connection : m_ToggleChangedConnections)
        connection.Disconnect();

    for (auto& connection : m_SliderValueChangedConnections)
        connection.Disconnect();

    for (auto& connection : m_SliderValueCommittedConnections)
        connection.Disconnect();

    for (auto& connection : m_RangedSliderValuesChangedConnections)
        connection.Disconnect();

    for (auto& connection : m_RangedSliderValuesCommittedConnections)
        connection.Disconnect();

    m_ButtonPlayground = nullptr;
    m_InteractiveBlockPlayground = nullptr;
    m_ProgressBarPlayground = nullptr;
    m_NumericInputPlayground = nullptr;
    m_ListViewPlayground = nullptr;
    m_Modal = nullptr;
    m_TransparentModal = nullptr;
    m_RootWidget.reset();
    m_Backend = nullptr;
}
