// Developed by Neko Creative Technologies
#include "Readers/Vehicles/Dnd5eJsonVehicleReader.h"
#include "Readers/Vehicles/Dnd5eJsonVehicleInternal.h"
#include "Catalog/Vehicles/Dnd5eVehicleCatalog.h"
#include "Readers/Dnd5eJsonPublicationReader.h"
#include "Readers/Dnd5eJsonMovement.h"
#include "Readers/Dnd5eJsonDefenses.h"

namespace Dnd5eJsonReader::Vehicles
{
 template<class T>
 bool CodesList(const FJsonObject& O,const TCHAR* Key,const FString& At,const TMap<FString,T>& CodesByName,TArray<T>& Out,FReadState& S)
 {
  return Each(FindExactField(O,Key),AppendPointer(At,Key),S,[&](const Value& Item,const FString& P)
  {
   FString Code;if (!GrantValues::Text(Item,P,Code,S)) { return false; }
   const auto* Found=CodesByName.Find(Code);
   if (!Found||Out.Contains(*Found)) { return Fail(S,Codes::InvalidFieldValue,P,TEXT("Unknown or duplicate vehicle code.")); }
   Out.Add(*Found);return true;
  });
 }

 static bool ReadKind(const FJsonObject& O,const FString& At,Record& R,FReadState& S)
 {
  if (R.Identity.Category==Dnd5e::Category::VehicleUpgrade)
  {
   using U=EDnd5eVehicleUpgradeType;
   static const TMap<FString,U> CodesByName={{TEXT("SHP:H"),U::ShipHull},{TEXT("SHP:M"),U::ShipMovement},{TEXT("SHP:W"),U::ShipWeapon},
    {TEXT("SHP:F"),U::ShipFigurehead},{TEXT("SHP:O"),U::ShipMiscellaneous},{TEXT("IWM:W"),U::WarMachineWeapon},
    {TEXT("IWM:A"),U::WarMachineArmor},{TEXT("IWM:G"),U::WarMachineGadget}};
   R.Kind=Kind::Upgrade;
   return CodesList(O,TEXT("upgradeType"),At,CodesByName,R.UpgradeTypes,S);
  }
  static const TMap<FString,Kind> Types={{TEXT("SHIP"),Kind::Ship},{TEXT("SPELLJAMMER"),Kind::Spelljammer},
   {TEXT("INFWAR"),Kind::InfernalWarMachine},{TEXT("ELEMENTAL_AIRSHIP"),Kind::ElementalAirship},{TEXT("CREATURE"),Kind::Creature},{TEXT("OBJECT"),Kind::Object}};
  FString Type;const FString P=AppendPointer(At,TEXT("vehicleType"));
  if (!GrantValues::Text(FindExactField(O,TEXT("vehicleType")),P,Type,S)) { return false; }
  const auto* Found=Types.Find(Type);
  if (!Found) { return Fail(S,Codes::UnsupportedRequiredValue,P,TEXT("Unknown vehicle type.")); }
  R.Kind=*Found;
  using T=EDnd5eVehicleTerrain;
  static const TMap<FString,T> Terrains={{TEXT("land"),T::Land},{TEXT("sea"),T::Sea},{TEXT("air"),T::Air},{TEXT("space"),T::Space}};
  return CodesList(O,TEXT("terrain"),At,Terrains,R.Terrain,S);
 }

