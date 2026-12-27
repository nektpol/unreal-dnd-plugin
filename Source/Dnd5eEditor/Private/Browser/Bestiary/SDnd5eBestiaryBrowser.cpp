// Developed by Neko Creative Technologies

#include "Browser/Bestiary/SDnd5eBestiaryBrowser.h"
#include "Browser/Dnd5eBrowserText.h"
#include "Framework/Application/SlateApplication.h"
#include "Subsystems/Dnd5eEditorDatasetSubsystem.h"
#include "Subsystems/Dnd5eEditorItemDatasetSubsystem.h"
#include "Subsystems/VariantRules/Dnd5eEditorVariantRuleDatasetSubsystem.h"
#include "Widgets/SWindow.h"
#include "Editor.h"
#include "Styling/AppStyle.h"
#include "Subsystems/Dnd5eEditorBestiaryDatasetSubsystem.h"
#include "Widgets/Input/SSearchBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SSeparator.h"
#include "Widgets/Layout/SSplitter.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Views/STableRow.h"
#include "Browser/Bestiary/Dnd5eBestiaryStatBlockText.h"
#include "Widgets/Layout/SUniformGridPanel.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SWidgetSwitcher.h"
#include "Content/Dnd5eContentLibrary.h"
#include "Engine/Texture2D.h"
#include "Browser/Bestiary/Dnd5eBestiaryArtwork.h"
#include "Browser/Media/Dnd5eBrowserArtwork.h"
#include "Misc/Paths.h"
#include "Settings/Dnd5eEditorBestiaryDatasetSettings.h"
#include "UObject/StrongObjectPtr.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SHyperlink.h"
#include "Dnd5eTags.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SNullWidget.h"
#include "Styling/CoreStyle.h"
#include "Styling/SlateStyle.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Text/SRichTextBlock.h"
#include "Widgets/SToolTip.h"
#include "Browser/Dnd5eBrowserStyles.h"
#include "Widgets/Layout/SGridPanel.h"
#include "Widgets/Layout/SExpandableArea.h"

#define LOCTEXT_NAMESPACE "Dnd5eBestiaryBrowser"

namespace
{
    using FBestiaryArtwork=Dnd5eBrowserArtwork::FArtwork;
    TSharedPtr<FBestiaryArtwork> LoadLocalArtwork(const FDnd5eMediaReference& Resource,const FString& Root,float MaxDisplaySize)
    { return Dnd5eBrowserArtwork::LoadLocal(Resource,Root,MaxDisplaySize); }

    FSlateColor GetBestiarySourceColor(const FDnd5eRecordHeader& Header)
    {
        if (!Header.Provenance.IsEmpty())
        {
            const FString& SourceId = Header.Provenance[0].SourceId;
            if (SourceId.Equals(TEXT("MM"), ESearchCase::CaseSensitive))
            {
                return FSlateColor(FLinearColor(FColor(126, 202, 139)));
            }
            if (SourceId.Equals(TEXT("XMM"), ESearchCase::CaseSensitive))
            {
                return FSlateColor(FLinearColor(FColor(128, 182, 242)));
            }
        }
        return FSlateColor::UseForeground();
    }

    TSharedRef<SWidget> MakeStatBlockDivider()
    {
        return SNew(SSeparator)
            .SeparatorImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
            .Thickness(1.0f)
            .ColorAndOpacity(FSlateColor(FLinearColor(FColor(204, 158, 76))));
    }

    const FSlateStyleSet& GetStatBlockTextStyles() { return Dnd5eBrowserStyles::GetContentTextStyles(); }

    TSharedRef<SWidget> MakeStatBlockText(const FText& Markup, ETextJustify::Type Justification = ETextJustify::Left,
        TArray<TSharedRef<ITextDecorator>> Decorators = {})
    {
        return SNew(SRichTextBlock)
            .Text(Markup)
            .TextStyle(&FAppStyle::Get().GetWidgetStyle<FTextBlockStyle>("NormalText"))
            .DecoratorStyleSet(&GetStatBlockTextStyles())
            .Decorators(MoveTemp(Decorators))
            .Justification(Justification)
            .AutoWrapText(true);
    }

    const FDnd5eRecordId* GetReferenceTarget(const FSlateHyperlinkRun::FMetadata& Metadata, const TArray<FDnd5eRecordId>& Links)
    {
        const FString* Target = Metadata.Find(TEXT("target"));
        int32 Index;
        return Target && LexTryParseString(Index, **Target) && Links.IsValidIndex(Index) ? &Links[Index] : nullptr;
    }

