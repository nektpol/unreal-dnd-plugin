// Developed by Neko Creative Technologies
#include "Catalog/Decks/Dnd5eDeckCatalog.h"
#include "Decks/Dnd5eDeckLibrary.h"
#include "Content/Dnd5eContentValidationLibrary.h"
#include "Dnd5eTags.h"
#include "Records/Dnd5ePublicationLookup.h"
#include "Catalog/Options/Dnd5eOptionValidation.h"

namespace Dnd5e::Decks
{
 static bool ValidImage(const FDnd5eRecordId& Id,const FDnd5eContentBlock& Block)
 {
  if (!Block.Kind.IsValid()) { return !Block.Payload.IsValid(); }
  return Block.Kind==Content::Block::Image&&UDnd5eContentValidationLibrary::ValidateContent(Id,{Block}).bValid;
 }

 static bool ValidSpreads(const FDnd5eDeckRecord& R,const TSet<FDnd5eRecordId>& Members)
 {
  const auto& Id=R.Header.RecordId;
  const auto ValidDocument=[](FGameplayTag Kind){return Kind==Document::Kind::Book||Kind==Document::Kind::Adventure;};
  const auto Outcomes=[&](const TArray<FDnd5eDeckOutcome>& Rows)
  {
   for (const auto& Row:Rows)
   {
    FDnd5eRecordId Key;
    if (!ValidDocument(Row.DocumentKind)||Row.DocumentId.TrimStartAndEnd().IsEmpty()||Row.AnchorId.TrimStartAndEnd().IsEmpty()||
        !TryMakeId(Id.DatasetNamespace,Row.Card,Key)||!Members.Contains(Key)) { return false; }
   }
   return true;
  };
  for (const auto& Spread:R.Spreads)
  {
   if (Spread.Name.TrimStartAndEnd().IsEmpty()||Spread.Origin.SourceId.TrimStartAndEnd().IsEmpty()||Spread.Positions.IsEmpty()||
       !UDnd5eContentValidationLibrary::ValidateContent(Id,Spread.Description).bValid||!Outcomes(Spread.Outcomes)) { return false; }
   for (const auto& Link:Spread.SeeAlso)
   {
    if (!ValidDocument(Link.DocumentKind)||Link.DocumentId.TrimStartAndEnd().IsEmpty()||!OptionValidation::Inlines(Id,Link.Display)||
        (Link.bHasChapter?Link.ChapterIndex<0:Link.ChapterIndex!=-1)||(Link.bHasNamedSectionIndex?Link.NamedSectionIndex<0:Link.NamedSectionIndex!=-1)) { return false; }
   }
   for (const auto& Position:Spread.Positions)
   {
    if (Position.Description.IsEmpty()||!UDnd5eContentValidationLibrary::ValidateContent(Id,Position.Description).bValid||
        !Outcomes(Position.Outcomes)||Position.Suits.ContainsByPredicate([](const FString& V){return V.TrimStartAndEnd().IsEmpty();})) { return false; }
   }
  }
  return true;
 }
}

bool FDnd5eDeckCatalog::ReplaceRecords(const TArray<FDnd5eDeckRecord>& Values,TArray<FDnd5eDiagnostic>& Issues)
{
 using namespace Dnd5e::Decks;
 using namespace Dnd5e::PublicationLookup;
 using Kind=EDnd5eDeckKind;
 Issues.Reset();
 TMap<FDnd5eRecordId,int32> Map;
 TMap<FDnd5eRecordId,TArray<FDnd5eRecordId>> Reverse;
 const FDnd5eRecordProvenance* Origin=nullptr;
 const auto Fail=[&](const TCHAR* Message,const FString& Path=FString{})
 {
  auto& D=Issues.AddDefaulted_GetRef();
  D.Code=TEXT("Dnd5e.Decks.InvalidCatalog");D.Severity=EDnd5eDiagnosticSeverity::Error;D.Message=Message;
  if (Origin) { D.RelativeFilePath=Origin->RelativeFilePath;D.JsonPointer=Origin->JsonPointer+Path; }
  return false;
 };
 if (Values.Num()>100000) { return Fail(TEXT("Deck and card record limit exceeded.")); }
 for (int32 I=0;I<Values.Num();++I)
 {
  const auto& R=Values[I];const auto& Id=R.Header.RecordId;
  Origin=R.Header.Provenance.IsEmpty()?nullptr:&R.Header.Provenance[0];
  FDnd5eRecordId Expected;
  if (!TryMakeId(Id.DatasetNamespace,R.Identity,Expected)||Expected!=Id||Map.Contains(Id)||!Origin||
      !Same(Origin->SourceId,R.Identity.SourceId)||R.Header.DisplayName.TrimStartAndEnd().IsEmpty())
  { return Fail(TEXT("Invalid or duplicate deck or card identity.")); }
  if (!ValidImage(Id,R.Face)||!ValidImage(Id,R.Back)||!UDnd5eContentValidationLibrary::ValidateContent(Id,R.Description).bValid)
  { return Fail(TEXT("Invalid card art or description.")); }
  if (Id.Category==Dnd5e::Category::Card)
  {
   if (R.Kind!=Kind::Card||R.Value< -1||!R.Cards.IsEmpty()||!R.Spreads.IsEmpty()||R.CardArtHint!=EDnd5eDataAvailability::Unknown)
   { return Fail(TEXT("Invalid card rank or deck-only properties on a card.")); }
  }
  else if (R.Kind!=Kind::Deck||R.Face.Kind.IsValid()||R.Value!=-1||!R.Suit.IsEmpty()||!R.ValueName.IsEmpty()||
           R.Cards.IsEmpty()||R.Cards.Num()>10000||UDnd5eDeckLibrary::CountCards(R)<1||R.CardArtHint>EDnd5eDataAvailability::Present)
  { return Fail(TEXT("Invalid deck membership or card-only properties on a deck.")); }
  for (const auto& Reprint:R.ReprintSelectors)
  {
   if (Reprint.Category!=Id.Category||!TryMakeId(Id.DatasetNamespace,Reprint,Expected)||Expected==Id)
   { return Fail(TEXT("Invalid reprint target.")); }
  }
  Map.Add(Id,I);
 }
 // Resolve after indexing all documents. Repeated slots stay in Cards, each reverse link is unique.
 for (const auto& R:Values)
 {
  if (R.Kind!=Kind::Deck) { continue; }
  Origin=&R.Header.Provenance[0];
  const auto& Id=R.Header.RecordId;TSet<FDnd5eRecordId> Members;
  for (int32 I=0;I<R.Cards.Num();++I)
  {
   const auto& M=R.Cards[I];FDnd5eRecordId Key;
   if (M.Card.Category!=Dnd5e::Category::Card||!TryMakeId(Id.DatasetNamespace,M.Card,Key)||Key!=M.CardId||!Map.Contains(Key))
   { return Fail(TEXT("Missing or inconsistent card in deck."),FString::Printf(TEXT("/cards/%d"),I)); }
   if (!Members.Contains(Key)) { Members.Add(Key);Reverse.FindOrAdd(Key).Add(Id); }
  }
  if (!ValidSpreads(R,Members)) { return Fail(TEXT("Invalid spread, position or outcome target."),TEXT("/spreads")); }
 }
 Records=Values;Indices=MoveTemp(Map);ContainingDecks=MoveTemp(Reverse);return true;
}

