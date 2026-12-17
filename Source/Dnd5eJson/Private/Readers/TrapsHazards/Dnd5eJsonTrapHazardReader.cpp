// Developed by Neko Creative Technologies
#include "Readers/TrapsHazards/Dnd5eJsonTrapHazardReader.h"
#include "Catalog/TrapsHazards/Dnd5eTrapHazardCatalog.h"
#include "Readers/Dnd5eJsonPublicationReader.h"
#include "Readers/Grants/Dnd5eJsonGrantValueInternal.h"
#include "Dnd5eTags.h"

namespace Dnd5eJsonReader::TrapsHazards
{
 using Record=FDnd5eTrapHazardRecord;
 using Kind=EDnd5eTrapHazardKind;

 bool ReadKind(const FJsonObject& O,const FString& At,Record& R,FReadState& S)
 {
  static const TMap<FString,Kind> Traps={{TEXT("MECH"),Kind::MechanicalTrap},{TEXT("MAG"),Kind::MagicalTrap},
   {TEXT("SMPL"),Kind::SimpleTrap},{TEXT("CMPX"),Kind::ComplexTrap},{TEXT("HAUNT"),Kind::HauntedTrap},{TEXT("TRP"),Kind::Trap}};
  static const TMap<FString,Kind> Hazards={{TEXT("HAZ"),Kind::Hazard},{TEXT("WTH"),Kind::Weather},{TEXT("ENV"),Kind::EnvironmentalHazard},
   {TEXT("WLD"),Kind::WildernessHazard},{TEXT("GEN"),Kind::Generic},{TEXT("EST"),Kind::EldritchStorm}};
  const bool bTrap=R.Identity.Category==Dnd5e::Category::Trap;
  if (!bTrap&&!FindExactField(O,TEXT("trapHazType"))) { R.Kind=Kind::Hazard;return true; }
  FString Code;
  if (!ReadRequiredString(O,TEXT("trapHazType"),At,Code,S)) { return false; }
  const auto* Found=(bTrap?Traps:Hazards).Find(Code);
  if (!Found) { return Fail(S,Codes::InvalidFieldValue,AppendPointer(At,TEXT("trapHazType")),TEXT("Unknown type for this category.")); }
  R.Kind=*Found;return true;
 }

 bool ReadRatings(const FJsonObject& O,const FString& At,Record& R,FReadState& S)
 {
  const auto V=FindExactField(O,TEXT("rating"));if (!V) { return true; }
  const FString P=AppendPointer(At,TEXT("rating"));const TArray<TSharedPtr<FJsonValue>>* Items=nullptr;
  if (!RequireArray(V,P,Items,S)) { return false; }
  if (Items->IsEmpty()||Items->Num()>4) { return Fail(S,Codes::InvalidFieldValue,P,TEXT("Expected one to four tier ratings.")); }
  static const TMap<FString,EDnd5eThreat> Threats={{TEXT("deadly"),EDnd5eThreat::Deadly},{TEXT("dangerous"),EDnd5eThreat::Dangerous},
   {TEXT("moderate"),EDnd5eThreat::Moderate},{TEXT("setback"),EDnd5eThreat::Setback},{TEXT("nuisance"),EDnd5eThreat::Nuisance}};
  TSet<int32> Seen;
  for (int32 I=0;I<Items->Num();++I)
  {
   const FString Path=AppendPointer(P,FString::FromInt(I));
   TSharedPtr<FJsonObject> Item;FString Code,Literal;
   auto& Rating=R.Ratings.AddDefaulted_GetRef();
   if (!RequireObject((*Items)[I],Path,Item,S)||!CheckAllowedKeys(*Item,{TEXT("tier"),TEXT("threat")},Path,S)||
       !ReadRequiredInteger(*Item,TEXT("tier"),Path,1,4,Rating.Tier,Literal,S)||!ReadRequiredString(*Item,TEXT("threat"),Path,Code,S)) { return false; }
   if (Seen.Contains(Rating.Tier)) { return Fail(S,Codes::InvalidFieldValue,AppendPointer(Path,TEXT("tier")),TEXT("Repeated rating tier.")); }
   Seen.Add(Rating.Tier);
   const auto* Threat=Threats.Find(Code);
   if (!Threat) { return Fail(S,Codes::UnsupportedRequiredValue,AppendPointer(Path,TEXT("threat")),TEXT("Unknown threat.")); }
   Rating.Threat=*Threat;
  }
  return true;
 }

