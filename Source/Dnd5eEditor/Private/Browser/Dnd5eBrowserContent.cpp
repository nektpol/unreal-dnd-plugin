// Developed by Neko Creative Technologies
#include "Browser/Dnd5eBrowserContent.h"
#include "Browser/Dnd5eBrowserStyles.h"
#include "Browser/Dnd5eBrowserText.h"
#include "Browser/Dnd5eBrowserTable.h"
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
 void Content(SVerticalBox& Box,const TArray<FDnd5eContentBlock>& Blocks,int32 Depth)
 {
  if (Depth>24) { Text(Box,FText::FromString(TEXT("See Typed details for deeper content.")));return; }
  for (const auto& Block:Blocks)
  {
   if (const auto* T=Block.Payload.GetPtr<FDnd5eTableContent>())
   {
    Content(Box,T->Intro,Depth+1);Box.AddSlot().AutoHeight().Padding(0,0,0,10)[Dnd5eBrowserTable::TableWidget(*T)];
    Content(Box,T->Footnotes,Depth+1);Content(Box,T->Outro,Depth+1);
   }
   else if (const auto* Section=Block.Payload.GetPtr<FDnd5eSectionContent>())
   {
    if (!Section->Heading.IsEmpty()) { Heading(Box,Dnd5eBrowserText::FormatInlines(Section->Heading)); }
    Content(Box,Section->Blocks,Depth+1);
   }
   else
   {
    Box.AddSlot().AutoHeight().Padding(0,0,0,8)[SNew(SRichTextBlock).Text(Dnd5eBrowserText::FormatRichDescription({Block}))
     .TextStyle(&FAppStyle::Get().GetWidgetStyle<FTextBlockStyle>(TEXT("NormalText"))).DecoratorStyleSet(&Dnd5eBrowserStyles::GetContentTextStyles()).AutoWrapText(true)];
   }
  }
 }
}