    TSharedRef<SWidget> MakeReferenceCard(const Dnd5eBestiaryReferences::FPreview& Details, bool bTooltip)
    {
        const FSlateColor Gold(FLinearColor(FColor(239, 191, 107)));
        const FSlateColor Blue(FLinearColor(FColor(132, 192, 247)));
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
                SNew(STextBlock).Text(Details.Title).ColorAndOpacity(Gold)
                .Font(FCoreStyle::GetDefaultFontStyle(TEXT("Bold"), bTooltip ? 14 : 18)).AutoWrapText(true)
            ]
            + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
            [
                SNew(STextBlock).Text(Details.Source).ColorAndOpacity(Blue)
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
            Card->AddSlot().AutoHeight().Padding(0, 2, 0, 5)[MakeStatBlockDivider()];
            Card->AddSlot().AutoHeight()
            [
                SNew(STextBlock).Text(FText::FromString(MoveTemp(Body))).AutoWrapText(true)
            ];
        }
        return SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
            .BorderBackgroundColor(FLinearColor(FColor(33, 38, 48))).Padding(12)[Card];
    }

    class SBestiaryReferenceToolTip : public SToolTip
    {
    public:
        DECLARE_DELEGATE_RetVal_OneParam(bool, FReadPreview, Dnd5eBestiaryReferences::FPreview&);

        void Construct(SToolTip::FArguments Arguments, FReadPreview InReadPreview)
        {
            ReadPreview = MoveTemp(InReadPreview);
            SToolTip::Construct(Arguments.Text(LOCTEXT("ReferenceUnavailable", "Reference unavailable")));
        }

        void OnOpening() override
        {
            Dnd5eBestiaryReferences::FPreview Preview;
            if (ReadPreview.IsBound() && ReadPreview.Execute(Preview))
            {
                SetContentWidget(SNew(SBox).WidthOverride(380)[MakeReferenceCard(Preview, true)]);
            }
        }

        void OnClosed() override { ResetContentWidget(); }

    private:
        FReadPreview ReadPreview;
    };

    TSharedRef<SWidget> MakeAbilityScoreRow(const TArray<Dnd5eBestiaryStatBlockText::FAbility>& Abilities)
    {
        constexpr float MinimumCellWidth = 48.0f;
        TSharedRef<SUniformGridPanel> Grid = SNew(SUniformGridPanel)
            .MinDesiredSlotWidth(MinimumCellWidth)
            .SlotPadding(FMargin(1, 2));

        for (int32 Column = 0; Column < Abilities.Num(); ++Column)
        {
            const auto& Ability = Abilities[Column];
            Grid->AddSlot(Column, 0)
            [
                SNew(SVerticalBox)
                + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
                [
                    SNew(STextBlock)
                    .Font(FCoreStyle::GetDefaultFontStyle(TEXT("Bold"), 10))
                    .Text(Ability.Label)
                ]
                + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
                [
                    SNew(STextBlock)
                    .ColorAndOpacity(FSlateColor(FLinearColor(FColor(137, 195, 245))))
                    .Text(Ability.Value).ColorAndOpacity(FLinearColor(FColor(132, 192, 247)))
                ]
            ];
        }

        return SNew(SScrollBox)
            .Orientation(Orient_Horizontal)
            .ConsumeMouseWheel(EConsumeMouseWheel::Never)
            + SScrollBox::Slot()
              .FillContentSize(1.0f)
              .MinSize(MinimumCellWidth * Abilities.Num())
            [
                Grid
            ];
    }

    TSharedRef<SWidget> MakeChallengeRow(const FText& Challenge, const FText& Proficiency)
    {
        if (Proficiency.IsEmpty()) { return MakeStatBlockText(Challenge); }
        if (Challenge.IsEmpty()) { return MakeStatBlockText(Proficiency); }

        return SNew(SHorizontalBox)
            + SHorizontalBox::Slot().FillWidth(1.25f).VAlign(VAlign_Top)
            [
                MakeStatBlockText(Challenge)
            ]
            + SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Top).Padding(6, 0, 0, 0)
            [
                MakeStatBlockText(Proficiency, ETextJustify::Right)
            ];
    }

    struct FInfoReferences
    {
        const Dnd5eBrowserText::FReferenceLink* Resolve;
        const TArray<TSharedRef<ITextDecorator>>& Decorators;
    };

    TSharedRef<SWidget> MakeInfoQuote(const FDnd5eQuoteContent& Quote, const FInfoReferences& References)
    {
        TSharedRef<SVerticalBox> Content = SNew(SVerticalBox);
        if (!Quote.Blocks.IsEmpty())
        {
            FString Body = Dnd5eBrowserText::FormatRichDescription(Quote.Blocks, Quote.bItalicize, References.Resolve).ToString();
            if (Quote.bShowQuotationMarks)
            {
                Body = FString(TEXT("\u201C")) + Body + TEXT("\u201D");
            }

            Content->AddSlot().AutoHeight()
            [
                MakeStatBlockText(FText::FromString(MoveTemp(Body)), ETextJustify::Left, References.Decorators)
            ];
        }

        if (!Quote.Attribution.IsEmpty())
        {
            const FString Attribution = FString(TEXT("\u2014 ")) +
                Dnd5eBrowserText::FormatRichDescription(Quote.Attribution, false, References.Resolve).ToString();
            Content->AddSlot().AutoHeight().HAlign(HAlign_Right).Padding(0, 5, 0, 0)
            [
                MakeStatBlockText(FText::FromString(Attribution), ETextJustify::Left, References.Decorators)
            ];
        }

        if (!Quote.Source.IsEmpty())
        {
            Content->AddSlot().AutoHeight().HAlign(HAlign_Right).Padding(0, 2, 0, 0)
            [
                MakeStatBlockText(Dnd5eBrowserText::FormatRichInlines(Quote.Source, false, References.Resolve), ETextJustify::Left, References.Decorators)
            ];
        }

        return SNew(SBorder)
            .BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
            .BorderBackgroundColor(FSlateColor(FLinearColor(FColor(37, 44, 54))))
            .Padding(10)
            [
                Content
            ];
    }

    constexpr int32 MaxInfoTableColumns = 12;
    constexpr int32 MaxInfoTableHeaderRows = 8;
    constexpr int32 MaxInfoTableBodyRows = 64;

    ETextJustify::Type GetInfoTableJustification(EDnd5eContentAlignment Alignment)
    {
        if (Alignment == EDnd5eContentAlignment::Center) { return ETextJustify::Center; }
        if (Alignment == EDnd5eContentAlignment::Right) { return ETextJustify::Right; }
        return ETextJustify::Left;
    }

    int32 CountInfoTableColumns(const TArray<FDnd5eTableRowContent>& Rows, int32 MaxRows, bool& bShortened)
    {
        bShortened |= Rows.Num() > MaxRows;
        int32 Count = 0;
        for (int32 Index = 0; Index < FMath::Min(Rows.Num(), MaxRows); ++Index)
        {
            int32 Width = 0;
            for (const FDnd5eTableCellContent& Cell : Rows[Index].Cells)
            {
                const int32 Span = FMath::Max(1, Cell.ColumnSpan);
                const int32 Space = MaxInfoTableColumns - Width;
                if (Span > Space)
                {
                    bShortened = true;
                    Width = MaxInfoTableColumns;
                    break;
                }
                Width += Span;
            }
            Count = FMath::Max(Count, Width);
        }
        return Count;
    }

    FText FormatInfoTableCell(const FDnd5eTableCellContent& Cell, const FInfoReferences& References)
    {
        if (!Cell.Blocks.IsEmpty()) { return Dnd5eBrowserText::FormatRichDescription(Cell.Blocks, false, References.Resolve); }
        if (Cell.bHasRollRange)
        {
            return FText::FromString(Dnd5eBrowserText::EscapeRichText(Dnd5eBrowserText::FormatTableRoll(Cell.RollRange)));
        }
        return FText::GetEmpty();
    }

    void AddInfoTableRows(SGridPanel& Grid, const FDnd5eTableContent& Table,
        const TArray<FDnd5eTableRowContent>& Rows, const TArray<float>& Widths,
        bool bHeader, int32& GridRow, int32& RemainingCells, bool& bShortened, const FInfoReferences& References)
    {
        const int32 RowLimit = bHeader ? MaxInfoTableHeaderRows : MaxInfoTableBodyRows;
        for (int32 RowIndex = 0; RowIndex < FMath::Min(Rows.Num(), RowLimit); ++RowIndex, ++GridRow)
        {
            int32 Column = 0;
            const bool bStripe = !bHeader && Table.bStripedRows && RowIndex % 2 == 1;
            const FColor Fill = bHeader ? FColor(52, 61, 73) : bStripe ? FColor(38, 43, 49) : FColor(30, 34, 39);
            for (const FDnd5eTableCellContent& Cell : Rows[RowIndex].Cells)
            {
                if (RemainingCells <= 0)
                {
                    bShortened = true;
                    return;
                }
                if (Column >= Widths.Num()) { break; }

                const int32 Span = FMath::Clamp(Cell.ColumnSpan, 1, Widths.Num() - Column);
                // The sizing row sets the widths. Spanning cells should fill their allotted space
                // without asking Slate to distribute their desired width evenly across the span.
                const float DesiredCellWidth = Span == 1 ? Widths[Column] - 1.0f : 0.0f;

                EDnd5eContentAlignment Alignment = Cell.Alignment;
                if (Alignment == EDnd5eContentAlignment::Unspecified && Table.Columns.IsValidIndex(Column))
                {
                    Alignment = Table.Columns[Column].Alignment;
                }

                Grid.AddSlot(Column, GridRow)
                    .ColumnSpan(Span)
                    .Padding(FMargin(0, 0, 1, 1))
                    [
                        SNew(SBox)
                        .WidthOverride(DesiredCellWidth)
                        [
                            SNew(SBorder)
                            .BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
                            .BorderBackgroundColor(FSlateColor(FLinearColor(Fill)))
                            .Padding(FMargin(6, 4))
                            [
                                MakeStatBlockText(FormatInfoTableCell(Cell, References), GetInfoTableJustification(Alignment), References.Decorators)
                            ]
                        ]
                    ];
                --RemainingCells;
                Column += Span;
            }
        }
    }

    TSharedRef<SWidget> MakeInfoTable(const FDnd5eTableContent& Table, int32& RemainingCells, const FInfoReferences& References)
    {
        TSharedRef<SVerticalBox> Layout = SNew(SVerticalBox);
        const auto AddText = [&Layout, &References](const FText& Text, FMargin Padding)
        {
            if (Text.IsEmpty()) { return; }
            Layout->AddSlot().AutoHeight().Padding(Padding)
            [
                MakeStatBlockText(Text, ETextJustify::Left, References.Decorators)
            ];
        };

        AddText(Dnd5eBrowserText::FormatRichInlines(Table.Caption, true, References.Resolve), FMargin(0, 0, 0, 4));
        if (!Table.Intro.IsEmpty()) { AddText(Dnd5eBrowserText::FormatRichDescription(Table.Intro, false, References.Resolve), FMargin(0, 0, 0, 4)); }

        bool bShortened = Table.Columns.Num() > MaxInfoTableColumns;
        const int32 HeaderColumns = CountInfoTableColumns(Table.HeaderRows, MaxInfoTableHeaderRows, bShortened);
        const int32 BodyColumns = CountInfoTableColumns(Table.Rows, MaxInfoTableBodyRows, bShortened);
        const int32 Count = FMath::Max(FMath::Min(Table.Columns.Num(), MaxInfoTableColumns), FMath::Max(HeaderColumns, BodyColumns));
        if (Count > 0 && (!Table.HeaderRows.IsEmpty() || !Table.Rows.IsEmpty()))
        {
            TSharedRef<SGridPanel> Grid = SNew(SGridPanel);
            TArray<float> Widths;
            Widths.Reserve(Count);

            const auto GetAuthoredWeight = [&Table](int32 Column)
            {
                if (!Table.Columns.IsValidIndex(Column)) { return 0.0; }
                const auto& Definition = Table.Columns[Column];
                return Definition.bHasWidthWeight && FMath::IsFinite(Definition.WidthWeight) &&
                    Definition.WidthWeight > 0.0f ? static_cast<double>(Definition.WidthWeight) : 0.0;
            };

            double TotalWeight = 0.0;
            int32 WeightedColumns = 0;
            for (int32 Column = 0; Column < Count; ++Column)
            {
                const double Weight = GetAuthoredWeight(Column);
                if (Weight <= 0.0) { continue; }
                TotalWeight += Weight;
                ++WeightedColumns;
            }
            const double AverageWeight = WeightedColumns > 0 ? TotalWeight / WeightedColumns : 1.0;

            for (int32 Column = 0; Column < Count; ++Column)
            {
                const double AuthoredWeight = GetAuthoredWeight(Column);
                const double RelativeWeight = AuthoredWeight > 0.0
                    ? FMath::Clamp(AuthoredWeight / AverageWeight, 0.55, 2.2) : 1.0;
                const float Width = 132.0f * static_cast<float>(RelativeWeight);
                Widths.Add(Width);
                Grid->AddSlot(Column, 0)
                [
                    SNew(SBox).WidthOverride(Width).HeightOverride(0)
                ];
            }

            int32 GridRow = 1;
            AddInfoTableRows(*Grid, Table, Table.HeaderRows, Widths, true, GridRow, RemainingCells, bShortened, References);
            AddInfoTableRows(*Grid, Table, Table.Rows, Widths, false, GridRow, RemainingCells, bShortened, References);
            if (Grid->GetChildren()->Num() > Count)
            {
                Layout->AddSlot().AutoHeight()
                [
                    SNew(SBox).MaxDesiredHeight(320)
                    [
                        SNew(SScrollBox)
                        .ConsumeMouseWheel(EConsumeMouseWheel::WhenScrollingPossible)
                        + SScrollBox::Slot()
                        [
                            SNew(SScrollBox)
                            .Orientation(Orient_Horizontal)
                            .ConsumeMouseWheel(EConsumeMouseWheel::Never)
                            + SScrollBox::Slot()
                            [
                                Grid
                            ]
                        ]
                    ]
                ];
            }
        }

        if (bShortened)
        {
            Layout->AddSlot().AutoHeight().Padding(0, 4, 0, 0)
            [
                SNew(STextBlock).AutoWrapText(true)
                .Text(LOCTEXT("InfoTableShortened", "Table preview shortened."))
            ];
        }
        if (!Table.Footnotes.IsEmpty())
        {
            AddText(Dnd5eBrowserText::FormatRichDescription(Table.Footnotes, false, References.Resolve), FMargin(0, 4, 0, 0));
        }
        if (!Table.Outro.IsEmpty())
        {
            AddText(Dnd5eBrowserText::FormatRichDescription(Table.Outro, false, References.Resolve), FMargin(0, 4, 0, 0));
        }

        return Layout;
    }

    void AppendInfoBlocks(SVerticalBox& Body, const TArray<FDnd5eContentBlock>& Entries,
        int32 Depth, int32& RemainingSlots, int32& RemainingTableCells, bool& bShortened, const FInfoReferences& References)
    {
        if (Depth >= 16)
        {
            bShortened |= !Entries.IsEmpty();
            return;
        }

        const auto AddInfoText = [&Body, &RemainingSlots, &References](const FText& Text, const FMargin& Padding)
        {
            if (Text.IsEmpty()) { return; }
            Body.AddSlot().AutoHeight().Padding(Padding)
            [
                MakeStatBlockText(Text, ETextJustify::Left, References.Decorators)
            ];
            --RemainingSlots;
        };

        for (const FDnd5eContentBlock& Block : Entries)
        {
            if (RemainingSlots <= 0)
            {
                bShortened = true;
                return;
            }

            FDnd5eQuoteContent Quote;
            FDnd5eTableContent Table;
            FDnd5eSectionContent Section;
            FDnd5eInsetContent Inset;
            if (UDnd5eContentLibrary::TryGetQuote(Block, Quote))
            {
                if (Quote.Blocks.IsEmpty() && Quote.Attribution.IsEmpty() && Quote.Source.IsEmpty()) { continue; }

                Body.AddSlot().AutoHeight().Padding(10, 4, 4, 8)
                [
                    MakeInfoQuote(Quote, References)
                ];
                --RemainingSlots;
            }
            else if (UDnd5eContentLibrary::TryGetTable(Block, Table))
            {
                Body.AddSlot().AutoHeight().Padding(0, 4, 0, 8)
                [
                    MakeInfoTable(Table, RemainingTableCells, References)
                ];
                --RemainingSlots;
            }
            else if (UDnd5eContentLibrary::TryGetSection(Block, Section))
            {
                AddInfoText(Dnd5eBrowserText::FormatRichInlines(Section.Heading, true, References.Resolve), FMargin(0, 4, 0, 3));
                AppendInfoBlocks(Body, Section.Blocks, Depth + 1, RemainingSlots, RemainingTableCells, bShortened, References);
            }
            else if (UDnd5eContentLibrary::TryGetInset(Block, Inset))
            {
                AddInfoText(Dnd5eBrowserText::FormatRichInlines(Inset.Heading, true, References.Resolve), FMargin(0, 4, 0, 3));
                AppendInfoBlocks(Body, Inset.Blocks, Depth + 1, RemainingSlots, RemainingTableCells, bShortened, References);
            }
            else
            {
                AddInfoText(Dnd5eBrowserText::FormatRichBlock(Block, References.Resolve), FMargin(0, 0, 0, 5));
            }
        }
    }
}

