// Developed by Neko Creative Technologies
#include "Browser/Dnd5eBrowserStyles.h"
#include "Styling/AppStyle.h"
#include "Styling/CoreStyle.h"
#include "Styling/SlateStyle.h"

namespace Dnd5eBrowserStyles
{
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
