#include "Browser/Dnd5eBrowserLabels.h"
FString Dnd5eBrowserLabels::OptionType(const FString& Code,bool bFeat)
{
 const TMap<FString,FString> Feats={{TEXT("D"),TEXT("Dragonmark")},{TEXT("DG"),TEXT("Dark Gift")},{TEXT("G"),TEXT("General")},{TEXT("O"),TEXT("Origin")},{TEXT("FS"),TEXT("Fighting Style")},{TEXT("FS:P"),TEXT("Fighting Style Replacement (Paladin)")},{TEXT("FS:R"),TEXT("Fighting Style Replacement (Ranger)")},{TEXT("EB"),TEXT("Epic Boon")}};
 const TMap<FString,FString> Features={{TEXT("AI"),TEXT("Artificer Infusion")},{TEXT("ED"),TEXT("Elemental Discipline")},{TEXT("EI"),TEXT("Eldritch Invocation")},{TEXT("MM"),TEXT("Metamagic")},{TEXT("MV"),TEXT("Maneuver")},{TEXT("MV:B"),TEXT("Battle Master Maneuver")},{TEXT("MV:C2-UA"),TEXT("Cavalier Maneuver (UA)")},{TEXT("AS"),TEXT("Arcane Shot")},{TEXT("AS:V1-UA"),TEXT("Arcane Shot V1 (UA)")},{TEXT("AS:V2-UA"),TEXT("Arcane Shot V2 (UA)")},{TEXT("OTH"),TEXT("Other")},{TEXT("FS:F"),TEXT("Fighter Fighting Style")},{TEXT("FS:B"),TEXT("Bard Fighting Style")},{TEXT("FS:P"),TEXT("Paladin Fighting Style")},{TEXT("FS:R"),TEXT("Ranger Fighting Style")},{TEXT("PB"),TEXT("Pact Boon")},{TEXT("OR"),TEXT("Onomancy Resonant")},{TEXT("RN"),TEXT("Rune Knight Rune")},{TEXT("AF"),TEXT("Alchemical Formula")},{TEXT("TT"),TEXT("Traveler's Trick")},{TEXT("RP"),TEXT("Renown Perk")}};
 const auto* Label=(bFeat?Feats:Features).Find(Code);return Label?*Label+TEXT(" (")+Code+TEXT(")"):Code;
}
FString Dnd5eBrowserLabels::CreationType(const FString& Code)
{
 static const TMap<FString,FString> Types={
  {TEXT("CS"),TEXT("Character Secret")},{TEXT("SG"),TEXT("Supernatural Gift")},
  {TEXT("RF:B"),TEXT("Background Replacement Feature")},{TEXT("DG"),TEXT("Dark Gift")},
  {TEXT("OF"),TEXT("Optional Feature")},{TEXT("PTH"),TEXT("Path")}
 };
 const auto* Label=Types.Find(Code);
 return Label?*Label:Code;
}
FString Dnd5eBrowserLabels::Grant(const FString& Field)
{
 const TMap<FString,FString> Names={{TEXT("skillProficiencies"),TEXT("Skill proficiencies")},{TEXT("toolProficiencies"),TEXT("Tool proficiencies")},{TEXT("languageProficiencies"),TEXT("Languages")},{TEXT("armorProficiencies"),TEXT("Armor training")},{TEXT("weaponProficiencies"),TEXT("Weapon proficiencies")},{TEXT("savingThrowProficiencies"),TEXT("Saving throw proficiencies")},{TEXT("skillToolLanguageProficiencies"),TEXT("Skill, tool or language training")},{TEXT("expertise"),TEXT("Expertise")},{TEXT("resist"),TEXT("Damage resistance")},{TEXT("vulnerable"),TEXT("Damage vulnerability")},{TEXT("immune"),TEXT("Damage immunity")},{TEXT("conditionImmune"),TEXT("Condition immunity")}};
 const auto* Label=Names.Find(Field);return Label?*Label:Field;
}
