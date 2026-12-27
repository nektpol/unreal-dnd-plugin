// Developed by Neko Creative Technologies
#include "Browser/Dnd5eBrowserStyles.h"
#include "Styling/AppStyle.h"
#include "Styling/CoreStyle.h"
#include "Styling/SlateStyle.h"

namespace Dnd5eBrowserStyles
{
    FSlateColor GetTitleColor()
    {
        return FLinearColor(FColor(239, 191, 107));
    }

    FSlateColor GetSourceColor(const FString& SourceId)
    {
        static const TMap<FString, FColor> Colors = {
            {TEXT("PHB"), FColor(132, 192, 247)}, {TEXT("XPHB"), FColor(240, 176, 90)},
            {TEXT("DMG"), FColor(202, 156, 235)}, {TEXT("XDMG"), FColor(236, 135, 148)},
            {TEXT("MM"), FColor(126, 202, 139)}, {TEXT("XMM"), FColor(128, 182, 242)},
            {TEXT("XGE"), FColor(224, 178, 83)}, {TEXT("TCE"), FColor(239, 168, 109)},
            {TEXT("VGM"), FColor(175, 181, 191)}, {TEXT("MTF"), FColor(102, 202, 211)},
            {TEXT("MPMM"), FColor(123, 191, 213)}, {TEXT("FTD"), FColor(237, 130, 123)},
            {TEXT("ERLW"), FColor(222, 138, 119)}, {TEXT("SCAG"), FColor(150, 203, 151)},
            {TEXT("GOS"), FColor(137, 193, 172)}, {TEXT("WDH"), FColor(229, 198, 104)},
            {TEXT("COS"), FColor(222, 154, 222)}, {TEXT("MOT"), FColor(178, 191, 111)},
            {TEXT("EGW"), FColor(207, 159, 181)}, {TEXT("IDROTF"), FColor(168, 208, 222)},
            {TEXT("BGDIA"), FColor(241, 150, 124)}, {TEXT("VRGR"), FColor(242, 123, 134)},
            {TEXT("SRD"), FColor(173, 194, 212)}, {TEXT("SRD51"), FColor(173, 194, 212)},
            {TEXT("SRD52"), FColor(173, 194, 212)}
        };
        if (const auto* Color = Colors.Find(SourceId.ToUpper())) { return FLinearColor(*Color); }
        return FSlateColor::UseForeground();
    }

    const FSlateStyleSet& GetContentTextStyles()
    {
        static const TUniquePtr<FSlateStyleSet> Styles = []
        {
            auto Result = MakeUnique<FSlateStyleSet>(TEXT("Dnd5eBrowserContentText"));
            const FTextBlockStyle& Normal = FAppStyle::Get().GetWidgetStyle<FTextBlockStyle>("NormalText");

            FTextBlockStyle StatValue = Normal;
            StatValue.SetColorAndOpacity(FLinearColor(FColor(132, 192, 247)));
            Result->Set(TEXT("StatValue"), StatValue);
            FHyperlinkStyle Hyperlink = FCoreStyle::Get().GetWidgetStyle<FHyperlinkStyle>(TEXT("Hyperlink"));
            Hyperlink.SetTextStyle(StatValue);
            Result->Set(TEXT("Hyperlink"), Hyperlink);

            FTextBlockStyle StatLabel = Normal;
            StatLabel.SetFont(FCoreStyle::GetDefaultFontStyle(TEXT("Bold"), Normal.Font.Size));
            Result->Set(TEXT("StatLabel"), StatLabel);

            FTextBlockStyle EntryName = Normal;
            EntryName.SetFont(FCoreStyle::GetDefaultFontStyle(TEXT("BoldItalic"), Normal.Font.Size));
            Result->Set(TEXT("EntryName"), EntryName);

            Result->Set(TEXT("ContentBold"), StatLabel);
            FTextBlockStyle Red = Normal;
            Red.SetColorAndOpacity(FLinearColor(1.0f,0.12f,0.12f));
            Result->Set(TEXT("ContentRed"),Red);

            FTextBlockStyle Italic = Normal;
            Italic.SetFont(FCoreStyle::GetDefaultFontStyle(TEXT("Italic"), Normal.Font.Size));
            Result->Set(TEXT("ContentItalic"), Italic);

            Result->Set(TEXT("ContentBoldItalic"), EntryName);
            const auto AddSmallCapsStyle = [&Result, &Normal](const TCHAR* Name, const TCHAR* Face)
            {
                FTextBlockStyle Reduced = Normal;
                Reduced.SetFont(FCoreStyle::GetDefaultFontStyle(Face, FMath::Max(1, Normal.Font.Size - 2)));
                Result->Set(Name, Reduced);
            };
            AddSmallCapsStyle(TEXT("ContentSmallCaps"), TEXT("Regular"));
            AddSmallCapsStyle(TEXT("ContentSmallCapsBold"), TEXT("Bold"));
            AddSmallCapsStyle(TEXT("ContentSmallCapsItalic"), TEXT("Italic"));
            AddSmallCapsStyle(TEXT("ContentSmallCapsBoldItalic"), TEXT("BoldItalic"));
            return Result;
        }();
        return *Styles;
    }

}
