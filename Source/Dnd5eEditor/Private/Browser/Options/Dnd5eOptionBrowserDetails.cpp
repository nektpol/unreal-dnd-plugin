#include "Browser/Options/Dnd5eOptionBrowserDetails.h"
#include "Browser/Classes/Dnd5eClassBrowserDetails.h"
#include "Browser/Dnd5eBrowserText.h"
#include "Dnd5eTags.h"
#include "Browser/Dnd5eBrowserLabels.h"
namespace
{
 FString Selector(const FDnd5eRecordSelector& S)
 { return S.Name+(S.bHasSource?TEXT(" | ")+S.SourceId:TEXT(" (source omitted)")); }
 FString Abilities(const FGameplayTagContainer& Values)
 { TArray<FString> V;for (const auto& A:Values) { V.Add(Dnd5eClassBrowserDetails::Ability(A)); }return FString::Join(V,TEXT(" or ")); }
 FString Options(const TArray<FDnd5eProficiencyOption>& Values)
 {
  TArray<FString> Alternatives;for (const auto& O:Values)
  {
   TArray<FString> Parts=O.Fixed;for (const auto& C:O.Choices)
   { const FString Pool=!C.From.IsEmpty()?FString::Join(C.From,TEXT(", ")):!C.Pool.IsEmpty()?C.Pool:C.Filter;Parts.Add(FString::Printf(TEXT("choose %d from [%s]"),C.Count,*Pool)); }Alternatives.Add(TEXT("(")+FString::Join(Parts,TEXT(" and "))+TEXT(")"));
  }return FString::Join(Alternatives,TEXT(" OR "));
 }
 FString Requirement(const FDnd5eOptionRequirement& R)
 {
  using K=EDnd5eOptionRequirementKind;
  if (R.Kind==K::Level)
  { FString T=FString::Printf(TEXT("Level %d+"),R.Level);if (!R.Class.Name.IsEmpty()) { T+=TEXT(" in ")+Selector(R.Class); }if (!R.Subclass.Name.IsEmpty()) { T+=TEXT(" / ")+Selector(R.Subclass); }return T; }
  if (R.Kind==K::Ability)
  {
   TArray<FString> Groups;for (const auto& G:R.AbilityAlternatives) { TArray<FString> All;for (const auto& A:G.Minimums) { All.Add(Dnd5eClassBrowserDetails::Ability(A.Ability)+FString::Printf(TEXT(" %d+"),A.Minimum)); }Groups.Add(TEXT("(")+FString::Join(All,TEXT(" and "))+TEXT(")")); }return FString::Join(Groups,TEXT(" OR "));
  }
  if (R.Kind==K::Membership) { return TEXT("Membership in ")+FString::Join(R.Values,TEXT(" or ")); }
  if (R.Kind==K::SpellcastingFocus)
  {
   if (R.bFlag) { return TEXT("Ability to use a spellcasting focus"); }
   const TMap<FString,FString> Names={{TEXT("arcane"),TEXT("an arcane focus")},{TEXT("holy"),TEXT("a holy symbol")},
    {TEXT("druid"),TEXT("a druidic focus")},{TEXT("artisansTool"),TEXT("artisan's tools")},{TEXT("tool"),TEXT("a tool")}};
   TArray<FString> Labels;
   for (const auto& V:R.Values) { const auto* Name=Names.Find(V);Labels.Add(Name?*Name:V); }
   return TEXT("Ability to use ")+FString::Join(Labels,TEXT(" or "))+TEXT(" as a spellcasting focus");
  }
  if (R.Kind==K::Spellcasting) { return R.bFlag?TEXT("Ability to cast at least one spell"):TEXT("Spellcasting predicate: false"); }
  if (R.Kind==K::Spellcasting2020) { return R.bFlag?TEXT("Spellcasting or Pact Magic feature"):TEXT("Spellcasting/Pact Magic predicate: false"); }
  if (R.Kind==K::SpellcastingFeature) { return R.bFlag?TEXT("Spellcasting feature"):TEXT("Spellcasting feature predicate: false"); }
  if (!R.Display.IsEmpty()) { return Dnd5eBrowserText::FormatInlines(R.Display); }
  if (!R.ProficiencyAlternatives.IsEmpty())
  {
   TArray<FString> Alts;
   for (const auto& Alt:R.ProficiencyAlternatives)
   {
    TArray<FString> All;
    for (const auto& Pred:Alt.AllOf)
    {
     if (Pred.Domain==TEXT("skill")) { All.Add(Pred.bAny?FString(TEXT("a skill")):Pred.Value); }
     else { All.Add(Pred.Domain+TEXT(": ")+Pred.Value); }
    }
    Alts.Add(TEXT("(")+FString::Join(All,TEXT(" and "))+TEXT(")"));
   }
   const FString Label=R.Kind==K::Expertise?TEXT("Expertise in "):TEXT("Proficiency: ");
   return Label+FString::Join(Alts,TEXT(" OR "));
  }
  FString Prefix;
  switch (R.Kind)
  {
   case K::Feat:Prefix=TEXT("Feat: ");break;case K::OptionalFeature:Prefix=TEXT("Optional feature: ");break;case K::Species:Prefix=TEXT("Species: ");break;case K::Background:Prefix=TEXT("Background: ");break;case K::Spell:Prefix=TEXT("Spell: ");break;
   case K::Campaign:Prefix=TEXT("Campaign: ");break;case K::Feature:Prefix=TEXT("Feature: ");break;case K::Item:Prefix=TEXT("Item: ");break;case K::Pact:Prefix=TEXT("Pact: ");break;case K::FeatCategory:Prefix=TEXT("Any feat category: ");break;case K::ExclusiveFeatCategory:Prefix=TEXT("Cannot have another feat in category: ");break;default:break;
  }
  TArray<FString> Values=R.Values;if (R.Kind==K::FeatCategory||R.Kind==K::ExclusiveFeatCategory) { for (auto& V:Values) { V=Dnd5eBrowserLabels::OptionType(V,true); } }
  for (const auto& C:R.Choices)
  {
   FString V=!C.Display.IsEmpty()?Dnd5eBrowserText::FormatInlines(C.Display):!C.Filter.IsEmpty()?TEXT("Choose matching [")+C.Filter+TEXT("]"):Selector(C.Selector);
   if (!C.Subspecies.IsEmpty()) { V+=TEXT(" (")+C.Subspecies+TEXT(")"); }
   if (C.SpellSuffix==TEXT("c")) { V+=TEXT(" cantrip"); }else if (C.SpellSuffix==TEXT("x")) { V+=TEXT(" or a Warlock feature that curses"); }else if (!C.SpellSuffix.IsEmpty()) { V+=TEXT(" [")+C.SpellSuffix+TEXT("]"); }Values.Add(MoveTemp(V));
  }return Prefix+FString::Join(Values,TEXT(" OR "));
 }
}
FString Dnd5eOptionBrowserDetails::KindLabel(const FDnd5eCharacterOption& R)
{
 if (R.Identity.Category==Dnd5e::Category::Feat) { return TEXT("Feat"); }
 if (R.Identity.Category==Dnd5e::Category::OptionalFeature) { return TEXT("Optional feature"); }
 TArray<FString> Types;
 for (const auto& Code:R.CreationTypes) { Types.Add(Dnd5eBrowserLabels::CreationType(Code)); }
 return TEXT("Character creation | ")+FString::Join(Types,TEXT(", "));
}
FText Dnd5eOptionBrowserDetails::Summary(const FDnd5eCharacterOption& R)
{
 FString T=KindLabel(R);
 if (!R.FeatCategory.IsEmpty()) { T+=TEXT(" | Category: ")+Dnd5eBrowserLabels::OptionType(R.FeatCategory,true); }if (!R.FeatureTypes.IsEmpty()) { TArray<FString> Labels;for (const auto& V:R.FeatureTypes) { Labels.Add(Dnd5eBrowserLabels::OptionType(V,false)); }T+=TEXT(" | Types: ")+FString::Join(Labels,TEXT(", ")); }
 if (R.bHasRepeatable) { T+=R.bRepeatable?TEXT(" | Repeatable"):TEXT(" | Not repeatable"); }if (R.bIsVariantFeature) { T+=TEXT(" | Variant feature"); }if (R.bIsGeneratedVersion) { T+=TEXT(" | Authored version"); }
 if (!R.ConsumedResource.IsEmpty()) { T+=TEXT("\nConsumes: ")+R.ConsumedResource;if (R.bHasResourceAmount) { T+=FString::Printf(TEXT(" x %d"),R.ResourceAmount); }if (R.bHasResourceRange) { T+=FString::Printf(TEXT(" (%d-%d)"),R.ResourceMinimum,R.ResourceMaximum); } }
 if (!R.TraitLabels.IsEmpty()) { T+=TEXT("\nTraits: ")+FString::Join(R.TraitLabels,TEXT(", ")); }return FText::FromString(T);
}
FText Dnd5eOptionBrowserDetails::Prerequisites(const FDnd5eCharacterOption& R)
{
 return Prerequisites(R.Prerequisites);
}
FText Dnd5eOptionBrowserDetails::Prerequisites(const TArray<FDnd5eOptionPrerequisite>& Alternatives)
{
 TArray<FString> Groups;
 for (const auto& G:Alternatives)
 {
  TArray<FString> Parts;
  for (const auto& Q:G.AllOf) { Parts.Add(Requirement(Q)); }
  FString Group=TEXT("(")+FString::Join(Parts,TEXT(" AND "))+TEXT(")");
  if (!G.Note.IsEmpty()) { Group+=TEXT("\n")+Dnd5eBrowserText::FormatInlines(G.Note); }
  Groups.Add(MoveTemp(Group));
 }
 return FText::FromString(Groups.IsEmpty()?TEXT("No prerequisite declaration supplied."):TEXT("Prerequisites: ")+FString::Join(Groups,TEXT("\nOR ")));
}
FText Dnd5eOptionBrowserDetails::Grants(const FDnd5eCharacterOption& R)
{
 FDnd5eClassRecord Proxy;Proxy.GrantProgressions=R.GrantProgressions;
 return FText::FromString((Declarations(R.AbilityIncreases,R.Grants,R.Senses).ToString()+TEXT("\n")+Dnd5eClassBrowserDetails::SpellGrants(R.AdditionalSpells).ToString()+TEXT("\n")+Dnd5eClassBrowserDetails::ProgressionChoices(Proxy).ToString()).TrimStartAndEnd());
}
namespace
{
 FString FormatAbilityAdjustments(const TArray<FDnd5eAbilityIncreaseOption>& Increases, bool bOverview)
 {
  TArray<FString> Alternatives;
  bool bHasPenalty = false;
  for (const auto& Option : Increases)
  {
   if (bOverview && Option.bHidden) { continue; }
   TArray<FString> Parts;
   for (const auto& Fixed : Option.Fixed)
   {
    bHasPenalty |= Fixed.Amount < 0;
    Parts.Add(Dnd5eClassBrowserDetails::Ability(Fixed.Ability) + FString::Printf(TEXT(" %+d"), Fixed.Amount));
   }
   if (!Option.Weights.IsEmpty())
   {
    TArray<FString> Weights;
    for (int32 Weight : Option.Weights) { Weights.Add(FString::Printf(TEXT("+%d"), Weight)); }
    Parts.Add(TEXT("assign ") + FString::Join(Weights, TEXT(", ")) + TEXT(" to distinct abilities from ") + Abilities(Option.ChooseFrom));
   }
   else if (!Option.ChooseFrom.IsEmpty())
   {
    Parts.Add(FString::Printf(TEXT("choose %d (%s), +%d each"), Option.Count, *Abilities(Option.ChooseFrom), Option.Amount));
   }

   FString Value = FString::Join(Parts, bOverview ? TEXT("; ") : TEXT(" and "));
   if (!bOverview) { Value = TEXT("(") + Value + FString::Printf(TEXT("; maximum %d)"), Option.Maximum); }
   else if (!Value.IsEmpty() && Option.Maximum != FDnd5eAbilityIncreaseOption{}.Maximum)
   {
    Value += FString::Printf(TEXT(" (maximum %d)"), Option.Maximum);
   }
   if (Option.bHidden) { Value += TEXT(" [presentation hidden]"); }
   if (!Option.Display.IsEmpty())
   {
    if (!Value.IsEmpty()) { Value += TEXT(" "); }
    Value += Dnd5eBrowserText::FormatInlines(Option.Display);
   }
   if (!Value.IsEmpty()) { Alternatives.Add(MoveTemp(Value)); }
  }
  if (Alternatives.IsEmpty()) { return {}; }
  const FString Value = FString::Join(Alternatives, TEXT(" OR "));
  if (bOverview) { return Value; }
  return (bHasPenalty ? TEXT("Ability adjustments: ") : TEXT("Ability increases: ")) + Value;
 }
}

FString Dnd5eOptionBrowserDetails::AbilityScores(const TArray<FDnd5eAbilityIncreaseOption>& Increases)
{
 return FormatAbilityAdjustments(Increases, true);
}

FText Dnd5eOptionBrowserDetails::Declarations(const TArray<FDnd5eAbilityIncreaseOption>& Increases,const TArray<FDnd5eOptionGrant>& GrantsList,const TArray<FDnd5eOptionSense>& Senses)
{
 FString T = FormatAbilityAdjustments(Increases, false);
 if (!T.IsEmpty()) { T += TEXT("\n"); }
 for (const auto& G:GrantsList) { T+=Dnd5eBrowserLabels::Grant(G.Field)+TEXT(": ")+Options(G.Alternatives)+TEXT("\n"); }
 for (const auto& S:Senses) { T+=(S.bIsBonus?TEXT("Increase "):TEXT("Sense: "))+S.Sense+TEXT(" ")+Dnd5eBrowserText::FormatNumber(S.Distance.Amount)+TEXT(" ft\n"); }
 return FText::FromString(T.TrimStartAndEnd());
}
