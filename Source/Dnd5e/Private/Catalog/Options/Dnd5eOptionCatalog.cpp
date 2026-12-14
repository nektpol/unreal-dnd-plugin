#include "Catalog/Options/Dnd5eOptionCatalog.h"
#include "Catalog/Options/Dnd5eOptionValidation.h"
#include "Content/Dnd5eContentValidationLibrary.h"
#include "Dnd5eTags.h"
namespace
{
 bool Same(const FString& A,const FString& B) { return A.TrimStartAndEnd().Equals(B.TrimStartAndEnd(),ESearchCase::IgnoreCase); }

}
bool FDnd5eOptionCatalog::ReplaceRecords(const TArray<FDnd5eCharacterOption>& Values,TArray<FDnd5eDiagnostic>& Issues)
{
 Issues.Reset();TMap<FDnd5eRecordId,int32> Map;const FDnd5eRecordProvenance* Origin=nullptr;
 const auto Fail=[&](const TCHAR* Message)
 { auto& D=Issues.AddDefaulted_GetRef();D.Code=TEXT("Dnd5e.Options.InvalidCatalog");D.Severity=EDnd5eDiagnosticSeverity::Error;D.Message=Message;if (Origin) { D.RelativeFilePath=Origin->RelativeFilePath;D.JsonPointer=Origin->JsonPointer; } return false; };
 if (Values.Num()>100000) { return Fail(TEXT("Option catalog record limit exceeded.")); }
 for (int32 I=0;I<Values.Num();++I)
 {
  const auto& R=Values[I];const auto& Id=R.Header.RecordId;FDnd5eRecordId Expected;Origin=R.Header.Provenance.IsEmpty()?nullptr:&R.Header.Provenance[0];
  if (!Dnd5e::Options::TryMakeId(Id.DatasetNamespace,R.Identity,Expected)||Expected!=Id||Map.Contains(Id)||R.Header.DisplayName.TrimStartAndEnd().IsEmpty()||!Origin||!Same(Origin->SourceId,R.Identity.SourceId)) { return Fail(TEXT("Invalid or duplicate option identity.")); }
  const bool bCreation = R.Identity.Category == Dnd5e::Category::CharacterOption;
  const bool bHasTypes = !R.CreationTypes.IsEmpty();
  if (bCreation != bHasTypes || R.CreationTypes.Num() > 1024 ||
      R.CreationTypes.ContainsByPredicate([](const FString& Type){ return Type.TrimStartAndEnd().IsEmpty(); }))
  { return Fail(TEXT("Character creation options require nonempty type codes exclusive to this category.")); }
  if ((!R.bHasRepeatable&&R.bRepeatable)||(R.bHasResourceAmount&&R.ResourceAmount<0)||(R.bHasResourceRange&&(R.ResourceMinimum<0||R.ResourceMaximum<R.ResourceMinimum))||
   (R.bIsGeneratedVersion&&(!Dnd5e::Options::IsCategory(R.VersionParent.Category)||R.VersionParent.DatasetNamespace!=Id.DatasetNamespace||R.VersionParent.Category!=Id.Category||R.VersionParent==Id))) { return Fail(TEXT("Invalid option presence, resource cost or version parent.")); }
  if (!UDnd5eContentValidationLibrary::ValidateContent(Id,R.Description).bValid||!UDnd5eContentValidationLibrary::ValidateContent(Id,R.SupplementaryContent.Entries).bValid||!UDnd5eContentValidationLibrary::ValidateContent(Id,R.SupplementaryContent.Images).bValid) { return Fail(TEXT("Invalid option Content.")); }
  if (!Dnd5e::Grants::ValidateSpellGrants(R.AdditionalSpells)||!Dnd5e::Grants::ValidateProgressions(R.GrantProgressions)) { return Fail(TEXT("Invalid option spell grants or progression.")); }
  if (!Dnd5e::OptionValidation::ValidateDeclarations(R,Fail)) { return false; }
  Map.Add(Id,I);
 }
 Records=Values;Indices=MoveTemp(Map);return true;
}
bool FDnd5eOptionCatalog::TryGetRecord(const FDnd5eRecordId& Id,FDnd5eCharacterOption& Out) const
{ Out={};if (const auto* At=Indices.Find(Id)) { Out=Records[*At];return true; } return false; }
TArray<FDnd5eRecordId> FDnd5eOptionCatalog::QueryIds(const FString& Namespace,FGameplayTag Category) const
{
 TArray<FDnd5eRecordId> Out;for (const auto& R:Records) { if ((Namespace.IsEmpty()||R.Header.RecordId.DatasetNamespace==Namespace)&&(!Category.IsValid()||R.Identity.Category==Category)) { Out.Add(R.Header.RecordId); } }return Out;
}
TArray<FDnd5eRecordId> FDnd5eOptionCatalog::QueryProgression(const FString& Namespace,const FDnd5eGrantProgression& P) const
{
 TArray<FDnd5eRecordId> Out;if (!Dnd5e::Grants::ValidateProgressions({P})||!Dnd5e::Options::IsCategory(P.Category)) { return Out; }
 for (const auto& R:Records)
 {
  if (R.Header.RecordId.DatasetNamespace!=Namespace||R.Identity.Category!=P.Category) { continue; }
  const bool Match=P.Category==Dnd5e::Category::Feat?P.Filters.Contains(R.FeatCategory):P.Filters.ContainsByPredicate([&](const auto& V){return R.FeatureTypes.Contains(V);});
  if (Match) { Out.Add(R.Header.RecordId); }
 }return Out;
}
EDnd5eOptionMatchStatus FDnd5eOptionCatalog::MatchSelector(const FString& Namespace,const FDnd5eRecordSelector& S,TArray<FDnd5eRecordId>& Candidates) const
{
 Candidates.Reset();if (!Dnd5e::Options::IsCategory(S.Category)) { return EDnd5eOptionMatchStatus::UnsupportedCategory; }
 if (Namespace.TrimStartAndEnd().IsEmpty()||S.Name.TrimStartAndEnd().IsEmpty()||S.Qualifier.IsValid()||(S.bHasSource&&S.SourceId.TrimStartAndEnd().IsEmpty())) { return EDnd5eOptionMatchStatus::InvalidInput; }
 for (const auto& R:Records) { if (R.Header.RecordId.DatasetNamespace==Namespace&&R.Identity.Category==S.Category&&Same(S.Name,R.Identity.Name)&&(!S.bHasSource||Same(S.SourceId,R.Identity.SourceId))) { Candidates.Add(R.Header.RecordId); } }
 if (!S.bHasSource) { return EDnd5eOptionMatchStatus::MissingSource; }
 return Candidates.IsEmpty()?EDnd5eOptionMatchStatus::NoMatch:Candidates.Num()==1?EDnd5eOptionMatchStatus::Matched:EDnd5eOptionMatchStatus::Ambiguous;
}
EDnd5eOptionMatchStatus FDnd5eOptionCatalog::ResolveReference(const FString& Namespace,const FDnd5eReferenceContent& Ref,FDnd5eCharacterOption& Out,TArray<FDnd5eRecordId>& Candidates) const
{
 Out={};Candidates.Reset();
 if (Ref.bHasTargetRecordId)
 {
  if (!Dnd5e::Options::IsCategory(Ref.TargetRecordId.Category)) { return EDnd5eOptionMatchStatus::UnsupportedCategory; }
  FDnd5eRecordId Expected;if (Ref.TargetRecordId.DatasetNamespace!=Namespace||(Ref.bHasTargetSelector&&(!Dnd5e::Options::TryMakeId(Namespace,Ref.TargetSelector,Expected)||Expected!=Ref.TargetRecordId))) { return EDnd5eOptionMatchStatus::InvalidInput; }
  if (!TryGetRecord(Ref.TargetRecordId,Out)) { return EDnd5eOptionMatchStatus::NoMatch; }Candidates.Add(Ref.TargetRecordId);return EDnd5eOptionMatchStatus::Matched;
 }
 if (!Ref.bHasTargetSelector) { return EDnd5eOptionMatchStatus::InvalidInput; }
 auto Status=MatchSelector(Namespace,Ref.TargetSelector,Candidates);if (Status==EDnd5eOptionMatchStatus::Matched) { TryGetRecord(Candidates[0],Out); }return Status;
}
