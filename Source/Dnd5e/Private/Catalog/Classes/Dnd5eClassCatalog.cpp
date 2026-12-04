#include "Catalog/Classes/Dnd5eClassCatalog.h"
#include "Content/Dnd5eContentValidationLibrary.h"
#include "Dnd5eTags.h"

namespace
{
 bool Same(const FString& A, const FString& B) { return A.TrimStartAndEnd().Equals(B.TrimStartAndEnd(), ESearchCase::IgnoreCase); }
 bool Matches(const FDnd5eRecordSelector& Request, const FDnd5eRecordSelector& Actual)
 {
  if (Request.Category != Actual.Category || !Same(Request.Name, Actual.Name) || (Request.bHasSource && !Same(Request.SourceId, Actual.SourceId))) { return false; }
  if (const auto* Q = Request.Qualifier.GetPtr<FDnd5eClassFeatureSelector>())
  {
   const auto* A = Actual.Qualifier.GetPtr<FDnd5eClassFeatureSelector>();
   return A && Same(Q->ClassName, A->ClassName) && Q->Level == A->Level && (!Q->bHasClassSource || Same(Q->ClassSourceId, A->ClassSourceId));
  }
  if (const auto* Q = Request.Qualifier.GetPtr<FDnd5eSubclassFeatureSelector>())
  {
   const auto* A = Actual.Qualifier.GetPtr<FDnd5eSubclassFeatureSelector>();
   return A && Same(Q->ClassFeature.ClassName, A->ClassFeature.ClassName) && Q->ClassFeature.Level == A->ClassFeature.Level && Same(Q->SubclassShortName, A->SubclassShortName) &&
    (!Q->ClassFeature.bHasClassSource || Same(Q->ClassFeature.ClassSourceId, A->ClassFeature.ClassSourceId)) && (!Q->bHasSubclassSource || Same(Q->SubclassSourceId, A->SubclassSourceId));
  }
  if (const auto* Q = Request.Qualifier.GetPtr<FDnd5eSubclassSelector>())
  {
   const auto* A = Actual.Qualifier.GetPtr<FDnd5eSubclassSelector>();
   return A && Same(Q->ClassName, A->ClassName) && (!Q->bHasClassSource || Same(Q->ClassSourceId, A->ClassSourceId));
  }
  return !Request.Qualifier.IsValid() && !Actual.Qualifier.IsValid();
 }
}

