// Developed by Neko Creative Technologies
#include "Catalog/Rewards/Dnd5eRewardCatalog.h"
#include "Content/Dnd5eContentValidationLibrary.h"
#include "Dnd5eTags.h"

namespace Dnd5e::Rewards
{
 bool Same(const FString& A,const FString& B)
 { return A.TrimStartAndEnd().Equals(B.TrimStartAndEnd(),ESearchCase::IgnoreCase); }

 bool ValidLink(const FDnd5eRecordSelector& S)
 {
  return !S.Qualifier.IsValid()&&!S.Name.TrimStartAndEnd().IsEmpty()&&
   (S.bHasSource?!S.SourceId.TrimStartAndEnd().IsEmpty():S.SourceId.IsEmpty());
 }
}

bool FDnd5eRewardCatalog::ReplaceRecords(const TArray<FDnd5eReward>& Values,TArray<FDnd5eDiagnostic>& Issues)
{
 using namespace Dnd5e::Rewards;
 Issues.Reset();
 TMap<FDnd5eRecordId,int32> Map;
 const FDnd5eRecordProvenance* Origin=nullptr;
 const auto Fail=[&](const TCHAR* Message)
 {
  auto& D=Issues.AddDefaulted_GetRef();
  D.Code=TEXT("Dnd5e.Rewards.InvalidCatalog");D.Severity=EDnd5eDiagnosticSeverity::Error;D.Message=Message;
  if (Origin) { D.RelativeFilePath=Origin->RelativeFilePath;D.JsonPointer=Origin->JsonPointer; }
  return false;
 };
 if (Values.Num()>100000) { return Fail(TEXT("Reward record limit exceeded.")); }
 for (int32 I=0;I<Values.Num();++I)
 {
  const auto& R=Values[I];const auto& Id=R.Header.RecordId;
  Origin=R.Header.Provenance.IsEmpty()?nullptr:&R.Header.Provenance[0];
  FDnd5eRecordId Expected;
  if (!TryMakeId(Id.DatasetNamespace,R.Identity,Expected)||Expected!=Id||Map.Contains(Id)||!Origin||
      !Same(Origin->SourceId,R.Identity.SourceId)||R.Header.DisplayName.TrimStartAndEnd().IsEmpty()||R.RewardType.TrimStartAndEnd().IsEmpty())
  { return Fail(TEXT("Invalid or duplicate reward identity or type.")); }
  if (!UDnd5eContentValidationLibrary::ValidateContent(Id,R.Description).bValid||
      !UDnd5eContentValidationLibrary::ValidateContent(Id,R.SupplementaryContent.Entries).bValid||
      !UDnd5eContentValidationLibrary::ValidateContent(Id,R.SupplementaryContent.Images).bValid||
      (!R.bHasSupplementaryContent&&(!R.SupplementaryContent.Entries.IsEmpty()||!R.SupplementaryContent.Images.IsEmpty())))
  { return Fail(TEXT("Invalid reward Content.")); }
  if (!Dnd5e::Grants::ValidateSpellGrants(R.AdditionalSpells)) { return Fail(TEXT("Invalid reward spell grants.")); }
  if (R.ReprintSelectors.Num()>1024||R.Facilities.Num()>1024) { return Fail(TEXT("Reward link limit exceeded.")); }
  for (const auto& Target:R.ReprintSelectors)
  {
   if ((Target.Category!=Dnd5e::Category::Reward&&Target.Category!=Dnd5e::Category::Feat)||!Target.bHasSource||!ValidLink(Target))
   { return Fail(TEXT("Invalid reward reprint.")); }
  }
  for (const auto& Target:R.Facilities)
  { if (Target.Category!=Dnd5e::Category::Facility||!ValidLink(Target)) { return Fail(TEXT("Invalid reward facility.")); } }
  Map.Add(Id,I);
 }
 Records=Values;Indices=MoveTemp(Map);return true;
}

bool FDnd5eRewardCatalog::TryGetRecord(const FDnd5eRecordId& Id,FDnd5eReward& Out) const
{
 Out={};const auto* Index=Indices.Find(Id);
 if (!Index) { return false; }
 Out=Records[*Index];return true;
}

TArray<FDnd5eRecordId> FDnd5eRewardCatalog::QueryIds(const FString& Namespace,const FString& RewardType) const
{
 TArray<FDnd5eRecordId> Out;
 for (const auto& R:Records)
 {
  if ((Namespace.IsEmpty()||R.Header.RecordId.DatasetNamespace==Namespace)&&
      (RewardType.IsEmpty()||Dnd5e::Rewards::Same(RewardType,R.RewardType))) { Out.Add(R.Header.RecordId); }
 }
 return Out;
}

EDnd5eOptionMatchStatus FDnd5eRewardCatalog::MatchSelector(const FString& Namespace,const FDnd5eRecordSelector& S,TArray<FDnd5eRecordId>& Candidates) const
{
 using Status=EDnd5eOptionMatchStatus;
 Candidates.Reset();
 if (S.Category!=Dnd5e::Category::Reward) { return Status::UnsupportedCategory; }
 if (Namespace.TrimStartAndEnd().IsEmpty()||!Dnd5e::Rewards::ValidLink(S)) { return Status::InvalidInput; }
 if (S.bHasSource)
 {
  FDnd5eRecordId Id;
  if (!Dnd5e::Rewards::TryMakeId(Namespace,S,Id)) { return Status::InvalidInput; }
  if (!Indices.Contains(Id)) { return Status::NoMatch; }
  Candidates.Add(Id);return Status::Matched;
 }
 for (const auto& R:Records)
 {
  if (R.Header.RecordId.DatasetNamespace==Namespace&&Dnd5e::Rewards::Same(S.Name,R.Identity.Name)) { Candidates.Add(R.Header.RecordId); }
 }
 return Status::MissingSource;
}

EDnd5eOptionMatchStatus FDnd5eRewardCatalog::ResolveReference(const FString& Namespace,const FDnd5eReferenceContent& Ref,FDnd5eReward& Out,TArray<FDnd5eRecordId>& Candidates) const
{
 using Status=EDnd5eOptionMatchStatus;
 Out={};Candidates.Reset();
 if (Ref.bHasTargetRecordId)
 {
  const auto& Id=Ref.TargetRecordId;FDnd5eRecordId Expected;
  if (Id.Category!=Dnd5e::Category::Reward) { return Status::UnsupportedCategory; }
  if (Id.DatasetNamespace!=Namespace||Id.SourceKey.IsEmpty()||
      (Ref.bHasTargetSelector&&(!Dnd5e::Rewards::TryMakeId(Namespace,Ref.TargetSelector,Expected)||Expected!=Id))) { return Status::InvalidInput; }
  if (!TryGetRecord(Id,Out)) { return Status::NoMatch; }
  Candidates.Add(Id);return Status::Matched;
 }
 if (!Ref.bHasTargetSelector) { return Status::InvalidInput; }
 const auto Result=MatchSelector(Namespace,Ref.TargetSelector,Candidates);
 if (Result==Status::Matched) { TryGetRecord(Candidates[0],Out); }
 return Result;
}
