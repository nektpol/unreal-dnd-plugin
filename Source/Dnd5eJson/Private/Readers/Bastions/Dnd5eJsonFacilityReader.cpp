// Developed by Neko Creative Technologies
#include "Readers/Bastions/Dnd5eJsonFacilityReader.h"
#include "Catalog/Bastions/Dnd5eFacilityCatalog.h"
#include "Readers/Dnd5eJsonPublicationReader.h"
#include "Readers/Grants/Dnd5eJsonGrantValueInternal.h"

#include "Readers/Options/Dnd5eJsonOptionValues.h"

namespace Dnd5eJsonReader::Bastions
{
 using Space=EDnd5eFacilitySpace;
 using Order=EDnd5eFacilityOrder;
 using Count=EDnd5eHirelingCountKind;

 Space SpaceCode(const FString& Value)
 {
  if (Value.Equals(TEXT("cramped"),ESearchCase::CaseSensitive)) { return Space::Cramped; }
  if (Value.Equals(TEXT("roomy"),ESearchCase::CaseSensitive)) { return Space::Roomy; }
  if (Value.Equals(TEXT("vast"),ESearchCase::CaseSensitive)) { return Space::Vast; }
  return Space::Unspecified;
 }

 Order OrderCode(const FString& Value)
 {
  if (Value.Equals(TEXT("craft"),ESearchCase::CaseSensitive)) { return Order::Craft; }
  if (Value.Equals(TEXT("empower"),ESearchCase::CaseSensitive)) { return Order::Empower; }
  if (Value.Equals(TEXT("harvest"),ESearchCase::CaseSensitive)) { return Order::Harvest; }
  if (Value.Equals(TEXT("recruit"),ESearchCase::CaseSensitive)) { return Order::Recruit; }
  if (Value.Equals(TEXT("research"),ESearchCase::CaseSensitive)) { return Order::Research; }
  if (Value.Equals(TEXT("trade"),ESearchCase::CaseSensitive)) { return Order::Trade; }
  return Order::Unspecified;
 }

 template<typename Code>
 bool ReadCodes(const FJsonObject& O,const TCHAR* Field,const FString& At,Code (*Decode)(const FString&),TArray<Code>& Out,FReadState& S)
 {
  const TArray<TSharedPtr<FJsonValue>>* Items=nullptr;
  if (!ReadRequiredArray(O,Field,At,Items,S)) { return false; }
  const FString Path=AppendPointer(At,Field);
  if (Items->IsEmpty()) { return Fail(S,Codes::InvalidFieldValue,Path,TEXT("Expected at least one facility value.")); }
  for (int32 I=0;I<Items->Num();++I)
  {
   const FString P=AppendPointer(Path,FString::FromInt(I));FString Text;
   if (!GrantValues::Text((*Items)[I],P,Text,S)) { return false; }
   const Code Value=Decode(Text);
   if (Value==Code::Unspecified||Out.Contains(Value)) { return Fail(S,Codes::InvalidFieldValue,P,TEXT("Unknown or duplicate facility value.")); }
   Out.Add(Value);
  }
  return true;
 }

 bool ReadStaffing(const FJsonObject& O,const FString& At,FDnd5eFacility& Out,FReadState& S)
 {
  const TArray<TSharedPtr<FJsonValue>>* Items=nullptr;
  if (!ReadRequiredArray(O,TEXT("hirelings"),At,Items,S)) { return false; }
  const FString Path=AppendPointer(At,TEXT("hirelings"));
  if (Items->IsEmpty()||Items->Num()>Out.Spaces.Num()) { return Fail(S,Codes::InvalidFieldValue,Path,TEXT("Expected one shared count or one per space.")); }
  TSet<Space> Used;
  for (int32 I=0;I<Items->Num();++I)
  {
   const FString P=AppendPointer(Path,FString::FromInt(I));
   TSharedPtr<FJsonObject> H;
   if (!RequireObject((*Items)[I],P,H,S)||!CheckAllowedKeys(*H,{TEXT("space"),TEXT("exact"),TEXT("min"),TEXT("max")},P,S)) { return false; }
   auto& Rule=Out.Hirelings.AddDefaulted_GetRef();
   if (const auto V=FindExactField(*H,TEXT("space")))
   {
    const FString Location=AppendPointer(P,TEXT("space"));FString Value;
    if (!GrantValues::Text(V,Location,Value,S)) { return false; }
    Rule.Space=SpaceCode(Value);
    if (!Out.Spaces.Contains(Rule.Space)||Used.Contains(Rule.Space)) { return Fail(S,Codes::InvalidFieldValue,Location,TEXT("Unknown or repeated staffing space.")); }
    Used.Add(Rule.Space);
   }
   else if (Items->Num()!=1) { return Fail(S,Codes::MissingRequiredField,AppendPointer(P,TEXT("space")),TEXT("Specify a space for each count.")); }
   const bool bExact=FindExactField(*H,TEXT("exact")).IsValid();
   const bool bRange=FindExactField(*H,TEXT("max")).IsValid();
   if (bExact&&(FindExactField(*H,TEXT("min"))||bRange)) { return Fail(S,Codes::InvalidFieldValue,P,TEXT("An exact hireling count cannot include bounds.")); }
   Rule.Kind=bExact?Count::Exact:bRange?Count::Range:Count::Minimum;
   FString Literal;
   if (!ReadRequiredInteger(*H,bExact?TEXT("exact"):TEXT("min"),P,1,MAX_int32,Rule.Count,Literal,S)) { return false; }
   if (bRange&&!ReadRequiredInteger(*H,TEXT("max"),P,Rule.Count,MAX_int32,Rule.Maximum,Literal,S)) { return false; }
  }
  return Used.IsEmpty()||Used.Num()==Out.Spaces.Num()||Fail(S,Codes::InvalidFieldValue,Path,TEXT("Missing staffing for a listed space."));
 }

