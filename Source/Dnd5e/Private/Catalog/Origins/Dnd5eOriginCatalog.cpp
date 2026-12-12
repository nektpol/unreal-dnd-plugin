#include "Catalog/Origins/Dnd5eOriginCatalog.h"
#include "Catalog/Options/Dnd5eOptionValidation.h"
#include "Content/Dnd5eContentValidationLibrary.h"
#include "Dnd5eTags.h"
namespace
{
 bool Same(const FString& A,const FString& B) { return A.TrimStartAndEnd().Equals(B.TrimStartAndEnd(),ESearchCase::IgnoreCase); }

}
bool FDnd5eOriginCatalog::ReplaceRecords(const TArray<FDnd5eOriginRecord>& Values,TArray<FDnd5eDiagnostic>& Issues)
{
 Issues.Reset();TMap<FDnd5eRecordId,int32> Map;const FDnd5eRecordProvenance* Origin=nullptr;
 const auto Fail=[&](const TCHAR* Message)
 { auto& D=Issues.AddDefaulted_GetRef();D.Code=TEXT("Dnd5e.Origins.InvalidCatalog");D.Severity=EDnd5eDiagnosticSeverity::Error;D.Message=Message;if (Origin) { D.RelativeFilePath=Origin->RelativeFilePath;D.JsonPointer=Origin->JsonPointer; } return false; };
 if (Values.Num()>100000) { return Fail(TEXT("Origin catalog record limit exceeded.")); }
 for (int32 I=0;I<Values.Num();++I)
 {
  const auto& R=Values[I];const auto& Id=R.Header.RecordId;FDnd5eRecordId Expected;Origin=R.Header.Provenance.IsEmpty()?nullptr:&R.Header.Provenance[0];
  if (!Dnd5e::Origins::TryMakeId(Id.DatasetNamespace,R.Identity,Expected)||Expected!=Id||Map.Contains(Id)||R.Header.DisplayName.TrimStartAndEnd().IsEmpty()||!Origin||!Same(Origin->SourceId,R.Identity.SourceId)) { return Fail(TEXT("Invalid or duplicate origin identity.")); }
  if (R.bIsGeneratedVersion&&(R.VersionParent.DatasetNamespace!=Id.DatasetNamespace||R.VersionParent.Category!=Id.Category||R.VersionParent==Id)) { return Fail(TEXT("Invalid origin version parent.")); }
  if (R.bIsSubspecies&&(Id.Category!=Dnd5e::Category::Species||R.ParentSpecies.Category!=Id.Category||R.ParentSpecies.DatasetNamespace!=Id.DatasetNamespace||R.ParentSpecies==Id)) { return Fail(TEXT("Invalid parent species.")); }
  if ((!R.bIsSubspecies&&(!R.SubspeciesName.IsEmpty()||R.ParentSpecies.Category.IsValid()))||(!R.bIsGeneratedVersion&&R.VersionParent.Category.IsValid())) { return Fail(TEXT("Unexpected origin parent.")); }
  if (!R.bHasSupplementaryContent&&(!R.SupplementaryContent.Entries.IsEmpty()||!R.SupplementaryContent.Images.IsEmpty())) { return Fail(TEXT("Undeclared supplementary content.")); }
  int32 Previous=INDEX_NONE;
  for (int32 Index:R.FeatureBlockIndices)
  {
   if (!R.Description.IsValidIndex(Index)||Index<=Previous) { return Fail(TEXT("Invalid feature block index.")); }
   Previous=Index;
  }
  const auto& T=R.Species;
  if (T.MatureYears < -1||T.MaximumYears < -1||(T.MaximumYears>=0&&T.MatureYears>T.MaximumYears)||T.BaseHeightInches < -1||T.BaseWeightPounds < -1) { return Fail(TEXT("Invalid species measurements.")); }
  if (T.Pronunciation.Kind!=EDnd5eMediaReferenceKind::Unspecified&&(T.Pronunciation.Kind!=EDnd5eMediaReferenceKind::DatasetRelative||!Dnd5eMedia::IsDatasetRelativePath(T.Pronunciation.RelativePath))) { return Fail(TEXT("Invalid pronunciation path.")); }
  for (auto Size:T.Sizes) { if (Size<EDnd5eSize::Tiny||Size>EDnd5eSize::Gargantuan) { return Fail(TEXT("Invalid species size.")); } }
  for (const auto& Speed:T.Speeds)
  {
   const auto& N=Speed.Distance.Amount;
   if (Speed.Mode.IsEmpty()||(Speed.bEqualsWalk?Speed.Mode==TEXT("walk"):Speed.Distance.Unit!=EDnd5eDistanceUnit::Feet||!((N.Kind==EDnd5eNumberKind::Integer&&N.Integer>=0)||(N.Kind==EDnd5eNumberKind::Decimal&&FMath::IsFinite(N.Decimal)&&N.Decimal>=0)))) { return Fail(TEXT("Invalid movement speed.")); }
  }
  for (const auto& Choice:R.FeatAlternatives)
  {
   if (!Choice.Fixed.Category.IsValid()&&(!Choice.Fixed.Name.IsEmpty()||Choice.Fixed.bHasSource||Choice.Fixed.Qualifier.IsValid())) { return Fail(TEXT("Incomplete fixed feat selector.")); }
   for (const auto& Code:Choice.Categories) { if (Code.TrimStartAndEnd().IsEmpty()) { return Fail(TEXT("Empty feat category.")); } }
   FDnd5eRecordId Target;
   if (Choice.Count<1||Choice.Count>1024||(Choice.Fixed.Category.IsValid()&&(Choice.Fixed.Category!=Dnd5e::Category::Feat||!Choice.Categories.IsEmpty()||Choice.Count!=1||!Dnd5e::Options::TryMakeId(Id.DatasetNamespace,Choice.Fixed,Target)))) { return Fail(TEXT("Invalid feat choice.")); }
  }
  if (!UDnd5eContentValidationLibrary::ValidateContent(Id,T.SizeDescription).bValid||!Dnd5e::Grants::ValidateEquipment(R.StartingEquipment)) { return Fail(TEXT("Invalid size or starting equipment.")); }
  if (!UDnd5eContentValidationLibrary::ValidateContent(Id,R.Description).bValid||!UDnd5eContentValidationLibrary::ValidateContent(Id,R.SupplementaryContent.Entries).bValid||!UDnd5eContentValidationLibrary::ValidateContent(Id,R.SupplementaryContent.Images).bValid) { return Fail(TEXT("Invalid origin Content.")); }
  if (!Dnd5e::Grants::ValidateSpellGrants(R.AdditionalSpells)) { return Fail(TEXT("Invalid spell grants.")); }
  if (!Dnd5e::OptionValidation::ValidateDeclarations(R,Fail,true)) { return false; }
  Map.Add(Id,I);
 }
 for (const auto& R:Values)
 {
  Origin=&R.Header.Provenance[0];
  if (R.bIsSubspecies&&(!Map.Contains(R.ParentSpecies)||Values[Map[R.ParentSpecies]].bIsSubspecies||Values[Map[R.ParentSpecies]].bIsGeneratedVersion)) { return Fail(TEXT("Subspecies requires its base species.")); }
  if (R.bIsGeneratedVersion&&(!Map.Contains(R.VersionParent)||Values[Map[R.VersionParent]].bIsGeneratedVersion)) { return Fail(TEXT("Version requires its original record.")); }
 }
 Records=Values;Indices=MoveTemp(Map);return true;
}
bool FDnd5eOriginCatalog::TryGetRecord(const FDnd5eRecordId& Id,FDnd5eOriginRecord& Out) const
{ Out={};if (const auto* At=Indices.Find(Id)) { Out=Records[*At];return true; } return false; }
TArray<FDnd5eRecordId> FDnd5eOriginCatalog::QueryIds(const FString& Namespace,FGameplayTag Category) const
{
 TArray<FDnd5eRecordId> Out;for (const auto& R:Records) { if ((Namespace.IsEmpty()||R.Header.RecordId.DatasetNamespace==Namespace)&&(!Category.IsValid()||R.Identity.Category==Category)) { Out.Add(R.Header.RecordId); } }return Out;
}
EDnd5eOptionMatchStatus FDnd5eOriginCatalog::MatchSelector(const FString& Namespace,const FDnd5eRecordSelector& S,TArray<FDnd5eRecordId>& Candidates) const
{
 Candidates.Reset();if (!Dnd5e::Origins::IsCategory(S.Category)) { return EDnd5eOptionMatchStatus::UnsupportedCategory; }
 if (Namespace.TrimStartAndEnd().IsEmpty()||S.Name.TrimStartAndEnd().IsEmpty()||S.Qualifier.IsValid()||(S.bHasSource&&S.SourceId.TrimStartAndEnd().IsEmpty())) { return EDnd5eOptionMatchStatus::InvalidInput; }
 for (const auto& R:Records) { if (R.Header.RecordId.DatasetNamespace==Namespace&&R.Identity.Category==S.Category&&Same(S.Name,R.Identity.Name)&&(!S.bHasSource||Same(S.SourceId,R.Identity.SourceId))) { Candidates.Add(R.Header.RecordId); } }
 if (!S.bHasSource) { return EDnd5eOptionMatchStatus::MissingSource; }
 return Candidates.IsEmpty()?EDnd5eOptionMatchStatus::NoMatch:Candidates.Num()==1?EDnd5eOptionMatchStatus::Matched:EDnd5eOptionMatchStatus::Ambiguous;
}
EDnd5eOptionMatchStatus FDnd5eOriginCatalog::ResolveReference(const FString& Namespace,const FDnd5eReferenceContent& Ref,FDnd5eOriginRecord& Out,TArray<FDnd5eRecordId>& Candidates) const
{
 Out={};Candidates.Reset();
 if (Ref.bHasTargetRecordId)
 {
  if (!Dnd5e::Origins::IsCategory(Ref.TargetRecordId.Category)) { return EDnd5eOptionMatchStatus::UnsupportedCategory; }
  FDnd5eRecordId Expected;if (Ref.TargetRecordId.DatasetNamespace!=Namespace||(Ref.bHasTargetSelector&&(!Dnd5e::Origins::TryMakeId(Namespace,Ref.TargetSelector,Expected)||Expected!=Ref.TargetRecordId))) { return EDnd5eOptionMatchStatus::InvalidInput; }
  if (!TryGetRecord(Ref.TargetRecordId,Out)) { return EDnd5eOptionMatchStatus::NoMatch; }Candidates.Add(Ref.TargetRecordId);return EDnd5eOptionMatchStatus::Matched;
 }
 if (!Ref.bHasTargetSelector) { return EDnd5eOptionMatchStatus::InvalidInput; }
 auto Status=MatchSelector(Namespace,Ref.TargetSelector,Candidates);if (Status==EDnd5eOptionMatchStatus::Matched) { TryGetRecord(Candidates[0],Out); }return Status;
}
