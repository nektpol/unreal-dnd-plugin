#include "Browser/Dnd5eBrowserTable.h"
#include "Browser/Dnd5eBrowserContent.h"
#include "Browser/Dnd5eBrowserStyles.h"
#include "Styling/AppStyle.h"
#include "Widgets/Text/SRichTextBlock.h"
#include "Dnd5eTags.h"
#include "Content/Dnd5eTablePresentation.h"
#include "Browser/Dnd5eBrowserText.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SGridPanel.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

namespace Dnd5eBrowserTable
{
 const FLinearColor Gold(0.82f,0.52f,0.16f);
 void Text(SVerticalBox& Box,const FText& Value)
 { if (!Value.IsEmpty()) { Box.AddSlot().AutoHeight().Padding(0,0,0,8)[SNew(STextBlock).Text(Value).AutoWrapText(true)]; } }
 FString Tooltip(const TArray<FDnd5eInlineContent>& Inlines,int32 Depth=0)
 {
  if (Depth>16) { return {}; } FString Out;
  for (const auto& I:Inlines)
  {
   if (const auto* T=I.Payload.GetPtr<FDnd5eTooltipContent>()) { if (!Out.IsEmpty()) { Out+=TEXT("\n"); } Out+=T->Tooltip; }
   else if (const auto* F=I.Payload.GetPtr<FDnd5eFormattedContent>()) { Out+=Tooltip(F->Inlines,Depth+1); }
  } return Out;
 }
 TSharedRef<SWidget> TableWidget(const FDnd5eTableContent& Table, const Dnd5eBrowserContent::FLinks* Links)
 {
  auto Grid=SNew(SGridPanel).Tag(TEXT("Dnd5eContentTable"));int32 RowIndex=0,Remaining=4096,ColumnCount=Table.Columns.Num();
  const auto Measure=[&ColumnCount](const TArray<FDnd5eTableRowContent>& Rows)
  {
   for (const auto& Row:Rows) { int32 Width=0;for (const auto& C:Row.Cells) { Width+=FMath::Max(1,C.ColumnSpan); } ColumnCount=FMath::Max(ColumnCount,Width); }
  };
  Measure(Table.HeaderRows);Measure(Table.Rows);ColumnCount=FMath::Clamp(ColumnCount,0,64);
  const auto AddRow=[&](const FDnd5eTableRowContent& Row,bool bHeader)
  {
   if (RowIndex>=256||Remaining<=0) { return; } int32 Column=0;
   for (const auto& Cell:Row.Cells)
   {
    if (Column>=64||Remaining--<=0) { break; } const int32 Span=FMath::Clamp(Cell.ColumnSpan,1,64-Column);
    FString Full=Cell.Blocks.IsEmpty()?FString():Dnd5eBrowserText::FormatDescription(Cell.Blocks).ToString(),Tip;
    if (Full.IsEmpty()&&Cell.bHasRollRange) { Full=Dnd5eBrowserText::FormatTableRoll(Cell.RollRange); }
    for (const auto& B:Cell.Blocks) { if (const auto* P=B.Payload.GetPtr<FDnd5eParagraphContent>()) { Tip+=Tooltip(P->Inlines); } }
    if (Full.Len()>512) { Tip+=TEXT("\n")+Full; }
    const auto Align=Cell.Alignment!=EDnd5eContentAlignment::Unspecified?Cell.Alignment:Table.Columns.IsValidIndex(Column)?Table.Columns[Column].Alignment:EDnd5eContentAlignment::Left;
    const auto* Style=Table.Columns.IsValidIndex(Column)?&Table.Columns[Column]:nullptr;
    const bool bBold=bHeader||(Style&&Style->Presentation.HasTagExact(Dnd5e::Content::Formatting::Bold));
    const bool bWrap=!Style||!Style->Presentation.HasTagExact(Dnd5e::Content::Presentation::NoWrap);
    const bool bInset=Column==0&&Row.Presentation.HasTagExact(Dnd5e::Content::Presentation::IndentFirstCell);
    const FMargin Inset(bInset?22.f:8.f,5.f,8.f,5.f);
    const auto Justification = Align == EDnd5eContentAlignment::Center ? ETextJustify::Center :
     Align == EDnd5eContentAlignment::Right ? ETextJustify::Right : ETextJustify::Left;
    const auto Background = bHeader ? FLinearColor(0.12f, 0.10f, 0.06f) :
     RowIndex % 2 ? FLinearColor(0.045f, 0.045f, 0.045f) : FLinearColor(0.075f, 0.075f, 0.075f);
    TSharedPtr<SWidget> CellText;
    if (Links && !Cell.Blocks.IsEmpty() && Full.Len() <= 512)
    {
     const auto& Styles = Dnd5eBrowserStyles::GetContentTextStyles();
     CellText = SNew(SRichTextBlock).Text(Dnd5eBrowserText::FormatRichDescription(Cell.Blocks, false, &Links->Resolve))
      .TextStyle(bBold ? &Styles.GetWidgetStyle<FTextBlockStyle>(TEXT("ContentBold")) : &FAppStyle::Get().GetWidgetStyle<FTextBlockStyle>(TEXT("NormalText")))
      .DecoratorStyleSet(&Styles).Decorators(Links->Decorators).Justification(Justification)
      .ToolTipText(FText::FromString(Tip)).AutoWrapText(bWrap);
    }
    else
    {
     CellText = SNew(STextBlock).Text(FText::FromString(Full.Len() > 512 ? Full.Left(509) + TEXT("...") : Full))
      .ToolTipText(FText::FromString(Tip)).Font(FCoreStyle::GetDefaultFontStyle(bBold ? TEXT("Bold") : TEXT("Regular"), 10))
      .ColorAndOpacity(bHeader ? FSlateColor(Gold) : FSlateColor::UseForeground()).Justification(Justification).AutoWrapText(bWrap);
    }
    Grid->AddSlot(Column, RowIndex).ColumnSpan(Span).Padding(1)
    [
     SNew(SBox).MinDesiredWidth(72.f * Span)[SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush(TEXT("WhiteBrush")))
      .BorderBackgroundColor(Background).Padding(Inset)[CellText.ToSharedRef()]]
    ];
    Column+=Span;
    }
    while (Column<ColumnCount&&Remaining-->0)
    {
     Grid->AddSlot(Column++,RowIndex).Padding(1)
     [SNew(SBox).MinDesiredWidth(72.f)[SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush(TEXT("WhiteBrush"))).BorderBackgroundColor(bHeader?FLinearColor(0.12f,0.10f,0.06f):RowIndex%2?FLinearColor(0.045f,0.045f,0.045f):FLinearColor(0.075f,0.075f,0.075f)).Padding(FMargin(8,5))]];
    }
    ++RowIndex;
  };
  for (const auto& R:Table.HeaderRows) { AddRow(R,true); } for (const auto& R:Table.Rows) { AddRow(R,false); }
  auto Layout=SNew(SVerticalBox);
  if (!Table.Caption.IsEmpty())
  {
   Layout->AddSlot().AutoHeight().Padding(0,4,0,5)
   [SNew(STextBlock).Text(FText::FromString(Dnd5eBrowserText::FormatInlines(Table.Caption))).Font(FCoreStyle::GetDefaultFontStyle(TEXT("Bold"),12)).ColorAndOpacity(Gold).AutoWrapText(true)];
  }
  Layout->AddSlot().AutoHeight()[SNew(SScrollBox).Orientation(Orient_Horizontal)+SScrollBox::Slot()[Grid]];
  if (Remaining<=0||Table.Rows.Num()+Table.HeaderRows.Num()>256||Table.Columns.Num()>64) { Text(*Layout,FText::FromString(TEXT("Large table preview limited; the complete table is available in Typed details."))); }
  return Layout;
 }
}