 bool ReadTrapDurations(const FJsonObject& O,const FString& At,Record& R,FReadState& S)
 {
  const auto V=FindExactField(O,TEXT("duration"));if (!V) { return true; }
  const FString P=AppendPointer(At,TEXT("duration"));const TArray<TSharedPtr<FJsonValue>>* Items=nullptr;
  if (!RequireArray(V,P,Items,S)) { return false; }
  if (Items->IsEmpty()||Items->Num()>1024) { return Fail(S,Codes::InvalidFieldValue,P,TEXT("Expected 1 to 1024 durations.")); }
  for (int32 I=0;I<Items->Num();++I)
  {
   const FString Path=AppendPointer(P,FString::FromInt(I));
   TSharedPtr<FJsonObject> Item;FString Type;
   if (!RequireObject((*Items)[I],Path,Item,S)||!ReadRequiredString(*Item,TEXT("type"),Path,Type,S)) { return false; }
   auto& D=R.Durations.AddDefaulted_GetRef();
   if (Type==TEXT("instant"))
   {
    if (!CheckAllowedKeys(*Item,{TEXT("type")},Path,S)) { return false; }
    D.Kind=EDnd5eDurationKind::Instantaneous;
   }
   else if (Type==TEXT("special"))
   {
    TSharedPtr<FJsonValue> Condition;
    const auto Location=AppendPointer(Path,TEXT("condition"));
    if (!CheckAllowedKeys(*Item,{TEXT("type"),TEXT("condition")},Path,S)||
        !ReadRequiredValue(*Item,TEXT("condition"),EJson::String,Path,Condition,S)) { return false; }
    if (Condition->AsString().TrimStartAndEnd().IsEmpty()) { return Fail(S,Codes::InvalidFieldValue,Location,TEXT("Empty duration condition.")); }
    D.Kind=EDnd5eDurationKind::Special;
    if (!ReadContent(Condition,Location,D.Description.AddDefaulted_GetRef(),S)) { return false; }
   }
   else { return Fail(S,Codes::UnsupportedRequiredValue,AppendPointer(Path,TEXT("type")),TEXT("Unknown trap duration.")); }
  }
  return true;
 }

 bool ReadTrapFields(const FJsonObject& O,const FString& At,Record& R,FReadState& S)
 {
  if (!ReadTrapDurations(O,At,R,S)) { return false; }
  if (const auto V=FindExactField(O,TEXT("hauntBonus")))
  {
   const FString P=AppendPointer(At,TEXT("hauntBonus"));FString Bonus;
   if (!GrantValues::Text(V,P,Bonus,S)) { return false; }
   const bool bNegative=Bonus.StartsWith(TEXT("-"));
   if (!TryParseBoundedIntegerToken(Bonus.Mid(bNegative||Bonus.StartsWith(TEXT("+"))?1:0),0,MAX_int32,R.HauntBonus))
   { return Fail(S,Codes::InvalidFieldValue,P,TEXT("Expected a signed integer bonus.")); }
   if (bNegative) { R.HauntBonus=-R.HauntBonus; }
   R.bHasHauntBonus=true;
  }
  if (FindExactField(O,TEXT("initiative")))
  {
   int32 Code=0;FString Literal;
   if (!ReadRequiredInteger(O,TEXT("initiative"),At,1,3,Code,Literal,S)) { return false; }
   R.Initiative=Code==1?EDnd5eTrapInitiative::Count10:Code==2?EDnd5eTrapInitiative::Count20:EDnd5eTrapInitiative::Counts20And10;
  }
  if (const auto V=FindExactField(O,TEXT("initiativeNote")))
  {
   const FString P=AppendPointer(At,TEXT("initiativeNote"));FString Note;
   if (R.Initiative==EDnd5eTrapInitiative::Unspecified) { return Fail(S,Codes::InvalidFieldValue,P,TEXT("An initiative note needs an initiative.")); }
   if (!GrantValues::Text(V,P,Note,S)||!ReadInlines(Note,P,R.InitiativeNote,S)) { return false; }
  }
  return true;
 }

 bool ReadReprints(const FJsonObject& O,const FString& At,Record& R,FReadState& S)
 {
  const auto V=FindExactField(O,TEXT("reprintedAs"));if (!V) { return true; }
  const FString P=AppendPointer(At,TEXT("reprintedAs"));const TArray<TSharedPtr<FJsonValue>>* Items=nullptr;
  if (!RequireArray(V,P,Items,S)) { return false; }
  if (Items->Num()>1024) { return Fail(S,Codes::ResourceLimitExceeded,P,TEXT("Reprint limit exceeded.")); }
  const TCHAR* Tag=R.Identity.Category==Dnd5e::Category::Trap?TEXT("trap"):TEXT("hazard");
  for (int32 I=0;I<Items->Num();++I)
  {
   const FString Path=AppendPointer(P,FString::FromInt(I));FString Uid,Display;TArray<FString> Parts;
   if (!GrantValues::Text((*Items)[I],Path,Uid,S)) { return false; }
   Uid.ParseIntoArray(Parts,TEXT("|"),false);
   auto& Target=R.ReprintSelectors.AddDefaulted_GetRef();
   if (Parts.Num()!=2||!TryReadRecordSelector(Tag,Parts,Target,Display)||!Target.bHasSource)
   { return Fail(S,Codes::InvalidFieldValue,Path,TEXT("Expected a reprint name and publication.")); }
  }
  return true;
 }