TSharedRef<SWidget> SDnd5eBestiaryBrowser::MakeCreatureHeading()
{
    return SNew(SHorizontalBox)
        + SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)
        [
            SNew(STextBlock)
            .Font(FCoreStyle::GetDefaultFontStyle(TEXT("Bold"), 18))
            .ColorAndOpacity(FSlateColor(FLinearColor(FColor(231, 181, 83))))
            .Text_Lambda([this]() { return CardTitle; })
            .AutoWrapText(true)
        ]
        + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(8, 0, 0, 0)
        [
            SNew(STextBlock)
            .Font(FCoreStyle::GetDefaultFontStyle(TEXT("Bold"), 11))
            .Text_Lambda([this]() { return CardSource; })
            .ColorAndOpacity_Lambda([this]() { return CardSourceColor; })
        ];
}

void SDnd5eBestiaryBrowser::Construct(const FArguments& InArgs)
{
    ChildSlot
    [
        SNew(SSplitter)
        + SSplitter::Slot().Value(0.35f)
        [
            SNew(SVerticalBox)
            + SVerticalBox::Slot().AutoHeight().Padding(6)
            [
                SNew(STextBlock).Text(this, &SDnd5eBestiaryBrowser::GetSummary)
            ]
            + SVerticalBox::Slot().AutoHeight().Padding(6, 0, 6, 6)
            [
                SAssignNew(SearchBox, SSearchBox)
                .HintText(LOCTEXT("Search", "Search creatures (e.g. goblin source:MM)"))
                .ToolTipText(LOCTEXT("SearchHelp", "Use source: followed by an exact publication ID. Separate search terms with spaces."))
                .OnTextChanged(this, &SDnd5eBestiaryBrowser::HandleSearchChanged)
                .OnTextCommitted(this, &SDnd5eBestiaryBrowser::HandleSearchCommitted)
            ]
            + SVerticalBox::Slot().FillHeight(1).Padding(6, 0, 6, 6)
            [
                SAssignNew(ListView, SListView<FRowPtr>)
                .ListItemsSource(&VisibleRows)
                .SelectionMode(ESelectionMode::Single)
                .OnGenerateRow(this, &SDnd5eBestiaryBrowser::GenerateRow)
                .OnSelectionChanged(this, &SDnd5eBestiaryBrowser::HandleSelectionChanged)
            ]
        ]
        + SSplitter::Slot().Value(0.65f)
        [
            SNew(SVerticalBox)
            + SVerticalBox::Slot().AutoHeight().Padding(12, 8, 12, 6)
            [
                SNew(SHorizontalBox)
                + SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 4, 0)
                [
                    SNew(SButton)
                    .Text(LOCTEXT("StatBlock", "Stat Block"))
                    .OnClicked(this, &SDnd5eBestiaryBrowser::ShowDetailsPage, 0)
                ]
                + SHorizontalBox::Slot().AutoWidth()
                [
                    SNew(SButton)
                    .Text(LOCTEXT("Info", "Info"))
                    .OnClicked(this, &SDnd5eBestiaryBrowser::ShowDetailsPage, 1)
                ]
                + SHorizontalBox::Slot().AutoWidth().Padding(4, 0, 0, 0)
                [
                    SNew(SButton)
                    .Text(LOCTEXT("Images", "Images"))
                    .OnClicked(this, &SDnd5eBestiaryBrowser::ShowDetailsPage, 2)
                ]
            ]
            + SVerticalBox::Slot().AutoHeight()
            [
                SNew(SSeparator)
            ]
            + SVerticalBox::Slot().AutoHeight().Padding(12, 8)
            [
                SAssignNew(OtherPageHeading, SBox)
                .Visibility(EVisibility::Collapsed)
                [
                    MakeCreatureHeading()
                ]
            ]
            + SVerticalBox::Slot().FillHeight(1)
            [
                SAssignNew(DetailsPages, SWidgetSwitcher)
                .WidgetIndex(0)
                + SWidgetSwitcher::Slot()
                [
                    SAssignNew(StatBlockScroll, SScrollBox)
                    + SScrollBox::Slot().Padding(12, 8, 12, 4)
                    [
                        SNew(SHorizontalBox)
                        + SHorizontalBox::Slot().FillWidth(1)
                        [
                            SNew(SVerticalBox)
                            + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 4)
                            [
                                MakeCreatureHeading()
                            ]
                            + SVerticalBox::Slot().AutoHeight()
                            [
                                SAssignNew(StatBlockIntro, SVerticalBox)
                            ]
                        ]
                        + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Top)
                        [
                            SAssignNew(TokenBox, SBox)
                            .Visibility(EVisibility::SelfHitTestInvisible)
                        ]
                    ]
                    + SScrollBox::Slot().Padding(12, 0, 12, 12)
                    [
                        SAssignNew(StatBlockBody, SVerticalBox)
                    ]
                ]
                + SWidgetSwitcher::Slot()
                [
                    SAssignNew(InfoScroll, SScrollBox)
                    + SScrollBox::Slot().Padding(12)
                    [
                        SAssignNew(InfoBody, SVerticalBox)
                    ]
                ]
                + SWidgetSwitcher::Slot()
                [
                    SAssignNew(ImageScroll, SScrollBox)
                    + SScrollBox::Slot().Padding(12)
                    [
                        SAssignNew(ImageBody, SVerticalBox)
                    ]
                ]
            ]
        ]
    ];

    Session = GEditor ? GEditor->GetEditorSubsystem<UDnd5eEditorBestiaryDatasetSubsystem>() : nullptr;
    if (auto* DatasetSession = Session.Get())
    {
        CatalogChangedHandle = DatasetSession->OnCatalogChanged().AddSP(this, &SDnd5eBestiaryBrowser::RefreshCatalog);
    }
    SpellSession = GEditor ? GEditor->GetEditorSubsystem<UDnd5eEditorDatasetSubsystem>() : nullptr;
    if (auto* SpellDataset = SpellSession.Get())
    {
        SpellCatalogChangedHandle = SpellDataset->OnCatalogChanged().AddSP(this, &SDnd5eBestiaryBrowser::RefreshReferenceLinks);
    }
    ItemSession = GEditor ? GEditor->GetEditorSubsystem<UDnd5eEditorItemDatasetSubsystem>() : nullptr;
    if (auto* Items = ItemSession.Get())
    {
        ItemCatalogChangedHandle = Items->OnCatalogChanged().AddSP(this, &SDnd5eBestiaryBrowser::RefreshReferenceLinks);
    }
    RuleSession = GEditor ? GEditor->GetEditorSubsystem<UDnd5eEditorVariantRuleDatasetSubsystem>() : nullptr;
    if (auto* Rules = RuleSession.Get())
    {
        RuleCatalogChangedHandle = Rules->OnCatalogChanged().AddSP(this, &SDnd5eBestiaryBrowser::RefreshReferenceLinks);
    }
    RefreshCatalog();
}

