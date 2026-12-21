// Developed by Neko Creative Technologies
#pragma once
#include "Objects/Dnd5eObjectRecord.h"
#include "Catalog/Options/Dnd5eOptionValidation.h"
#include "Dnd5eTags.h"

namespace Dnd5e::StatValidation
{
 inline bool Abilities(const TArray<FDnd5eObjectAbility>& Values,int32 Minimum)
 {
  const TSet<FGameplayTag> ValidAbilities={Dnd5e::Ability::Strength,Dnd5e::Ability::Dexterity,Dnd5e::Ability::Constitution,
   Dnd5e::Ability::Intelligence,Dnd5e::Ability::Wisdom,Dnd5e::Ability::Charisma};
  TSet<FGameplayTag> Seen;
  for (const auto& Value:Values)
  {
   if (!ValidAbilities.Contains(Value.Ability)||Seen.Contains(Value.Ability)||Value.Score<Minimum||Value.Score>30) { return false; }
   Seen.Add(Value.Ability);
  }
  return true;
 }

 inline bool Defenses(const FDnd5eRecordId& Id,const FDnd5eCreatureDefenseList& List)
 {
  using OptionValidation::Inlines;
  using K=EDnd5eCreatureDefenseEntryKind;
  if (List.Presence!=EDnd5eValuePresence::Present&&!List.Entries.IsEmpty()) { return false; }
  for (int32 I=0;I<List.Entries.Num();++I)
  {
   const auto& E=List.Entries[I];
   if (E.ParentIndex!=INDEX_NONE&&(E.ParentIndex<0||E.ParentIndex>=I||List.Entries[E.ParentIndex].Kind!=K::Group)) { return false; }
   if (E.Kind>K::Special||(E.Kind==K::Type&&E.SourceToken.TrimStartAndEnd().IsEmpty())||(E.Kind==K::Special&&E.Special.IsEmpty())||
       !Inlines(Id,E.Special)||!Inlines(Id,E.Note)||!Inlines(Id,E.PreNote)) { return false; }
  }
  return true;
 }
}
