// Developed by Neko Creative Technologies
#include "Browser/Decks/SDnd5eDeckBrowser.h"
#include "Browser/Dnd5eBrowserContent.h"
#include "Browser/Publications/Dnd5ePublicationArtwork.h"
#include "Browser/Dnd5eBrowserText.h"
#include "Browser/Media/Dnd5eBrowserArtwork.h"
#include "Catalog/Decks/Dnd5eDeckCatalogObject.h"
#include "Decks/Dnd5eDeckLibrary.h"
#include "Settings/Decks/Dnd5eEditorDeckDatasetSettings.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

using namespace Dnd5eBrowserContent;
namespace
{
 void Subtitle(SVerticalBox& Box,const FString& Title)
 {
  Box.AddSlot().AutoHeight().Padding(0,0,0,6)[SNew(STextBlock).Text(FText::FromString(Title))
   .Font(FCoreStyle::GetDefaultFontStyle(TEXT("Bold"),11)).ColorAndOpacity(Blue).AutoWrapText(true)];
 }

 FString SlotLabel(const FDnd5eDeckMember& M,int32 Index)
 {
  FString Title=FString::Printf(TEXT("%d.  %s"),Index+1,*M.Card.Name);
  if (M.Count>1) { Title+=FString::Printf(TEXT("  × %d"),M.Count); }
  if (M.bReplacement) { Title+=TEXT("  •  Replace after drawing"); }
  return Title;
 }

 void Outcomes(SVerticalBox& Box,const TArray<FDnd5eDeckOutcome>& Values)
 {
  if (Values.IsEmpty()) { return; }
  TArray<FString> Rows;
  for (const auto& Row:Values)
  { Rows.Add(Row.Card.Name+TEXT("  →  ")+Row.DocumentId+TEXT("  #")+Row.AnchorId); }
  Text(Box,FText::FromString(FString::Join(Rows,TEXT("\n"))));
 }

 void Reading(SVerticalBox& Box,const FDnd5eDeckSpread& Spread)
 {
  FDnd5eRecordHeader Header;Header.Provenance.Add(Spread.Origin);
  Heading(Box,Spread.Name+TEXT("  •  ")+Dnd5eBrowserText::FormatSource(Header).ToString());
  Content(Box,Spread.Description);
  for (const auto& Link:Spread.SeeAlso)
  {
   FString Label=Link.DocumentId;
   if (Link.bHasChapter) { Label+=FString::Printf(TEXT("  •  Chapter index %d"),Link.ChapterIndex); }
   Text(Box,FText::FromString(Label+TEXT("  •  ")+Dnd5eBrowserText::FormatInlines(Link.Display)));
  }
  for (int32 I=0;I<Spread.Positions.Num();++I)
  {
   const auto& P=Spread.Positions[I];
   FString Label=FString::Printf(TEXT("Position %d"),I+1);
   if (!P.Name.IsEmpty()) { Label+=TEXT("  •  ")+P.Name; }
   Subtitle(Box,Label);
   if (!P.Suits.IsEmpty()) { Text(Box,FText::FromString(TEXT("Suits  ")+FString::Join(P.Suits,TEXT(", ")))); }
   Content(Box,P.Description);Outcomes(Box,P.Outcomes);
  }
  if (!Spread.Outcomes.IsEmpty()) { Subtitle(Box,TEXT("Spread outcomes"));Outcomes(Box,Spread.Outcomes); }
 }
}

FReply SDnd5eDeckBrowser::OpenRecord(FDnd5eRecordId Id)
{
 SelectById(Id);return FReply::Handled();
}

void SDnd5eDeckBrowser::RecordLink(SVerticalBox& Box,const FDnd5eRecordId& Id,const FString& Title)
{
 Box.AddSlot().AutoHeight().Padding(0,0,0,3)[SNew(SButton).OnClicked(this,&SDnd5eDeckBrowser::OpenRecord,Id)
  [SNew(STextBlock).Text(FText::FromString(Title)).AutoWrapText(true)]];
}