SDnd5eBestiaryBrowser::~SDnd5eBestiaryBrowser()
{
    if (auto* DatasetSession = Session.Get())
    {
        DatasetSession->OnCatalogChanged().Remove(CatalogChangedHandle);
    }
    if (auto* SpellDataset = SpellSession.Get())
    {
        SpellDataset->OnCatalogChanged().Remove(SpellCatalogChangedHandle);
    }
    if (auto* Items = ItemSession.Get()) { Items->OnCatalogChanged().Remove(ItemCatalogChangedHandle); }
    if (auto* Rules = RuleSession.Get()) { Rules->OnCatalogChanged().Remove(RuleCatalogChangedHandle); }
    if (const auto Window = ReferencePreviewWindow.Pin())
    {
        Window->SetContent(SNullWidget::NullWidget);
        if (FSlateApplication::IsInitialized()) { Window->RequestDestroyWindow(); }
    }
}

Dnd5eBestiaryReferences::FCatalogs SDnd5eBestiaryBrowser::GetReferenceCatalogs() const
{
    return {
        SpellSession.IsValid() ? SpellSession->GetCatalog() : nullptr,
        ItemSession.IsValid() ? ItemSession->GetItemCatalog() : nullptr,
        Session.IsValid() ? Session->GetCatalog() : nullptr,
        RuleSession.IsValid() ? RuleSession->GetCatalog() : nullptr,
        ItemSession.IsValid() ? ItemSession->GetDefinitionCatalog() : nullptr
    };
}

