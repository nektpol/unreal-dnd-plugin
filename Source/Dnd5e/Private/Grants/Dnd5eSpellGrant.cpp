// Developed by Neko Creative Technologies
#include "Grants/Dnd5eSpellGrant.h"
#include "Records/Dnd5eIdentityInternal.h"
#include "Dnd5eTags.h"

namespace
{
 bool IsAbility(FGameplayTag V)
 { return V==Dnd5e::Ability::Strength||V==Dnd5e::Ability::Dexterity||V==Dnd5e::Ability::Constitution||V==Dnd5e::Ability::Intelligence||V==Dnd5e::Ability::Wisdom||V==Dnd5e::Ability::Charisma; }
 bool SameUsage(const FDnd5eSpellGrantUsage& A,const FDnd5eSpellGrantUsage& B)
 { return A.Kind==B.Kind&&A.bHasCount==B.bHasCount&&A.Count==B.Count&&A.CountAbility==B.CountAbility&&A.bUseProficiencyBonus==B.bUseProficiencyBonus&&A.bEach==B.bEach; }
}
namespace Dnd5e::Grants
{
 bool ValidateSpellGrants(const TArray<FDnd5eSpellGrantSet>& Values)
 {
  if (Values.Num()>1024) { return false; }
  for (const auto& Set:Values)
  {
   if ((Set.Ability.IsValid()+!Set.AbilityChoices.IsEmpty()+Set.bInheritAbility)>1) { return false; }
   for (const auto& A:Set.AbilityChoices) { if (!IsAbility(A)) { return false; } }
   if ((Set.Ability.IsValid()&&!IsAbility(Set.Ability))||Set.Grants.Num()>65536) { return false; }
   TMap<FString,FDnd5eSpellGrantUsage> Pools;
   for (const auto& G:Set.Grants)
   {
    if (G.Mode<EDnd5eSpellGrantMode::Known||G.Mode>EDnd5eSpellGrantMode::Expanded||G.Unlock>EDnd5eSpellGrantUnlock::SpellLevel) { return false; }
    if ((G.Unlock==EDnd5eSpellGrantUnlock::Unspecified&&G.Level!=0)||(G.Unlock==EDnd5eSpellGrantUnlock::Level&&(G.Level<1||G.Level>20))||
     (G.Unlock==EDnd5eSpellGrantUnlock::SpellLevel&&(G.Level<0||G.Level>9))) { return false; }
    const auto& U=G.Usage;
    if (U.Kind>EDnd5eSpellGrantUsageKind::Limited||U.GroupKey.IsEmpty()||(U.CountAbility.IsValid()&&!IsAbility(U.CountAbility))) { return false; }
    if (U.Kind==EDnd5eSpellGrantUsageKind::Unspecified||U.Kind==EDnd5eSpellGrantUsageKind::AtWill||U.Kind==EDnd5eSpellGrantUsageKind::Ritual)
    { if (U.bHasCount||U.CountAbility.IsValid()||U.bUseProficiencyBonus||U.bEach) { return false; } }
    else if ((U.bHasCount+U.CountAbility.IsValid()+U.bUseProficiencyBonus)!=1||(U.bHasCount&&U.Count<1)) { return false; }
    if (U.Kind==EDnd5eSpellGrantUsageKind::Resource&&Set.ResourceName.TrimStartAndEnd().IsEmpty()) { return false; }
    if (const auto* Previous=Pools.Find(U.GroupKey)) { if (!SameUsage(*Previous,U)) { return false; } } else { Pools.Add(U.GroupKey,U); }
    if (G.Selection==EDnd5eSpellGrantSelection::Specific)
    { if (G.Count!=1||G.Spells.Num()!=1||G.bHasFilter||!G.Filter.IsEmpty()) { return false; } }
    else if (G.Selection==EDnd5eSpellGrantSelection::Choose)
    { if (G.Count<1||G.bHasFilter==!G.Spells.IsEmpty()||(!G.bHasFilter&&(G.Count>G.Spells.Num()||!G.Filter.IsEmpty()))) { return false; } }
    else if (G.Selection==EDnd5eSpellGrantSelection::All)
    { if (!G.bHasFilter||!G.Spells.IsEmpty()||G.Count!=0) { return false; } }
    else { return false; }
    if (G.Spells.Num()>1024) { return false; }
    for (const auto& Spell:G.Spells)
    {
     FString Normalized;const auto& R=Spell.Selector;
     if (R.Category!=Dnd5e::Category::Spell||R.Qualifier.IsValid()||!IdentityInternal::NormalizeIdPart(R.Name,false,Normalized)||
      (R.bHasSource&&!IdentityInternal::NormalizeIdPart(R.SourceId,false,Normalized))||(Spell.bHasCastLevel&&(Spell.CastLevel<0||Spell.CastLevel>9))) { return false; }
    }
   }
  } return true;
 }
 bool ValidateFixedSpells(const TArray<FDnd5eFixedSpellProgression>& Values)
 {
  int32 Previous=0;
  for (const auto& V:Values)
  {
   if (V.Level<1||V.Level>20||V.SpellLevel<0||V.SpellLevel>9||V.Count<0) { return false; }
   const int32 Key=V.Level*10+V.SpellLevel;if (Key<=Previous) { return false; } Previous=Key;
  } return true;
 }
}
