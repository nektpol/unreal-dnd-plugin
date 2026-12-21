// Developed by Neko Creative Technologies
#include "Decks/Dnd5eDeckLibrary.h"
#include "Grants/Dnd5eDeclarationReferences.h"
#include "Records/Dnd5ePublicationLookup.h"

bool Dnd5e::Decks::IsCategory(FGameplayTag Category)
{
 return Category==Dnd5e::Category::Deck||Category==Dnd5e::Category::Card;
}

bool Dnd5e::Decks::TryMakeId(const FString& Namespace,const FDnd5eRecordSelector& S,FDnd5eRecordId& Out)
{
 using namespace IdentityInternal;
 Out={};
 if (S.Category==Category::Deck) { return PublicationLookup::MakeId(Namespace,S,Out,Category::Deck,TEXT("dnd5e:deck:v1:")); }
 if (S.Category!=Category::Card||!S.bHasSource) { return false; }
 const auto* Q=S.Qualifier.GetPtr<FDnd5eCardSelector>();
 FString Scope,Name,Set,Source;
 if (!Q||!NormalizeIdPart(Namespace,false,Scope)||!NormalizeIdPart(S.Name,true,Name)||
     !NormalizeIdPart(Q->SetName,true,Set)||!NormalizeIdPart(S.SourceId,true,Source)) { return false; }
 Out.DatasetNamespace=Scope;Out.Category=Category::Card;
 Out.SourceKey=TEXT("dnd5e:card:v1:")+EscapeIdPart(Name)+TEXT("|")+EscapeIdPart(Set)+TEXT("|")+EscapeIdPart(Source);
 return true;
}

FString UDnd5eDeckLibrary::GetCardSet(const FDnd5eRecordSelector& Selector)
{
 const auto* Q=Selector.Qualifier.GetPtr<FDnd5eCardSelector>();
 return Selector.Category==Dnd5e::Category::Card&&Q?Q->SetName:FString{};
}

int32 UDnd5eDeckLibrary::CountCards(const FDnd5eDeckRecord& Deck)
{
 int32 Total=0;
 for (const auto& M:Deck.Cards)
 {
  if (M.Count<1||M.Count>MAX_int32-Total) { return INDEX_NONE; }
  Total+=M.Count;
 }
 return Total;
}

bool UDnd5eDeckLibrary::CollectDeckReferences(const FDnd5eDeckRecord& Owner,TArray<FDnd5eContentReferenceOccurrence>& Occurrences,TArray<FDnd5eDiagnostic>& Diagnostics)
{
 using namespace Dnd5e::DeclarationReferences;
 using namespace Dnd5e::Decks;
 Occurrences.Reset();Diagnostics.Reset();
 const auto& Id=Owner.Header.RecordId;
 FDnd5eRecordId Expected;
 if (!TryMakeId(Id.DatasetNamespace,Owner.Identity,Expected)||Expected!=Id)
 { return CollectionFailure(Owner,TEXT("/Header/RecordId"),TEXT("Invalid deck or card identity."),Diagnostics); }
 TArray<FDnd5eContentReferenceOccurrence> Out;
 const auto Collect=[&](const TArray<FDnd5eContentBlock>& Values,const FString& Path)
 { return Values.IsEmpty()||Blocks(Owner,Values,Path,Out,Diagnostics); };
 const auto Target=[&](const FDnd5eRecordSelector& S,FGameplayTag Kind,const FString& Path,const FString& Uid,const FDnd5eRecordId* Required)
 {
  FDnd5eRecordId Key;
  if (S.Category!=Kind||!TryMakeId(Id.DatasetNamespace,S,Key)||Key==Id||(Required&&*Required!=Key))
  { return CollectionFailure(Owner,Path,TEXT("Invalid deck or card link."),Diagnostics); }
  return Selector(Owner,S,Path,Uid,Out,Diagnostics,&Key);
 };
 const auto Outcomes=[&](const TArray<FDnd5eDeckOutcome>& Values,const FString& Path)
 {
  for (int32 I=0;I<Values.Num();++I)
  { if (!Target(Values[I].Card,Dnd5e::Category::Card,Path+FString::Printf(TEXT("/%d/Card"),I),TEXT(""),nullptr)) { return false; } }
  return true;
 };
 if (!Collect(Owner.Description,TEXT("/Description"))) { return false; }
 for (const auto* Image:{&Owner.Face,&Owner.Back})
 {
  if (!Image->Kind.IsValid()) { continue; }
  const int32 First=Out.Num();
  if (!Collect({*Image},TEXT(""))) { return false; }
  const FString Prefix=Image==&Owner.Face?TEXT("/Face"):TEXT("/Back");
  // Blocks traverses a one-element array. Drop its synthetic /0 for a single image field.
  for (int32 I=First;I<Out.Num();++I) { Out[I].ContentPath=Prefix+Out[I].ContentPath.RightChop(2); }
 }
 for (int32 I=0;I<Owner.Cards.Num();++I)
 {
  const auto& M=Owner.Cards[I];
  if (!Target(M.Card,Dnd5e::Category::Card,FString::Printf(TEXT("/Cards/%d/Card"),I),M.SourceUid,&M.CardId)) { return false; }
 }
 for (int32 I=0;I<Owner.Spreads.Num();++I)
 {
  const auto& Spread=Owner.Spreads[I];const FString P=FString::Printf(TEXT("/Spreads/%d/"),I);
  if (!Collect(Spread.Description,P+TEXT("Description"))||!Outcomes(Spread.Outcomes,P+TEXT("Outcomes"))) { return false; }
  for (int32 J=0;J<Spread.SeeAlso.Num();++J)
  { if (!Inlines(Owner,Spread.SeeAlso[J].Display,P+FString::Printf(TEXT("SeeAlso/%d/Display"),J),Out,Diagnostics)) { return false; } }
  for (int32 J=0;J<Spread.Positions.Num();++J)
  {
   const auto& Position=Spread.Positions[J];const FString At=P+FString::Printf(TEXT("Positions/%d/"),J);
   if (!Collect(Position.Description,At+TEXT("Description"))||!Outcomes(Position.Outcomes,At+TEXT("Outcomes"))) { return false; }
  }
 }
 for (int32 I=0;I<Owner.ReprintSelectors.Num();++I)
 { if (!Target(Owner.ReprintSelectors[I],Id.Category,FString::Printf(TEXT("/ReprintSelectors/%d"),I),TEXT(""),nullptr)) { return false; } }
 Occurrences=MoveTemp(Out);return true;
}