void SDnd5eBestiaryBrowser::RefreshReferenceLinks()
{
    const auto* Bestiary = Session.IsValid() ? Session->GetCatalog() : nullptr;
    const auto Selected = ListView->GetSelectedItems();
    FDnd5eCreature Creature;
    if (!Bestiary || Selected.IsEmpty() || !Selected[0] || !Bestiary->TryGetCreature(Selected[0]->Id, Creature)) { return; }

    const float StatOffset = StatBlockScroll->GetScrollOffset();
    const float InfoOffset = InfoScroll->GetScrollOffset();
    RebuildStatBlock(Dnd5eBestiaryStatBlockText::Build(Creature, GetReferenceCatalogs()), Creature.Relationships);
    RebuildInfo(Creature);
    StatBlockScroll->SetScrollOffset(StatOffset);
    InfoScroll->SetScrollOffset(InfoOffset);
}

TArray<TSharedRef<ITextDecorator>> SDnd5eBestiaryBrowser::MakeReferenceDecorators(TSharedRef<const TArray<FDnd5eRecordId>> Links)
{
    const auto Click = FSlateHyperlinkRun::FOnClick::CreateSPLambda(this, [this, Links](const FSlateHyperlinkRun::FMetadata& Metadata)
    {
        if (const auto* Id = GetReferenceTarget(Metadata, *Links)) { OpenReferencePreview(*Id); }
    });
    const auto Hover = FSlateHyperlinkRun::FOnGenerateTooltip::CreateSPLambda(this,
        [this, Links](const FSlateHyperlinkRun::FMetadata& Metadata) -> TSharedRef<IToolTip>
        {
            const auto* Id = GetReferenceTarget(Metadata, *Links);
            if (!Id) { return SNew(SToolTip).Text(LOCTEXT("ReferenceUnavailable", "Reference unavailable")); }
            return MakeReferenceToolTip(*Id);
        });
    return { FHyperlinkDecorator::Create(TEXT("dnd5e-reference"), Click, {}, Hover) };
}

TSharedRef<IToolTip> SDnd5eBestiaryBrowser::MakeReferenceToolTip(FDnd5eRecordId Id)
{
    return SNew(SBestiaryReferenceToolTip, SBestiaryReferenceToolTip::FReadPreview::CreateSPLambda(this,
        [this, Id = MoveTemp(Id)](Dnd5eBestiaryReferences::FPreview& Preview)
        {
            return Dnd5eBestiaryReferences::ReadPreview(GetReferenceCatalogs(), Id, Preview);
        }));
}

bool SDnd5eBestiaryBrowser::OpenReferencePreview(const FDnd5eRecordId& Id)
{
    Dnd5eBestiaryReferences::FPreview Details;
    if (!FSlateApplication::IsInitialized() || !Dnd5eBestiaryReferences::ReadPreview(GetReferenceCatalogs(), Id, Details)) { return false; }
    const auto Content = SNew(SScrollBox) + SScrollBox::Slot()[MakeReferenceCard(Details, false)];
    if (auto Window = ReferencePreviewWindow.Pin())
    {
        Window->SetTitle(Details.Title);
        Window->SetContent(Content);
        Window->BringToFront();
        return true;
    }

    auto Window = SNew(SWindow).Title(Details.Title).ClientSize(FVector2D(480, 480))
        .SupportsMaximize(false).SupportsMinimize(false)[Content];
    auto& Slate = FSlateApplication::Get();
    if (auto Parent = Slate.FindWidgetWindow(SharedThis(this))) { Slate.AddWindowAsNativeChild(Window, Parent.ToSharedRef()); }
    else { Slate.AddWindow(Window); }
    ReferencePreviewWindow = Window;
    return true;
}

void SDnd5eBestiaryBrowser::RefreshCatalog()
{
    AllRows.Reset();
    const auto* DatasetSession = Session.Get();
    const auto* Catalog = DatasetSession ? DatasetSession->GetCatalog() : nullptr;
    if (Catalog)
    {
        const auto Ids = Catalog->QueryCreatureIds({});
        AllRows.Reserve(Ids.Num());
        for (const FDnd5eRecordId& Id : Ids)
        {
            FDnd5eCreature Creature;
            if (Catalog->TryGetCreature(Id, Creature))
            {
                auto Row = MakeShared<FRow>();
                Row->Id = Id;
                Row->Name = Creature.Header.DisplayName;
                if (!Creature.Header.Provenance.IsEmpty())
                {
                    Row->SourceId = Creature.Header.Provenance[0].SourceId;
                }
                Row->Source = Dnd5eBrowserText::FormatSource(Creature.Header).ToString();
                AllRows.Add(MoveTemp(Row));
            }
        }
    }
    ApplyFilter();
}

void SDnd5eBestiaryBrowser::ApplyFilter()
{
    const TArray<FRowPtr> SelectedRows = ListView->GetSelectedItems();
    const FRowPtr Previous = SelectedRows.IsEmpty() ? FRowPtr() : SelectedRows[0];

    RebuildVisibleRows();
    ListView->RequestListRefresh();

    if (!Previous)
    {
        HandleSelectionChanged(nullptr, ESelectInfo::Direct);
        return;
    }

    const FRowPtr* MatchingRow = VisibleRows.FindByPredicate([&Previous](const FRowPtr& Row)
    {
        return Row->Id == Previous->Id;
    });

    if (!MatchingRow)
    {
        ListView->ClearSelection();
        return;
    }

    const FRowPtr RowToSelect = *MatchingRow;
    if (RowToSelect != Previous)
    {
        ListView->SetSelection(RowToSelect);
        ListView->RequestScrollIntoView(RowToSelect);
    }
}

