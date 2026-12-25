// Developed by Neko Creative Technologies
#include "Catalog/Deities/Dnd5eDeityCatalog.h"
#include "Catalog/Options/Dnd5eOptionValidation.h"
#include "Deities/Dnd5eDeityLibrary.h"
#include "Records/Dnd5ePublicationLookup.h"

namespace Dnd5e::Deities
{
 static FString PrintKey(const FDnd5eDeityRecord& R)
 { return (R.ReprintAlias.IsEmpty()?R.Identity.Name:R.ReprintAlias).TrimStartAndEnd().ToLower(); }

 static bool ValidAlignment(const FGameplayTagContainer& Tags)
 {
  using namespace Alignment;
  if (Tags.IsEmpty()) { return true; }
  if (Tags.Num()==1) { return Tags.HasTagExact(Neutral)||Tags.HasTagExact(Unaligned); }
  if (Tags.Num()!=2) { return false; }
  const int32 Law=Tags.HasTagExact(Lawful)+Tags.HasTagExact(Chaotic);
  const int32 Moral=Tags.HasTagExact(Good)+Tags.HasTagExact(Evil);
  return Tags.HasTagExact(Neutral)?Law+Moral==1:Law==1&&Moral==1;
 }
}

bool FDnd5eDeityCatalog::ReplaceRecords(const TArray<FDnd5eDeityRecord>& Values,TArray<FDnd5eDiagnostic>& Issues)
{
 using namespace Dnd5e::Deities;
 Issues.Reset();
 TMap<FDnd5eRecordId,int32> Map;
 TMultiMap<FString,int32> Prints;
 TMap<int32,FDnd5eRecordId> Parents;
 const auto Fail=[&](int32 Index,const TCHAR* Path,const TCHAR* Message)
 {
  auto& D=Issues.AddDefaulted_GetRef();D.Code=TEXT("Dnd5e.Deities.InvalidCatalog");
  D.Severity=EDnd5eDiagnosticSeverity::Error;D.Message=Message;D.JsonPointer=Path;
  if (Values.IsValidIndex(Index)&&!Values[Index].Header.Provenance.IsEmpty())
  {
   const auto& O=Values[Index].Header.Provenance[0];
   D.RelativeFilePath=O.RelativeFilePath;D.JsonPointer=O.JsonPointer+Path;
  }
  return false;
 };
 if (Values.Num()>100000) { return Fail(INDEX_NONE,TEXT(""),TEXT("Too many deity records.")); }
 for (int32 I=0;I<Values.Num();++I)
 {
  const auto& R=Values[I];const auto& Id=R.Header.RecordId;
  FDnd5eRecordId Expected;
  if (!TryMakeId(Id.DatasetNamespace,R.Identity,Expected)||Expected!=Id||Map.Contains(Id)||R.Header.Provenance.IsEmpty()||
      !Dnd5e::PublicationLookup::Same(R.Header.Provenance[0].SourceId,R.Identity.SourceId)||R.Header.DisplayName.TrimStartAndEnd().IsEmpty())
  { return Fail(I,TEXT(""),TEXT("Invalid or duplicate deity identity.")); }
  if (!ValidAlignment(R.Alignment)) { return Fail(I,TEXT("/alignment"),TEXT("Invalid alignment.")); }
  if (R.Piety>EDnd5eDataAvailability::Present) { return Fail(I,TEXT("/piety"),TEXT("Invalid piety declaration.")); }
  if (R.Domains.ContainsByPredicate([](const auto& Name){return Name.TrimStartAndEnd().IsEmpty();}))
  { return Fail(I,TEXT("/domains"),TEXT("Expected named domains.")); }
  if (!R.Symbol.IsEmpty()&&!Dnd5e::OptionValidation::Inlines(Id,R.Symbol)) { return Fail(I,TEXT("/symbol"),TEXT("Invalid symbol description.")); }
  const auto& Image=R.SymbolImage;
  if (Image.Kind.IsValid()?(Image.Kind!=Dnd5e::Content::Block::Image||!UDnd5eContentValidationLibrary::ValidateContent(Id,{Image}).bValid):Image.Payload.IsValid())
  { return Fail(I,TEXT("/symbolImg"),TEXT("Invalid deity symbol image.")); }
  if (!UDnd5eContentValidationLibrary::ValidateContent(Id,R.Description).bValid) { return Fail(I,TEXT("/entries"),TEXT("Invalid deity description.")); }
  for (const auto* Link:{&R.CopySource,&R.ExtensionOf})
  {
   if (!Link->Category.IsValid()&&Link->Name.IsEmpty()&&!Link->bHasSource&&Link->SourceId.IsEmpty()&&!Link->Qualifier.IsValid()) { continue; }
   if (!TryMakeId(Id.DatasetNamespace,*Link,Expected)||Expected==Id)
   { return Fail(I,Link==&R.CopySource?TEXT("/_copy"):TEXT("/customExtensionOf"),TEXT("Invalid deity source link.")); }
   if (Link==&R.CopySource) { Parents.Add(I,Expected); }
  }
  Map.Add(Id,I);Prints.Add(PrintKey(R),I);
 }
 for (const auto& Pair:Parents)
 {
  int32 Current=Pair.Key,Depth=0;
  while (const auto* Parent=Parents.Find(Current))
  {
   const int32* Index=Map.Find(*Parent);
   if (!Index||++Depth>32) { return Fail(Current,TEXT("/_copy"),TEXT("Missing, cyclic or excessively deep deity copy.")); }
   Current=*Index;
  }
 }
 Records=Values;Indices=MoveTemp(Map);PrintNames=MoveTemp(Prints);return true;
}

