// Developed by Neko Creative Technologies
#include "Browser/Classes/Dnd5eClassBrowserDetails.h"
#include "Browser/Dnd5eBrowserText.h"
#include "Dnd5eTags.h"
#include "Browser/Dnd5eBrowserLabels.h"

namespace
{
 FString JoinTags(const FGameplayTagContainer& Tags)
 { TArray<FString> Names;for (const auto& T:Tags) { Names.Add(Dnd5eClassBrowserDetails::Ability(T)); } return FString::Join(Names,TEXT(", ")); }
 FString Selector(const FDnd5eRecordSelector& R)
 { return R.Name+(R.bHasSource?TEXT(" (")+R.SourceId+TEXT(")"):FString{}); }
 FString Domain(EDnd5eProficiencyDomain D)
 { switch (D) { case EDnd5eProficiencyDomain::Skill:return TEXT("Skills");case EDnd5eProficiencyDomain::Armor:return TEXT("Armor");case EDnd5eProficiencyDomain::Weapon:return TEXT("Weapons");case EDnd5eProficiencyDomain::Tool:return TEXT("Tools");default:return TEXT("Proficiencies"); } }
 FString Pool(const FString& P)
 { return P==TEXT("any")?TEXT("any skill"):P==TEXT("anyArtisansTool")?TEXT("artisan's tools"):P==TEXT("anyMusicalInstrument")?TEXT("musical instruments"):P; }
 FString Proficiencies(const TArray<FDnd5eProficiencyGrant>& Values)
 {
  FString Out;
  for (const auto& G:Values)
  {
   Out+=Domain(G.Domain)+TEXT(":\n");
   for (const auto& D:G.Display)
   { Out+=TEXT("  ")+Dnd5eBrowserText::FormatInlines(D.Display)+(D.bOptional?TEXT(" (optional)"):TEXT(""))+TEXT("\n"); }
   for (int32 I=0;I<G.Alternatives.Num();++I)
   {
    const auto& O=G.Alternatives[I];TArray<FString> Parts=O.Fixed;
    for (const auto& C:O.Choices)
    {
     const FString From=!C.From.IsEmpty()?FString::Join(C.From,TEXT(", ")):!C.Pool.IsEmpty()?Pool(C.Pool):C.Filter;
     Parts.Add(C.bAll?TEXT("All matching: ")+From:FString::Printf(TEXT("Choose %d from: %s"),C.Count,*From));
    }
    Out+=(G.Alternatives.Num()>1?FString::Printf(TEXT("  Option %d: "),I+1):TEXT("  "))+FString::Join(Parts,TEXT("; "))+TEXT("\n");
   }
  } return Out;
 }
 FString EquipmentGrant(const FDnd5eEquipmentGrant& G)
 {
  const FString Q=G.Quantity==1?FString{}:FString::FromInt(G.Quantity)+TEXT(" x ");
  switch (G.Kind)
  {
   case EDnd5eEquipmentGrantKind::Item:return Q+Selector(G.Item);
   case EDnd5eEquipmentGrantKind::CategoryChoice:return Q+TEXT("Choose equipment from: ")+FString::Join(G.EquipmentTypes,TEXT(" or "));
   case EDnd5eEquipmentGrantKind::Special:return Q+G.SpecialText;
   case EDnd5eEquipmentGrantKind::Money:
   { TArray<FString> M;for (const auto& V:G.Money) { M.Add(Dnd5eBrowserText::FormatNumber(V.Amount)+TEXT(" ")+Dnd5eBrowserText::FormatCurrency(V.Currency)); } return FString::Join(M,TEXT(", ")); }
   default:return {};
  }
 }
 FString Spell(const FDnd5eGrantedSpell& S)
 { return Selector(S.Selector)+(S.bHasCastLevel?(S.CastLevel==0?TEXT(" [cast as a cantrip]"):FString::Printf(TEXT(" [cast at spell level %d]"),S.CastLevel)):FString{}); }
 FString Usage(const FDnd5eSpellGrantUsage& U,const FString& Resource)
 {
  const FString Count=U.bUseProficiencyBonus?TEXT("proficiency bonus"):U.bHasCount?FString::FromInt(U.Count):Dnd5eClassBrowserDetails::Ability(U.CountAbility)+TEXT(" modifier");
  switch (U.Kind)
  {
   case EDnd5eSpellGrantUsageKind::AtWill:return TEXT("At will");
   case EDnd5eSpellGrantUsageKind::Ritual:return TEXT("Ritual");
   case EDnd5eSpellGrantUsageKind::Resource:return TEXT("Costs ")+Count+TEXT(" ")+Resource+TEXT(" per casting");
   case EDnd5eSpellGrantUsageKind::Daily:return Count+TEXT(" per day")+(U.bEach?TEXT(" per spell"):TEXT(" (shared pool)"));
   case EDnd5eSpellGrantUsageKind::Rest:return Count+TEXT(" per rest")+(U.bEach?TEXT(" per spell"):TEXT(" (shared pool)"));
   case EDnd5eSpellGrantUsageKind::Limited:return Count+TEXT(" ")+(Resource.IsEmpty()?(Count==TEXT("1")?TEXT("use"):TEXT("uses")):Resource)+(U.bEach?TEXT(" per spell"):TEXT(" (shared pool)"));
   default:return {};
  }
 }
 FString Mode(EDnd5eSpellGrantMode M)
 { switch (M) { case EDnd5eSpellGrantMode::Known:return TEXT("Known spells");case EDnd5eSpellGrantMode::Prepared:return TEXT("Prepared spells");case EDnd5eSpellGrantMode::Expanded:return TEXT("Expanded spell list");case EDnd5eSpellGrantMode::Innate:return TEXT("Innate spells");default:return TEXT("Spells"); } }
}
namespace Dnd5eClassBrowserDetails
{
 FString Ability(FGameplayTag T)
 {
  if (!T.IsValid()) { return {}; }
  FString S=T.ToString();int32 Dot=INDEX_NONE;return S.FindLastChar(TEXT('.'),Dot)?S.Mid(Dot+1):S;
 }
 FString ProgressionName(const FString& F)
 {
  if (F==TEXT("cantripProgression")) { return TEXT("Cantrips"); }
  if (F==TEXT("spellsKnownProgression")) { return TEXT("Spells known"); }
  if (F==TEXT("preparedSpellsProgression")) { return TEXT("Prepared spells"); }
  if (F==TEXT("spellsKnownProgressionFixed")) { return TEXT("Fixed known-spell count"); } return F;
 }
 FText Overview(const FDnd5eClassRecord& R)
 {
  FString Out;
  if (R.Header.Classification.HasTagExact(Dnd5e::Rules::Edition::Original2014)) { Out+=TEXT("Rules: 2014\n"); }
  if (R.Header.Classification.HasTagExact(Dnd5e::Rules::Edition::Revised2024)) { Out+=TEXT("Rules: 2024\n"); }
  if (R.bHasHitDice) { Out+=TEXT("Hit Dice: ")+R.HitDice.Expression+TEXT("\n"); }
  if (!R.SavingThrows.IsEmpty()) { Out+=TEXT("Saving throw proficiencies: ")+JoinTags(R.SavingThrows)+TEXT("\n"); }
  if (!R.PrimaryAbilities.IsEmpty())
  {
   TArray<FString> Groups;for (const auto& G:R.PrimaryAbilities) { TArray<FString> A;for (const auto& T:G.Abilities) { A.Add(Ability(T)); } Groups.Add(FString::Join(A,TEXT(" and "))); }
   Out+=TEXT("Primary ability: ")+FString::Join(Groups,TEXT(" or "))+TEXT("\n");
  }
  if (R.SpellcastingAbility.IsValid()) { Out+=TEXT("Spellcasting ability: ")+Ability(R.SpellcastingAbility)+TEXT("\n"); }
  if (!R.CasterProgression.IsEmpty()) { Out+=TEXT("Spellcasting progression: ")+R.CasterProgression+TEXT("\n"); }
  if (!R.PreparedSpellsExpression.IsEmpty()) { Out+=TEXT("Prepared spell count: ")+R.PreparedSpellsExpression+TEXT("\n"); }
  if (!R.PreparedSpellsChange.IsEmpty()) { Out+=TEXT("Changing prepared spells: ")+R.PreparedSpellsChange+TEXT("\n"); }
  if (!R.SubclassTitle.IsEmpty()) { Out+=TEXT("Subclass choice: ")+R.SubclassTitle+TEXT("\n"); }
  if (R.bIsSidekick) { Out+=TEXT("Sidekick class\n"); }
  if (R.bHasItemMasteries) { Out+=R.bItemMasteries?TEXT("Weapon mastery: available\n"):TEXT("Weapon mastery: not granted\n"); }
  if (R.bHasIsReprinted&&R.bIsReprinted) { Out+=TEXT("This record is marked as reprinted.\n"); }
  if (!R.ConsumedResource.IsEmpty())
  { Out+=TEXT("Resource: ")+R.ConsumedResource+(R.bHasResourceAmount?FString::Printf(TEXT(" (%d)"),R.ResourceAmount):R.bHasResourceRange?FString::Printf(TEXT(" (%d-%d)"),R.ResourceMinimum,R.ResourceMaximum):FString{})+TEXT("\n"); }
  return FText::FromString(Out.TrimEnd());
 }
 FText Training(const FDnd5eClassRecord& R)
 {
  FString Out;if (R.bHasStartingProficiencies) { Out+=TEXT("Starting training\n")+Proficiencies(R.StartingProficiencies); }
  if (R.bHasMulticlassing)
  {
   Out+=TEXT("\nMulticlassing\n");TArray<FString> All;
   for (const auto& V:R.MulticlassRequirements.AllOf) { All.Add(Ability(V.Ability)+TEXT(" ")+FString::FromInt(V.Minimum)); }
   for (const auto& G:R.MulticlassRequirements.AnyGroups)
   { TArray<FString> Any;for (const auto& V:G.Minimums) { Any.Add(Ability(V.Ability)+TEXT(" ")+FString::FromInt(V.Minimum)); } All.Add(TEXT("(")+FString::Join(Any,TEXT(" or "))+TEXT(")")); }
   if (!All.IsEmpty()) { Out+=TEXT("Requirements: ")+FString::Join(All,TEXT(" and "))+TEXT("\n"); }
   Out+=Dnd5eBrowserText::FormatDescription(R.MulticlassRequirements.Entries).ToString()+TEXT("\n")+Proficiencies(R.MulticlassProficiencies);
  } return FText::FromString(Out.TrimStartAndEnd());
 }
 FText Equipment(const FDnd5eClassRecord& R)
 {
  return R.bHasStartingEquipment?Equipment(R.StartingEquipment):FText{};
 }
 FText Equipment(const FDnd5eStartingEquipment& E)
 {
  FString Out;
  if (E.bHasAdditionalFromBackground) { Out+=E.bAdditionalFromBackground?TEXT("Also gain your background equipment.\n"):TEXT("Background equipment is not added by this declaration.\n"); }
  for (int32 I=0;I<E.Choices.Num();++I)
  {
   const auto& G=E.Choices[I];Out+=(G.bChoose?FString::Printf(TEXT("\nGroup %d - choose one complete bundle:\n"),I+1):FString::Printf(TEXT("\nGroup %d - receive all:\n"),I+1));
   for (const auto& B:G.Options) { TArray<FString> Items;for (const auto& V:B.Items) { FString Label=EquipmentGrant(V);
    if (!V.DisplayName.IsEmpty()) { Label=V.DisplayName+TEXT(" (")+Label+TEXT(")"); }
    for (const auto& M:V.ContainedMoney) { Label+=TEXT(" containing ")+Dnd5eBrowserText::FormatNumber(M.Amount)+TEXT(" ")+Dnd5eBrowserText::FormatCurrency(M.Currency); }
    for (const auto& M:V.Worth) { Label+=TEXT(" worth ")+Dnd5eBrowserText::FormatNumber(M.Amount)+TEXT(" ")+Dnd5eBrowserText::FormatCurrency(M.Currency); }
    Items.Add(MoveTemp(Label)); } Out+=(G.bChoose?B.Label+TEXT(": "):FString{})+FString::Join(Items,TEXT("; "))+TEXT("\n"); }
  }
  if (E.bHasGoldAlternative) { Out+=TEXT("\nAlternative starting gold: ")+Dnd5eBrowserText::FormatInlines(E.GoldAlternative)+TEXT(" ")+Dnd5eBrowserText::FormatCurrency(E.AlternativeCurrency)+TEXT("\n"); }
  return FText::FromString(Out.TrimStartAndEnd());
 }
 FText SpellGrants(const FDnd5eClassRecord& R)
 {
  return SpellGrants(R.AdditionalSpells);
 }
 FText SpellGrants(const TArray<FDnd5eSpellGrantSet>& Grants)
 {
  FString Out;
  for (const auto& S:Grants)
  {
   if (!S.Name.IsEmpty()) { Out+=S.Name+TEXT("\n"); }
   if (S.Ability.IsValid()) { Out+=TEXT("Spellcasting ability: ")+Ability(S.Ability)+TEXT("\n"); }
   if (!S.AbilityChoices.IsEmpty()) { Out+=TEXT("Choose spellcasting ability: ")+JoinTags(S.AbilityChoices)+TEXT("\n"); }
   if (S.bInheritAbility) { Out+=TEXT("Spellcasting ability: inherited from the granting context\n"); }
   TArray<const FDnd5eSpellGrant*> Ordered;for (const auto& G:S.Grants) { Ordered.Add(&G); }
   Ordered.StableSort([](const auto& A,const auto& B){return A.Mode!=B.Mode?A.Mode<B.Mode:A.Unlock!=B.Unlock?A.Unlock<B.Unlock:A.Level!=B.Level?A.Level<B.Level:A.Usage.GroupKey<B.Usage.GroupKey;});
   FString LastGroup;
   for (const auto* G:Ordered)
   {
    if (G->Usage.GroupKey!=LastGroup)
    {
     LastGroup=G->Usage.GroupKey;Out+=TEXT("\n")+Mode(G->Mode);
     if (G->Unlock!=EDnd5eSpellGrantUnlock::Unspecified) { Out+=(G->Unlock==EDnd5eSpellGrantUnlock::SpellLevel?FString::Printf(TEXT(" - spell level %d available"),G->Level):FString::Printf(TEXT(" - level %d"),G->Level)); }
     const FString Uses=Usage(G->Usage,S.ResourceName);if (!Uses.IsEmpty()) { Out+=TEXT(" - ")+Uses; } Out+=TEXT("\n");
    }
    TArray<FString> Names;for (const auto& V:G->Spells) { Names.Add(Spell(V)); }
    if (G->Selection==EDnd5eSpellGrantSelection::Specific) { Out+=TEXT("  ")+FString::Join(Names,TEXT(", "))+TEXT("\n"); }
    else
    {
     const FString From=G->bHasFilter?(G->Filter.IsEmpty()?TEXT("any eligible spell"):G->Filter):FString::Join(Names,TEXT(", "));
     Out+=G->Selection==EDnd5eSpellGrantSelection::All?TEXT("  All matching spells: ")+From+TEXT("\n"):FString::Printf(TEXT("  Choose %d from: %s\n"),G->Count,*From);
    }
   } Out+=TEXT("\n");
  } return FText::FromString(Out.TrimStartAndEnd());
 }
 FText ProgressionChoices(const FDnd5eClassRecord& R)
 {
  FString Out;
  for (const auto& G:R.GrantProgressions)
  {
   Out+=(G.Name.IsEmpty()?TEXT("Weapon mastery"):G.Name)+TEXT("\n");if (!G.Filters.IsEmpty()) { TArray<FString> Labels;for (const auto& F:G.Filters) { Labels.Add(Dnd5eBrowserLabels::OptionType(F,G.Category==Dnd5e::Category::Feat)); }Out+=TEXT("Declared category filter: ")+FString::Join(Labels,TEXT(", "))+TEXT("\n"); }
   if (G.bHasWildcardCount) { Out+=FString::Printf(TEXT("  On gaining this option: %d selections (no owner level specified)\n"),G.WildcardCount); }
   for (const auto& S:G.Steps)
   { Out+=FString::Printf(TEXT("  Level %d: %d"),S.Level,S.Count);if (!S.Required.IsEmpty()) { TArray<FString> Names;for (const auto& V:S.Required) { Names.Add(Selector(V)); } Out+=TEXT("; required: ")+FString::Join(Names,TEXT(", ")); } Out+=TEXT("\n"); } Out+=TEXT("\n");
  } return FText::FromString(Out.TrimStartAndEnd());
 }
 FText Citations(const FDnd5eClassRecord& R)
 {
  FString Out=Dnd5eBrowserText::FormatSource(R.Header).ToString();
  for (const auto& C:R.OtherSources)
  { Out+=TEXT("\nAlso published in: ")+C.SourceId;if (C.Page.Kind==EDnd5ePageReferenceKind::Number) { Out+=FString::Printf(TEXT(" p. %d"),C.Page.Number); } else if (C.Page.Kind==EDnd5ePageReferenceKind::Text) { Out+=TEXT(" p. ")+C.Page.Text; } }
  for (const auto& C:R.ReprintSelectors) { Out+=TEXT("\nReprinted as: ")+Selector(C); } return FText::FromString(Out);
 }
 bool HasGrants(const FDnd5eClassRecord& R)
 { return R.bHasStartingProficiencies||R.bHasMulticlassing||R.bHasStartingEquipment||!R.AdditionalSpells.IsEmpty()||!R.GrantProgressions.IsEmpty(); }
}