 static bool ReadCapacity(const FJsonObject& O,const FString& At,Record& R,FReadState& S)
 {
  if (!Sizes(O,At,R.Sizes,S)||!Price(O,At,R.Cost,S)||!OptionalInt(O,TEXT("capCrew"),At,R.Crew,S)||
      !OptionalInt(O,TEXT("capPassenger"),At,R.Passengers,S)||!OptionalInt(O,TEXT("capCreature"),At,R.CreatureCapacity,S)||
      !Note(O,TEXT("capCrewNote"),At,R.CrewNote,S)) { return false; }
  if (const auto V=FindExactField(O,TEXT("dimensions")))
  {
   if (!Each(V,AppendPointer(At,TEXT("dimensions")),S,[&](const Value& Item,const FString& P)
   {
    FString Text;int32 Feet=0;
    if (!GrantValues::Text(Item,P,Text,S)) { return false; }
    if (!Text.RemoveFromEnd(TEXT(" ft."))||!TryParseBoundedIntegerToken(Text,1,MAX_int32,Feet))
    { return Fail(S,Codes::InvalidFieldValue,P,TEXT("Expected a dimension in feet.")); }
    R.Dimensions.Add(MakeCreatureSpeedDistance(Feet));return true;
   })) { return false; }
  }
  if (const auto V=FindExactField(O,TEXT("weight")))
  {
   R.Weight.Unit=EDnd5eMassUnit::Pounds;
   if (!ReadNonnegativeNumber(V,AppendPointer(At,TEXT("weight")),R.Weight.Amount,S)) { return false; }
  }
  if (const auto V=FindExactField(O,TEXT("capCargo")))
  {
   if (V->Type==EJson::String) { return Note(O,TEXT("capCargo"),At,R.CargoNote,S); }
   R.CargoCapacity.Unit=R.Kind==Kind::InfernalWarMachine?EDnd5eMassUnit::Pounds:EDnd5eMassUnit::Tons;
   return ReadNonnegativeNumber(V,AppendPointer(At,TEXT("capCargo")),R.CargoCapacity.Amount,S);
  }
  return true;
 }

 static bool TravelValue(const Value& V,const FString& At,bool bPace,bool bMode,EDnd5eCreatureMovementMode Mode,Record& R,FReadState& S)
 {
  auto* Row=R.Travel.FindByPredicate([&](const auto& X){return X.bHasMode==bMode&&X.Mode==Mode;});
  if (!Row) { Row=&R.Travel.AddDefaulted_GetRef();Row->bHasMode=bMode;Row->Mode=Mode; }
  if (!bPace)
  {
   FDnd5eCreatureSpeed Speed;
   if (!ReadCreatureSpeed(V,At,Mode,Speed,S)) { return false; }
   Row->Speed=Speed.Distance;Row->Condition=MoveTemp(Speed.Condition);return true;
  }
  auto& N=Row->MilesPerHour;
  if (V->Type!=EJson::String) { return ReadNonnegativeNumber(V,At,N,S); }
  N.SourceLiteral=V->AsString();int32 Whole=0;
  if (!N.SourceLiteral.EndsWith(TEXT("\u00bd"))||!TryParseBoundedIntegerToken(N.SourceLiteral.LeftChop(1),0,MAX_int32,Whole))
  { return Fail(S,Codes::InvalidFieldValue,At,TEXT("Expected numeric pace or a whole number followed by a half.")); }
  N.Kind=EDnd5eNumberKind::Decimal;N.Decimal=Whole+0.5;return true;
 }

 static bool Travel(const FJsonObject& O,const FString& At,Record& R,FReadState& S)
 {
  for (const bool bPace:{false,true})
  {
   const TCHAR* Key=bPace?TEXT("pace"):TEXT("speed");const auto V=FindExactField(O,Key);if (!V) { continue; }
   const FString P=AppendPointer(At,Key);
   if (V->Type!=EJson::Object)
   {
    if (!TravelValue(V,P,bPace,false,EDnd5eCreatureMovementMode::Walk,R,S)) { return false; }
    continue;
   }
   TSharedPtr<FJsonObject> Modes;
   if (!RequireObject(V,P,Modes,S)||!CheckAllowedKeys(*Modes,{TEXT("walk"),TEXT("burrow"),TEXT("climb"),TEXT("fly"),TEXT("swim"),TEXT("canHover")},P,S)) { return false; }
   if (bPace&&FindExactField(*Modes,TEXT("canHover"))) { return Fail(S,Codes::InvalidFieldValue,P,TEXT("Hover belongs to speed.")); }
   if (!bPace&&!ReadOptionalBool(*Modes,TEXT("canHover"),P,R.bCanHover,S)) { return false; }
   bool bAny=false;
   for (const auto& Pair:CreatureMovementKeys)
   {
    const auto Item=FindExactField(*Modes,Pair.Key);if (!Item) { continue; }
    if (!TravelValue(Item,AppendPointer(P,Pair.Key),bPace,true,Pair.Mode,R,S)) { return false; }
    bAny=true;
   }
   if (!bAny) { return Fail(S,Codes::InvalidFieldValue,P,TEXT("Expected a movement mode.")); }
  }
  return true;
 }

