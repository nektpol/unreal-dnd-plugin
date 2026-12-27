// Developed by Neko Creative Technologies
#include "Browser/Dnd5eBrowserContent.h"
#include "Browser/Dnd5eBrowserStyles.h"
#include "Browser/Dnd5eBrowserText.h"
#include "Browser/Dnd5eBrowserTable.h"
#include "Dnd5eTags.h"
#include "Styling/AppStyle.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/SRichTextBlock.h"
#include "Widgets/Text/STextBlock.h"

namespace Dnd5eBrowserContent
{
 void Text(SVerticalBox& Box,const FText& Value)
 { if (!Value.IsEmpty()) { Box.AddSlot().AutoHeight().Padding(0,0,0,8)[SNew(STextBlock).Text(Value).AutoWrapText(true)]; } }
 void Fact(SVerticalBox& Box,const TCHAR* Label,const FString& Value,bool bRich)
 {
  if (Value.IsEmpty()) { return; }
  const FString Markup=FString(TEXT("<ContentBold>"))+Label+TEXT("</>  ")+(bRich?Value:Dnd5eBrowserText::EscapeRichText(Value));
  Box.AddSlot().AutoHeight().Padding(0,0,0,4)
   [SNew(SRichTextBlock).Text(FText::FromString(Markup)).AutoWrapText(true)
    .TextStyle(&FAppStyle::Get().GetWidgetStyle<FTextBlockStyle>(TEXT("NormalText"))).DecoratorStyleSet(&Dnd5eBrowserStyles::GetContentTextStyles())];
 }
 void Heading(SVerticalBox& Box,const FString& Title)
 {
  Box.AddSlot().AutoHeight().Padding(0,8,0,4)[SNew(STextBlock).Text(FText::FromString(Title)).Font(FCoreStyle::GetDefaultFontStyle(TEXT("Bold"),13)).ColorAndOpacity(Gold).AutoWrapText(true)];
  Box.AddSlot().AutoHeight().Padding(0,0,0,7)[SNew(SBox).HeightOverride(1)[SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush(TEXT("WhiteBrush"))).BorderBackgroundColor(Gold).Padding(0)]];
 }
 void Content(SVerticalBox& Box, const TArray<FDnd5eContentBlock>& Blocks, int32 Depth, const FLinks* Links)
 {
  if (Depth > 24) { Text(Box, FText::FromString(TEXT("See Typed details for deeper content."))); return; }

  const auto* Resolve = Links ? &Links->Resolve : nullptr;
  const TArray<TSharedRef<ITextDecorator>> Decorators = Links ? Links->Decorators : TArray<TSharedRef<ITextDecorator>>{};
  const auto AddRichText = [&](const FText& Markup, float Padding)
  {
   if (Markup.IsEmpty()) { return; }
   Box.AddSlot().AutoHeight().Padding(0, 0, 0, Padding)
   [
    SNew(SRichTextBlock).Text(Markup).AutoWrapText(true).Decorators(Decorators)
     .TextStyle(&FAppStyle::Get().GetWidgetStyle<FTextBlockStyle>(TEXT("NormalText")))
     .DecoratorStyleSet(&Dnd5eBrowserStyles::GetContentTextStyles())
   ];
  };
  const auto AddSection = [&](const TArray<FDnd5eInlineContent>& Title, const TArray<FDnd5eContentBlock>& Children)
  {
   if (!Title.IsEmpty())
   {
    if (Links) { AddRichText(Dnd5eBrowserText::FormatRichInlines(Title, true, Resolve), 3); }
    else { Heading(Box, Dnd5eBrowserText::FormatInlines(Title)); }
   }
   Content(Box, Children, Depth + 1, Links);
  };

  for (const auto& Block : Blocks)
  {
   if (const auto* Table = Block.Payload.GetPtr<FDnd5eTableContent>())
   {
    Content(Box, Table->Intro, Depth + 1, Links);
    Box.AddSlot().AutoHeight().Padding(0, 0, 0, 10)[Dnd5eBrowserTable::TableWidget(*Table, Links)];
    Content(Box, Table->Footnotes, Depth + 1, Links);
    Content(Box, Table->Outro, Depth + 1, Links);
   }
   else if (const auto* Section = Block.Payload.GetPtr<FDnd5eSectionContent>())
   {
    AddSection(Section->Heading, Section->Blocks);
   }
   else if (const auto* List = Block.Payload.GetPtr<FDnd5eListContent>())
   {
    AddRichText(Dnd5eBrowserText::FormatRichInlines(List->Heading, true, Resolve), 3);
    const bool bHanging = List->Presentation.HasTagExact(Dnd5e::Content::Presentation::HangingList);
    int64 Number = List->StartIndex;
    for (const auto& Entry : List->Items)
    {
     const FString Marker = Dnd5eBrowserText::FormatListMarker(List->MarkerStyle, Number++);
     const auto EntryBody = SNew(SVerticalBox);
     if (!Entry.Label.IsEmpty())
     {
      EntryBody->AddSlot().AutoHeight()
      [
       SNew(SRichTextBlock).Text(Dnd5eBrowserText::FormatRichInlines(Entry.Label, bHanging, Resolve))
        .DecoratorStyleSet(&Dnd5eBrowserStyles::GetContentTextStyles()).Decorators(Decorators).AutoWrapText(true)
      ];
     }
     Content(*EntryBody, Entry.Blocks, Depth + 1, Links);
     Box.AddSlot().AutoHeight()
     [
      SNew(SHorizontalBox)
      + SHorizontalBox::Slot().AutoWidth()[SNew(STextBlock).Text(FText::FromString(Marker))]
      + SHorizontalBox::Slot().FillWidth(1)[EntryBody]
     ];
    }
   }
   else if (const auto* Inset = Block.Payload.GetPtr<FDnd5eInsetContent>())
   {
    AddSection(Inset->Heading, Inset->Blocks);
   }
   else
   {
    AddRichText(Dnd5eBrowserText::FormatRichBlock(Block, Resolve), 8);
   }
  }
 }
}
