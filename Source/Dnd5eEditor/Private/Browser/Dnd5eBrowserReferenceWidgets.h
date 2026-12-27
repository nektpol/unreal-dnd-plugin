// Developed by Neko Creative Technologies
#pragma once

#include "Browser/Dnd5eBrowserReferences.h"

class ITextDecorator;
class IToolTip;
class SWindow;
class SWidget;

namespace Dnd5eBrowserReferenceWidgets
{
    DECLARE_DELEGATE_RetVal_OneParam(bool, FReadPreview, Dnd5eBrowserReferences::FPreview&);
    DECLARE_DELEGATE_OneParam(FOpenPreview, const FDnd5eRecordId&);
    DECLARE_DELEGATE_RetVal_OneParam(TSharedRef<IToolTip>, FMakeTooltip, const FDnd5eRecordId&);

    TSharedRef<IToolTip> MakeTooltip(FReadPreview ReadPreview);
    TArray<TSharedRef<ITextDecorator>> MakeDecorators(TSharedRef<const TArray<FDnd5eRecordId>> Links,
        FOpenPreview Open, FMakeTooltip Tooltip);
    bool OpenWindow(const TSharedRef<SWidget>& Owner, const Dnd5eBrowserReferences::FPreview& Preview, TWeakPtr<SWindow>& Window);
    void CloseWindow(TWeakPtr<SWindow>& Window);
}