void SDnd5eDeckBrowser::Overview(SVerticalBox& Box)
{
 const auto& R=Selection->Record;
 if (R.Kind==EDnd5eDeckKind::Deck)
 {
  const int32 Count=UDnd5eDeckLibrary::CountCards(R);
  Subtitle(Box,FString::Printf(TEXT("Deck  •  %d %s"),Count,Count==1?TEXT("card"):TEXT("cards")));
  if (!R.Description.IsEmpty()) { Content(Box,R.Description); }
  Heading(Box,TEXT("Cards in order"));
  for (int32 I=0;I<FMath::Min(1024,R.Cards.Num());++I)
  {
   const auto& M=R.Cards[I];
   RecordLink(Box,M.CardId,SlotLabel(M,I)+TEXT("  •  ")+M.Card.SourceId);
  }
  if (R.Cards.Num()>1024) { Text(Box,FText::FromString(TEXT("Remaining slots are listed in Typed details."))); }
  for (const auto& Spread:R.Spreads) { Reading(Box,Spread); }
  return;
 }
 TArray<FString> Facts={UDnd5eDeckLibrary::GetCardSet(R.Identity)};
 if (!R.Suit.IsEmpty()) { Facts.Add(R.Suit); }
 if (R.Value>=0) { Facts.Add(FString::FromInt(R.Value)); }
 if (!R.ValueName.IsEmpty()) { Facts.Add(R.ValueName); }
 Subtitle(Box,FString::Join(Facts,TEXT("  •  ")));
 if (!R.Header.Aliases.IsEmpty()) { Text(Box,FText::FromString(TEXT("Also known as ")+FString::Join(R.Header.Aliases,TEXT(", ")))); }
 if (!R.Description.IsEmpty()) { Content(Box,R.Description); }
 else { Text(Box,FText::FromString(R.Face.Kind.IsValid()?TEXT("See Images for the card face."):TEXT("No description supplied."))); }
 Heading(Box,TEXT("Appears in"));
 const auto Decks=Catalog()->FindContainingDecks(R.Header.RecordId);
 if (Decks.IsEmpty()) { Text(Box,FText::FromString(TEXT("No loaded deck lists this card."))); }
 for (const auto& Id:Decks)
 {
  FDnd5eDeckRecord Deck;
  if (Catalog()->TryGetRecord(Id,Deck)) { RecordLink(Box,Id,Deck.Header.DisplayName+TEXT("  •  ")+Deck.Identity.SourceId); }
 }
}

FReply SDnd5eDeckBrowser::ShowCard(int32 Index)
{
 if (Selection->Record.Cards.IsValidIndex(Index))
 {
  CardIndex=Index;Pages[1]->ClearChildren();BuildImages(*Pages[1]);
 }
 return FReply::Handled();
}

void SDnd5eDeckBrowser::BuildImages(SVerticalBox& Box)
{
 auto* C=Catalog();if (!C) { return; }
 const auto& R=Selection->Record;const FString Root=GetDefault<UDnd5eEditorDeckDatasetSettings>()->ArtworkRoot.Path;
 TArray<FDnd5eContentBlock> Plates;Dnd5ePublicationArtwork::Illustrations(R.Description,Plates);
 if (!Plates.IsEmpty())
 {
  Heading(Box,TEXT("Illustrations"));Box.AddSlot().AutoHeight()[Dnd5eBrowserArtwork::MakeGallery(Plates,Root)];
 }
 const auto Show=[&](const FString& Label,const FDnd5eContentBlock& Block)
 {
  if (!Block.Kind.IsValid()) { return; }
  Heading(Box,Label);
  Box.AddSlot().AutoHeight()[Dnd5eBrowserArtwork::MakeGallery({Block},Root)];
 };
 if (R.Kind==EDnd5eDeckKind::Deck)
 {
  if (!R.Cards.IsValidIndex(CardIndex)) { return; }
  const auto& M=R.Cards[CardIndex];FDnd5eDeckRecord Card;
  if (!C->TryGetRecord(M.CardId,Card)) { return; }
  Box.AddSlot().AutoHeight().Padding(0,0,0,6)[SNew(SHorizontalBox)
   +SHorizontalBox::Slot().AutoWidth()[SNew(SButton).Text(FText::FromString(TEXT("Previous"))).IsEnabled(CardIndex>0)
    .OnClicked(this,&SDnd5eDeckBrowser::ShowCard,CardIndex-1)]
   +SHorizontalBox::Slot().FillWidth(1).HAlign(HAlign_Center).VAlign(VAlign_Center)
    [SNew(STextBlock).Text(FText::FromString(FString::Printf(TEXT("%d / %d"),CardIndex+1,R.Cards.Num())))]
   +SHorizontalBox::Slot().AutoWidth()[SNew(SButton).Text(FText::FromString(TEXT("Next"))).IsEnabled(CardIndex+1<R.Cards.Num())
    .OnClicked(this,&SDnd5eDeckBrowser::ShowCard,CardIndex+1)]];
  RecordLink(Box,M.CardId,SlotLabel(M,CardIndex));
  Show(TEXT("Face"),Card.Face);
  if (!Card.Face.Kind.IsValid()) { Text(Box,FText::FromString(TEXT("No card face supplied."))); }
  if (Card.Back.Kind.IsValid()) { Show(TEXT("Card back"),Card.Back); }
  else { Show(TEXT("Deck back"),R.Back); }
  return;
 }
 Show(TEXT("Face"),R.Face);
 if (R.Back.Kind.IsValid()) { Show(TEXT("Card back"),R.Back);return; }
 TSet<FString> Seen;
 for (const auto& Id:C->FindContainingDecks(R.Header.RecordId))
 {
  FDnd5eDeckRecord Deck;if (!C->TryGetRecord(Id,Deck)) { continue; }
  const auto* Image=Deck.Back.Payload.GetPtr<FDnd5eImageContent>();
  if (!Image) { continue; }
  const auto& Media=Image->Resource;
  const FString Key=Media.RelativePath.IsEmpty()?Media.Url:Media.RelativePath;
  if (!Seen.Contains(Key)) { Seen.Add(Key);Show(TEXT("Back  •  ")+Deck.Header.DisplayName,Deck.Back); }
 }
 if (Plates.IsEmpty()&&!R.Face.Kind.IsValid()&&Seen.IsEmpty()) { Text(Box,FText::FromString(TEXT("No card artwork supplied."))); }
}