void SDnd5eBestiaryBrowser::RebuildVisibleRows()
{
    static constexpr TCHAR SourcePrefix[] = TEXT("source:");
    static constexpr int32 SourcePrefixLength = UE_ARRAY_COUNT(SourcePrefix) - 1;

    TArray<FString> Terms;
    Filter.ParseIntoArrayWS(Terms);

    TArray<FString> TextTerms;
    FString RequestedSource;
    for (FString& Term : Terms)
    {
        if (!Term.StartsWith(SourcePrefix, ESearchCase::IgnoreCase))
        {
            TextTerms.Add(MoveTemp(Term));
            continue;
        }

        FString SourceId = Term.Mid(SourcePrefixLength);
        if (SourceId.IsEmpty() || (!RequestedSource.IsEmpty() && !RequestedSource.Equals(SourceId, ESearchCase::IgnoreCase)))
        {
            VisibleRows.Reset();
            return;
        }
        RequestedSource = MoveTemp(SourceId);
    }

    VisibleRows.Reset();
    VisibleRows.Reserve(AllRows.Num());
    for (const FRowPtr& Row : AllRows)
    {
        if (!RequestedSource.IsEmpty() && !Row->SourceId.Equals(RequestedSource, ESearchCase::IgnoreCase)) { continue; }

        const bool bMatchesAll = !TextTerms.ContainsByPredicate([&Row](const FString& Term)
        {
            return !Row->Name.Contains(Term, ESearchCase::IgnoreCase) &&
                !Row->Source.Contains(Term, ESearchCase::IgnoreCase);
        });
        if (bMatchesAll) { VisibleRows.Add(Row); }
    }
}

void SDnd5eBestiaryBrowser::HandleSearchChanged(const FText& Text)
{
    Filter = Text.ToString().TrimStartAndEnd();
    ApplyFilter();
}

void SDnd5eBestiaryBrowser::HandleSearchCommitted(const FText& Text, ETextCommit::Type CommitType)
{
    if (CommitType != ETextCommit::OnEnter) { return; }

    const FString CommittedFilter = Text.ToString().TrimStartAndEnd();
    if (Filter != CommittedFilter)
    {
        HandleSearchChanged(Text);
    }
    if (Filter.IsEmpty() || VisibleRows.Num() != 1) { return; }

    const FRowPtr Row = VisibleRows[0];
    const TArray<FRowPtr> Selection = ListView->GetSelectedItems();
    if (Selection.Num() != 1 || Selection[0] != Row)
    {
        ListView->SetSelection(Row, ESelectInfo::OnKeyPress);
    }
    ListView->RequestScrollIntoView(Row);
}

TSharedRef<ITableRow> SDnd5eBestiaryBrowser::GenerateRow(FRowPtr Row, const TSharedRef<STableViewBase>& OwnerTable)
{
    return SNew(STableRow<FRowPtr>, OwnerTable)
    [
        SNew(STextBlock).Text(FText::Format(LOCTEXT("Row", "{0}  |  {1}"),
            FText::FromString(Row->Name), FText::FromString(Row->Source)))
    ];
}

FText SDnd5eBestiaryBrowser::GetSummary() const
{
    const auto* DatasetSession = Session.Get();
    if (!DatasetSession || !DatasetSession->GetCatalog())
    {
        return LOCTEXT("SummaryNoCatalog", "No Bestiary dataset loaded");
    }
    if (AllRows.IsEmpty())
    {
        return LOCTEXT("SummaryEmptyCatalog", "The loaded dataset contains no creatures");
    }
    if (VisibleRows.IsEmpty())
    {
        return FText::Format(LOCTEXT("SummaryNoMatches", "No matches among {0} {0}|plural(one=creature,other=creatures)"),
            AllRows.Num());
    }
    return FText::Format(LOCTEXT("Summary", "Showing {0} of {1} {1}|plural(one=creature,other=creatures)"),
        VisibleRows.Num(), AllRows.Num());
}

FText SDnd5eBestiaryBrowser::GetEmptySelectionMessage(bool bCatalogLoaded) const
{
    if (!bCatalogLoaded)
    {
        return LOCTEXT("NoCatalog", "Load a Bestiary dataset from the Tools menu.");
    }
    if (AllRows.IsEmpty())
    {
        return LOCTEXT("EmptyCatalog", "This Bestiary dataset contains no creatures. Load another dataset from the Tools menu.");
    }
    if (VisibleRows.IsEmpty())
    {
        return LOCTEXT("NoSearchMatches", "No creatures match this search. Change or clear the search to see more results.");
    }
    return LOCTEXT("SelectCreature", "Select a creature to view its details.");
}

void SDnd5eBestiaryBrowser::HandleSelectionChanged(FRowPtr Row, ESelectInfo::Type SelectInfo)
{
    CardTitle = FText::GetEmpty();
    CardSource = FText::GetEmpty();
    CardSourceColor = FSlateColor::UseForeground();
    SelectedTokens.Reset();
    SelectedTokenIndex = 0;
    TokenBox->SetContent(SNullWidget::NullWidget);

    const auto* DatasetSession = Session.Get();
    const auto* Catalog = DatasetSession ? DatasetSession->GetCatalog() : nullptr;
    FDnd5eCreature Creature;
    if (Catalog && Row && Catalog->TryGetCreature(Row->Id, Creature))
    {
        ShowCreature(Creature);
        return;
    }

    const FText Message = GetEmptySelectionMessage(Catalog != nullptr);
    ShowStatBlockMessage(Message);
    SetInfoText(Message);
    SetImagesMessage(Message);
}

void SDnd5eBestiaryBrowser::ShowCreature(const FDnd5eCreature& Creature)
{
    SetImagesMessage(LOCTEXT("NoArtwork", "No local artwork is available for this creature."));
    SelectedImages = Creature.SupplementaryContent.Images;
    if (DetailsPages->GetActiveWidgetIndex() == 2) { RebuildImages(); }
    CardTitle = FText::FromString(Creature.Header.DisplayName);
    CardSource = Dnd5eBrowserText::FormatSource(Creature.Header);
    CardSourceColor = GetBestiarySourceColor(Creature.Header);
    SelectedTokens.Reset();
    if (Creature.Token.Kind != EDnd5eMediaReferenceKind::Unspecified) { SelectedTokens.Add(Creature.Token); }
    SelectedTokens.Append(Creature.AlternateTokens);
    SelectedTokenIndex = 0;
    RebuildToken(SelectedTokens.IsEmpty() ? Creature.Token : SelectedTokens[0]);
    RebuildStatBlock(Dnd5eBestiaryStatBlockText::Build(Creature, GetReferenceCatalogs()),
        Creature.Relationships);

    RebuildInfo(Creature);
}

void SDnd5eBestiaryBrowser::SetInfoText(const FText& Text)
{
    InfoBody->ClearChildren();
    InfoBody->AddSlot().AutoHeight()
    [
        SNew(STextBlock).Text(Text).AutoWrapText(true)
    ];
    InfoScroll->ScrollToStart();
}

