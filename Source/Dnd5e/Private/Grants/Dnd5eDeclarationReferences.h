#pragma once
#include "Spells/Dnd5eSpellContentLibrary.h"
#include "Grants/Dnd5eEquipmentGrant.h"
#include "Dnd5eTags.h"
#include "Life/Dnd5eLifeRecord.h"
#include "Encounter/Dnd5eEncounterRecord.h"
#include "Loot/Dnd5eLootRecord.h"
#include "Options/Dnd5eCharacterOption.h"
namespace Dnd5e::DeclarationReferences
{
 constexpr int32 Limit=100000;
 template<typename Record>
 bool CollectionFailure(const Record& Owner,const FString& Path,const TCHAR* Message,TArray<FDnd5eDiagnostic>& Issues)
 {
  auto& D=Issues.AddDefaulted_GetRef();
  D.Severity=EDnd5eDiagnosticSeverity::Error;
  const auto Category=Owner.Header.RecordId.Category;
  if (Category==Dnd5e::Category::Rule) { D.Code=TEXT("Dnd5e.Rules.ReferenceCollection"); }
  else if (Dnd5e::Options::IsCategory(Category)) { D.Code=TEXT("Dnd5e.Options.ReferenceCollection"); }
  else if (Category==Dnd5e::Category::Trap||Category==Dnd5e::Category::Hazard) { D.Code=TEXT("Dnd5e.TrapsHazards.ReferenceCollection"); }
  else if (Category==Dnd5e::Category::Vehicle||Category==Dnd5e::Category::VehicleUpgrade) { D.Code=TEXT("Dnd5e.Vehicles.ReferenceCollection"); }
  else if (Category==Dnd5e::Category::Deity) { D.Code=TEXT("Dnd5e.Deities.ReferenceCollection"); }
  else if (Category==Dnd5e::Category::Cult||Category==Dnd5e::Category::Boon) { D.Code=TEXT("Dnd5e.CultsBoons.ReferenceCollection"); }
  else if (Category==Dnd5e::Category::Deck||Category==Dnd5e::Category::Card) { D.Code=TEXT("Dnd5e.Decks.ReferenceCollection"); }
  else if (Dnd5e::Life::IsCategory(Category)) { D.Code=TEXT("Dnd5e.Life.ReferenceCollection"); }
  else if (Category==Dnd5e::Encounter::Publication) { D.Code=TEXT("Dnd5e.Encounter.ReferenceCollection"); }
  else if (Dnd5e::Loot::KindOf(Category)!=EDnd5eLootKind::Unspecified) { D.Code=TEXT("Dnd5e.Loot.ReferenceCollection"); }
  else if (Category==Dnd5e::Category::Table) { D.Code=TEXT("Dnd5e.Tables.ReferenceCollection"); }
  else if (Category==Dnd5e::Category::Homecraft) { D.Code=TEXT("Dnd5e.Homecrafts.ReferenceCollection"); }
  else if (Category==Dnd5e::Category::Recipe) { D.Code=TEXT("Dnd5e.Recipes.ReferenceCollection"); }
  else if (Category==Dnd5e::Category::Object) { D.Code=TEXT("Dnd5e.Objects.ReferenceCollection"); }
  else if (Category==Dnd5e::Category::Facility) { D.Code=TEXT("Dnd5e.Bastions.ReferenceCollection"); }
  else if (Category==Dnd5e::Category::Reward) { D.Code=TEXT("Dnd5e.Rewards.ReferenceCollection"); }
  else if (Category==Dnd5e::Category::Psionic) { D.Code=TEXT("Dnd5e.Psionics.ReferenceCollection"); }
  else if (Category==Dnd5e::Category::Species||Category==Dnd5e::Category::Background) { D.Code=TEXT("Dnd5e.Origins.ReferenceCollection"); }
  else { D.Code=TEXT("Dnd5e.Classes.ReferenceCollection"); }
  D.Message=Message;D.JsonPointer=Path;
  if (!Owner.Header.Provenance.IsEmpty()) { D.RelativeFilePath=Owner.Header.Provenance[0].RelativeFilePath; }
  return false;
 }
 template<typename Record>
 bool Blocks(const Record& Owner,const TArray<FDnd5eContentBlock>& Values,const FString& Prefix,TArray<FDnd5eContentReferenceOccurrence>& Out,TArray<FDnd5eDiagnostic>& Issues)
 {
  FDnd5eSpell Proxy;Proxy.Header=Owner.Header;Proxy.Description=Values;TArray<FDnd5eContentReferenceOccurrence> Found;TArray<FDnd5eDiagnostic> Local;
  const bool Ok=UDnd5eSpellContentLibrary::CollectSpellReferences(Proxy,Found,Local);Issues.Append(Local);if (!Ok) { return false; }
  if (Found.Num()>Limit-Out.Num()) { return CollectionFailure(Owner,Prefix,TEXT("Record reference limit exceeded."),Issues); }
  for (auto& V:Found) { V.ContentPath=Prefix+V.ContentPath.RightChop(FString(TEXT("/Description")).Len());Out.Add(MoveTemp(V)); }return true;
 }
 template<typename Record>
 bool Inlines(const Record& Owner,const TArray<FDnd5eInlineContent>& Values,const FString& Prefix,TArray<FDnd5eContentReferenceOccurrence>& Out,TArray<FDnd5eDiagnostic>& Issues)
 {
  if (Values.IsEmpty()) { return true; }
  FDnd5eParagraphContent P;P.Inlines=Values;FDnd5eContentBlock B;B.Kind=Dnd5e::Content::Block::Paragraph;B.Payload=FInstancedStruct::Make<FDnd5eParagraphContent>(P);
  TArray<FDnd5eContentReferenceOccurrence> Found;if (!Blocks(Owner,{B},TEXT(""),Found,Issues)) { return false; }
  if (Found.Num()>Limit-Out.Num()) { return CollectionFailure(Owner,Prefix,TEXT("Record reference limit exceeded."),Issues); }
  const FString Stem=TEXT("/0/Payload/Inlines");for (auto& F:Found) { F.ContentPath=Prefix+F.ContentPath.RightChop(Stem.Len());Out.Add(MoveTemp(F)); }return true;
 }
 template<typename Record>
 bool Selector(const Record& Owner,const FDnd5eRecordSelector& Value,const FString& Path,const FString& Uid,TArray<FDnd5eContentReferenceOccurrence>& Out,TArray<FDnd5eDiagnostic>& Issues,const FDnd5eRecordId* Id=nullptr)
 {
  if (!Value.Category.IsValid()||Value.Name.TrimStartAndEnd().IsEmpty()||(Value.bHasSource&&Value.SourceId.TrimStartAndEnd().IsEmpty())) { return CollectionFailure(Owner,Path,TEXT("Invalid record target selector."),Issues); }
  if (Out.Num()>=Limit) { return CollectionFailure(Owner,Path,TEXT("Record reference limit exceeded."),Issues); }
  auto& F=Out.AddDefaulted_GetRef();F.ContentPath=Path;F.Reference.bHasTargetSelector=true;F.Reference.TargetSelector=Value;F.Reference.SourceReference=Uid;
  if (Id) { F.Reference.bHasTargetRecordId=true;F.Reference.TargetRecordId=*Id; }return true;
 }
 template<typename Record>
 bool CollectProgressions(const Record& Owner,TArray<FDnd5eContentReferenceOccurrence>& Out,TArray<FDnd5eDiagnostic>& Diagnostics)
 {
  for (int32 I=0;I<Owner.GrantProgressions.Num();++I)
  {
   const auto& Steps=Owner.GrantProgressions[I].Steps;
   for (int32 J=0;J<Steps.Num();++J)
   {
    const auto& Required=Steps[J].Required;
    for (int32 K=0;K<Required.Num();++K)
    {
     const FString Path=FString::Printf(TEXT("/GrantProgressions/%d/Steps/%d/Required/%d"),I,J,K);
     if (!Selector(Owner,Required[K],Path,TEXT(""),Out,Diagnostics)) { return false; }
    }
   }
  }
  return true;
 }
 template<typename Record>
 bool CollectPrerequisites(const Record& Owner,TArray<FDnd5eContentReferenceOccurrence>& Out,TArray<FDnd5eDiagnostic>& Diagnostics)
 {
  for (int32 I=0;I<Owner.Prerequisites.Num();++I)
  {
   const auto& Group=Owner.Prerequisites[I];
   if (!Inlines(Owner,Group.Note,FString::Printf(TEXT("/Prerequisites/%d/Note"),I),Out,Diagnostics)) { return false; }
   for (int32 J=0;J<Group.AllOf.Num();++J)
   {
    const auto& Term=Group.AllOf[J];const FString Path=FString::Printf(TEXT("/Prerequisites/%d/AllOf/%d"),I,J);
    if (!Inlines(Owner,Term.Display,Path+TEXT("/Display"),Out,Diagnostics)) { return false; }
    if (Term.Class.Category.IsValid()&&!Selector(Owner,Term.Class,Path+TEXT("/Class"),TEXT(""),Out,Diagnostics)) { return false; }
    if (Term.Subclass.Category.IsValid()&&!Selector(Owner,Term.Subclass,Path+TEXT("/Subclass"),TEXT(""),Out,Diagnostics)) { return false; }
    for (int32 Alt=0;Alt<Term.ProficiencyAlternatives.Num();++Alt)
    {
     const auto& Predicates=Term.ProficiencyAlternatives[Alt].AllOf;
     for (int32 K=0;K<Predicates.Num();++K)
     {
      const auto& Pred=Predicates[K];
      if (Pred.Domain!=TEXT("skill")||Pred.bAny) { continue; }
      FDnd5eRecordSelector Skill;Skill.Category=Dnd5e::Category::Skill;Skill.Name=Pred.Value;
      const auto P=Path+FString::Printf(TEXT("/ProficiencyAlternatives/%d/AllOf/%d/Value"),Alt,K);
      if (!Selector(Owner,Skill,P,Pred.Value,Out,Diagnostics)) { return false; }
     }
    }
    for (int32 K=0;K<Term.Choices.Num();++K)
    {
     const auto& Choice=Term.Choices[K];const auto P=Path+FString::Printf(TEXT("/Choices/%d"),K);
     if (!Inlines(Owner,Choice.Display,P+TEXT("/Display"),Out,Diagnostics)) { return false; }
     if (Choice.Selector.Category.IsValid()&&!Selector(Owner,Choice.Selector,P+TEXT("/Selector"),TEXT(""),Out,Diagnostics)) { return false; }
    }
   }
  }
  return true;
 }
 template<typename Record>
 bool CollectRequirements(const Record& Owner,TArray<FDnd5eContentReferenceOccurrence>& Out,TArray<FDnd5eDiagnostic>& Diagnostics)
 {
  for (int32 I=0;I<Owner.AbilityIncreases.Num();++I)
  { if (!Inlines(Owner,Owner.AbilityIncreases[I].Display,FString::Printf(TEXT("/AbilityIncreases/%d/Display"),I),Out,Diagnostics)) { return false; } }
  return CollectPrerequisites(Owner,Out,Diagnostics);
 }
 template<typename Record>
 bool CollectSpellGrantsAndReprints(const Record& Owner,TArray<FDnd5eContentReferenceOccurrence>& Out,TArray<FDnd5eDiagnostic>& Diagnostics)
 {
 for (int32 I=0;I<Owner.ReprintSelectors.Num();++I) { if (!Selector(Owner,Owner.ReprintSelectors[I],FString::Printf(TEXT("/ReprintSelectors/%d"),I),TEXT(""),Out,Diagnostics)) { return false; } }
 for (int32 I=0;I<Owner.AdditionalSpells.Num();++I) { for (int32 J=0;J<Owner.AdditionalSpells[I].Grants.Num();++J) { const auto& G=Owner.AdditionalSpells[I].Grants[J];for (int32 K=0;K<G.Spells.Num();++K)
 { if (!Selector(Owner,G.Spells[K].Selector,FString::Printf(TEXT("/AdditionalSpells/%d/Grants/%d/Spells/%d/Selector"),I,J,K),G.Spells[K].SourceUid,Out,Diagnostics)) { return false; } } } }
  return true;
 }
 template<typename Record>
 bool CollectGrants(const Record& Owner,TArray<FDnd5eContentReferenceOccurrence>& Out,TArray<FDnd5eDiagnostic>& Diagnostics)
 {
  if (!CollectSpellGrantsAndReprints(Owner,Out,Diagnostics)) { return false; }
 for (int32 I=0;I<Owner.StartingEquipment.Choices.Num();++I) { const auto& G=Owner.StartingEquipment.Choices[I];for (int32 J=0;J<G.Options.Num();++J) { for (int32 K=0;K<G.Options[J].Items.Num();++K)
 { const auto& Item=G.Options[J].Items[K];if (Item.Kind==EDnd5eEquipmentGrantKind::Item&&!Selector(Owner,Item.Item,FString::Printf(TEXT("/StartingEquipment/Choices/%d/Options/%d/Items/%d/Item"),I,J,K),TEXT(""),Out,Diagnostics)) { return false; } } } }
  return true;
 }
}