 bool Token(const FString& Name,const FString& Source,const FString& P,FDnd5eMediaReference& Out,FReadState& S)
 {
  const FString Path=TEXT("vehicles/tokens/")+Source+TEXT("/")+Name+TEXT(".webp");
  if (Name.Contains(TEXT("/"))||Source.Contains(TEXT("/"))||!Dnd5eMedia::IsDatasetRelativePath(Path))
  { return Fail(S,Codes::InvalidFieldValue,P,TEXT("Invalid local token name or source.")); }
  Out.Kind=EDnd5eMediaReferenceKind::DatasetRelative;Out.RelativePath=Path;return true;
 }

 static bool ReadVehicle(const FJsonObject& O,const FString& At,Record& R,FReadState& S)
 {
  if (const auto V=FindExactField(O,TEXT("type")))
  { if (!GrantValues::Text(V,AppendPointer(At,TEXT("type")),R.CreatureType,S)) { return false; } }
  for (const TCHAR* Key:{TEXT("str"),TEXT("dex"),TEXT("con"),TEXT("int"),TEXT("wis"),TEXT("cha")})
  {
   if (const auto V=FindExactField(O,Key))
   {
    auto& A=R.Abilities.AddDefaulted_GetRef();A.Ability=GrantValues::Ability(Key);
    if (!GrantValues::Int(V,AppendPointer(At,Key),0,30,A.Score,S)) { return false; }
   }
  }
  if (const auto V=FindExactField(O,TEXT("actionThresholds")))
  {
   const FString P=AppendPointer(At,TEXT("actionThresholds"));TSharedPtr<FJsonObject> Counts;
   if (!RequireObject(V,P,Counts,S)) { return false; }
   if (Counts->Values.IsEmpty()) { return Fail(S,Codes::InvalidFieldValue,P,TEXT("Empty crew thresholds.")); }
   for (const auto& Key:GrantValues::Keys(*Counts))
   {
    auto& Row=R.ActionThresholds.AddDefaulted_GetRef();const FString Path=AppendPointer(P,Key);
    if (!TryParseBoundedIntegerToken(Key,0,MAX_int32,Row.Actions)) { return Fail(S,Codes::InvalidFieldValue,Path,TEXT("Invalid action count.")); }
    if (!GrantValues::Int(FindExactField(*Counts,*Key),Path,0,MAX_int32,Row.MinimumCrew,S)) { return false; }
   }
   R.ActionThresholds.Sort([](const auto& A,const auto& B){return A.Actions<B.Actions;});
  }
  bool bToken=false;
  if (!ReadOptionalBool(O,TEXT("hasToken"),At,bToken,S)||!ReadOptionalBool(O,TEXT("tokenCustom"),At,R.bCustomToken,S)) { return false; }
  if (FindExactField(O,TEXT("tokenCredit"))&&!ReadRequiredString(O,TEXT("tokenCredit"),At,R.TokenCredit,S)) { return false; }
  if (bToken&&!Token(R.Identity.Name,R.Identity.SourceId,AppendPointer(At,TEXT("hasToken")),R.Token,S)) { return false; }
  return ReadCapacity(O,At,R,S)&&Travel(O,At,R,S)&&Integrity(O,At,R.Integrity,S,true)&&Components(O,At,R,S)&&
   ReadCreatureDefenseList(O,TEXT("immune"),false,At,R.DamageImmunities,S)&&ReadCreatureDefenseList(O,TEXT("conditionImmune"),true,At,R.ConditionImmunities,S);
 }