void SDnd5eBestiaryBrowser::RebuildInfo(const FDnd5eCreature& Creature)
{
    InfoBody->ClearChildren();
    InfoScroll->ScrollToStart();

    int32 RemainingSlots = 96;
    int32 RemainingTableCells = 600;
    bool bShortened = false;
    const auto Catalogs = GetReferenceCatalogs();
    const auto Links = MakeShared<TArray<FDnd5eRecordId>>();
    const Dnd5eBrowserText::FReferenceLink Resolve = [&](const FDnd5eReferenceContent& Reference) -> TOptional<int32>
    {
        const auto Id = Dnd5eBestiaryReferences::Resolve(Catalogs, Creature.Header.RecordId.DatasetNamespace, Reference);
        return Id.IsSet() ? TOptional<int32>(Links->AddUnique(Id.GetValue())) : TOptional<int32>{};
    };
    const auto Decorators = MakeReferenceDecorators(Links);
    const FInfoReferences References{ &Resolve, Decorators };
    AppendInfoBlocks(*InfoBody, Creature.SupplementaryContent.Entries, 0, RemainingSlots, RemainingTableCells, bShortened, References);
    if (bShortened)
    {
        InfoBody->AddSlot().AutoHeight()
        [
            SNew(STextBlock).Text(LOCTEXT("InfoShortened", "Preview shortened."))
        ];
    }
    else if (InfoBody->GetChildren()->Num() == 0)
    {
        SetInfoText(LOCTEXT("NoLore", "No lore is available for this creature in the loaded dataset."));
    }
}

FReply SDnd5eBestiaryBrowser::ShowDetailsPage(int32 PageIndex)
{
    if (PageIndex == 2 && !bImagesBuilt && !SelectedImages.IsEmpty()) { RebuildImages(); }
    DetailsPages->SetActiveWidgetIndex(PageIndex);
    TokenBox->SetVisibility(PageIndex == 0 ? EVisibility::SelfHitTestInvisible : EVisibility::Collapsed);
    OtherPageHeading->SetVisibility(PageIndex == 0 ? EVisibility::Collapsed : EVisibility::Visible);
    return FReply::Handled();
}

void SDnd5eBestiaryBrowser::RebuildToken(const FDnd5eMediaReference& Token)
{
    const FString Root = GetDefault<UDnd5eEditorBestiaryDatasetSettings>()->ArtworkRoot.Path;
    auto Artwork = LoadLocalArtwork(Token, Root, 112.0f);
    const int32 StartingIndex = SelectedTokenIndex;
    for (int32 Offset = 1; !Artwork && Offset < SelectedTokens.Num(); ++Offset)
    {
        SelectedTokenIndex = (StartingIndex + Offset) % SelectedTokens.Num();
        Artwork = LoadLocalArtwork(SelectedTokens[SelectedTokenIndex], Root, 112.0f);
    }
    if (!Artwork)
    {
        TokenBox->SetContent(SNullWidget::NullWidget);
        return;
    }

    TokenBox->SetContent(
        SNew(SVerticalBox)
        + SVerticalBox::Slot().AutoHeight().Padding(8, 0, 0, 0)
        [
            SNew(SImage).Image_Lambda([Artwork]() { return &Artwork->Brush; })
        ]
        + SVerticalBox::Slot().AutoHeight()
        [
            SNew(SButton)
            .Visibility(SelectedTokens.Num() > 1 ? EVisibility::Visible : EVisibility::Collapsed)
            .Text(LOCTEXT("NextToken", "Next token"))
            .OnClicked_Lambda([this]()
            {
                SelectedTokenIndex = (SelectedTokenIndex + 1) % SelectedTokens.Num();
                RebuildToken(SelectedTokens[SelectedTokenIndex]);
                return FReply::Handled();
            })
        ]);
}

void SDnd5eBestiaryBrowser::ShowStatBlockMessage(const FText& Message)
{
    StatBlockIntro->ClearChildren();
    StatBlockBody->ClearChildren();
    StatBlockBody->AddSlot().AutoHeight()
    [
        SNew(STextBlock).Text(Message).AutoWrapText(true)
    ];
    StatBlockScroll->ScrollToStart();
}

void SDnd5eBestiaryBrowser::SetImagesMessage(const FText& Message)
{
    SelectedImages.Reset();
    bImagesBuilt = false;
    ImageBody->ClearChildren();
    ImageScroll->ScrollToStart();
    ImageBody->AddSlot().AutoHeight()
    [
        SNew(STextBlock).AutoWrapText(true).Text(Message)
    ];
}

void SDnd5eBestiaryBrowser::RebuildImages()
{
    ImageBody->ClearChildren();
    ImageScroll->ScrollToStart();
    bImagesBuilt = true;

    const FString Root = GetDefault<UDnd5eEditorBestiaryDatasetSettings>()->ArtworkRoot.Path;
    int32 Displayed = 0;
    for (const FDnd5eContentBlock& Block : SelectedImages)
    {
        if (Displayed == 8) { break; }

        FDnd5eImageContent Image;
        if (!UDnd5eContentLibrary::TryGetImage(Block, Image)) { continue; }

        const auto Artwork = LoadLocalArtwork(Image.Resource, Root, 640.0f);
        if (!Artwork) { continue; }

        const bool bLight = Image.Presentation.HasTagExact(Dnd5e::Content::Presentation::ExpectsLightBackground);
        const bool bDark = Image.Presentation.HasTagExact(Dnd5e::Content::Presentation::ExpectsDarkBackground);
        // Conflicting hints use the neutral editor background.
        const FLinearColor Background = bLight != bDark
            ? FLinearColor(bLight ? FColor(240, 240, 240) : FColor(24, 24, 24)) : FLinearColor::Transparent;
        TSharedRef<SVerticalBox> Illustration = SNew(SVerticalBox);
        if (!Image.Title.IsEmpty())
        {
            Illustration->AddSlot().AutoHeight().Padding(0, 0, 0, 4)
            [ MakeStatBlockText(Dnd5eBrowserText::FormatRichInlines(Image.Title, true)) ];
        }
        Illustration->AddSlot().AutoHeight().HAlign(HAlign_Left)
        [
            SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
            .BorderBackgroundColor(Background).Padding(4)
            [
                SNew(SImage).Image_Lambda([Artwork]() { return &Artwork->Brush; })
                .ToolTipText(FText::FromString(Image.AltText))
            ]
        ];
        if (!Image.Credit.IsEmpty())
        {
            Illustration->AddSlot().AutoHeight().Padding(0, 4, 0, 0)
            [ MakeStatBlockText(Dnd5eBrowserText::FormatRichInlines(Image.Credit)) ];
        }
        ImageBody->AddSlot().AutoHeight().Padding(0, 0, 0, 8)[ Illustration ];
        ++Displayed;
    }

    if (Displayed == 0)
    {
        ImageBody->AddSlot().AutoHeight()
        [
            SNew(STextBlock).AutoWrapText(true)
            .Text(LOCTEXT("NoArtwork", "No local artwork is available for this creature."))
        ];
    }
}

