// Developed by Neko Creative Technologies
#include "Browser/Media/Dnd5eBrowserArtwork.h"
#include "Browser/Dnd5eBrowserText.h"
#include "Browser/Dnd5eBrowserStyles.h"
#include "Content/Dnd5eContentLibrary.h"
#include "Dnd5eTags.h"
#include "Styling/AppStyle.h"
#include "Styling/CoreStyle.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Text/SRichTextBlock.h"
#include "Widgets/Text/STextBlock.h"
namespace
{
 TSharedRef<SWidget> Rich(const TArray<FDnd5eInlineContent>& Inlines)
 { return SNew(SRichTextBlock).Text(Dnd5eBrowserText::FormatRichInlines(Inlines)).TextStyle(&FAppStyle::Get().GetWidgetStyle<FTextBlockStyle>(TEXT("NormalText"))).DecoratorStyleSet(&Dnd5eBrowserStyles::GetContentTextStyles()).AutoWrapText(true); }
 void Add(SVerticalBox& Box,const TArray<FDnd5eContentBlock>& Images,const FString& Root,int32 Depth,int32& Budget,int32& Shown)
 {
  if (Depth>8) { return; }
  for (const auto& Block:Images)
  {
   if (Budget--<=0||Shown>=8) { return; }
   FDnd5eImageContent Image;FDnd5eGalleryContent Group;
   if (UDnd5eContentLibrary::TryGetGallery(Block,Group))
   { if (!Group.Heading.IsEmpty()) { Box.AddSlot().AutoHeight().Padding(0,0,0,6)[Rich(Group.Heading)]; }Add(Box,Group.Images,Root,Depth+1,Budget,Shown);continue; }
   if (!UDnd5eContentLibrary::TryGetImage(Block,Image)) { continue; }
   auto Art=Dnd5eBrowserArtwork::LoadLocal(Image.Resource,Root,640);
   if (!Art) { Box.AddSlot().AutoHeight().Padding(0,0,0,8)[SNew(STextBlock).Text(FText::FromString(Image.Resource.Kind==EDnd5eMediaReferenceKind::ExternalUrl?TEXT("External artwork reference retained: ")+Image.Resource.Url:TEXT("Local artwork unavailable: ")+Image.Resource.RelativePath)).AutoWrapText(true)];continue; }
   const bool Light=Image.Presentation.HasTagExact(Dnd5e::Content::Presentation::ExpectsLightBackground),Dark=Image.Presentation.HasTagExact(Dnd5e::Content::Presentation::ExpectsDarkBackground);
   const FLinearColor Background=Light!=Dark?FLinearColor(Light?FColor(240,240,240):FColor(24,24,24)):FLinearColor::Transparent;
   if (Image.Classification.HasTag(Dnd5e::Content::ImageRole::Map))
   {
    FString Label=Image.Classification.HasTagExact(Dnd5e::Content::ImageRole::PlayerMap)?TEXT("Player map"):TEXT("Map");
    if (Image.Grid.Size>0) { Label+=FString::Printf(TEXT("  •  Square grid, %d px"),Image.Grid.Size); }
    Box.AddSlot().AutoHeight().Padding(0,4,0,4)[SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle(TEXT("Bold"),10)).Text(FText::FromString(Label))];
   }
   if (!Image.Title.IsEmpty()) { Box.AddSlot().AutoHeight().Padding(0,0,0,5)[Rich(Image.Title)]; }
   Box.AddSlot().AutoHeight().HAlign(HAlign_Left).Padding(0,0,0,5)[SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush(TEXT("WhiteBrush"))).BorderBackgroundColor(Background).Padding(4)[SNew(SImage).Image_Lambda([Art](){return &Art->Brush;}).ToolTipText(FText::FromString(Image.AltText))]];
   if (!Image.Credit.IsEmpty()) { Box.AddSlot().AutoHeight().Padding(0,0,0,10)[Rich(Image.Credit)]; }++Shown;
  }
 }
}
TSharedRef<SWidget> Dnd5eBrowserArtwork::MakeGallery(const TArray<FDnd5eContentBlock>& Images,const FString& Root)
{
 auto Box=SNew(SVerticalBox);int32 Budget=256,Shown=0;Add(*Box,Images,Root,0,Budget,Shown);
 if (Images.IsEmpty()) { Box->AddSlot().AutoHeight()[SNew(STextBlock).Text(FText::FromString(TEXT("No artwork is declared for this selection.")))]; }
 else if (Shown==0) { Box->AddSlot().AutoHeight()[SNew(STextBlock).Text(FText::FromString(TEXT("No local artwork could be loaded. Check Artwork Root in Dataset settings."))).AutoWrapText(true)]; }
 if (Shown>=8||Budget<=0) { Box->AddSlot().AutoHeight()[SNew(STextBlock).Text(FText::FromString(TEXT("Artwork preview limit reached; all image references remain in Typed details."))).AutoWrapText(true)]; }return Box;
}