 bool ReadPrimary(const FJsonObject& O,const FString& At,FDnd5eFacility& Out,FReadState& S)
 {
  Out.Header.DisplayName=Out.Identity.Name;
  auto& Origin=Out.Header.Provenance[0];
  Out.SourceRecordJson=Origin.AdditionalMetadataJson;
  FString Type;
  if (!ReadRequiredString(O,TEXT("facilityType"),At,Type,S)||!ReadCodes(O,TEXT("space"),At,SpaceCode,Out.Spaces,S)||
      !ReadSourceMemberships(O,At,Origin.Memberships,S)) { return false; }
  if (Type.Equals(TEXT("basic"),ESearchCase::CaseSensitive))
  {
   Out.Kind=EDnd5eFacilityKind::Basic;
   for (const TCHAR* Key:{TEXT("level"),TEXT("orders"),TEXT("hirelings"),TEXT("prerequisite")})
   {
    if (FindExactField(O,Key)) { return Fail(S,Codes::InvalidFieldValue,AppendPointer(At,Key),TEXT("A basic facility cannot declare special facility fields.")); }
   }
  }
  else if (Type.Equals(TEXT("special"),ESearchCase::CaseSensitive))
  {
   Out.Kind=EDnd5eFacilityKind::Special;
   FString Literal;
   if (!ReadRequiredInteger(O,TEXT("level"),At,1,20,Out.Level,Literal,S)||!ReadCodes(O,TEXT("orders"),At,OrderCode,Out.Orders,S)||
       !ReadStaffing(O,At,Out,S)) { return false; }
  }
  else { return Fail(S,Codes::InvalidFieldValue,AppendPointer(At,TEXT("facilityType")),TEXT("Expected basic or special.")); }
  if (!ReadRequirementsAndHints(O,At,Out.Prerequisites,Out.SupplementaryTextHint,Out.SupplementaryImagesHint,S)) { return false; }
  TSharedPtr<FJsonValue> Entries;
  if (!ReadRequiredValue(O,TEXT("entries"),EJson::Array,At,Entries,S)||!ReadBlocks(Entries,AppendPointer(At,TEXT("entries")),Out.Description,S)) { return false; }
  if (Out.Description.IsEmpty()) { return Fail(S,Codes::InvalidFieldValue,AppendPointer(At,TEXT("entries")),TEXT("Expected facility content.")); }
  static const TSet<FString> Known={TEXT("name"),TEXT("source"),TEXT("page"),TEXT("facilityType"),TEXT("level"),TEXT("prerequisite"),TEXT("space"),
   TEXT("orders"),TEXT("hirelings"),TEXT("entries"),TEXT("hasFluff"),TEXT("hasFluffImages"),TEXT("srd"),TEXT("srd52"),TEXT("basicRules"),TEXT("basicRules2024")};
  for (const auto& Key:GrantValues::Keys(O))
  {
   if (Known.Contains(Key)) { continue; }
   const FString P=AppendPointer(At,Key);
   if (Key==TEXT("_copy")||Key==TEXT("_versions")) { return Fail(S,Codes::UnsupportedRequiredValue,P,TEXT("Facility inheritance is unsupported.")); }
   auto& Field=Out.PreservedFields.AddDefaulted_GetRef();Field.Field=Key;Field.Metadata=MakeContentMetadata(P,S);
   if (!SerializeValue(FindExactField(O,*Key),Field.SourceJson,P,S)) { return false; }
   AddDiagnostic(S,EDnd5eDiagnosticSeverity::Warning,TEXT("Dnd5e.Bastions.PreservedDeclaration"),P,TEXT("Unknown facility declaration retained."));
  }
  return true;
 }
}

FDnd5eJsonFacilityReadResult FDnd5eJsonFacilityReader::ReadDocuments(const TArray<FDnd5eJsonDocument>& Documents)
{
 return Dnd5eJsonReader::Publications::Read<FDnd5eFacility,FDnd5eJsonFacilityReadResult,FDnd5eFacilityCatalog>(
  Documents,{{TEXT("facility"),TEXT("facilityFluff"),Dnd5e::Category::Facility}},TEXT("Dnd5e.Bastions.InvalidInput"),
  Dnd5e::Bastions::TryMakeId,Dnd5eJsonReader::Bastions::ReadPrimary);
}
