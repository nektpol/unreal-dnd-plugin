// Developed by Neko Creative Technologies
#include "Browser/Dnd5eBrowserReferenceWidgets.h"

#include "Browser/Dnd5eBrowserStyles.h"
#include "Browser/Dnd5eBrowserContent.h"
#include "Framework/Application/SlateApplication.h"
#include "Framework/Text/SlateHyperlinkRun.h"
#include "Framework/Text/TextDecorators.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SSeparator.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SNullWidget.h"
#include "Widgets/SToolTip.h"
#include "Widgets/SWindow.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "Dnd5eBrowserReferenceWidgets"

namespace Dnd5eBrowserReferenceWidgets
{
namespace
{
    const FDnd5eRecordId* GetReferenceTarget(const FSlateHyperlinkRun::FMetadata& Metadata, const TArray<FDnd5eRecordId>& Links)
    {
        const FString* Target = Metadata.Find(TEXT("target"));
        int32 Index;
        return Target && LexTryParseString(Index, **Target) && Links.IsValidIndex(Index) ? &Links[Index] : nullptr;
    }

    TSharedRef<SWidget> MakeReferenceCard(const Dnd5eBrowserReferences::FPreview& Details, bool bTooltip)
    {
        FString Body = Details.Body.ToString();
        if (bTooltip && Body.Len() > 900)
        {
            Body.LeftInline(900);
            Body.TrimEndInline();
            Body += TEXT("…");
        }

        auto Card = SNew(SVerticalBox);
        Card->AddSlot().AutoHeight().Padding(0, 0, 0, 5)
        [
            SNew(SHorizontalBox)
            + SHorizontalBox::Slot().FillWidth(1).Padding(0, 0, 8, 0)
            [
                SNew(STextBlock).Text(Details.Title).ColorAndOpacity(Dnd5eBrowserStyles::GetTitleColor())
                .Font(FCoreStyle::GetDefaultFontStyle(TEXT("Bold"), bTooltip ? 14 : 18)).AutoWrapText(true)
            ]
            + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
            [
                SNew(STextBlock).Text(Details.Source).ColorAndOpacity(Dnd5eBrowserStyles::GetSourceColor(Details.SourceId))
            ]
        ];
        if (!Details.Subtitle.IsEmpty())
        {
            Card->AddSlot().AutoHeight().Padding(0, 0, 0, 5)
            [
                SNew(STextBlock).Text(Details.Subtitle).AutoWrapText(true)
                .Font(FCoreStyle::GetDefaultFontStyle(TEXT("Italic"), 10))
            ];
        }
        if (!Details.Facts.IsEmpty())
        {
            Card->AddSlot().AutoHeight().Padding(0, 0, 0, 5)
            [
                SNew(STextBlock).Text(Details.Facts).AutoWrapText(true)
            ];
        }
        if (!Body.IsEmpty())
        {
            Card->AddSlot().AutoHeight().Padding(0, 2, 0, 5)[SNew(SSeparator).SeparatorImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
                .Thickness(1).ColorAndOpacity(FLinearColor(FColor(204, 158, 76)))];
            if (!bTooltip && !Details.BodyBlocks.IsEmpty())
            {
                Dnd5eBrowserContent::Content(*Card, Details.BodyBlocks);
            }
            else
            {
                Card->AddSlot().AutoHeight()
                [
                    SNew(STextBlock).Text(FText::FromString(MoveTemp(Body))).AutoWrapText(true)
                ];
            }
        }
        return SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
            .BorderBackgroundColor(FLinearColor(FColor(33, 38, 48))).Padding(12)[Card];
    }

    class SReferenceToolTip : public SToolTip
    {
    public:
        void Construct(SToolTip::FArguments Arguments, FReadPreview InReadPreview)
        {
            ReadPreview = MoveTemp(InReadPreview);
            SToolTip::Construct(Arguments.Text(LOCTEXT("ReferenceUnavailable", "Reference unavailable")));
        }

        void OnOpening() override
        {
            Dnd5eBrowserReferences::FPreview Preview;
            if (ReadPreview.IsBound() && ReadPreview.Execute(Preview))
            {
                SetContentWidget(SNew(SBox).WidthOverride(380)[MakeReferenceCard(Preview, true)]);
            }
        }

        void OnClosed() override { ResetContentWidget(); }

    private:
        FReadPreview ReadPreview;
    };

}
    TSharedRef<IToolTip> MakeTooltip(FReadPreview ReadPreview)
    {
        return SNew(SReferenceToolTip, MoveTemp(ReadPreview));
    }

    TArray<TSharedRef<ITextDecorator>> MakeDecorators(TSharedRef<const TArray<FDnd5eRecordId>> Links,
        FOpenPreview Open, FMakeTooltip Tooltip)
    {
        const auto Click = FSlateHyperlinkRun::FOnClick::CreateLambda([Links, Open](const auto& Metadata)
        {
            if (const auto* Id = GetReferenceTarget(Metadata, *Links)) { Open.ExecuteIfBound(*Id); }
        });
        const auto Hover = FSlateHyperlinkRun::FOnGenerateTooltip::CreateLambda([Links, Tooltip](const auto& Metadata) -> TSharedRef<IToolTip>
        {
            const auto* Id = GetReferenceTarget(Metadata, *Links);
            if (Id && Tooltip.IsBound()) { return Tooltip.Execute(*Id); }
            return MakeTooltip({});
        });
        return {FHyperlinkDecorator::Create(TEXT("dnd5e-reference"), Click, {}, Hover)};
    }

    bool OpenWindow(const TSharedRef<SWidget>& Owner, const Dnd5eBrowserReferences::FPreview& Preview, TWeakPtr<SWindow>& Window)
    {
        if (!FSlateApplication::IsInitialized()) { return false; }
        const auto Content = SNew(SScrollBox) + SScrollBox::Slot()[MakeReferenceCard(Preview, false)];
        if (auto Current = Window.Pin())
        {
            Current->SetTitle(Preview.Title);
            Current->SetContent(Content);
            Current->BringToFront();
            return true;
        }

        auto NewWindow = SNew(SWindow).Title(Preview.Title).ClientSize(FVector2D(480, 480))
            .SupportsMaximize(false).SupportsMinimize(false)[Content];
        auto& Slate = FSlateApplication::Get();
        if (auto Parent = Slate.FindWidgetWindow(Owner)) { Slate.AddWindowAsNativeChild(NewWindow, Parent.ToSharedRef()); }
        else { Slate.AddWindow(NewWindow); }
        Window = NewWindow;
        return true;
    }

    void CloseWindow(TWeakPtr<SWindow>& Window)
    {
        if (auto Current = Window.Pin())
        {
            Current->SetContent(SNullWidget::NullWidget);
            if (FSlateApplication::IsInitialized()) { Current->RequestDestroyWindow(); }
        }
        Window.Reset();
    }
}

#undef LOCTEXT_NAMESPACE
