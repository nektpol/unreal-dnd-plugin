// Developed by Neko Creative Technologies
#include "Catalog/TrapsHazards/Dnd5eTrapHazardCatalog.h"
#include "Content/Dnd5eContentValidationLibrary.h"
#include "Dnd5eTags.h"
#include "Records/Dnd5ePublicationLookup.h"
#include "Catalog/Options/Dnd5eOptionValidation.h"

namespace Dnd5e::TrapsHazards
{
 bool ValidConfiguration(const FDnd5eTrapHazardRecord& R)
 {
  using Kind=EDnd5eTrapHazardKind;
  const auto& Id=R.Header.RecordId;
  const bool bTrap=Id.Category==Category::Trap;
  if (R.Kind==Kind::Unspecified||R.Kind>Kind::EldritchStorm||bTrap!=(R.Kind<=Kind::Trap)||R.Description.IsEmpty()) { return false; }
  TSet<int32> Tiers;
  for (const auto& Rating:R.Ratings)
  {
   if (Rating.Tier<1||Rating.Tier>4||Tiers.Contains(Rating.Tier)||Rating.Threat==EDnd5eThreat::Unspecified||Rating.Threat>EDnd5eThreat::Deadly) { return false; }
   Tiers.Add(Rating.Tier);
  }
  if (R.Initiative>EDnd5eTrapInitiative::Counts20And10||
      (R.Initiative==EDnd5eTrapInitiative::Unspecified&&!R.InitiativeNote.IsEmpty())||
      !OptionValidation::Inlines(Id,R.InitiativeNote)||(!R.bHasHauntBonus&&R.HauntBonus!=0)) { return false; }
  if (!bTrap&&(R.bHasHauntBonus||!R.Durations.IsEmpty()||R.Initiative!=EDnd5eTrapInitiative::Unspecified)) { return false; }
  for (const auto* Blocks:{&R.Trigger,&R.Effect,&R.ActiveElements,&R.DynamicElements,&R.ConstantElements,&R.Countermeasures})
  {
   if (!Blocks->IsEmpty()&&(!bTrap||!UDnd5eContentValidationLibrary::ValidateContent(Id,*Blocks).bValid)) { return false; }
  }
  for (const auto& D:R.Durations)
  {
   if (D.bHasTime||D.bIsMaximum||!D.EndingConditions.IsEmpty()) { return false; }
   if (D.Kind==EDnd5eDurationKind::Instantaneous&&D.Description.IsEmpty()) { continue; }
   if (D.Kind!=EDnd5eDurationKind::Special||D.Description.IsEmpty()||!UDnd5eContentValidationLibrary::ValidateContent(Id,D.Description).bValid) { return false; }
  }
  for (const auto& Origin:R.OtherSources) { if (Origin.SourceId.TrimStartAndEnd().IsEmpty()) { return false; } }
  for (const auto& S:R.ReprintSelectors)
  {
   FDnd5eRecordId Target;
   if (S.Category!=Id.Category||!TryMakeId(Id.DatasetNamespace,S,Target)||Target==Id) { return false; }
  }
  return true;
 }
}

