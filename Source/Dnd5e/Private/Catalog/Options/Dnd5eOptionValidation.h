#pragma once
#include "Options/Dnd5eCharacterOption.h"
#include "Content/Dnd5eContentValidationLibrary.h"
#include "Dnd5eTags.h"
namespace Dnd5e::OptionValidation
{
 inline bool ValidOptions(const TArray<FDnd5eProficiencyOption>& Options)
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
 inline bool Inlines(const FDnd5eRecordId& Id,const TArray<FDnd5eInlineContent>& Values)
 {
  FDnd5eParagraphContent P;P.Inlines=Values;FDnd5eContentBlock B;B.Kind=Dnd5e::Content::Block::Paragraph;B.Payload=FInstancedStruct::Make<FDnd5eParagraphContent>(P);
  return UDnd5eContentValidationLibrary::ValidateContent(Id,{B}).bValid;
 }
 template<typename Record,typename OnError>
 bool ValidateDeclarations(const Record& R, OnError Fail, bool bAllowPenalty=false)
 {
  const auto& Id=R.Header.RecordId;
  if (R.Prerequisites.Num()>1024||R.AbilityIncreases.Num()>1024||R.Grants.Num()>1024) { return Fail(TEXT("Option declaration limit exceeded.")); }
  for (const auto& A:R.Prerequisites)
  {
   if (A.AllOf.IsEmpty()||A.AllOf.Num()>64) { return Fail(TEXT("Invalid prerequisite conjunction.")); }
   if (!Inlines(Id,A.Note)) { return Fail(TEXT("Invalid prerequisite note.")); }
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
   if (!A.Weights.IsEmpty())
   {
    if (A.ChooseFrom.IsEmpty()||A.Weights.Num()!=A.Count||A.Amount!=1) { return Fail(TEXT("Invalid weighted ability selection.")); }
    for (int32 Weight:A.Weights) { if (Weight<1||Weight>30) { return Fail(TEXT("Invalid ability weight.")); } }
   }
   for (const auto& F:A.Fixed) { FDnd5eAbilityGroup G;G.Abilities.AddTag(F.Ability);if (F.Amount==0||F.Amount>30||F.Amount<(bAllowPenalty?-30:1)||!Dnd5e::Grants::ValidatePrimaryAbilities({G})) { return Fail(TEXT("Invalid fixed ability increase.")); } }
   for (const auto& Tag:A.ChooseFrom) { FDnd5eAbilityGroup G;G.Abilities.AddTag(Tag);if (!Dnd5e::Grants::ValidatePrimaryAbilities({G})) { return Fail(TEXT("Invalid ability increase choice.")); } }
  }
  for (const auto& G:R.Grants) { if (G.Field.IsEmpty()||!ValidOptions(G.Alternatives)) { return Fail(TEXT("Invalid option grant choices.")); } }
  for (const auto& S:R.Senses) { if (S.Sense.IsEmpty()||S.Distance.Unit!=EDnd5eDistanceUnit::Feet||!((S.Distance.Amount.Kind==EDnd5eNumberKind::Integer&&S.Distance.Amount.Integer>=0)||(S.Distance.Amount.Kind==EDnd5eNumberKind::Decimal&&FMath::IsFinite(S.Distance.Amount.Decimal)&&S.Distance.Amount.Decimal>=0))) { return Fail(TEXT("Invalid sense grant.")); } }
  for (const auto* Citations:{&R.OtherSources,&R.AdditionalSources}) { for (const auto& C:*Citations) { if (C.SourceId.IsEmpty()) { return Fail(TEXT("Invalid option citation.")); } } }
  return true;
 }
}