bool FDnd5eDeityCatalog::TryGetRecord(const FDnd5eRecordId& Id,FDnd5eDeityRecord& Out) const
{
 Out={};const auto* Index=Indices.Find(Id);
 if (!Index) { return false; }
 Out=Records[*Index];return true;
}

TArray<FDnd5eRecordId> FDnd5eDeityCatalog::QueryIds(const FString& Namespace) const
{
 TArray<FDnd5eRecordId> Out;
 for (const auto& R:Records)
 { if (Namespace.IsEmpty()||R.Header.RecordId.DatasetNamespace==Namespace) { Out.Add(R.Header.RecordId); } }
 return Out;
}

TArray<FDnd5eRecordId> FDnd5eDeityCatalog::FindRelatedPrintings(const FDnd5eRecordId& DeityId) const
{
 TArray<FDnd5eRecordId> Out;
 const auto* Index=Indices.Find(DeityId);if (!Index) { return Out; }
 const auto& Owner=Records[*Index];TArray<int32> Related;
 PrintNames.MultiFind(Dnd5e::Deities::PrintKey(Owner),Related,true);
 for (const int32 I:Related)
 {
  const auto& R=Records[I];
  if (R.Header.RecordId.DatasetNamespace==DeityId.DatasetNamespace&&!Dnd5e::PublicationLookup::Same(Owner.Identity.SourceId,R.Identity.SourceId))
  { Out.Add(R.Header.RecordId); }
 }
 return Out;
}

EDnd5eOptionMatchStatus FDnd5eDeityCatalog::MatchSelector(const FString& Namespace,const FDnd5eRecordSelector& S,TArray<FDnd5eRecordId>& Candidates) const
{
 using Status=EDnd5eOptionMatchStatus;
 using Dnd5e::IdentityInternal::NormalizeIdPart;
 using Dnd5e::PublicationLookup::Same;
 Candidates.Reset();
 if (S.Category!=Dnd5e::Category::Deity) { return Status::UnsupportedCategory; }
 if (S.bHasSource&&S.Qualifier.IsValid())
 {
  FDnd5eRecordId Id;
  if (!Dnd5e::Deities::TryMakeId(Namespace,S,Id)) { return Status::InvalidInput; }
  if (!Indices.Contains(Id)) { return Status::NoMatch; }
  Candidates.Add(Id);return Status::Matched;
 }
 FString Scope,Name,Pantheon,Source;
 if (!NormalizeIdPart(Namespace,false,Scope)||!NormalizeIdPart(S.Name,true,Name)||
     (S.bHasSource?!NormalizeIdPart(S.SourceId,true,Source):!S.SourceId.IsEmpty())||
     (S.Qualifier.IsValid()&&!NormalizeIdPart(UDnd5eDeityLibrary::GetPantheon(S),true,Pantheon))) { return Status::InvalidInput; }
 for (const auto& R:Records)
 {
  if (R.Header.RecordId.DatasetNamespace==Scope&&Same(R.Identity.Name,Name)&&(!S.bHasSource||Same(R.Identity.SourceId,Source))&&
      (Pantheon.IsEmpty()||Same(UDnd5eDeityLibrary::GetPantheon(R.Identity),Pantheon))) { Candidates.Add(R.Header.RecordId); }
 }
 if (!S.bHasSource) { return Status::MissingSource; }
 if (Candidates.IsEmpty()) { return Status::NoMatch; }
 return Candidates.Num()==1?Status::Matched:Status::Ambiguous;
}

EDnd5eOptionMatchStatus FDnd5eDeityCatalog::ResolveReference(const FString& Namespace,const FDnd5eReferenceContent& Ref,FDnd5eDeityRecord& Out,TArray<FDnd5eRecordId>& Candidates) const
{
 return Dnd5e::PublicationLookup::Resolve(Namespace,Ref,Out,Candidates,Dnd5e::Category::Deity,Dnd5e::Deities::TryMakeId,*this);
}