 bool ReadReprints(const FJsonObject& O,const FString& At,Record& R,FReadState& S)
 {
  const auto V=FindExactField(O,TEXT("reprintedAs"));if (!V) { return true; }
  const FString P=AppendPointer(At,TEXT("reprintedAs"));const TArray<TSharedPtr<FJsonValue>>* Items=nullptr;
  if (!RequireArray(V,P,Items,S)) { return false; }
  if (Items->Num()>1024) { return Fail(S,Codes::ResourceLimitExceeded,P,TEXT("Reprint limit exceeded.")); }
  const TCHAR* Tag=R.Identity.Category==Dnd5e::Category::Vehicle?TEXT("vehicle"):TEXT("vehupgrade");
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
      !ReadKind(O,At,R,S)||!ReadReprints(O,At,R,S)) { return false; }
  const bool bUpgrade=R.Kind==Kind::Upgrade;
  if (!bUpgrade&&!ReadVehicle(O,At,R,S)) { return false; }
  static const TSet<FString> Common={TEXT("name"),TEXT("source"),TEXT("page"),TEXT("reprintedAs"),
   TEXT("otherSources"),TEXT("srd"),TEXT("srd52"),TEXT("basicRules"),TEXT("basicRules2024")};
  static const TSet<FString> Mechanics={TEXT("vehicleType"),TEXT("type"),TEXT("terrain"),TEXT("size"),TEXT("dimensions"),
   TEXT("weight"),TEXT("capCargo"),TEXT("capCrew"),TEXT("capCrewNote"),TEXT("capPassenger"),TEXT("capCreature"),TEXT("cost"),
   TEXT("ac"),TEXT("hp"),TEXT("hull"),TEXT("speed"),TEXT("pace"),TEXT("actionThresholds"),TEXT("immune"),TEXT("conditionImmune"),
   TEXT("str"),TEXT("dex"),TEXT("con"),TEXT("int"),TEXT("wis"),TEXT("cha"),TEXT("control"),TEXT("movement"),TEXT("weapon"),
   TEXT("station"),TEXT("hasToken"),TEXT("tokenCredit"),TEXT("tokenCustom")};
  static const TMap<FString,TArray<FDnd5eContentBlock> Record::*> Sections={
   {TEXT("entries"),&Record::Description},{TEXT("trait"),&Record::Traits},{TEXT("action"),&Record::Actions},
   {TEXT("actionStation"),&Record::ActionStations},{TEXT("reaction"),&Record::Reactions}};
  if (bUpgrade&&!FindExactField(O,TEXT("entries"))) { return Fail(S,Codes::MissingRequiredField,AppendPointer(At,TEXT("entries")),TEXT("Missing upgrade description.")); }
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
   if (Key==TEXT("upgradeType"))
   {
    if (!bUpgrade) { return Fail(S,Codes::InvalidFieldValue,P,TEXT("Upgrade type on a vehicle.")); }
    continue;
   }
   if (bUpgrade&&((Section&&Key!=TEXT("entries"))||Mechanics.Contains(Key)))
   { return Fail(S,Codes::InvalidFieldValue,P,TEXT("Vehicle field on an upgrade.")); }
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
   AddDiagnostic(S,EDnd5eDiagnosticSeverity::Warning,TEXT("Dnd5e.Vehicles.PreservedDeclaration"),P,TEXT("Unknown declaration retained."));
  }
  return true;
 }
}

FDnd5eJsonVehicleReadResult FDnd5eJsonVehicleReader::ReadDocuments(const TArray<FDnd5eJsonDocument>& Documents)
{
 return Dnd5eJsonReader::Publications::Read<FDnd5eVehicleRecord,FDnd5eJsonVehicleReadResult,FDnd5eVehicleCatalog>(
  Documents,{{TEXT("vehicle"),TEXT("vehicleFluff"),Dnd5e::Category::Vehicle},{TEXT("vehicleUpgrade"),TEXT("vehicleUpgradeFluff"),Dnd5e::Category::VehicleUpgrade}},
  TEXT("Dnd5e.Vehicles.InvalidInput"),Dnd5e::Vehicles::TryMakeId,Dnd5eJsonReader::Vehicles::ReadPrimary);
}