 bool ReadPrimary(const FJsonObject& O,const FString& At,Record& R,FReadState& S)
 {
  auto& Origin=R.Header.Provenance[0];
  R.Header.DisplayName=R.Identity.Name;R.SourceRecordJson=Origin.AdditionalMetadataJson;
  if (!ReadSourceMemberships(O,At,Origin.Memberships,S)||!ReadSourceCitations(O,TEXT("otherSources"),At,R.OtherSources,S)||
      !ReadKind(O,At,R,S)||!ReadRatings(O,At,R,S)||!ReadReprints(O,At,R,S)) { return false; }
  const bool bTrap=R.Identity.Category==Dnd5e::Category::Trap;
  if (bTrap&&!ReadTrapFields(O,At,R,S)) { return false; }
  static const TSet<FString> Common={TEXT("name"),TEXT("source"),TEXT("page"),TEXT("trapHazType"),TEXT("rating"),TEXT("reprintedAs"),
   TEXT("otherSources"),TEXT("srd"),TEXT("srd52"),TEXT("basicRules"),TEXT("basicRules2024")};
  static const TSet<FString> Mechanics={TEXT("duration"),TEXT("hauntBonus"),TEXT("initiative"),TEXT("initiativeNote")};
  static const TMap<FString,TArray<FDnd5eContentBlock> Record::*> Sections={
   {TEXT("entries"),&Record::Description},{TEXT("trigger"),&Record::Trigger},{TEXT("effect"),&Record::Effect},
   {TEXT("eActive"),&Record::ActiveElements},{TEXT("eDynamic"),&Record::DynamicElements},
   {TEXT("eConstant"),&Record::ConstantElements},{TEXT("countermeasures"),&Record::Countermeasures}};
  if (!FindExactField(O,TEXT("entries"))) { return Fail(S,Codes::MissingRequiredField,AppendPointer(At,TEXT("entries")),TEXT("Missing description.")); }
  for (const auto& Key:GrantValues::Keys(O))
  {
   if (Common.Contains(Key)) { continue; }
   const FString P=AppendPointer(At,Key);
   if (Key==TEXT("_copy")||Key==TEXT("_versions")) { return Fail(S,Codes::UnsupportedRequiredValue,P,TEXT("Unsupported primary inheritance.")); }
   if (Key==TEXT("hasFluff")||Key==TEXT("hasFluffImages"))
   {
    bool bFlag=false;if (!ReadOptionalBool(O,*Key,At,bFlag,S)) { return false; }
    auto& Hint=Key==TEXT("hasFluff")?R.SupplementaryTextHint:R.SupplementaryImagesHint;
    Hint=bFlag?EDnd5eDataAvailability::Present:EDnd5eDataAvailability::Absent;
    continue;
   }
   const auto* Section=Sections.Find(Key);
   if (!bTrap&&((Section&&Key!=TEXT("entries"))||Mechanics.Contains(Key)))
   { return Fail(S,Codes::InvalidFieldValue,P,TEXT("Trap field on a hazard.")); }
   if (Mechanics.Contains(Key)) { continue; }
   if (Section)
   {
    auto& Blocks=R.*(*Section);
    if (!ReadBlocks(FindExactField(O,*Key),P,Blocks,S)) { return false; }
    if (Blocks.IsEmpty()) { return Fail(S,Codes::InvalidFieldValue,P,TEXT("Empty content section.")); }
    continue;
   }
   auto& X=R.PreservedFields.AddDefaulted_GetRef();X.Field=Key;X.Metadata=MakeContentMetadata(P,S);
   if (!SerializeValue(FindExactField(O,*Key),X.SourceJson,P,S)) { return false; }
   AddDiagnostic(S,EDnd5eDiagnosticSeverity::Warning,TEXT("Dnd5e.TrapsHazards.PreservedDeclaration"),P,TEXT("Unknown declaration retained."));
  }
  return true;
 }
}

FDnd5eJsonTrapHazardReadResult FDnd5eJsonTrapHazardReader::ReadDocuments(const TArray<FDnd5eJsonDocument>& Documents)
{
 return Dnd5eJsonReader::Publications::Read<FDnd5eTrapHazardRecord,FDnd5eJsonTrapHazardReadResult,FDnd5eTrapHazardCatalog>(
  Documents,{{TEXT("trap"),TEXT("trapFluff"),Dnd5e::Category::Trap},{TEXT("hazard"),TEXT("hazardFluff"),Dnd5e::Category::Hazard}},
  TEXT("Dnd5e.TrapsHazards.InvalidInput"),Dnd5e::TrapsHazards::TryMakeId,Dnd5eJsonReader::TrapsHazards::ReadPrimary);
}