bool FDnd5eClassCatalog::ReplaceRecords(const TArray<FDnd5eClassRecord>& Values, TArray<FDnd5eDiagnostic>& Diagnostics)
{
 Diagnostics.Reset(); TMap<FDnd5eRecordId, int32> Candidate; const FDnd5eRecordProvenance* Origin=nullptr;
 const auto Fail = [&Diagnostics,&Origin](const TCHAR* Message)
 { auto& D = Diagnostics.AddDefaulted_GetRef(); D.Severity = EDnd5eDiagnosticSeverity::Error; D.Code = TEXT("Dnd5e.Classes.InvalidCatalog"); D.Message = Message; if (Origin) { D.RelativeFilePath=Origin->RelativeFilePath; D.JsonPointer=Origin->JsonPointer; } return false; };
 if (Values.Num() > 100000) { return Fail(TEXT("Class catalog row limit exceeded.")); }
 for (int32 Index = 0; Index < Values.Num(); ++Index)
 {
  const auto& R = Values[Index]; FDnd5eRecordId Id; Origin=R.Header.Provenance.IsEmpty()?nullptr:&R.Header.Provenance[0];
  if (!Dnd5e::Classes::TryMakeId(R.Header.RecordId.DatasetNamespace, R.Identity, Id) || Id != R.Header.RecordId ||
   R.Header.DisplayName.TrimStartAndEnd().IsEmpty() || R.Header.Provenance.IsEmpty() || !Same(R.Identity.SourceId, R.Header.Provenance[0].SourceId)) { return Fail(TEXT("Invalid qualified class identity.")); }
  if (Candidate.Contains(Id)) { return Fail(TEXT("Duplicate qualified class identity.")); }
  int32 ExpectedLevel=0;
  if (const auto* F=R.Identity.Qualifier.GetPtr<FDnd5eClassFeatureSelector>()) { ExpectedLevel=F->Level; }
  if (const auto* F=R.Identity.Qualifier.GetPtr<FDnd5eSubclassFeatureSelector>()) { ExpectedLevel=F->ClassFeature.Level; }
  if (R.Level!=ExpectedLevel || (R.bHasResourceAmount && R.ResourceAmount<0) || (R.bHasResourceRange && (R.ResourceMinimum<0 || R.ResourceMaximum<R.ResourceMinimum))) { return Fail(TEXT("Invalid feature level or resource cost.")); }
  if (!Dnd5e::Grants::ValidatePrimaryAbilities(R.PrimaryAbilities)||!Dnd5e::Grants::ValidateProficiencies(R.StartingProficiencies)||
   !Dnd5e::Grants::ValidateProficiencies(R.MulticlassProficiencies)||!Dnd5e::Grants::ValidateRequirements(R.MulticlassRequirements)||!Dnd5e::Grants::ValidateProgressions(R.GrantProgressions)||
   (!R.bHasStartingProficiencies&&!R.StartingProficiencies.IsEmpty())||
   (!R.bHasMulticlassRequirements&&(!R.MulticlassRequirements.AllOf.IsEmpty()||!R.MulticlassRequirements.AnyGroups.IsEmpty()||!R.MulticlassRequirements.Entries.IsEmpty()))||(!R.bHasMulticlassing&&(R.bHasMulticlassRequirements||!R.MulticlassProficiencies.IsEmpty())))
  { return Fail(TEXT("Invalid ability, proficiency or grant progression declaration.")); }
  if (!UDnd5eContentValidationLibrary::ValidateContent(Id,R.MulticlassRequirements.Entries).bValid) { return Fail(TEXT("Invalid multiclass requirement Content.")); }
  for (const auto* Grants:{&R.StartingProficiencies,&R.MulticlassProficiencies})
  {
   for (const auto& G:*Grants) { for (const auto& D:G.Display)
   {
    FDnd5eContentBlock Block;Block.Kind=Dnd5e::Content::Block::Paragraph;FDnd5eParagraphContent P;P.Inlines=D.Display;Block.Payload=FInstancedStruct::Make<FDnd5eParagraphContent>(P);
    if (!UDnd5eContentValidationLibrary::ValidateContent(Id,{Block}).bValid) { return Fail(TEXT("Invalid proficiency display Content.")); }
   } }
  }
  if (!Dnd5e::Grants::ValidateEquipment(R.StartingEquipment)||!Dnd5e::Grants::ValidateSpellGrants(R.AdditionalSpells)||!Dnd5e::Grants::ValidateFixedSpells(R.FixedKnownSpells))
  { return Fail(TEXT("Invalid equipment or additional-spell declaration.")); }
  if (!R.bHasStartingEquipment&&(!R.StartingEquipment.Choices.IsEmpty()||!R.StartingEquipment.DefaultDescription.IsEmpty()||!R.StartingEquipment.Entries.IsEmpty()||R.StartingEquipment.bHasGoldAlternative||R.StartingEquipment.bHasAdditionalFromBackground))
  { return Fail(TEXT("Starting equipment values require their presence flag.")); }
  if ((!R.bHasIsReprinted&&R.bIsReprinted)||(!R.bHasFixedSpellsAllowLowerLevel&&R.bFixedSpellsAllowLowerLevel)) { return Fail(TEXT("Inconsistent class declaration presence flags.")); }
  if (!UDnd5eContentValidationLibrary::ValidateContent(Id,R.StartingEquipment.DefaultDescription).bValid||!UDnd5eContentValidationLibrary::ValidateContent(Id,R.StartingEquipment.Entries).bValid)
  { return Fail(TEXT("Invalid starting equipment Content.")); }
  if (R.StartingEquipment.bHasGoldAlternative)
  {
   FDnd5eContentBlock Block;Block.Kind=Dnd5e::Content::Block::Paragraph;FDnd5eParagraphContent P;P.Inlines=R.StartingEquipment.GoldAlternative;Block.Payload=FInstancedStruct::Make<FDnd5eParagraphContent>(P);
   if (!UDnd5eContentValidationLibrary::ValidateContent(Id,{Block}).bValid) { return Fail(TEXT("Invalid gold alternative Content.")); }
  }
  for (const auto& Citation:R.OtherSources)
  { if (Citation.SourceId.TrimStartAndEnd().IsEmpty()) { return Fail(TEXT("Invalid class publication citation.")); } }
  for (const auto& P:R.Progressions)
  {
   if (P.Field.IsEmpty() || P.Values.Num()>20) { return Fail(TEXT("Invalid progression declaration.")); }
   for (const auto& V:P.Values)
   {
    if (!((V.Kind==EDnd5eNumberKind::Integer && V.Integer>=0) || (V.Kind==EDnd5eNumberKind::Decimal && FMath::IsFinite(V.Decimal) && V.Decimal>=0))) { return Fail(TEXT("Invalid progression value.")); }
   }
  }
  if (!UDnd5eContentValidationLibrary::ValidateContent(Id, R.Description).bValid || !UDnd5eContentValidationLibrary::ValidateContent(Id, R.LevelTables).bValid ||
   (R.bHasSupplementaryContent && (!UDnd5eContentValidationLibrary::ValidateContent(Id, R.SupplementaryContent.Entries).bValid || !UDnd5eContentValidationLibrary::ValidateContent(Id, R.SupplementaryContent.Images).bValid))) { return Fail(TEXT("Invalid class Content.")); }
  for (const auto& Link : R.Features)
  {
   FDnd5eRecordId Expected;
   if (!Dnd5e::Classes::TryMakeId(Id.DatasetNamespace, Link.EffectiveSelector, Expected) || Expected != Link.TargetId) { return Fail(TEXT("Invalid feature link identity.")); }
  }
  Candidate.Add(Id, Index);
 }
 Records = Values; Indices = MoveTemp(Candidate); return true;
}