TArray<FDnd5eRecordId> FDnd5eDeckCatalog::FindContainingDecks(const FDnd5eRecordId& CardId) const
{
 return ContainingDecks.FindRef(CardId);
}

bool FDnd5eDeckCatalog::TryGetRecord(const FDnd5eRecordId& Id,FDnd5eDeckRecord& Out) const
{
 Out={};const auto* Index=Indices.Find(Id);
 if (!Index) { return false; }
 Out=Records[*Index];return true;
}

TArray<FDnd5eRecordId> FDnd5eDeckCatalog::QueryIds(const FString& Namespace,EDnd5eDeckKind Kind) const
{
 TArray<FDnd5eRecordId> Out;
 for (const auto& R:Records)
 {
  if ((Namespace.IsEmpty()||R.Header.RecordId.DatasetNamespace==Namespace)&&
      (Kind==EDnd5eDeckKind::Unspecified||Kind==R.Kind)) { Out.Add(R.Header.RecordId); }
 }
 return Out;
}

EDnd5eOptionMatchStatus FDnd5eDeckCatalog::MatchSelector(const FString& Namespace,const FDnd5eRecordSelector& S,TArray<FDnd5eRecordId>& Candidates) const
{
 if (S.Category==Dnd5e::Category::Card)
 {
  using Status=EDnd5eOptionMatchStatus;
  using Dnd5e::PublicationLookup::Same;
  Candidates.Reset();FDnd5eRecordId Id;
  if (S.bHasSource)
  {
   if (!Dnd5e::Decks::TryMakeId(Namespace,S,Id)) { return Status::InvalidInput; }
   if (!Indices.Contains(Id)) { return Status::NoMatch; }
   Candidates.Add(Id);return Status::Matched;
  }
  using Dnd5e::IdentityInternal::NormalizeIdPart;
  FString Scope,Name,Set;
  if (!S.SourceId.IsEmpty()||!NormalizeIdPart(Namespace,false,Scope)||!NormalizeIdPart(S.Name,true,Name)||
      !NormalizeIdPart(UDnd5eDeckLibrary::GetCardSet(S),true,Set)) { return Status::InvalidInput; }
  for (const auto& R:Records)
  {
   if (R.Kind==EDnd5eDeckKind::Card&&Scope==R.Header.RecordId.DatasetNamespace&&
       Same(R.Identity.Name,Name)&&Same(UDnd5eDeckLibrary::GetCardSet(R.Identity),Set)) { Candidates.Add(R.Header.RecordId); }
  }
  return Status::MissingSource;
 }
 if (S.Category!=Dnd5e::Category::Deck) { Candidates.Reset();return EDnd5eOptionMatchStatus::UnsupportedCategory; }
 return Dnd5e::PublicationLookup::Match(Namespace,S,Candidates,S.Category,Dnd5e::Decks::TryMakeId,Records,Indices);
}

EDnd5eOptionMatchStatus FDnd5eDeckCatalog::ResolveReference(const FString& Namespace,const FDnd5eReferenceContent& Ref,FDnd5eDeckRecord& Out,TArray<FDnd5eRecordId>& Candidates) const
{
 const auto Category=Ref.bHasTargetRecordId?Ref.TargetRecordId.Category:Ref.TargetSelector.Category;
 if ((Ref.bHasTargetRecordId||Ref.bHasTargetSelector)&&!Dnd5e::Decks::IsCategory(Category))
 { Candidates.Reset();Out={};return EDnd5eOptionMatchStatus::UnsupportedCategory; }
 return Dnd5e::PublicationLookup::Resolve(Namespace,Ref,Out,Candidates,Category,Dnd5e::Decks::TryMakeId,*this);
}
