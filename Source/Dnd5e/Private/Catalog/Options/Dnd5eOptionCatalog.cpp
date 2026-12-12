#include "Catalog/Options/Dnd5eOptionCatalog.h"
#include "Content/Dnd5eContentValidationLibrary.h"
#include "Dnd5eTags.h"
namespace
{
 bool Same(const FString& A,const FString& B) { return A.TrimStartAndEnd().Equals(B.TrimStartAndEnd(),ESearchCase::IgnoreCase); }
 bool ValidOptions(const TArray<FDnd5eProficiencyOption>& Options)
 {
  if (Options.Num()>1024) { return false; }
  for (const auto& O:Options)
  {
   if (O.Fixed.IsEmpty()&&O.Choices.IsEmpty()) { return false; }
   for (const auto& V:O.Fixed) { if (V.TrimStartAndEnd().IsEmpty()) { return false; } }
   for (const auto& C:O.Choices)
   {
    if (C.Count<1||C.Count>1024||C.bAll||((!C.From.IsEmpty())+(!C.Pool.IsEmpty())+(!C.Filter.IsEmpty()))!=1||(!C.From.IsEmpty()&&!C.bFromPools&&C.Count>C.From.Num())) { return false; }
    for (const auto& V:C.From) { if (V.TrimStartAndEnd().IsEmpty()) { return false; } }
   }
  } return true;
 }
 bool Inlines(const FDnd5eRecordId& Id,const TArray<FDnd5eInlineContent>& Values)
 {
  FDnd5eParagraphContent P;P.Inlines=Values;FDnd5eContentBlock B;B.Kind=Dnd5e::Content::Block::Paragraph;B.Payload=FInstancedStruct::Make<FDnd5eParagraphContent>(P);
  return UDnd5eContentValidationLibrary::ValidateContent(Id,{B}).bValid;
 }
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
  if ((!R.bHasRepeatable&&R.bRepeatable)||(R.bHasResourceAmount&&R.ResourceAmount<0)||(R.bHasResourceRange&&(R.ResourceMinimum<0||R.ResourceMaximum<R.ResourceMinimum))||
   (R.bIsGeneratedVersion&&(!Dnd5e::Options::IsCategory(R.VersionParent.Category)||R.VersionParent.DatasetNamespace!=Id.DatasetNamespace||R.VersionParent.Category!=Id.Category||R.VersionParent==Id))) { return Fail(TEXT("Invalid option presence, resource cost or version parent.")); }
  if (!UDnd5eContentValidationLibrary::ValidateContent(Id,R.Description).bValid||!UDnd5eContentValidationLibrary::ValidateContent(Id,R.SupplementaryContent.Entries).bValid||!UDnd5eContentValidationLibrary::ValidateContent(Id,R.SupplementaryContent.Images).bValid) { return Fail(TEXT("Invalid option Content.")); }
  if (!Dnd5e::Grants::ValidateSpellGrants(R.AdditionalSpells)||!Dnd5e::Grants::ValidateProgressions(R.GrantProgressions)) { return Fail(TEXT("Invalid option spell grants or progression.")); }
  if (R.Prerequisites.Num()>1024||R.AbilityIncreases.Num()>1024||R.Grants.Num()>1024) { return Fail(TEXT("Option declaration limit exceeded.")); }
  for (const auto& A:R.Prerequisites)
  {
   if (A.AllOf.IsEmpty()||A.AllOf.Num()>64) { return Fail(TEXT("Invalid prerequisite conjunction.")); }
   for (const auto& Q:A.AllOf)
   {
    if (Q.Kind>EDnd5eOptionRequirementKind::OtherSummary||!Inlines(Id,Q.Display)) { return Fail(TEXT("Invalid prerequisite.")); }
    if (Q.Kind==EDnd5eOptionRequirementKind::Level&&(Q.Level<1||Q.Level>20)) { return Fail(TEXT("Invalid prerequisite level.")); }
    for (const auto& Alt:Q.ProficiencyAlternatives) { if (Alt.AllOf.IsEmpty()) { return Fail(TEXT("Empty proficiency requirement.")); }for (const auto& Pred:Alt.AllOf) { if ((Pred.Domain!=TEXT("armor")&&Pred.Domain!=TEXT("weapon")&&Pred.Domain!=TEXT("weaponGroup"))||Pred.Value.IsEmpty()) { return Fail(TEXT("Invalid proficiency predicate.")); } } }
    FDnd5eAbilityRequirements Ab;Ab.AnyGroups=Q.AbilityAlternatives;if (!Dnd5e::Grants::ValidateRequirements(Ab)) { return Fail(TEXT("Invalid ability requirement alternatives.")); }
    for (const auto& C:Q.Choices) { if (!Inlines(Id,C.Display)||(C.Selector.bHasSource&&C.Selector.SourceId.TrimStartAndEnd().IsEmpty())) { return Fail(TEXT("Invalid prerequisite target.")); } }
   }
  }
  for (const auto& A:R.AbilityIncreases)
  {
   if ((A.Fixed.IsEmpty()&&A.ChooseFrom.IsEmpty())||A.Count<1||A.Amount<1||A.Maximum<1||A.Maximum>30||(!A.ChooseFrom.IsEmpty()&&A.Count>A.ChooseFrom.Num())||!Inlines(Id,A.Display)) { return Fail(TEXT("Invalid ability increase.")); }
   for (const auto& F:A.Fixed) { FDnd5eAbilityGroup G;G.Abilities.AddTag(F.Ability);if (F.Amount<1||!Dnd5e::Grants::ValidatePrimaryAbilities({G})) { return Fail(TEXT("Invalid fixed ability increase.")); } }
   for (const auto& Tag:A.ChooseFrom) { FDnd5eAbilityGroup G;G.Abilities.AddTag(Tag);if (!Dnd5e::Grants::ValidatePrimaryAbilities({G})) { return Fail(TEXT("Invalid ability increase choice.")); } }
  }
  for (const auto& G:R.Grants) { if (G.Field.IsEmpty()||!ValidOptions(G.Alternatives)) { return Fail(TEXT("Invalid option grant choices.")); } }
  for (const auto& S:R.Senses) { if (S.Sense.IsEmpty()||S.Distance.Unit!=EDnd5eDistanceUnit::Feet||!((S.Distance.Amount.Kind==EDnd5eNumberKind::Integer&&S.Distance.Amount.Integer>=0)||(S.Distance.Amount.Kind==EDnd5eNumberKind::Decimal&&FMath::IsFinite(S.Distance.Amount.Decimal)&&S.Distance.Amount.Decimal>=0))) { return Fail(TEXT("Invalid sense grant.")); } }
  for (const auto* Citations:{&R.OtherSources,&R.AdditionalSources}) { for (const auto& C:*Citations) { if (C.SourceId.IsEmpty()) { return Fail(TEXT("Invalid option citation.")); } } }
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