bool FDnd5eClassCatalog::TryGetRecord(const FDnd5eRecordId& Id, FDnd5eClassRecord& Out) const
{ Out = {}; const auto* Index = Indices.Find(Id); if (!Index) { return false; } Out = Records[*Index]; return true; }
TArray<FDnd5eRecordId> FDnd5eClassCatalog::QueryIds(const FString& DatasetNamespace, FGameplayTag Category) const
{
 TArray<FDnd5eRecordId> Out;
 for (const auto& R : Records) { if ((DatasetNamespace.IsEmpty() || R.Header.RecordId.DatasetNamespace.Equals(DatasetNamespace, ESearchCase::CaseSensitive)) && (!Category.IsValid() || R.Header.RecordId.Category == Category)) { Out.Add(R.Header.RecordId); } }
 return Out;
}
EDnd5eClassMatchStatus FDnd5eClassCatalog::MatchSelector(const FString& DatasetNamespace, const FDnd5eRecordSelector& Selector, TArray<FDnd5eRecordId>& Candidates) const
{
 Candidates.Reset(); if (!Dnd5e::Classes::IsCategory(Selector.Category)) { return EDnd5eClassMatchStatus::UnsupportedCategory; }
 if (DatasetNamespace.TrimStartAndEnd().IsEmpty() || Selector.Name.TrimStartAndEnd().IsEmpty()) { return EDnd5eClassMatchStatus::InvalidInput; }
 FDnd5eRecordSelector Probe=Selector;
 if (!Probe.bHasSource) { Probe.bHasSource=true; Probe.SourceId=TEXT("probe"); }
 if (auto* F=Probe.Qualifier.GetMutablePtr<FDnd5eClassFeatureSelector>()) { if (!F->bHasClassSource) { F->bHasClassSource=true; F->ClassSourceId=TEXT("probe"); } }
 if (auto* S=Probe.Qualifier.GetMutablePtr<FDnd5eSubclassFeatureSelector>())
 {
  if (!S->ClassFeature.bHasClassSource) { S->ClassFeature.bHasClassSource=true; S->ClassFeature.ClassSourceId=TEXT("probe"); }
  if (!S->bHasSubclassSource) { S->bHasSubclassSource=true; S->SubclassSourceId=TEXT("probe"); }
 }
 if (auto* P=Probe.Qualifier.GetMutablePtr<FDnd5eSubclassSelector>()) { if (!P->bHasClassSource) { P->bHasClassSource=true; P->ClassSourceId=TEXT("probe"); } }
 FDnd5eRecordId Id;
 if (!Dnd5e::Classes::TryMakeId(DatasetNamespace,Probe,Id)) { return EDnd5eClassMatchStatus::InvalidInput; }
 const bool Complete = Dnd5e::Classes::TryMakeId(DatasetNamespace, Selector, Id);
 if (Complete && Indices.Contains(Id)) { Candidates.Add(Id); return EDnd5eClassMatchStatus::Matched; }
 if ((Selector.Category == Dnd5e::Category::Class && Selector.Qualifier.IsValid()) ||
  (Selector.Category == Dnd5e::Category::Subclass && !Selector.Qualifier.GetPtr<FDnd5eSubclassSelector>()) ||
  (Selector.Category == Dnd5e::Category::ClassFeature && !Selector.Qualifier.GetPtr<FDnd5eClassFeatureSelector>()) ||
  (Selector.Category == Dnd5e::Category::SubclassFeature && !Selector.Qualifier.GetPtr<FDnd5eSubclassFeatureSelector>())) { return EDnd5eClassMatchStatus::InvalidInput; }
 for (const auto& R : Records)
 {
  auto Actual=R.Identity;
  if (Selector.Category==Dnd5e::Category::Subclass && Same(Selector.Name,R.Header.DisplayName)) { Actual.Name=R.Header.DisplayName; }
  if (R.Header.RecordId.DatasetNamespace.Equals(DatasetNamespace, ESearchCase::CaseSensitive) && Matches(Selector,Actual)) { Candidates.Add(R.Header.RecordId); }
 }
 if (!Complete) { return EDnd5eClassMatchStatus::MissingSource; }
 return Candidates.Num()==1?EDnd5eClassMatchStatus::Matched:Candidates.IsEmpty()?EDnd5eClassMatchStatus::NoMatch:EDnd5eClassMatchStatus::Ambiguous;
}
EDnd5eClassMatchStatus FDnd5eClassCatalog::ResolveReference(const FString& DatasetNamespace, const FDnd5eReferenceContent& Reference, bool bApplyFeatureUidDefaults, FDnd5eClassRecord& Out, TArray<FDnd5eRecordId>& Candidates) const
{
 Out = {}; Candidates.Reset();
 if (Reference.bHasTargetRecordId)
 {
  if (!Dnd5e::Classes::IsCategory(Reference.TargetRecordId.Category)) { return EDnd5eClassMatchStatus::UnsupportedCategory; }
  if (!Reference.TargetRecordId.DatasetNamespace.Equals(DatasetNamespace, ESearchCase::CaseSensitive)) { return EDnd5eClassMatchStatus::InvalidInput; }
  if (Reference.bHasTargetSelector)
  {
   FDnd5eRecordId Expected;
   if (!Dnd5e::Classes::TryMakeId(DatasetNamespace, Reference.TargetSelector, Expected) || Expected != Reference.TargetRecordId) { return EDnd5eClassMatchStatus::InvalidInput; }
  }
  if (!TryGetRecord(Reference.TargetRecordId, Out)) { return EDnd5eClassMatchStatus::NoMatch; }
  Candidates.Add(Reference.TargetRecordId); return EDnd5eClassMatchStatus::Matched;
 }
 if (!Reference.bHasTargetSelector) { return EDnd5eClassMatchStatus::InvalidInput; }
 FDnd5eRecordSelector Selector = Reference.TargetSelector;
 if (bApplyFeatureUidDefaults && (Selector.Category == Dnd5e::Category::ClassFeature || Selector.Category == Dnd5e::Category::SubclassFeature))
 { if (!Dnd5e::Classes::CompleteSelector(Reference.TargetSelector, Selector)) { return EDnd5eClassMatchStatus::InvalidInput; } }
 const auto Status = MatchSelector(DatasetNamespace, Selector, Candidates);
 if (Status == EDnd5eClassMatchStatus::Matched) { TryGetRecord(Candidates[0], Out); } return Status;
}
