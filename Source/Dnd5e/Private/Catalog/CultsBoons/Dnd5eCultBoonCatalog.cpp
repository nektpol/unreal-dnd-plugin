// Developed by Neko Creative Technologies
#include "Catalog/CultsBoons/Dnd5eCultBoonCatalog.h"
#include "Content/Dnd5eContentValidationLibrary.h"
#include "Dnd5eTags.h"
#include "Records/Dnd5ePublicationLookup.h"
#include "Catalog/Options/Dnd5eOptionValidation.h"

bool FDnd5eCultBoonCatalog::ReplaceRecords(const TArray<FDnd5eCultBoonRecord>& Values,TArray<FDnd5eDiagnostic>& Issues)
{
 using namespace Dnd5e::PublicationLookup;
 Issues.Reset();
 TMap<FDnd5eRecordId,int32> Map;
 const FDnd5eRecordProvenance* Origin=nullptr;
 const auto Fail=[&](const TCHAR* Message)
 {
  auto& D=Issues.AddDefaulted_GetRef();
  D.Code=TEXT("Dnd5e.CultsBoons.InvalidCatalog");D.Severity=EDnd5eDiagnosticSeverity::Error;D.Message=Message;
  if (Origin) { D.RelativeFilePath=Origin->RelativeFilePath;D.JsonPointer=Origin->JsonPointer; }
  return false;
 };
 using Kind=EDnd5eCultBoonKind;
 using Dnd5e::CultsBoons::TryMakeId;
 if (Values.Num()>100000) { return Fail(TEXT("Cult and boon record limit exceeded.")); }
 for (int32 I=0;I<Values.Num();++I)
 {
  const auto& R=Values[I];const auto& Id=R.Header.RecordId;
  Origin=R.Header.Provenance.IsEmpty()?nullptr:&R.Header.Provenance[0];
  FDnd5eRecordId Expected;
  if (!TryMakeId(Id.DatasetNamespace,R.Identity,Expected)||Expected!=Id||Map.Contains(Id)||!Origin||
      !Same(Origin->SourceId,R.Identity.SourceId)||R.Header.DisplayName.TrimStartAndEnd().IsEmpty())
  { return Fail(TEXT("Invalid or duplicate cult or boon identity.")); }
  const bool bCult=Id.Category==Dnd5e::Category::Cult;
  if (R.Kind!=(bCult?Kind::Cult:Kind::Boon)||R.Classification.TrimStartAndEnd().IsEmpty()||
      (bCult?!R.AbilityAdjustment.IsEmpty():!R.Goal.IsEmpty()||!R.TypicalCultists.IsEmpty()))
  { return Fail(TEXT("Inconsistent cult or boon classification or fields.")); }
  for (const auto* ValuesToCheck:{&R.Goal,&R.TypicalCultists,&R.AbilityAdjustment,&R.SignatureSpells})
  {
   if (!ValuesToCheck->IsEmpty()&&!Dnd5e::OptionValidation::Inlines(Id,*ValuesToCheck))
   { return Fail(TEXT("Invalid cult or boon inline content.")); }
  }
  if (R.Description.IsEmpty()||!UDnd5eContentValidationLibrary::ValidateContent(Id,R.Description).bValid)
  { return Fail(TEXT("Expected a nonempty, valid description.")); }
  for (const auto& Citation:R.OtherSources)
  { if (Citation.SourceId.TrimStartAndEnd().IsEmpty()) { return Fail(TEXT("Missing additional source.")); } }
  Map.Add(Id,I);
 }
 TMap<FDnd5eRecordId,TArray<FDnd5eRecordId>> Previous;
 for (const auto& R:Values)
 {
  Origin=&R.Header.Provenance[0];const auto& Id=R.Header.RecordId;
  if (R.Reprints.Num()>1024) { return Fail(TEXT("Reprint limit exceeded.")); }
  TSet<FDnd5eRecordId> Seen;
  for (const auto& Link:R.Reprints)
  {
   FDnd5eRecordId Target;
   if (!TryMakeId(Id.DatasetNamespace,Link.Target,Target)||Target==Id)
   { return Fail(TEXT("Invalid cult or boon reprint.")); }
   if (Map.Contains(Target)&&!Seen.Contains(Target)) { Previous.FindOrAdd(Target).Add(Id);Seen.Add(Target); }
  }
 }
 Records=Values;Indices=MoveTemp(Map);PriorPrintings=MoveTemp(Previous);return true;
}

TArray<FDnd5eRecordId> FDnd5eCultBoonCatalog::FindPriorPrintings(const FDnd5eRecordId& Id) const
{ return PriorPrintings.FindRef(Id); }

bool FDnd5eCultBoonCatalog::TryGetRecord(const FDnd5eRecordId& Id,FDnd5eCultBoonRecord& Out) const
{
 Out={};const auto* Index=Indices.Find(Id);
 if (!Index) { return false; }
 Out=Records[*Index];return true;
}

TArray<FDnd5eRecordId> FDnd5eCultBoonCatalog::QueryIds(const FString& Namespace,EDnd5eCultBoonKind Kind) const
{
 TArray<FDnd5eRecordId> Out;
 for (const auto& R:Records)
 {
  if ((Namespace.IsEmpty()||R.Header.RecordId.DatasetNamespace==Namespace)&&
      (Kind==EDnd5eCultBoonKind::Unspecified||Kind==R.Kind)) { Out.Add(R.Header.RecordId); }
 }
 return Out;
}

EDnd5eOptionMatchStatus FDnd5eCultBoonCatalog::MatchSelector(const FString& Namespace,const FDnd5eRecordSelector& S,TArray<FDnd5eRecordId>& Candidates) const
{
 if (!Dnd5e::CultsBoons::IsCategory(S.Category)) { Candidates.Reset();return EDnd5eOptionMatchStatus::UnsupportedCategory; }
 return Dnd5e::PublicationLookup::Match(Namespace,S,Candidates,S.Category,Dnd5e::CultsBoons::TryMakeId,Records,Indices);
}

EDnd5eOptionMatchStatus FDnd5eCultBoonCatalog::ResolveReference(const FString& Namespace,const FDnd5eReferenceContent& Ref,FDnd5eCultBoonRecord& Out,TArray<FDnd5eRecordId>& Candidates) const
{
 const auto Category=Ref.bHasTargetRecordId?Ref.TargetRecordId.Category:Ref.TargetSelector.Category;
 if ((Ref.bHasTargetRecordId||Ref.bHasTargetSelector)&&!Dnd5e::CultsBoons::IsCategory(Category))
 { Candidates.Reset();Out={};return EDnd5eOptionMatchStatus::UnsupportedCategory; }
 return Dnd5e::PublicationLookup::Resolve(Namespace,Ref,Out,Candidates,Category,Dnd5e::CultsBoons::TryMakeId,*this);
}
