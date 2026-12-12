// Developed by Neko Creative Technologies
#include "Grants/Dnd5eGrantTypes.h"
#include "Dnd5eTags.h"

namespace
{
 bool IsAbility(FGameplayTag V)
 { return V==Dnd5e::Ability::Strength||V==Dnd5e::Ability::Dexterity||V==Dnd5e::Ability::Constitution||V==Dnd5e::Ability::Intelligence||V==Dnd5e::Ability::Wisdom||V==Dnd5e::Ability::Charisma; }
 bool Text(const FString& V) { return !V.TrimStartAndEnd().IsEmpty(); }
 bool UniqueText(const TArray<FString>& Values)
 { TSet<FString> Seen;for (const auto& V:Values) { if (!Text(V)||Seen.Contains(V)) { return false; } Seen.Add(V); } return true; }
 bool Minimums(const TArray<FDnd5eAbilityScoreMinimum>& Values)
 { FGameplayTagContainer Seen;for (const auto& V:Values) { if (!IsAbility(V.Ability)||V.Minimum<1||V.Minimum>30||Seen.HasTagExact(V.Ability)) { return false; } Seen.AddTag(V.Ability); } return true; }
}
namespace Dnd5e::Grants
{
 bool ValidatePrimaryAbilities(const TArray<FDnd5eAbilityGroup>& Values)
 {
  if (Values.Num()>64) { return false; }
  for (const auto& G:Values) { if (G.Abilities.IsEmpty()) { return false; } for (const auto& A:G.Abilities) { if (!IsAbility(A)) { return false; } } } return true;
 }
 bool ValidateRequirements(const FDnd5eAbilityRequirements& V)
 {
  if (!Minimums(V.AllOf)||V.AnyGroups.Num()>64) { return false; }
  for (const auto& G:V.AnyGroups) { if (G.Minimums.IsEmpty()||!Minimums(G.Minimums)) { return false; } } return true;
 }
 bool ValidateProficiencies(const TArray<FDnd5eProficiencyGrant>& Values)
 {
  TSet<EDnd5eProficiencyDomain> Seen;
  for (const auto& G:Values)
  {
   if (G.Domain<EDnd5eProficiencyDomain::Skill||G.Domain>EDnd5eProficiencyDomain::Tool||Seen.Contains(G.Domain)||G.Alternatives.Num()>1024||G.Display.Num()>1024) { return false; } Seen.Add(G.Domain);
   for (const auto& O:G.Alternatives)
   {
    if ((O.Fixed.IsEmpty()&&O.Choices.IsEmpty())||!UniqueText(O.Fixed)) { return false; }
    for (const auto& C:O.Choices)
    {
     if (C.bFromPools&&!C.From.Contains(TEXT("anySkill"))&&!C.From.Contains(TEXT("anyTool"))&&!C.From.Contains(TEXT("anyLanguage"))) { return false; }
     const int32 Sources=(!C.From.IsEmpty()?1:0)+(!C.Pool.IsEmpty()?1:0)+(!C.Filter.IsEmpty()?1:0);
     if (Sources!=1||!UniqueText(C.From)||C.From.Num()>1024||(!C.Filter.IsEmpty()&&!Text(C.Filter))) { return false; }
     if (C.bAll) { if (!Text(C.Filter)||C.Count!=0) { return false; } }
     else if (C.Count<1||C.Count>1024||(!C.From.IsEmpty()&&!C.bFromPools&&C.Count>C.From.Num())) { return false; }
     if (!C.Pool.IsEmpty()&&!((G.Domain==EDnd5eProficiencyDomain::Skill&&C.Pool==TEXT("any"))||
      (G.Domain==EDnd5eProficiencyDomain::Tool&&(C.Pool==TEXT("anyArtisansTool")||C.Pool==TEXT("anyMusicalInstrument"))))) { return false; }
    }
   }
   for (const auto& D:G.Display) { if (!Text(D.Proficiency)) { return false; } }
  } return true;
 }
 bool ValidateProgressions(const TArray<FDnd5eGrantProgression>& Values)
 {
  for (const auto& G:Values)
  {
   if (G.Category!=Dnd5e::Category::OptionalFeature&&G.Category!=Dnd5e::Category::Feat&&G.Category!=Dnd5e::Category::ItemMastery) { return false; }
   if (G.Category==Dnd5e::Category::ItemMastery)
   { if (!G.FilterField.IsEmpty()||!G.Filters.IsEmpty()) { return false; } }
   else if (!Text(G.Name)||G.Filters.IsEmpty()||!UniqueText(G.Filters)||G.FilterField!=(G.Category==Dnd5e::Category::Feat?TEXT("category"):TEXT("featureType"))) { return false; }
   if ((!G.bHasWildcardCount&&G.WildcardCount!=0)||(G.bHasWildcardCount&&(G.WildcardCount<0||G.bDense))) { return false; }
   if ((G.Steps.IsEmpty()&&!G.bHasWildcardCount)||G.Steps.Num()>20) { return false; } int32 Previous=0;
   for (const auto& Step:G.Steps)
   {
    if (Step.Level<=Previous||Step.Level>20||Step.Count<0||Step.Required.Num()>Step.Count||(G.bDense&&Step.Level!=Previous+1)) { return false; } Previous=Step.Level;
    for (const auto& R:Step.Required)
    { if (R.Category!=G.Category||!Text(R.Name)||R.Qualifier.IsValid()||(R.bHasSource&&!Text(R.SourceId))) { return false; } }
   }
  } return true;
 }
}