void SDnd5eBestiaryBrowser::RebuildStatBlock(const Dnd5eBestiaryStatBlockText::FStatBlock& Card,
    const TArray<FDnd5eRecordRelationship>& Relationships)
{
    StatBlockIntro->ClearChildren();
    StatBlockBody->ClearChildren();
    StatBlockScroll->ScrollToStart();

    const auto Decorators = Card.Links.IsEmpty() ? TArray<TSharedRef<ITextDecorator>>{} :
        MakeReferenceDecorators(MakeShared<TArray<FDnd5eRecordId>>(Card.Links));
    const auto AddRichText = [&Decorators](SVerticalBox& Box, const FText& Markup, const FMargin& Padding)
    {
        if (Markup.IsEmpty()) { return; }
        Box.AddSlot().AutoHeight().Padding(Padding)
        [
            MakeStatBlockText(Markup, ETextJustify::Left, Decorators)
        ];
    };
    const auto AddRule = [](SVerticalBox& Box)
    {
        Box.AddSlot().AutoHeight().Padding(0, 4, 0, 4)
        [
            MakeStatBlockDivider()
        ];
    };

    if (!Card.Classification.IsEmpty())
    {
        StatBlockIntro->AddSlot().AutoHeight().Padding(0, 0, 0, 2)
        [
            SNew(STextBlock)
            .Text(Card.Classification)
            .Font(FCoreStyle::GetDefaultFontStyle(TEXT("Italic"), 10))
            .AutoWrapText(true)
        ];
    }
    if (!Card.VitalsMarkup.IsEmpty())
    {
        AddRule(*StatBlockIntro);
        AddRichText(*StatBlockIntro, Card.VitalsMarkup, FMargin(0));
    }

    if (!Card.Abilities.IsEmpty())
    {
        AddRule(*StatBlockBody);
        StatBlockBody->AddSlot().AutoHeight()
        [
            MakeAbilityScoreRow(Card.Abilities)
        ];
        AddRule(*StatBlockBody);
    }

    AddRichText(*StatBlockBody, Card.FactsMarkup, FMargin(0, 0, 0, 3));
    if (!Card.ChallengeMarkup.IsEmpty() || !Card.ProficiencyMarkup.IsEmpty())
    {
        StatBlockBody->AddSlot().AutoHeight().Padding(0, 0, 0, 4)
        [
            MakeChallengeRow(Card.ChallengeMarkup, Card.ProficiencyMarkup)
        ];
    }

    for (const auto& Section : Card.Sections)
    {
        StatBlockBody->AddSlot().AutoHeight().Padding(0, 4, 0, 0)
        [
            SNew(STextBlock)
            .Font(FCoreStyle::GetDefaultFontStyle(TEXT("Bold"), 11))
            .ColorAndOpacity(FSlateColor(FLinearColor(FColor(231, 181, 83))))
            .Text(Section.Heading)
        ];
        AddRule(*StatBlockBody);
        AddRichText(*StatBlockBody, Section.BodyMarkup, FMargin(0, 0, 0, 4));
    }

    if (!Card.SourceMetadata.IsEmpty())
    {
        StatBlockBody->AddSlot().AutoHeight().Padding(0, 4)
        [
            SNew(SExpandableArea).InitiallyCollapsed(true)
            .HeaderContent()
            [
                SNew(STextBlock).Text(LOCTEXT("SourceMetadata", "Source record"))
            ]
            .BodyContent()
            [
                SNew(STextBlock).Text(Card.SourceMetadata).AutoWrapText(true)
            ]
        ];
    }

    AddReprintLinks(Relationships);

    if (!Card.EnvironmentMarkup.IsEmpty() || !Card.ReferencesMarkup.IsEmpty())
    {
        AddRule(*StatBlockBody);
        AddRichText(*StatBlockBody, Card.EnvironmentMarkup, FMargin(0, 0, 0, 4));
        AddRichText(*StatBlockBody, Card.ReferencesMarkup, FMargin(0));
    }

    if (StatBlockIntro->GetChildren()->Num() == 0 && StatBlockBody->GetChildren()->Num() == 0)
    {
        ShowStatBlockMessage(LOCTEXT("NoStats", "No stat block values supplied."));
    }
}

void SDnd5eBestiaryBrowser::AddReprintLinks(const TArray<FDnd5eRecordRelationship>& Relationships)
{
    const auto* DatasetSession = Session.Get();
    const auto* Catalog = DatasetSession ? DatasetSession->GetCatalog() : nullptr;
    bool bAddedHeading = false;

    for (const FDnd5eRecordRelationship& Relationship : Relationships)
    {
        if (Relationship.Kind != Dnd5e::Record::Relationship::ReprintedAs) { continue; }

        if (!bAddedHeading)
        {
            StatBlockBody->AddSlot().AutoHeight().Padding(0, 4)
            [
                MakeStatBlockDivider()
            ];
            StatBlockBody->AddSlot().AutoHeight().Padding(0, 0, 0, 4)
            [
                SNew(STextBlock)
                .Font(FAppStyle::GetFontStyle("DetailsView.CategoryFontStyle"))
                .Text(LOCTEXT("ReprintedAs", "Reprinted as"))
            ];
            bAddedHeading = true;
        }

        FDnd5eCreature Target;
        if (Catalog && Catalog->ResolveCreatureRelationship(Relationship, Target) == EDnd5eReferenceResolveStatus::Resolved)
        {
            const FText Label = FText::Format(LOCTEXT("ReprintTarget", "{0} ({1})"),
                FText::FromString(Target.Header.DisplayName), Dnd5eBrowserText::FormatSource(Target.Header));
            StatBlockBody->AddSlot().AutoHeight().HAlign(HAlign_Left).Padding(0, 0, 0, 4)
            [
                SNew(SHyperlink)
                .Style(&GetStatBlockTextStyles().GetWidgetStyle<FHyperlinkStyle>(TEXT("Hyperlink")))
                .ToolTip(MakeReferenceToolTip(Target.Header.RecordId))
                .Text(Label)
                .OnNavigate(this, &SDnd5eBestiaryBrowser::NavigateToCreature, Target.Header.RecordId)
            ];
        }
        else
        {
            const FText Label = FText::Format(
                Relationship.bHasTargetRecord ? LOCTEXT("UnavailableReprint", "{0} (not loaded)") :
                    LOCTEXT("UnresolvedReprint", "{0} (unresolved reference)"),
                FText::FromString(Relationship.SourceReference));
            StatBlockBody->AddSlot().AutoHeight().Padding(0, 0, 0, 4)
            [
                SNew(STextBlock).Text(Label).AutoWrapText(true)
            ];
        }
    }
}

void SDnd5eBestiaryBrowser::NavigateToCreature(FDnd5eRecordId Id)
{
    const auto* DatasetSession = Session.Get();
    const auto* Catalog = DatasetSession ? DatasetSession->GetCatalog() : nullptr;
    FDnd5eCreature Target;
    if (!Catalog || !Catalog->TryGetCreature(Id, Target)) { return; }

    const auto FindVisibleRow = [this, &Id]()
    {
        return VisibleRows.FindByPredicate([&Id](const FRowPtr& Row) { return Row->Id == Id; });
    };

    const FRowPtr* Found = FindVisibleRow();
    if (!Found && !Filter.IsEmpty())
    {
        SearchBox->SetText(FText::GetEmpty());
        Found = FindVisibleRow();
    }
    if (!Found) { return; }

    const FRowPtr Row = *Found;
    ListView->SetSelection(Row);
    ListView->RequestScrollIntoView(Row);
}

#undef LOCTEXT_NAMESPACE