bool FDnd5eTrapHazardCatalog::ReplaceRecords(const TArray<FDnd5eTrapHazardRecord>& Values,TArray<FDnd5eDiagnostic>& Issues)
{
 using namespace Dnd5e::PublicationLookup;
 Issues.Reset();
 TMap<FDnd5eRecordId,int32> Map;
 const FDnd5eRecordProvenance* Origin=nullptr;
 const auto Fail=[&](const TCHAR* Message)
 {
  auto& D=Issues.AddDefaulted_GetRef();
  D.Code=TEXT("Dnd5e.TrapsHazards.InvalidCatalog");D.Severity=EDnd5eDiagnosticSeverity::Error;D.Message=Message;
  if (Origin) { D.RelativeFilePath=Origin->RelativeFilePath;D.JsonPointer=Origin->JsonPointer; }
  return false;
 };
 if (Values.Num()>100000) { return Fail(TEXT("Trap and hazard record limit exceeded.")); }
 for (int32 I=0;I<Values.Num();++I)
 {
  const auto& R=Values[I];const auto& Id=R.Header.RecordId;
  Origin=R.Header.Provenance.IsEmpty()?nullptr:&R.Header.Provenance[0];
  FDnd5eRecordId Expected;
  if (!Dnd5e::TrapsHazards::TryMakeId(Id.DatasetNamespace,R.Identity,Expected)||Expected!=Id||Map.Contains(Id)||!Origin||
      !Same(Origin->SourceId,R.Identity.SourceId)||R.Header.DisplayName.TrimStartAndEnd().IsEmpty())
  { return Fail(TEXT("Invalid or duplicate trap or hazard identity.")); }
  if (!Dnd5e::TrapsHazards::ValidConfiguration(R)) { return Fail(TEXT("Invalid type, rating, trap mechanics or reprint.")); }
  if (!UDnd5eContentValidationLibrary::ValidateContent(Id,R.Description).bValid||
      !UDnd5eContentValidationLibrary::ValidateContent(Id,R.SupplementaryContent.Entries).bValid||
      !UDnd5eContentValidationLibrary::ValidateContent(Id,R.SupplementaryContent.Images).bValid||
      (!R.bHasSupplementaryContent&&(!R.SupplementaryContent.Entries.IsEmpty()||!R.SupplementaryContent.Images.IsEmpty())))
  { return Fail(TEXT("Invalid trap or hazard Content.")); }
  Map.Add(Id,I);
 }
 Records=Values;Indices=MoveTemp(Map);return true;
}

bool FDnd5eTrapHazardCatalog::TryGetRecord(const FDnd5eRecordId& Id,FDnd5eTrapHazardRecord& Out) const
{
 Out={};const auto* Index=Indices.Find(Id);
 if (!Index) { return false; }
 Out=Records[*Index];return true;
}

TArray<FDnd5eRecordId> FDnd5eTrapHazardCatalog::QueryIds(const FString& Namespace,EDnd5eTrapHazardKind Kind) const
{
 TArray<FDnd5eRecordId> Out;
 for (const auto& R:Records)
 {
  if ((Namespace.IsEmpty()||R.Header.RecordId.DatasetNamespace==Namespace)&&
      (Kind==EDnd5eTrapHazardKind::Unspecified||Kind==R.Kind)) { Out.Add(R.Header.RecordId); }
 }
 return Out;
}

EDnd5eOptionMatchStatus FDnd5eTrapHazardCatalog::MatchSelector(const FString& Namespace,const FDnd5eRecordSelector& S,TArray<FDnd5eRecordId>& Candidates) const
{
 if (!Dnd5e::TrapsHazards::IsCategory(S.Category)) { Candidates.Reset();return EDnd5eOptionMatchStatus::UnsupportedCategory; }
 return Dnd5e::PublicationLookup::Match(Namespace,S,Candidates,S.Category,Dnd5e::TrapsHazards::TryMakeId,Records,Indices);
}

EDnd5eOptionMatchStatus FDnd5eTrapHazardCatalog::ResolveReference(const FString& Namespace,const FDnd5eReferenceContent& Ref,FDnd5eTrapHazardRecord& Out,TArray<FDnd5eRecordId>& Candidates) const
{
 const auto Category=Ref.bHasTargetRecordId?Ref.TargetRecordId.Category:Ref.TargetSelector.Category;
 if ((Ref.bHasTargetRecordId||Ref.bHasTargetSelector)&&!Dnd5e::TrapsHazards::IsCategory(Category))
 { Candidates.Reset();Out={};return EDnd5eOptionMatchStatus::UnsupportedCategory; }
 return Dnd5e::PublicationLookup::Resolve(Namespace,Ref,Out,Candidates,Category,Dnd5e::TrapsHazards::TryMakeId,*this);
}
