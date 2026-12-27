// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
class FSlateStyleSet;
struct FSlateColor;
namespace Dnd5eBrowserStyles
{
    const FSlateStyleSet& GetContentTextStyles();
    FSlateColor GetTitleColor();
    FSlateColor GetSourceColor(const FString& SourceId);
}
